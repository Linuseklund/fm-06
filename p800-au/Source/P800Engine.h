// P-800 synth engine – portable C++ port of the web P-800 (no JUCE dependency).
// 8 voices (one DCO each) or 4 voices in Double mode (DCO1+DCO2), footage-stacked
// band-limited wavetables, one shared 24 dB low-pass filter (like the original),
// three 6-stage DEGs, MG with delay, noise and stereo chorus.
#pragma once
#include <cmath>
#include <cstring>
#include <cstdint>
#include <vector>
#include <algorithm>
#include <complex>

namespace p800 {

static constexpr int kTableSize = 4096;
static constexpr int kBands = 11;        // harmonic limits 1024,512,...,1
static constexpr int kVoices = 8;

// ---------------- small radix-2 FFT for table building ----------------
inline void fft(std::vector<std::complex<double>>& a, bool inverse) {
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(a[i], a[j]);
    }
    for (size_t len = 2; len <= n; len <<= 1) {
        const double ang = 2 * M_PI / (double)len * (inverse ? 1 : -1);
        const std::complex<double> wl(std::cos(ang), std::sin(ang));
        for (size_t i = 0; i < n; i += len) {
            std::complex<double> w(1);
            for (size_t j = 0; j < len / 2; ++j) {
                auto u = a[i + j], v = a[i + j + len / 2] * w;
                a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl;
            }
        }
    }
}

// One DCO waveform (saw/square with 16'/8'/4'/2' footages) as mip-mapped tables.
struct WaveSet {
    int key = -1;
    bool silent = true;
    std::vector<float> band[kBands];   // band b holds harmonics <= 1024 >> b

    void build(int waveform, const int feet[4]) {
        int k = waveform;
        for (int i = 0; i < 4; ++i) k = k * 2 + (feet[i] ? 1 : 0);
        if (k == key) return;
        key = k;
        silent = !(feet[0] || feet[1] || feet[2] || feet[3]);
        double norm = 0;
        for (int b = 0; b < kBands; ++b) {
            const int limit = 1024 >> b;
            std::vector<std::complex<double>> spec(kTableSize, 0.0);
            for (int f = 0; f < 4; ++f) {
                if (!feet[f]) continue;
                const int m = 1 << f;
                for (int h = 1; h * m <= limit && h * m < kTableSize / 2; ++h) {
                    if (waveform == 1 && (h % 2) == 0) continue;     // square: odd partials
                    const double amp = 1.0 / h;
                    // sine partial: imag part
                    spec[h * m] += std::complex<double>(0, -amp / 2);
                    spec[kTableSize - h * m] += std::complex<double>(0, amp / 2);
                }
            }
            fft(spec, true);
            band[b].assign(kTableSize + 1, 0.f);
            for (int i = 0; i < kTableSize; ++i) band[b][i] = (float)spec[i].real();
            band[b][kTableSize] = band[b][0];
            if (b == 0) for (int i = 0; i < kTableSize; ++i) norm = std::max(norm, (double)std::fabs(band[0][i]));
        }
        if (norm > 0) for (auto& t : band) for (auto& s : t) s = (float)(s / norm);
    }
    // f16 = frequency of the 16' fundamental, sr = sample rate
    inline const float* tableFor(double f16, double sr) const {
        const double maxH = (sr * 0.45) / std::max(1.0, f16);
        int b = 0;
        while (b < kBands - 1 && (1024 >> b) > maxH) ++b;
        return band[b].data();
    }
};

// 6-stage DEG: Attack → Decay to Break point → Slope to Sustain → Release
struct Deg {
    enum Stage { Idle, Attack, Decay, Slope, Sustain, Release } st = Idle;
    double v = 0, peak = 1, t = 0;
    double A = .003, D = .1, B = 1, Sl = .1, S = 1, R = .1;
    static double tm(int x) { return x == 0 ? 0.003 : 0.005 * std::pow(1.29, x); }
    void set(const int* P, int base, double pk) {
        A = tm(P[base + 1]); D = tm(P[base + 2]); B = P[base + 3] / 31.0;
        Sl = tm(P[base + 4]); S = P[base + 5] / 31.0; R = tm(P[base + 6]); peak = pk;
    }
    void on() { st = Attack; t = 0; }
    void off() { if (st != Idle) st = Release; }
    inline double tick(double dt) {
        switch (st) {
            case Idle: return 0;
            case Attack: v += peak * dt / A; if (v >= peak) { v = peak; st = Decay; t = 0; } break;
            case Decay: { const double c = 1 - std::exp(-dt / (D / 3)); v += (peak * B - v) * c; t += dt; if (t >= D) { st = Slope; } break; }
            case Slope: case Sustain: { const double c = 1 - std::exp(-dt / (Sl / 3)); v += (peak * S - v) * c; break; }
            case Release: { const double c = 1 - std::exp(-dt / (R / 4)); v += (0 - v) * c; if (v < 1e-5) { v = 0; st = Idle; } break; }
        }
        return v;
    }
    bool active() const { return st != Idle; }
};

struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    void lowpass(double f, double q, double sr) {
        f = std::min(std::max(f, 10.0), sr * 0.45);
        const double w = 2 * M_PI * f / sr, cs = std::cos(w), al = std::sin(w) / (2 * q), a0 = 1 + al;
        b0 = (1 - cs) / 2 / a0; b1 = (1 - cs) / a0; b2 = b0; a1 = -2 * cs / a0; a2 = (1 - al) / a0;
    }
    inline double process(double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void reset() { z1 = z2 = 0; }
};

struct Voice {
    int note = -1; bool on = false; double age = 0;
    double ph1 = 0, ph2 = 0, f1 = 0, f2 = 0;
    Deg e1, e2, en;
    double amp2 = 0;
};

class Engine {
public:
    int P[100] = {};
    float volume = 0.7f;

    void prepare(double sampleRate) {
        sr = sampleRate;
        const int maxDelay = (int)(sr * 0.05) + 4;
        dl.assign(maxDelay, 0.f); dr.assign(maxDelay, 0.f); dw = 0;
        f1.reset(); f2.reset();
        for (auto& v : voices) v = Voice();
        held.clear();
    }

    void ensureWaves() {
        const int feet1[4] = {P[13], P[14], P[15], P[16]}, feet2[4] = {P[23], P[24], P[25], P[26]};
        w1.build(P[12], feet1); w2.build(P[22], feet2);
    }
    void noteOn(int n) {
        ensureWaves();
        held.push_back(n);
        sustained.erase(std::remove(sustained.begin(), sustained.end(), n), sustained.end());
        const bool dbl = P[18] != 0;
        const int nv = dbl ? 4 : kVoices;
        bool first = true;
        for (auto& v : voices) if (v.on) first = false;
        Voice* pick = nullptr;
        for (int i = 0; i < nv; ++i) if (voices[i].note == n) { pick = &voices[i]; break; }
        if (!pick) { double best = 1e30; for (int i = 0; i < nv; ++i) if (!voices[i].on && voices[i].age < best) { best = voices[i].age; pick = &voices[i]; } }
        if (!pick) { double best = 1e30; for (int i = 0; i < nv; ++i) if (voices[i].age < best) { best = voices[i].age; pick = &voices[i]; } }
        Voice& v = *pick;
        const double f = 440.0 * std::pow(2.0, (n - 69) / 12.0);
        static const double OM[3] = {0.5, 1, 2};
        static const int IV[5] = {0, 3, 4, 5, 7};
        v.f1 = f * OM[clampi(P[11], 0, 2)] * 0.5;
        v.f2 = f * OM[clampi(P[21], 0, 2)] * 0.5 * std::pow(2.0, IV[clampi(P[28], 0, 4)] / 12.0);
        v.e1.set(P, 40, w1.silent ? 0 : P[17] / 31.0 * 0.16); v.e1.on();
        if (dbl) { v.e2.set(P, 50, w2.silent ? 0 : P[27] / 31.0 * 0.16); v.e2.on(); } else { v.e2.st = Deg::Idle; v.e2.v = 0; }
        v.en.set(P, 40, P[32] / 15.0 * 0.12); v.en.on();
        kbdNote = n;
        if (P[38] || first) { fenv.set(P, 60, 1.0); fenv.on(); }
        if (first) { mgDelayPos = P[72] ? 0.0 : 1.0; }
        v.note = n; v.on = true; v.age = clock;
    }
    void noteOff(int n) {
        held.erase(std::remove(held.begin(), held.end(), n), held.end());
        if (std::find(held.begin(), held.end(), n) != held.end()) return;
        if (sustain) { sustained.push_back(n); return; }
        release(n);
    }
    void setSustain(bool s) {
        sustain = s;
        if (!s) { auto list = sustained; sustained.clear(); for (int n : list) if (std::find(held.begin(), held.end(), n) == held.end()) release(n); }
    }
    void allNotesOff() { held.clear(); sustained.clear(); for (auto& v : voices) if (v.on) release(v.note); }
    void setPitchBend(double b) { bend = b; }   // -1..1
    void setModWheel(double m) { modWheel = m; } // 0..1
    void doubleChanged() { allNotesOff(); }

