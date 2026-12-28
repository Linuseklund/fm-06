// P-800 FX - Knob FX for the MPC Sample (and an insert effect on other MPCs)
// by Linus Eklund.
//
// The sound of the P-800 synth's signal path applied to any sample:
//   input -> drive -> 24 dB resonant low-pass (two cascaded biquads, like the
//   P-800's shared VCF) whose cutoff is swept by the MG (triangle LFO)
//   -> P-800 stereo chorus.
//
// Parameter 0 is an output Level (not on a knob), so the host's nudge is harmless.
// Knobs:        Cutoff | Reso   | Chorus
// SHIFT knobs:  MG Rate | MG Depth | Drive
//

#include "mpc_plugin.h"

#include <cmath>
#include <vector>

namespace {

enum ParamIndex
{
    kLevel = 0,    // dB output level (parameter 0: nudged by the host, harmless)
    kCutoff,       // Hz
    kReso,         // %
    kChorus,       // %
    kRate,         // Hz
    kDepth,        // %
    kDrive,        // %
    kNumParams
};

constexpr int   kMaxChannels = 2;
constexpr float kPi          = 3.14159265358979f;

struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void lowpass(float f, float q, float sr)
    {
        f = mpc::clamp(f, 20.0f, 0.45f * sr);
        const float w = 2.0f * kPi * f / sr, cs = std::cos(w), al = std::sin(w) / (2.0f * q), a0 = 1.0f + al;
        b0 = (1.0f - cs) * 0.5f / a0; b1 = (1.0f - cs) / a0; b2 = b0; a1 = -2.0f * cs / a0; a2 = (1.0f - al) / a0;
    }
    float process(float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0.0f; }
};

struct Smoother
{
    float value = 0.0f;
    float rate  = 0.002f;
    void  snap(float v) { value = v; }
    float next(float target) { value += rate * (target - value); return value; }
};

} // namespace

class P800FX : public mpc::Plugin
{
public:
    P800FX() : mpc::Plugin(makeInfo())
    {
        addParam(mpc::floatParam("level",  "Level",   -24.0f, 6.0f,     0.0f,     "dB", 1));
        addParam(mpc::logParam  ("cutoff", "Cutoff",   40.0f, 18000.0f, 18000.0f, "Hz", 0));
        addParam(mpc::floatParam("reso",   "Reso",     0.0f,  100.0f,   20.0f,    "%",  0));
        addParam(mpc::floatParam("chorus", "Chorus",   0.0f,  100.0f,   60.0f,    "%",  0));
        addParam(mpc::logParam  ("rate",   "MG Rate",  0.1f,  20.0f,    0.8f,     "Hz", 2));
        addParam(mpc::floatParam("depth",  "MG Depth", 0.0f,  100.0f,   0.0f,     "%",  0));
        addParam(mpc::floatParam("drive",  "Drive",    0.0f,  100.0f,   10.0f,    "%",  0));

        // Program 0 is what the MPC Sample loads: an open filter with chorus,
        // so the effect is useful the moment it is selected.
        addProgram("P-800 Chorus", {0.0f, 18000.0f, 20.0f, 60.0f, 0.8f, 0.0f, 10.0f});
        addProgram("Poly Sweep",   {0.0f, 900.0f,   65.0f, 50.0f, 0.25f, 70.0f, 25.0f});
        addProgram("Dark Pad",     {0.0f, 1400.0f,  30.0f, 80.0f, 0.4f, 15.0f, 15.0f});
        addProgram("Acid Wobble",  {-3.0f, 600.0f,   85.0f, 0.0f,  4.0f, 60.0f, 60.0f});
    }

    void prepare(double sampleRate, int maxBlockSize) override
    {
        (void)maxBlockSize;
        sr_ = (float)sampleRate;
        const int len = (int)(sr_ * 0.05f) + 4;
        delay_[0].assign((size_t)len, 0.0f);
        delay_[1].assign((size_t)len, 0.0f);
        reset();
    }

    void reset() override
    {
        for (int ch = 0; ch < kMaxChannels; ++ch) { f1_[ch].reset(); f2_[ch].reset(); }
        for (auto& d : delay_) std::fill(d.begin(), d.end(), 0.0f);
        dw_ = 0;
        cutoff_.snap(std::log2(get(kCutoff)));
        chorus_.snap(get(kChorus) * 0.01f);
        drive_.snap(get(kDrive) * 0.01f);
        level_.snap(std::pow(10.0f, get(kLevel) / 20.0f));
    }

