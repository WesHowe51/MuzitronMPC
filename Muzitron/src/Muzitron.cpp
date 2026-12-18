// Muzitron - a Max Crook "Musitron" / Clavioline-style lead for Akai MPC standalone
// By Wes Howe. Built with the MPC Plugin SDK (MIT). v0.2: defaults voiced against the "Runaway" solo.
//
// SPDX-License-Identifier: MIT
//
// v0.4: Voices 1-8 (default 1 = the original mono behaviour) and a Reset button on each page.
// v0.6: Vib Shape knob Sine/Triangle/Saw/Square, vibrato always centred; Vib Rate 1.0-10.0 Hz in 0.1 Hz steps;
//       CC1 is a knob (Off / Vib Depth / Depth+Rate); CC76/CC74/CC91 are latching on/off buttons;
//       Voices becomes the latching Polyphonic button (Off = 1 voice mono with glide, On = 8 voices).
//
// Signal path (Voices = 1: one voice, monophonic, high-note priority, legato):
//   pulse oscillator (+ sub-octave square)
//   [Voices > 1: up to 8 voices, each (pulse + sub) * its own amp envelope, summed, then:]
//   -> reed high-pass  -> "tone tab" formant (SVF low-pass + resonant band-pass)
//   -> fixed 3.7 kHz resonance (+12 dB, Q 5; measured on the record) - the piercing edge
//   -> amp envelope * CC11 swell (the Clavioline knee lever)   [in poly the envelopes are applied per voice]
//   -> asymmetric tube-amp drive -> speaker low-pass (Speaker knob, 12 dB/oct)
//   -> spring "slap" echo (dark, short, feedback)  -> DC blocker -> output level -> L+R
// Poly: one shared vibrato, filters, tube amp, speaker and echo. Glide works only when Voices = 1.
//   pulse oscillator (+ sub-octave square)
//   -> reed high-pass  -> "tone tab" formant (SVF low-pass + resonant band-pass)
//   -> fixed 3.7 kHz resonance (+12 dB, Q 5; measured on the record) - the piercing edge
//   -> amp envelope * CC11 swell (the Clavioline knee lever)
//   -> asymmetric tube-amp drive -> speaker low-pass (Speaker knob, 12 dB/oct)
//   -> spring "slap" echo (dark, short, feedback)  -> DC blocker -> output level -> L+R
//
// Pitch: standard A440, equal temperament, no transpose (use the MPC's own tune controls).
// MIDI: notes, pitch bend (Bend Range param), CC11 expression (Swell), CC123/120 all notes off.

#include "mpc_plugin.h"
#include "dsp/math.h"
#include "dsp/oscillator.h"
#include "dsp/svf.h"
#include "dsp/biquad.h"
#include "dsp/adsr.h"
#include "dsp/onepole.h"
#include "dsp/smoother.h"
#include "dsp/delay_line.h"

#include <cmath>
#include <thread>
#include <atomic>
#include <chrono>

// Fixed voicing constants (tuned against the 1961 record; override with build.py --define NAME=VALUE)
#ifndef MUZITRON_PRESENCE_HZ
#define MUZITRON_PRESENCE_HZ 3700.0f
#endif
#ifndef MUZITRON_PRESENCE_DB
#define MUZITRON_PRESENCE_DB 12.0f
#endif
#ifndef MUZITRON_PRESENCE_Q
#define MUZITRON_PRESENCE_Q 5.0f
#endif

using namespace mpc::dsp;

