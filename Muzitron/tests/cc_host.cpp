// cc_host.cpp - tiny VST2 host for Muzitron v0.3 CC tests.
// Sends MIDI CC / notes, runs audio blocks, then prints parameter values and the audioMasterAutomate
// notifications the plugin sent to the host (what makes the MPC screen knobs move).
// Usage: cc_host <plugin.so> <script.txt>
//   script lines:  cc <cc> <value> | note <n> <vel> <blocks> | run <blocks> | set <index> <norm> | show <label>
#include "mpc_vst2_abi.h"
#include <dlfcn.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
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
    if (op == audioMasterGetSampleRate) return 44100;
    if (op == audioMasterGetBlockSize) return 128;
    return 0;
}
static float out[2][128]; static float* outs[2] = {out[0], out[1]};
static float inb[2][128] = {}; static float* ins[2] = {inb[0], inb[1]};
static bool bad = false; static float peak = 0;
static void block()
{
    gE->processReplacing(gE, ins, outs, 128);
    for (int c = 0; c < 2; ++c) for (int i = 0; i < 128; ++i) { float v = out[c][i]; if (!std::isfinite(v)) bad = true; if (std::fabs(v) > peak) peak = std::fabs(v); }
}
static void midi(int st, int a, int b)
{
    VstMidiEvent ev; std::memset(&ev, 0, sizeof ev); ev.type = kVstMidiType; ev.byteSize = sizeof ev;
    ev.midiData[0] = (char)st; ev.midiData[1] = (char)a; ev.midiData[2] = (char)b;
    struct { VstInt32 n; VstIntPtr r; VstEvent* e[1]; } evs; evs.n = 1; evs.r = 0; evs.e[0] = (VstEvent*)&ev;
    gE->dispatcher(gE, effProcessEvents, 0, 0, &evs, 0);
}
static void name(int i, char* buf) { std::memset(buf, 0, 64); gE->dispatcher(gE, effGetParamName, i, 0, buf, 0); }
static void show(const char* label)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(40));   // let the plugin's notifier thread run
    int n = gE->numParams;
    std::printf("--- %s\n", label);
    for (int i = 0; i < n; ++i)
    {
        char nm[64], tx[64]; name(i, nm); std::memset(tx, 0, 64);
        gE->dispatcher(gE, effGetParamDisplay, i, 0, tx, 0);
        std::printf("  P%02d %-14s %-8s norm=%.4f\n", i, nm, tx, gE->getParameter(gE, i));
    }
    std::printf("  host automations so far: %zu\n", autos.size());
    for (auto& a : autos) { char nm[64]; name(a.idx, nm); std::printf("    audioMasterAutomate P%d %s = %.4f\n", a.idx, nm, a.v); }
    autos.clear();
}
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
        char cmd[32] = {0}, lab[128] = {0}; int a = 0, b = 0; float x = 0;
        if (std::sscanf(line, "%31s", cmd) != 1) continue;
        if (!std::strcmp(cmd, "cc")) { std::sscanf(line, "%*s %d %d", &a, &b); midi(0xB0, a, b); block(); }
        else if (!std::strcmp(cmd, "note")) { int blocks = 1; std::sscanf(line, "%*s %d %d %d", &a, &b, &blocks); midi(0x90, a, b); for (int i = 0; i < blocks; ++i) block(); midi(0x80, a, 0); }
        else if (!std::strcmp(cmd, "run")) { std::sscanf(line, "%*s %d", &a); for (int i = 0; i < a; ++i) block(); }
        else if (!std::strcmp(cmd, "set")) { std::sscanf(line, "%*s %d %f", &a, &x); gE->setParameter(gE, a, x); }
        else if (!std::strcmp(cmd, "show")) { std::sscanf(line, "%*s %127[^\n]", lab); show(lab); }
    }
    show("END");
    std::printf("peak %.3f  non-finite: %s\n", peak, bad ? "YES" : "no");
    gE->dispatcher(gE, effMainsChanged, 0, 0, nullptr, 0);
    gE->dispatcher(gE, effClose, 0, 0, nullptr, 0);
    return bad ? 1 : 0;
}
