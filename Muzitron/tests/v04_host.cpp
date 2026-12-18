// v04_host.cpp - VST2 host for Muzitron v0.4 polyphony + Reset button tests.
// Usage: v04_host <plugin.so> <script.txt> [out.wav]
//  on <note> | off <note> | alloff | cc <cc> <v> | run <blocks> | set <idx> <norm> | show <label>
//  expect <idx> <plain> <label>   (checks a parameter's plain value)
#include "mpc_vst2_abi.h"
#include <dlfcn.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <string>
#include <vector>
#include <chrono>
#include <thread>
static AEffect* gE = nullptr;
struct Auto { int idx; float v; };
static std::vector<Auto> autos;
static VstIntPtr hostCb(AEffect*, VstInt32 op, VstInt32 index, VstIntPtr, void*, float opt)
{
    if (op == audioMasterAutomate) autos.push_back({(int)index, opt});
    if (op == audioMasterVersion) return 2400;
    return 0;
}
static float out[2][128]; static float* outs[2] = {out[0], out[1]};
static float inb[2][128] = {}; static float* ins[2] = {inb[0], inb[1]};
static std::vector<float> rec; static bool bad = false; static double cpuSec = 0; static long blocks = 0;
static void block()
{
    auto t0 = std::chrono::steady_clock::now();
    gE->processReplacing(gE, ins, outs, 128);
    cpuSec += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    ++blocks;
    for (int i = 0; i < 128; ++i) { float v = out[0][i]; if (!std::isfinite(v)) bad = true; rec.push_back(v); }
}
static void midi(int st, int a, int b)
{
    VstMidiEvent ev; std::memset(&ev, 0, sizeof ev); ev.type = kVstMidiType; ev.byteSize = sizeof ev;
    ev.midiData[0] = (char)st; ev.midiData[1] = (char)a; ev.midiData[2] = (char)b;
    struct { VstInt32 n; VstIntPtr r; VstEvent* e[1]; } evs; evs.n = 1; evs.r = 0; evs.e[0] = (VstEvent*)&ev;
    gE->dispatcher(gE, effProcessEvents, 0, 0, &evs, 0);
}
static void name(int i, char* buf) { std::memset(buf, 0, 64); gE->dispatcher(gE, effGetParamName, i, 0, buf, 0); }
static float plain(int i)
{
    char tx[64]; std::memset(tx, 0, 64); gE->dispatcher(gE, effGetParamDisplay, i, 0, tx, 0);
    if (!std::strcmp(tx, "On")) return 1; if (!std::strcmp(tx, "Off")) return 0;
    return (float)std::atof(tx);
}
static void showAutos()
{
    std::this_thread::sleep_for(std::chrono::milliseconds(40));
    std::printf("  host notifications: %zu\n", autos.size());
    for (auto& a : autos) { char nm[64]; name(a.idx, nm); for (char* c = nm; *c; ++c) if (*c == '\n') *c = '/'; std::printf("    automate P%d %s = %.4f\n", a.idx, nm, a.v); }
    autos.clear();
}
static int fails = 0;
int main(int argc, char** argv)
{
    void* lib = dlopen(argv[1], RTLD_NOW); if (!lib) { std::fprintf(stderr, "dlopen: %s\n", dlerror()); return 2; }
    auto entry = (AEffect* (*)(audioMasterCallback))dlsym(lib, "VSTPluginMain");
    gE = entry(hostCb);
    gE->dispatcher(gE, effOpen, 0, 0, nullptr, 0);
    gE->dispatcher(gE, effSetSampleRate, 0, 0, nullptr, 44100.0f);
    gE->dispatcher(gE, effSetBlockSize, 0, 128, nullptr, 0);
    gE->dispatcher(gE, effMainsChanged, 0, 1, nullptr, 0);
    FILE* f = std::fopen(argv[2], "r"); char line[256];
    while (std::fgets(line, sizeof line, f))
    {
        char cmd[32] = {0}, lab[160] = {0}; int a = 0, b = 0; float x = 0;
        if (std::sscanf(line, "%31s", cmd) != 1) continue;
        if (cmd[0] == '#') continue;
        if (!std::strcmp(cmd, "on")) { std::sscanf(line, "%*s %d", &a); midi(0x90, a, 100); }
        else if (!std::strcmp(cmd, "off")) { std::sscanf(line, "%*s %d", &a); midi(0x80, a, 0); }
        else if (!std::strcmp(cmd, "alloff")) midi(0xB0, 123, 0);
        else if (!std::strcmp(cmd, "cc")) { std::sscanf(line, "%*s %d %d", &a, &b); midi(0xB0, a, b); }
        else if (!std::strcmp(cmd, "run")) { std::sscanf(line, "%*s %d", &a); for (int i = 0; i < a; ++i) block(); }
        else if (!std::strcmp(cmd, "set")) { std::sscanf(line, "%*s %d %f", &a, &x); gE->setParameter(gE, a, x); }
        else if (!std::strcmp(cmd, "mark")) { std::sscanf(line, "%*s %159[^\n]", lab); std::printf("MARK %s sample %zu\n", lab, rec.size()); }
        else if (!std::strcmp(cmd, "show")) { std::sscanf(line, "%*s %159[^\n]", lab); std::printf("--- %s\n", lab); showAutos(); }
        else if (!std::strcmp(cmd, "params"))
        {
            std::sscanf(line, "%*s %159[^\n]", lab); std::printf("--- params %s\n", lab);
            for (int i = 0; i < gE->numParams; ++i) { char nm[64], tx[64]; name(i, nm); for (char* c = nm; *c; ++c) if (*c == '\n') *c = '/'; std::memset(tx, 0, 64); gE->dispatcher(gE, effGetParamDisplay, i, 0, tx, 0); std::printf("  P%02d %-14s %s\n", i, nm, tx); }
        }
        else if (!std::strcmp(cmd, "expect"))
        {
            std::sscanf(line, "%*s %d %f %159[^\n]", &a, &x, lab);
            char tx[64]; std::memset(tx, 0, 64); gE->dispatcher(gE, effGetParamDisplay, a, 0, tx, 0);
            float v = plain(a);
            bool ok = std::fabs(v - x) < 0.051f || !std::strcmp(tx, lab);
            char nm[64]; name(a, nm); for (char* c = nm; *c; ++c) if (*c == '\n') *c = '/';
            std::printf("  %s P%02d %-14s = %s (expected %.4g)  [%s]\n", ok ? "PASS" : "FAIL", a, nm, tx, x, lab);
            if (!ok) ++fails;
        }
    }
    if (argc > 3)
    {
        FILE* w = std::fopen(argv[3], "wb");
        uint32_t n = (uint32_t)rec.size(), dl = n * 2 * 2, sr = 44100;
        auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, w); }; auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, w); };
        std::fwrite("RIFF", 1, 4, w); u32(36 + dl); std::fwrite("WAVEfmt ", 1, 8, w); u32(16); u16(1); u16(2); u32(sr); u32(sr * 4); u16(4); u16(16);
        std::fwrite("data", 1, 4, w); u32(dl);
        for (float v : rec) { int s = (int)std::lround(std::fmax(-1.f, std::fmin(1.f, v)) * 32767); int16_t q = (int16_t)s; std::fwrite(&q, 2, 1, w); std::fwrite(&q, 2, 1, w); }
        std::fclose(w);
    }
    float pk = 0; for (float v : rec) pk = std::fmax(pk, std::fabs(v));
    std::printf("peak %.4f (%.2f dBFS)  non-finite: %s  CPU %.3f%% of real time (%ld blocks)\n", pk, 20 * std::log10(pk + 1e-12), bad ? "YES" : "no",
                100.0 * cpuSec / (blocks * 128 / 44100.0), blocks);
    std::printf("expectation failures: %d\n", fails);
    gE->dispatcher(gE, effMainsChanged, 0, 0, nullptr, 0);
    gE->dispatcher(gE, effClose, 0, 0, nullptr, 0);
    return (bad || fails) ? 1 : 0;
}