    void process(mpc::ProcessContext& ctx) override
    {
        const int numFrames   = ctx.numFrames;
        const int numChannels = mpc::clamp(ctx.numOutputs, 0, kMaxChannels);
        if (delay_[0].empty()) { for (int ch = 0; ch < numChannels; ++ch) for (int i = 0; i < numFrames; ++i) ctx.outputs[ch][i] = 0.0f; return; }

        const float targetLogCut = std::log2(get(kCutoff));
        const float reso   = get(kReso) * 0.01f;
        const float q2     = 0.7f + std::pow(reso, 1.6f) * 18.0f;
        const float rate   = get(kRate);
        const float depthOct = get(kDepth) * 0.01f * 3.0f;   // up to +/-3 octaves
        const float targetChorus = get(kChorus) * 0.01f;
        const float targetDrive  = get(kDrive) * 0.01f;
        const int   N = (int)delay_[0].size();
        const float targetLevel = std::pow(10.0f, get(kLevel) / 20.0f);

        for (int i = 0; i < numFrames; ++i)
        {
            // MG: triangle LFO
            lfoPh_ += rate / sr_; if (lfoPh_ >= 1.0f) lfoPh_ -= 1.0f;
            const float tri = lfoPh_ < 0.5f ? lfoPh_ * 4.0f - 1.0f : 3.0f - lfoPh_ * 4.0f;
            const float logCut = cutoff_.next(targetLogCut);
            if ((i & 15) == 0)
            {
                const float fc = std::exp2(logCut + tri * depthOct);
                for (int ch = 0; ch < numChannels; ++ch) { f1_[ch].lowpass(fc, 0.5f, sr_); f2_[ch].lowpass(fc, q2, sr_); }
            }
            const float drive = drive_.next(targetDrive);
            const float pre   = 1.0f + drive * 6.0f;
            const float chorus = chorus_.next(targetChorus);
            const float lvl = level_.next(targetLevel) / (1.0f + 0.4f * chorus);   // keep level steady as chorus is added

            // chorus LFO (P-800: ~0.55 Hz, inverted between the two taps)
            chPh_ += 0.55f / sr_; if (chPh_ >= 1.0f) chPh_ -= 1.0f;
            const float m = std::sin(2.0f * kPi * chPh_) * 0.0025f * sr_;

            float y[kMaxChannels] = {0.0f, 0.0f};
            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float dry = (ctx.inputs != nullptr && ch < ctx.numInputs && ctx.inputs[ch] != nullptr) ? ctx.inputs[ch][i] : 0.0f;
                float x = std::tanh(dry * pre) / std::tanh(pre);         // drive, level-compensated
                x = f2_[ch].process(f1_[ch].process(x));
                y[ch] = std::tanh(x * 1.1f) / 1.1f;                       // keep resonance tame
            }
            const float mono = numChannels > 1 ? 0.5f * (y[0] + y[1]) : y[0];
            delay_[0][(size_t)dw_] = mono;
            delay_[1][(size_t)dw_] = mono;
            const float tl = read(0, sr_ * 0.012f + m, N), tr = read(1, sr_ * 0.016f - m, N);
            dw_ = (dw_ + 1) % N;

            if (numChannels > 1)
            {
                ctx.outputs[0][i] = lvl * (y[0] + chorus * (0.9f * tl + 0.1f * tr));
                ctx.outputs[1][i] = lvl * (y[1] + chorus * (0.1f * tl + 0.9f * tr));
            }
            else if (numChannels == 1)
            {
                ctx.outputs[0][i] = lvl * (y[0] + chorus * 0.5f * (tl + tr));
            }
        }
    }

    void parameterChanged(int index, float plainValue) override { (void)index; (void)plainValue; }

private:
    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo info;
        info.name         = "P-800 FX";
        info.vendor       = "Linus Eklund";
        info.uniqueId     = MPC_FOURCC(kUid[0], kUid[1], kUid[2], kUid[3]);
        info.version      = 1000;
        info.isInstrument = false;
        info.numInputs    = 2;
        info.numOutputs   = 2;
        info.tailSamples  = 4410;           // chorus delay line
        return info;
    }

    static constexpr char kUid[5] = "LLC3";

    float read(int c, float d, int N) const
    {
        float p = (float)dw_ - d;
        while (p < 0.0f) p += (float)N;
        const int i0 = (int)p % N, i1 = (i0 + 1) % N;
        const float fr = p - std::floor(p);
        return delay_[c][(size_t)i0] + (delay_[c][(size_t)i1] - delay_[c][(size_t)i0]) * fr;
    }

    Biquad   f1_[kMaxChannels], f2_[kMaxChannels];
    std::vector<float> delay_[2];
    int      dw_ = 0;
    float    lfoPh_ = 0.0f, chPh_ = 0.0f;
    Smoother cutoff_, chorus_, drive_, level_;
    float    sr_ = 44100.0f;
};

MPC_PLUGIN_ENTRY(P800FX)
