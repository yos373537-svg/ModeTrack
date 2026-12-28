#pragma once
#include "../Params.h"
#include "Effects.h"
#include "PitchCorrector.h"

namespace mt {
// Gate -> AutoTune -> Comp -> EQ -> DeEsser -> Stereo -> Delay -> Reverb -> Output
class Chain {
public:
    void prepare(double sampleRate) {
        sr = (float) sampleRate;
        gate.prepare(sr); tune.prepare(sr); comp.prepare(sr); deess.prepare(sr);
        stereo.prepare(sr); reverb.prepare(sr); delay.prepare(sr); limiter.prepare(sr);
        for (auto& ch : eq) for (auto& b : ch) b.reset();
        for (auto& l : bypassLine) l.prepare(tune.latencySamples() + 2);
        first = true;
    }
    int latency() const { return tune.latencySamples(); }

    // Coeficientes del EQ (también los usa la gráfica).
    static void eqCoefs(const float* p, float sr, Coefs (&c)[6]) {
        c[0] = Coefs::make(Coefs::HighPass,  sr, p[p_eqLowCut], 0.707f);
        c[1] = Coefs::make(Coefs::LowShelf,  sr, p[p_eqLowF], 0.707f, p[p_eqLow]);
        c[2] = Coefs::make(Coefs::Peak,      sr, p[p_eqLowMidF], 0.9f, p[p_eqLowMid]);
        c[3] = Coefs::make(Coefs::Peak,      sr, p[p_eqHighMidF], 0.9f, p[p_eqHighMid]);
        c[4] = Coefs::make(Coefs::Peak,      sr, p[p_eqHighF], 0.8f, p[p_eqHigh]);
        c[5] = Coefs::make(Coefs::HighShelf, sr, p[p_eqAirF], 0.707f, p[p_eqAir]);
    }

    void process(float* left, float* right, int n, const float* params, double bpm) {
        for (int i = 0; i < n; i += 32)
            block(left + i, right + i, std::min(32, n - i), params, bpm);
    }

    PitchCorrector tune;
    std::atomic<float> compReduction { 0 }, inPeak[2] {}, outPeak[2] {};

private:
    static void blend(float& l, float& r, float dl, float dr, float k) { l = dl + k * (l - dl); r = dr + k * (r - dr); }

    void block(float* L, float* R, int n, const float* target, double bpm) {
        // suavizado de parámetros continuos (sin clics ni zipper)
        const float a = first ? 0.0f : std::exp(-(float) n / (0.02f * sr));
        for (int i = 0; i < numParams; ++i)
            p[i] = paramInfo[i].kind == Kind::Float ? target[i] + a * (p[i] - target[i]) : target[i];
        const int onIds[] = { p_gateOn, p_tuneOn, p_compOn, p_eqOn, p_deOn, p_stOn, p_dlyOn, p_revOn, p_outOn, p_limiterOn };
        if (first) { for (int i = 0; i < 10; ++i) on[i] = p[onIds[i]]; byp = p[p_bypass]; first = false; }

        gate.set(p[p_gateThresh], p[p_gateRange], p[p_gateAttack], p[p_gateRelease]);
        tune.set((int) p[p_tuneKey], (int) p[p_tuneScale], p[p_tuneRetune], p[p_tuneHumanize], p[p_tuneAmount]);
        comp.set(p[p_compThresh], p[p_compRatio], p[p_compAttack], p[p_compRelease]);
        deess.set(p[p_deFreq], p[p_deThresh], p[p_deRatio], p[p_deAmount]);
        reverb.set((int) p[p_revType], p[p_revPre], p[p_revDecay]);
        Coefs c[6]; eqCoefs(p, sr, c);
        for (auto& ch : eq) for (int b = 0; b < 6; ++b) ch[b].k = c[b];

        const float makeup = dbToGain(p[p_compMakeup]), cmix = p[p_compMix] * 0.01f, out = dbToGain(p[p_outGain]);
        const float dms = p[p_dlySync] > 0.5f ? Delay::syncMs((int) p[p_dlyDiv], bpm) : p[p_dlyTime];
        const float step = 1.0f - std::exp(-1.0f / (0.008f * sr));
        float pkIn[2] = {}, pkOut[2] = {};

        for (int s = 0; s < n; ++s) {
            float l = std::isfinite(L[s]) ? L[s] : 0.0f, r = std::isfinite(R[s]) ? R[s] : 0.0f;
            pkIn[0] = std::max(pkIn[0], std::abs(l)); pkIn[1] = std::max(pkIn[1], std::abs(r));
            for (int i = 0; i < 10; ++i) on[i] += step * (p[onIds[i]] - on[i]);
            byp += step * (p[p_bypass] - byp);
            bypassLine[0].push(l); bypassLine[1].push(r);
            const float bl = bypassLine[0].read((float) latency() + 1), br = bypassLine[1].read((float) latency() + 1);

            float dl = l, dr = r;
            const float gg = gate.tick(std::max(std::abs(l), std::abs(r)));
            blend(l *= gg, r *= gg, dl, dr, on[0]);

            tune.process(l, r, dl, dr);
            blend(l, r, dl, dr, on[1]);

            const float cg = comp.tick(std::max(std::abs(l), std::abs(r))) * makeup;
            const float wet = 1 + cmix * (cg - 1);
            dl = l; dr = r; l *= wet; r *= wet; blend(l, r, dl, dr, on[2]);

            dl = l; dr = r;
            for (auto& b : eq[0]) l = b.tick(l);
            for (auto& b : eq[1]) r = b.tick(r);
            blend(l, r, dl, dr, on[3]);

            dl = l; dr = r; deess.tick(l, r); blend(l, r, dl, dr, on[4]);
            dl = l; dr = r; stereo.tick(l, r, p[p_stWidth], p[p_stBalance], p[p_stMS] > 0.5f, p[p_stMono] > 0.5f); blend(l, r, dl, dr, on[5]);

            // apagar delay/reverb corta la entrada y funde la cola
            float wl, wr;
            delay.tick(l * on[6], r * on[6], wl, wr, dms, p[p_dlyFeedback], p[p_dlyMode] < 0.5f);
            const float dm = p[p_dlyMix] * 0.01f * on[6]; l += wl * dm; r += wr * dm;
            reverb.tick(l * on[7], r * on[7], wl, wr);
            const float rm = p[p_revMix] * 0.01f * on[7]; l += rm * (wl - 0.5f * l); r += rm * (wr - 0.5f * r);

            const float og = 1 + on[8] * (out - 1); l *= og; r *= og;
            dl = l; dr = r; limiter.tick(l, r); blend(l, r, dl, dr, on[9]);
            l = std::clamp(l, -1.0f, 1.0f); r = std::clamp(r, -1.0f, 1.0f);

            blend(l, r, bl, br, 1 - byp);
            L[s] = l; R[s] = r;
            pkOut[0] = std::max(pkOut[0], std::abs(l)); pkOut[1] = std::max(pkOut[1], std::abs(r));
        }
        for (int c2 = 0; c2 < 2; ++c2) {
            inPeak[c2] = std::max(pkIn[c2], inPeak[c2].load() * 0.995f);
            outPeak[c2] = std::max(pkOut[c2], outPeak[c2].load() * 0.995f);
        }
        compReduction = comp.reductionDb();
    }

    float sr = 44100, p[numParams] = {}, on[10] = {}, byp = 0; bool first = true;
    Gate gate; Compressor comp; DeEsser deess; Stereo stereo; Reverb reverb; Delay delay; Limiter limiter;
    Biquad eq[2][6]; DelayLine bypassLine[2];
};
}