    // renders stereo, adds nothing: overwrites L/R
    void render(float* L, float* R, int n) {
        ensureWaves();
        const double dt = 1.0 / sr;
        const bool dbl = P[18] != 0;
        const double lfoHz = 0.12 * std::pow(1.41, P[71]);
        const double mgDcoC = std::pow(P[73] / 15.0, 2) * 90 + modWheel * 45;
        const double mgVcfC = P[74] / 15.0 * 2400;
        const double bendC = bend * P[75] * 100;
        const double bendVcfC = P[76] ? bend * 1800 : 0;
        const double detune2 = std::pow(2.0, P[31] * 3.5 / 1200.0);
        const double cutBase = 20 * std::pow(2.0, P[33] / 99.0 * 10);
        const double q2 = 0.7 + std::pow(P[34] / 15.0, 1.6) * 20;
        const double egC = (P[36] ? -1 : 1) * P[37] / 15.0 * 7200;
        static const double KT[3] = {0, 0.5, 1};
        const double kbdC = (kbdNote - 60) * 100 * KT[clampi(P[35], 0, 2)];
        const double mgDelayRate = P[72] ? dt / (P[72] * 0.22) : 1;
        const bool chorusOn = P[77] != 0;
        const int nv = dbl ? 4 : kVoices;

        for (int i = 0; i < n; ++i) {
            // modulators
            lfoPh += lfoHz * dt; if (lfoPh >= 1) lfoPh -= 1;
            const double tri = lfoPh < 0.5 ? lfoPh * 4 - 1 : 3 - lfoPh * 4;
            mgDelayPos = std::min(1.0, mgDelayPos + mgDelayRate);
            const double lfo = tri * mgDelayPos;
            const double pitchMul = std::pow(2.0, (lfo * mgDcoC + bendC) / 1200.0);
            const double fe = fenv.tick(dt);

            if ((i & 15) == 0) {
                const double cents = kbdC + fe * egC + lfo * mgVcfC + bendVcfC;
                const double fc = cutBase * std::pow(2.0, cents / 1200.0);
                f1.lowpass(fc, 0.5, sr); f2.lowpass(fc, q2, sr);
            }

            double mix = 0;
            for (int k = 0; k < nv; ++k) {
                Voice& v = voices[k];
                const double a1 = v.e1.tick(dt), an = v.en.tick(dt), a2 = dbl ? v.e2.tick(dt) : 0;
                if (a1 <= 0 && a2 <= 0 && an <= 0) continue;
                if (a1 > 0 && !w1.silent) {
                    const double fr = v.f1 * pitchMul;
                    mix += a1 * lookup(w1.tableFor(fr, sr), v.ph1);
                    v.ph1 += fr * dt; v.ph1 -= std::floor(v.ph1);
                }
                if (a2 > 0 && !w2.silent) {
                    const double fr = v.f2 * pitchMul * detune2;
                    mix += a2 * lookup(w2.tableFor(fr, sr), v.ph2);
                    v.ph2 += fr * dt; v.ph2 -= std::floor(v.ph2);
                }
                if (an > 0) mix += an * white();
            }
            double y = f2.process(f1.process(mix));
            y = std::tanh(y * 1.2) / 1.2;   // gentle saturation keeps resonance tame

            float outL = (float)y, outR = (float)y;
            if (chorusOn || chorusWet > 0.0001) {
                chorusWet += ((chorusOn ? 0.75 : 0.0) - chorusWet) * 0.001;
                chPh += 0.55 * dt; if (chPh >= 1) chPh -= 1;
                const double m = std::sin(2 * M_PI * chPh) * 0.0025 * sr;
                dl[dw] = (float)y; dr[dw] = (float)y;
                const double tl = sr * 0.012 + m, trr = sr * 0.016 - m;
                const float sl = readDelay(dl, tl), srr = readDelay(dr, trr);
                // equal-power-ish pan of the two taps
                outL = (float)(y + chorusWet * (0.9 * sl + 0.1 * srr));
                outR = (float)(y + chorusWet * (0.1 * sl + 0.9 * srr));
                dw = (dw + 1) % (int)dl.size();
            }
            const float g = volume;
            L[i] = softLimit(outL * g);
            R[i] = softLimit(outR * g);
            clock += dt;
        }
        for (auto& v : voices) if (!v.on && !v.e1.active() && !v.e2.active() && !v.en.active()) v.note = v.note; // keep note for reuse
    }

private:
    double sr = 48000;
    Voice voices[kVoices];
    WaveSet w1, w2;
    Deg fenv;
    Biquad f1, f2;
    std::vector<int> held, sustained;
    bool sustain = false;
    double bend = 0, modWheel = 0, lfoPh = 0, mgDelayPos = 1, clock = 0, chPh = 0, chorusWet = 0;
    int kbdNote = 60;
    std::vector<float> dl, dr; int dw = 0;
    uint32_t rng = 22222;

    static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
    inline double white() { rng = rng * 1664525u + 1013904223u; return (rng >> 8) / 8388608.0 - 1.0; }
    static inline double lookup(const float* t, double ph) {
        const double x = ph * kTableSize; const int i = (int)x; const double fr = x - i;
        return t[i] + (t[i + 1] - t[i]) * fr;
    }
    inline float readDelay(const std::vector<float>& b, double d) const {
        const int N = (int)b.size(); double p = dw - d; while (p < 0) p += N;
        const int i = (int)p; const double fr = p - i; const int j = (i + 1) % N;
        return (float)(b[i % N] + (b[j] - b[i % N]) * fr);
    }
    static inline float softLimit(float x) { return x > 0.9f || x < -0.9f ? std::tanh(x) : x; }
    void release(int n) {
        for (auto& v : voices) if (v.on && v.note == n) { v.on = false; v.age = clock; v.e1.off(); v.e2.off(); v.en.off(); }
        bool any = false; for (auto& v : voices) if (v.on) any = true;
        if (!any) fenv.off();
    }
};

} // namespace p800