class Muzitron : public mpc::Plugin
{
public:
    // Order must match the addParam() calls. Param 0 is nudged by the MPC on prepare: Pulse Width is harmless.
    enum Params
    {
        kPulseWidth, kSubMix, kTone, kResonance,
        kVibRate, kVibDepth, kVibDelay, kGlide,
        kAttack, kRelease, kSwell, kDrive,
        kEchoTime, kEchoFeedback, kEchoMix, kOutput,
        kBendRange, kVibShape, kSpeaker,
        kCc1, kCc76, kCc74, kCc91,
        kVoices, kResetTone, kResetVib, kResetEcho, kResetMidi,
        kNumParams
    };

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo i;
        i.name = "Muzitron";
        i.vendor = "Wes Howe";
        i.uniqueId = MPC_FOURCC('M', 'u', 'z', 'i');   // "Muzi"; must match "uid" in plugin.json
        i.version = 1000;                              // 1.0.0
        i.isInstrument = true;
        i.numInputs = 0;
        i.numOutputs = 2;
        i.tailSamples = 44100 * 4;                     // echo tail
        return i;
    }

    Muzitron() : mpc::Plugin(makeInfo())
    {
        using namespace mpc;
        addParam(floatParam("pw",      "Pulse Width",  5.0f, 50.0f, 28.0f, "%", 0));
        addParam(floatParam("sub",     "Sub Octave",   0.0f, 100.0f, 0.0f, "%", 0));
        addParam(logParam  ("tone",    "Tone",         300.0f, 6000.0f, 3000.0f, "Hz", 0));
        addParam(floatParam("reso",    "Resonance",    0.0f, 100.0f, 35.0f, "%", 0));
        addParam(floatParam("vrate",   "Vib Rate",     1.0f, 10.0f, 5.6f, "Hz", 1));   // v0.6: 1.0-10.0 Hz, snapped to 0.1 Hz
        addParam(floatParam("vdepth",  "Vib Depth",    0.0f, 150.0f, 60.0f, "ct", 0));
        addParam(floatParam("vdelay",  "Vib Delay",    0.0f, 1000.0f, 0.0f, "ms", 0));
        addParam(floatParam("glide",   "Glide",        0.0f, 500.0f, 0.0f, "ms", 0, 0.5f));
        addParam(logParam  ("atk",     "Attack",       1.0f, 500.0f, 5.0f, "ms", 0));
        addParam(logParam  ("rel",     "Release",      5.0f, 2000.0f, 80.0f, "ms", 0));
        addParam(floatParam("swell",   "Swell CC11",   0.0f, 100.0f, 100.0f, "%", 0));
        addParam(floatParam("drive",   "Tube Drive",   0.0f, 100.0f, 20.0f, "%", 0));
        addParam(floatParam("etime",   "Echo Time",    30.0f, 400.0f, 100.0f, "ms", 0));
        addParam(floatParam("efb",     "Echo Feedback", 0.0f, 90.0f, 25.0f, "%", 0));
        addParam(floatParam("emix",    "Echo Mix",     0.0f, 100.0f, 20.0f, "%", 0));
        addParam(floatParam("out",     "Output",       -40.0f, 6.0f, -6.0f, "dB", 1));
        addParam(intParam  ("bend",    "Bend Range",   0, 12, 2, "st"));
        addParam(choiceParam("vshape", "Vib Shape",    {"Sine", "Triangle", "Saw", "Square"}, 0));   // v0.6: always centred
        addParam(logParam  ("spk",     "Speaker",      1500.0f, 12000.0f, 3500.0f, "Hz", 0));
        // v0.3 MIDI CC wheel mappings (only take-over switches; they change nothing until a CC arrives)
        { mpc::Param p = mpc::choiceParam("cc1",  "CC1 Wheel",  {"Off", "Vib Depth", "Depth+Rate"}, 2); p.automatable = false; addParam(p); }   // v0.6: knob
        { mpc::Param p = mpc::boolParam("cc76", "CC76", true); p.automatable = false; addParam(p); }   // v0.6: latching 3D button (Vib Rate)
        { mpc::Param p = mpc::boolParam("cc74", "CC74", true); p.automatable = false; addParam(p); }   // v0.6: latching 3D button (Tone+Drive)
        { mpc::Param p = mpc::boolParam("cc91", "CC91", true); p.automatable = false; addParam(p); }   // v0.6: latching 3D button (Echo Mix)
        // v0.4: polyphony (1 = mono, exactly as before) and one self-resetting Reset button per page
        { mpc::Param p = mpc::boolParam("voices", "Polyphonic", false); p.automatable = false; addParam(p); }   // v0.6: Off = 1 voice, On = 8 voices
        { mpc::Param p = mpc::boolParam("reset_tone", "Reset TONE",    false); p.automatable = false; addParam(p); }
        { mpc::Param p = mpc::boolParam("reset_vib",  "Reset VIBRATO", false); p.automatable = false; addParam(p); }
        { mpc::Param p = mpc::boolParam("reset_echo", "Reset ECHO",    false); p.automatable = false; addParam(p); }
        { mpc::Param p = mpc::boolParam("reset_midi", "Reset MIDI",    false); p.automatable = false; addParam(p); }
        if (numParams() != kNumParams) mpc::log("Muzitron: parameter count mismatch (%d vs %d)", numParams(), (int)kNumParams);
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        sr_ = (float)sampleRate;
        osc_.setSampleRate(sampleRate); osc_.setWave(Wave::Square);
        sub_.setSampleRate(sampleRate); sub_.setWave(Wave::Square); sub_.setPulseWidth(0.5f);
        formant_.setSampleRate(sampleRate);
        presence_.setCoeffs(BiquadCoeffs::peak(sampleRate, MUZITRON_PRESENCE_HZ, MUZITRON_PRESENCE_Q, MUZITRON_PRESENCE_DB));
        reedHp_.setCutoff(140.0f, sampleRate);
        speaker_.setSampleRate(sampleRate);
        echoLp_.setCutoff(2800.0f, sampleRate);
        echoHp_.setCutoff(180.0f, sampleRate);
        dc_.prepare(sampleRate, 10.0f);
        env_.setSampleRate(sampleRate);
        echo_.prepare((int)(0.45f * sampleRate) + 8);   // allocation: prepare only
        for (int v = 0; v < kMaxVoices; ++v)
        {
            Voice& vc = voices_[(size_t)v];
            vc.osc.setSampleRate(sampleRate); vc.osc.setWave(Wave::Square);
            vc.sub.setSampleRate(sampleRate); vc.sub.setWave(Wave::Square); vc.sub.setPulseWidth(0.5f);
            vc.env.setSampleRate(sampleRate);
        }
        polyGainSm_.setTime(20.0f, sampleRate);
        vibSmoothCoef_ = 1.0f - std::exp(-(float)kCtrl / (0.0015f * (float)sampleRate));   // ~1.5 ms at control rate
        pitch_.setTime(1.0f, sampleRate);
        swellSm_.setTime(15.0f, sampleRate);
        outSm_.setTime(10.0f, sampleRate);
        echoTimeSm_.setTime(80.0f, sampleRate);
        if (!notifier_.joinable()) notifier_ = std::thread([this] { notifierLoop(); });
        reset();
    }

    ~Muzitron() override
    {
        quit_.store(true);
        if (notifier_.joinable()) notifier_.join();
    }

    void reset() override
    {
        env_.reset(); formant_.reset(); presence_.reset(); reedHp_.reset(); speaker_.reset();
        echoLp_.reset(); echoHp_.reset(); dc_.reset(); echo_.reset();
        numHeld_ = 0; curNote_ = -1; bend_ = 0.0f; cc11_ = 1.0f;
        for (auto& vc : voices_) { vc.env.reset(); vc.held = false; vc.note = -1; }
        polyHeld_ = 0; polyGainSm_.snap(1.0f);
        vibPhase_ = 0.0f; vibSamples_ = 0; ctr_ = 0; vibSmooth_ = 0.0f;
        swellSm_.snap(1.0f);
        outSm_.snap(dbToGain(get(kOutput)));
        echoTimeSm_.snap(get(kEchoTime) * 0.001f * sr_);
        pitch_.snap(60.0f);
    }

    // v0.4: a Reset button was switched on (touchscreen, Q-Link, automation or state load).
    void parameterChanged(int index, float plainValue) override
    {
        // v0.6: Vib Rate moves in 0.1 Hz steps (knob, Q-Link, CC1/CC76, automation, state load)
        if (index == kVibRate && !snappingRate_)
        {
            const float q = std::round(plainValue * 10.0f) / 10.0f;
            if (std::fabs(q - plainValue) > 0.002f)
            {
                snappingRate_ = true;
                set(kVibRate, q);
                snappingRate_ = false;
            }
            return;
        }
        if (index < kResetTone || index > kResetMidi || plainValue < 0.5f) return;
        // Only flag it: the audio thread does the reset and snaps the button back at the next block,
        // so a host that reads the button right after switching it on still sees "On".
        resetPending_[(size_t)(index - kResetTone)].store(true, std::memory_order_release);
    }

    void applyPendingResets()
    {
        for (int b = 0; b < 4; ++b)
            if (resetPending_[(size_t)b].exchange(false, std::memory_order_acq_rel))
                resetPage(kResetTone + b);
    }

    void process(mpc::ProcessContext& ctx) override
    {
        applyPendingResets();
        readParams();
        int pos = 0;
        for (int e = 0; e < ctx.numMidiEvents; ++e)
        {
            const mpc::MidiEvent& ev = ctx.midi[e];
            const int off = ev.sampleOffset < ctx.numFrames ? ev.sampleOffset : ctx.numFrames;
            if (off > pos) { render(ctx, pos, off); pos = off; }
            handleMidi(ev);
        }
        render(ctx, pos, ctx.numFrames);
        if (ctx.numOutputs > 1) for (int i = 0; i < ctx.numFrames; ++i) ctx.outputs[1][i] = ctx.outputs[0][i];
    }

private:
    static constexpr int kMaxHeld = 16;
    static constexpr int kCtrl = 16;   // control-rate interval (samples)

    static constexpr int kMaxVoices = 8;
    struct Voice
    {
        PolyBlepOsc osc, sub;
        ADSR env;
        int note = -1;
        bool held = false;
        uint32_t age = 0;
    };

    struct P { int vshape; float pw, sub, tone, reso, vrate, vdepth, vdelay, glide, swell, drive, etime, efb, emix, out, bend; } p_{};

    void readParams()
    {
        p_.pw = get(kPulseWidth) * 0.01f;  p_.sub = get(kSubMix) * 0.01f;
        p_.tone = get(kTone);              p_.reso = get(kResonance) * 0.01f;
        p_.vrate = get(kVibRate);          p_.vdepth = get(kVibDepth) * 0.01f;   // semitones
        p_.vdelay = get(kVibDelay) * 0.001f * sr_;
        p_.glide = get(kGlide);            p_.swell = get(kSwell) * 0.01f;
        p_.drive = get(kDrive) * 0.01f;    p_.etime = get(kEchoTime) * 0.001f * sr_;
        p_.efb = get(kEchoFeedback) * 0.01f; p_.emix = get(kEchoMix) * 0.01f;
        p_.out = dbToGain(get(kOutput));   p_.bend = (float)getInt(kBendRange);
        p_.vshape = getInt(kVibShape);
        p_.vrate = std::round(p_.vrate * 10.0f) / 10.0f;   // v0.6: 0.1 Hz steps
        speaker_.set(get(kSpeaker), 0.25f);
        env_.set(get(kAttack), 30.0f, 1.0f, get(kRelease));
        osc_.setPulseWidth(p_.pw);
        const int nv = getBool(kVoices) ? kMaxVoices : 1;   // v0.6: Polyphonic On = 8 voices, Off = 1 voice
        if (nv != nVoices_) voicesChanged(nv);
        for (int v = 0; v < kMaxVoices; ++v)
        {
            voices_[(size_t)v].osc.setPulseWidth(p_.pw);
            voices_[(size_t)v].env.set(get(kAttack), 30.0f, 1.0f, get(kRelease));
        }
        pitch_.setTime(p_.glide < 1.0f ? 0.5f : p_.glide, sr_);
        swellSm_.setTarget(1.0f - p_.swell * (1.0f - cc11_));
        outSm_.setTarget(p_.out);
        echoTimeSm_.setTarget(p_.etime);
        // drive: pre-gain 1..13, output compensation keeps the level roughly steady
        driveGain_ = 1.0f + p_.drive * 12.0f;
        driveComp_ = 1.0f / fastTanh(driveGain_ * 0.6f + kBias) ;
    }


    // v0.6 vibrato LFO: always centred (bipolar -1..+1 around the played note). Phase 0.25 = top, 0.75 = bottom,
    // matching the sine, so every shape starts at 0 and rises first.
    static float vibLfo(int shape, float ph)
    {
        switch (shape)
        {
        case 1:    // Triangle
            if (ph < 0.25f) return 4.0f * ph;
            if (ph < 0.75f) return 2.0f - 4.0f * ph;
            return 4.0f * ph - 4.0f;
        case 2:    // Saw: smooth ramp from -1 up to +1, jump back at the start of each cycle
            return 2.0f * ph - 1.0f;
        case 3:    // Square: +1 for the first half, -1 for the second half
            return ph < 0.5f ? 1.0f : -1.0f;
        default:   // Sine
            return fastSin01(ph);
        }
    }

    // Saw and Square jump; the jump is rounded over ~3 ms (one-pole) so it stays click-free.
    float shapeLfo(float lfo)
    {
        if (p_.vshape >= 2) { vibSmooth_ += vibSmoothCoef_ * (lfo - vibSmooth_); return vibSmooth_; }
        vibSmooth_ = lfo;
        return lfo;
    }

    // ----- monophonic note stack, high-note priority ---------------------------------------
    int highest() const { int h = -1; for (int i = 0; i < numHeld_; ++i) if (held_[i] > h) h = held_[i]; return h; }

    void noteOn(int note)
    {
        const bool wasHeld = numHeld_ > 0;
        for (int i = 0; i < numHeld_; ++i) if (held_[i] == note) { held_[i] = held_[--numHeld_]; break; }
        if (numHeld_ < kMaxHeld) held_[numHeld_++] = note;
        const int top = highest();
        if (!wasHeld)
        {
            // new phrase: retrigger envelope and vibrato delay; glide only if the last note is still ringing
            if (!(env_.isActive() && p_.glide >= 1.0f && curNote_ >= 0)) pitch_.snap((float)top);
            pitch_.setTarget((float)top);
            env_.noteOn();
            vibSamples_ = 0;
            osc_.resetPhase(0.0f); sub_.resetPhase(0.0f);
        }
        else
        {
            // legato: slide to the new top note, no retrigger (high-note priority: a lower note changes nothing)
            if (p_.glide < 1.0f) pitch_.snap((float)top);
            pitch_.setTarget((float)top);
        }
        curNote_ = top;
    }

    void noteOff(int note)
    {
        for (int i = 0; i < numHeld_; ++i) if (held_[i] == note) { held_[i] = held_[--numHeld_]; break; }
        if (numHeld_ == 0) { env_.noteOff(); return; }
        const int top = highest();
        if (top != curNote_)
        {
            if (p_.glide < 1.0f) pitch_.snap((float)top);
            pitch_.setTarget((float)top);
            curNote_ = top;
        }
    }

    void handleMidi(const mpc::MidiEvent& ev)
    {
        if (ev.isNoteOn()) { if (nVoices_ <= 1) noteOn(ev.note()); else polyNoteOn(ev.note()); }
        else if (ev.isNoteOff()) { if (nVoices_ <= 1) noteOff(ev.note()); else polyNoteOff(ev.note()); }
        else if (ev.isPitchBend()) bend_ = (float)ev.pitchBend() / 8192.0f;
        else if (ev.isAllNotesOff())
        {
            numHeld_ = 0; env_.noteOff();
            for (auto& vc : voices_) { vc.held = false; vc.env.noteOff(); }
            polyHeld_ = 0;
        }
        else if (ev.isController()) handleController(ev.controller(), ev.controllerValue());
    }

    // ----- v0.3: MIDI CC -> parameters (audio thread) ------------------------------------------
    // The CC value 0..127 becomes the parameter's normalised 0..1 position (knob fully left..right).
    // The parameter is set right away on the audio thread; the notifier thread then tells the host, so
    // the MPC screen/Q-Link shows the new value (host callbacks are avoided on the audio thread).
    void ccToParam(int param, int value)
    {
        setNormalised(param, value / 127.0f);
        hostDirty_[(size_t)param].store(true, std::memory_order_release);
    }

    void handleController(int cc, int value)
    {
        switch (cc)
        {
        case 11:   // expression pedal / wheel: live volume swell, exactly as in v0.2 (no knob moves)
            cc11_ = value / 127.0f;
            swellSm_.setTarget(1.0f - p_.swell * (1.0f - cc11_));
            break;
        case 1:    // mod wheel
        {
            const int mode = getInt(kCc1);
            if (mode >= 1) ccToParam(kVibDepth, value);
            if (mode >= 2) ccToParam(kVibRate, value);
            break;
        }
        case 76:   if (getInt(kCc76) >= 1) ccToParam(kVibRate, value); break;
        case 74:   if (getInt(kCc74) >= 1) { ccToParam(kTone, value); ccToParam(kDrive, value); } break;
        case 91:   if (getInt(kCc91) >= 1) ccToParam(kEchoMix, value); break;
        default:   break;
        }
    }

    // Notifier thread: tells the host about CC-moved parameters (a few ms later, never on the audio thread).
    void notifierLoop()
    {
        while (!quit_.load(std::memory_order_relaxed))
        {
            for (int i = 0; i < numParams() && i < kMaxTracked; ++i)
                if (hostDirty_[(size_t)i].exchange(false, std::memory_order_acq_rel))
                    notifyHostParameterChanged(i);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }

    static constexpr int kMaxTracked = 32;
    std::atomic<bool> hostDirty_[kMaxTracked] = {};
    std::atomic<bool> quit_{false};
    std::thread notifier_;

    static constexpr float kBias = 0.25f;   // asymmetry: even harmonics like a single-ended tube stage

    void render(mpc::ProcessContext& ctx, int from, int to)
    {
        float* out = ctx.outputs[0];
        const float vibInc = p_.vrate / sr_;
        const float vibRamp = 0.2f * sr_;            // vibrato fades in over 200 ms after the delay
        const float tanhBias = fastTanh(kBias);
        if (nVoices_ > 1) { renderPoly(ctx, from, to, vibInc, vibRamp, tanhBias); return; }
        for (int i = from; i < to; ++i)
        {
            // pitch / vibrato
            const float note = pitch_.process();
            vibPhase_ += vibInc; if (vibPhase_ >= 1.0f) vibPhase_ -= 1.0f;
            if (ctr_ <= 0)
            {
                ctr_ = kCtrl;
                float vAmt = 0.0f;
                if (vibSamples_ > p_.vdelay) vAmt = clamp((vibSamples_ - p_.vdelay) / vibRamp, 0.0f, 1.0f);
                const float s = shapeLfo(vibLfo(p_.vshape, vibPhase_));
                // Depth is the total swing. v0.6: always centred, the pitch swings half the depth either side of the note.
                const float vib = 0.5f * s * p_.vdepth * vAmt;
                const float hz = midiToHz(note + vib + bend_ * p_.bend);
                osc_.setFrequency(hz);
                sub_.setFrequency(hz * 0.5f);
                // tone tab: formant tracks the Tone knob (fixed, like the real tabs, not key-tracked)
                formant_.set(p_.tone, p_.reso * 0.92f);
            }
            --ctr_;
            ++vibSamples_;

            const float e = env_.process();
            float x = osc_.process() * 0.6f + sub_.process() * 0.6f * p_.sub;
            x = reedHp_.process(x);
            float lp, bp, hp;
            formant_.processAll(x, lp, bp, hp);
            x = lp + bp * (0.5f + p_.reso * 2.5f) + hp * 0.15f;
            x = presence_.process(x);
            x *= e * swellSm_.process();

            // tube amp: asymmetric soft saturation (bias removed again so silence stays silent)
            x = (fastTanh(x * driveGain_ * 0.6f + kBias) - tanhBias) * driveComp_;
            x = speaker_.process(x, SVF::Mode::Lowpass);

            // spring slap echo
            const float d = echo_.readLinear(echoTimeSm_.process());
            float fbSig = echoHp_.process(echoLp_.process(d));
            echo_.write(flushDenormal(softClip(x + fbSig * p_.efb)));
            float y = x + d * p_.emix;

            y = dc_.process(y);
            out[i] = sanitize(safety(y * outSm_.process() * 0.7f));
        }
    }

    // ----- v0.4 polyphony (Voices 2..8) ------------------------------------------------------
    int polyHeldCount() const { int n = 0; for (const auto& vc : voices_) if (vc.held) ++n; return n; }

    void polyNoteOn(int note)
    {
        const bool anyHeld = polyHeldCount() > 0;
        int v = -1;
        // 1) same note already held or still ringing: reuse that voice
        for (int i = 0; i < nVoices_; ++i)
            if (voices_[(size_t)i].note == note && (voices_[(size_t)i].held || voices_[(size_t)i].env.isActive())) { v = i; break; }
        // 2) a free voice
        if (v < 0)
            for (int i = 0; i < nVoices_; ++i)
                if (!voices_[(size_t)i].held && !voices_[(size_t)i].env.isActive()) { v = i; break; }
        // 3) steal the oldest releasing voice, else the oldest held voice
        if (v < 0)
        {
            uint32_t best = 0xffffffffu;
            for (int i = 0; i < nVoices_; ++i)
                if (!voices_[(size_t)i].held && voices_[(size_t)i].age < best) { best = voices_[(size_t)i].age; v = i; }
        }
        if (v < 0)
        {
            uint32_t best = 0xffffffffu;
            for (int i = 0; i < nVoices_; ++i)
                if (voices_[(size_t)i].age < best) { best = voices_[(size_t)i].age; v = i; }
        }
        if (v < 0) return;
        Voice& vc = voices_[(size_t)v];
        const bool wasSounding = vc.env.isActive();
        vc.note = note; vc.held = true; vc.age = ++ageCtr_;
        vc.env.noteOn();                                   // keeps the current level: smooth retrigger / steal
        if (!wasSounding) { vc.osc.resetPhase(0.0f); vc.sub.resetPhase(0.0f); }
        if (!anyHeld) vibSamples_ = 0;                     // new phrase: restart the vibrato delay, as in mono
        polyHeld_ = polyHeldCount();
    }

    void polyNoteOff(int note)
    {
        for (int i = 0; i < kMaxVoices; ++i)
        {
            Voice& vc = voices_[(size_t)i];
            if (vc.held && vc.note == note) { vc.held = false; vc.env.noteOff(); }
        }
        polyHeld_ = polyHeldCount();
    }

    // Voices knob moved: silence anything the new mode would leave hanging.
    void voicesChanged(int nv)
    {
        if (nVoices_ <= 1 && nv > 1)
        {
            // mono -> poly: move a sounding mono note onto poly voice 0 so it keeps ringing
            if (env_.isActive() && curNote_ >= 0)
            {
                Voice& vc = voices_[0];
                vc.env = env_; vc.note = curNote_; vc.held = numHeld_ > 0; vc.age = ++ageCtr_;
                vc.osc.resetPhase(0.0f); vc.sub.resetPhase(0.0f);
            }
            env_.reset(); numHeld_ = 0;
        }
        else if (nv <= 1 && nVoices_ > 1)
        {
            // poly -> mono: let every poly voice fade out with the mono envelope if one is still sounding
            float lvl = 0.0f; bool held = false; int loud = -1;
            for (int i = 0; i < kMaxVoices; ++i)
            {
                Voice& vc = voices_[(size_t)i];
                if (vc.env.isActive() && vc.env.level() >= lvl) { lvl = vc.env.level(); loud = i; }
                held = held || vc.held;
            }
            if (loud >= 0) { env_ = voices_[(size_t)loud].env; if (!held) env_.noteOff(); }
            for (auto& vc : voices_) { vc.held = false; vc.env.reset(); }
            numHeld_ = 0;
        }
        else
        {
            // poly -> fewer voices: release voices that fall outside the new limit
            for (int i = nv; i < kMaxVoices; ++i) { voices_[(size_t)i].held = false; voices_[(size_t)i].env.noteOff(); }
        }
        nVoices_ = nv;
        polyHeld_ = polyHeldCount();
    }

    void renderPoly(mpc::ProcessContext& ctx, int from, int to, float vibInc, float vibRamp, float tanhBias)
    {
        float* out = ctx.outputs[0];
        for (int i = from; i < to; ++i)
        {
            vibPhase_ += vibInc; if (vibPhase_ >= 1.0f) vibPhase_ -= 1.0f;
            if (ctr_ <= 0)
            {
                ctr_ = kCtrl;
                float vAmt = 0.0f;
                if (vibSamples_ > p_.vdelay) vAmt = clamp((vibSamples_ - p_.vdelay) / vibRamp, 0.0f, 1.0f);
                const float s = shapeLfo(vibLfo(p_.vshape, vibPhase_));
                vibNow_ = 0.5f * s * p_.vdepth * vAmt;   // v0.6: always centred
                for (int v = 0; v < kMaxVoices; ++v)
                {
                    Voice& vc = voices_[(size_t)v];
                    if (!vc.env.isActive()) continue;
                    const float hz = midiToHz((float)vc.note + vibNow_ + bend_ * p_.bend);   // no glide in poly
                    vc.osc.setFrequency(hz);
                    vc.sub.setFrequency(hz * 0.5f);
                }
                formant_.set(p_.tone, p_.reso * 0.92f);
                int active = 0;
                for (int v = 0; v < kMaxVoices; ++v) if (voices_[(size_t)v].env.isActive()) ++active;
                polyGainSm_.setTarget(active > 1 ? 1.0f / std::sqrt((float)active) : 1.0f);
            }
            --ctr_;
            ++vibSamples_;

            // each voice: (pulse + sub) * its own amp envelope, summed
            float x = 0.0f;
            for (int v = 0; v < kMaxVoices; ++v)
            {
                Voice& vc = voices_[(size_t)v];
                if (!vc.env.isActive()) continue;
                const float e = vc.env.process();
                x += (vc.osc.process() * 0.6f + vc.sub.process() * 0.6f * p_.sub) * e;
            }
            x *= polyGainSm_.process();

            // shared chain, same as mono
            x = reedHp_.process(x);
            float lp, bp, hp;
            formant_.processAll(x, lp, bp, hp);
            x = lp + bp * (0.5f + p_.reso * 2.5f) + hp * 0.15f;
            x = presence_.process(x);
            x *= swellSm_.process();

            x = (fastTanh(x * driveGain_ * 0.6f + kBias) - tanhBias) * driveComp_;
            x = speaker_.process(x, SVF::Mode::Lowpass);

            const float d = echo_.readLinear(echoTimeSm_.process());
            float fbSig = echoHp_.process(echoLp_.process(d));
            echo_.write(flushDenormal(softClip(x + fbSig * p_.efb)));
            float y = x + d * p_.emix;

            y = dc_.process(y);
            out[i] = sanitize(safety(y * outSm_.process() * 0.7f));
        }
    }

    // ----- v0.4 per-page Reset buttons ----------------------------------------------------------
    void resetToDefault(int param)
    {
        setNormalised(param, paramDefaultNormalised(param));
        hostDirty_[(size_t)param].store(true, std::memory_order_release);
    }
    float paramDefaultNormalised(int idx) const
    {
        const mpc::Param& pr = param(idx);
        return pr.toNormalised(pr.def);
    }

    void resetPage(int button)
    {
        static const int tone[] = { kPulseWidth, kSubMix, kTone, kResonance, kDrive, kAttack, kRelease, kSpeaker, kOutput };
        static const int vib[]  = { kVibRate, kVibDepth, kVibShape, kVibDelay, kGlide, kSwell, kBendRange };
        static const int echo[] = { kEchoTime, kEchoFeedback, kEchoMix, kOutput };
        static const int midi[] = { kCc1, kCc76, kCc74, kCc91, kVoices };
        const int* list = tone; int n = (int)(sizeof tone / sizeof tone[0]);
        if (button == kResetVib)  { list = vib;  n = (int)(sizeof vib / sizeof vib[0]); }
        if (button == kResetEcho) { list = echo; n = (int)(sizeof echo / sizeof echo[0]); }
        if (button == kResetMidi) { list = midi; n = (int)(sizeof midi / sizeof midi[0]); }
        for (int i = 0; i < n; ++i) resetToDefault(list[i]);
        // snap the button itself back to Off
        setNormalised(button, 0.0f);
        hostDirty_[(size_t)button].store(true, std::memory_order_release);
    }

    // Output safety: transparent below 0.8, soft knee above, never past +-1 (extreme echo/drive settings).
    static float safety(float y)
    {
        const float a = std::fabs(y);
        if (a <= 0.8f) return y;
        const float l = 0.8f + 0.2f * fastTanh((a - 0.8f) * 5.0f);
        return y < 0.0f ? -l : l;
    }

    float sr_ = 44100.0f;
    PolyBlepOsc osc_, sub_;
    SVF formant_;
    Biquad presence_;
    OnePoleHP reedHp_, echoHp_;
    OnePoleLP echoLp_;
    SVF speaker_;
    DCBlocker dc_;
    ADSR env_;
    DelayLine echo_;
    Smoother pitch_, swellSm_, outSm_, echoTimeSm_;
    int held_[kMaxHeld] = {0};
    int numHeld_ = 0, curNote_ = -1, ctr_ = 0, vibSamples_ = 0;
    float bend_ = 0.0f, cc11_ = 1.0f, vibPhase_ = 0.0f, driveGain_ = 1.0f, driveComp_ = 1.0f;
    // v0.4
    Voice voices_[kMaxVoices];
    int nVoices_ = 1, polyHeld_ = 0;
    uint32_t ageCtr_ = 0;
    float vibNow_ = 0.0f;
    float vibSmooth_ = 0.0f, vibSmoothCoef_ = 0.2f;
    Smoother polyGainSm_;
    std::atomic<bool> resetPending_[4] = {};
    bool snappingRate_ = false;
};

MPC_PLUGIN_ENTRY(Muzitron)
