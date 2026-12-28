#pragma once
#include "Common.h"

namespace mt {
// Afinador monofónico en tiempo real:
//  1) detección de periodo YIN (gruesa sobre señal diezmada, refinada a frecuencia completa)
//  2) cuantización a la escala, con Retune y Humanize
//  3) cambio de tono por línea de retardo con saltos de un periodo exacto y fundido
class PitchCorrector {
public:
    void prepare(float sampleRate) {
        sr = sampleRate;
        dec = std::max(1, (int) std::lround(sr / 11025.0f));
        maxP = (int) (sr / 70.0f) + 1;  minP = (int) (sr / 1000.0f);
        latency = maxP * 3 / 2;
        hop = (int) (sr * 0.005f);
        ring.assign((size_t) maxP * 3, 0.0f); frame.assign(ring.size(), 0.0f);
        small.assign(ring.size() / (size_t) dec + 1, 0.0f);
        diff.assign((size_t) (maxP / dec) + 2, 0.0f);
        for (auto& l : lines) l.prepare(latency + maxP * 3);
        lp1.k = lp2.k = Coefs::make(Coefs::LowPass, sr, 1800.0f, 0.707f);
        reset();
    }
    void reset() {
        std::fill(ring.begin(), ring.end(), 0.0f);
        for (auto& l : lines) std::fill(l.buf.begin(), l.buf.end(), 0.0f);
        lp1.reset(); lp2.reset();
        rp = count = 0; delay = oldDelay = (float) latency; fade = 0; fadeLen = 1;
        period = 0; shift = target = 0; note = -1; held = 0;
    }
    int latencySamples() const { return latency; }

    void set(int keyIn, int scaleIn, float retuneIn, float humanIn, float amountIn) {
        key = keyIn; scale = scaleIn; retune = retuneIn; human = humanIn * 0.01f; amount = amountIn * 0.01f;
    }

    // dry = señal retardada exactamente "latency"; l/r quedan con la señal afinada.
    void process(float& l, float& r, float& dryL, float& dryR) {
        ring[(size_t) rp] = lp2.tick(lp1.tick(0.5f * (l + r)));
        if (++rp >= (int) ring.size()) rp = 0;
        lines[0].push(l); lines[1].push(r);
        if (++count >= hop) { count = 0; analyse(); }

        // suavizado de la corrección en semitonos
        const float tau = std::pow(retune * 0.01f, 2.0f) * 400.0f
                        + (held > 0.15f ? human * 300.0f : 0.0f);
        const float a = tau < 0.5f ? 0.0f : timeCoef(tau, sr);
        shift = target + a * (shift - target);
        const float ratio = std::pow(2.0f, shift / 12.0f);
        delay += 1.0f - ratio;

        const float p = period > 0 ? period : (float) maxP * 0.5f;
        if (fade <= 0) {
            float jump = 0;
            if (delay < (float) latency - 0.55f * p) jump = p;
            else if (delay > (float) latency + 0.55f * p) jump = -p;
            if (jump != 0) { oldDelay = delay; delay += jump; fadeLen = std::max(8, (int) (p * 0.4f)); fade = fadeLen; }
        } else oldDelay += 1.0f - ratio;
        delay = std::clamp(delay, 2.0f, (float) (latency + maxP * 2));

        const float g = fade > 0 ? (float) fade / (float) fadeLen : 0.0f;
        float out[2];
        for (int c = 0; c < 2; ++c)
            out[c] = lines[c].read(delay + 1) * (1 - g) + lines[c].read(std::max(2.0f, oldDelay) + 1) * g;
        if (fade > 0) --fade;
        dryL = lines[0].read((float) latency + 1); dryR = lines[1].read((float) latency + 1);
        l = out[0]; r = out[1];
    }

    // Lecturas para la interfaz
    std::atomic<float> detectedHz { 0 }, correctionCents { 0 };
    std::atomic<int> noteClass { -1 };

private:
    bool inScale(int midi) const {
        static const int major[12] = {1,0,1,0,1,1,0,1,0,1,0,1};
        static const int minor[12] = {1,0,1,1,0,1,0,1,1,0,1,0};
        if (scale == 2) return true;
        const int d = ((midi - key) % 12 + 12) % 12;
        return (scale == 0 ? major : minor)[d] != 0;
    }
    float difference(int tau, int win) const {
        float s = 0; const int start = (int) frame.size() - win;
        for (int i = start; i < (int) frame.size(); ++i) { const float d = frame[(size_t) i] - frame[(size_t) (i - tau)]; s += d * d; }
        return s;
    }
    void analyse() {
        const int n = (int) ring.size();
        float energy = 0;
        for (int i = 0; i < n; ++i) { const float v = ring[(size_t) ((rp + i) % n)]; frame[(size_t) i] = v; energy += v * v; }
        if (std::sqrt(energy / (float) n) < 0.003f) return unvoiced();

        const int m = n / dec, offset = n - m * dec;
        for (int i = 0; i < m; ++i) small[(size_t) i] = frame[(size_t) (offset + i * dec)];
        const int hi = std::min(maxP / dec, m / 2), lo = std::max(2, minP / dec), win = m - hi;
        float running = 0; diff[0] = 1;
        for (int t = 1; t <= hi; ++t) {
            float s = 0;
            for (int i = hi; i < hi + win; ++i) { const float d = small[(size_t) i] - small[(size_t) (i - t)]; s += d * d; }
            running += s;
            diff[(size_t) t] = running > 0 ? s * (float) t / running : 1;
        }
        int best = -1;
        for (int t = lo; t < hi; ++t)
            if (diff[(size_t) t] < 0.15f) { while (t + 1 < hi && diff[(size_t) t + 1] < diff[(size_t) t]) ++t; best = t; break; }
        if (best < 0) return unvoiced();

        // refinado a resolución completa + interpolación parabólica
        const int fullWin = std::min(maxP, n - maxP - dec - 2);
        int bt = best * dec; float bv = difference(bt, fullWin);
        for (int t = std::max(2, best * dec - dec); t <= best * dec + dec; ++t) {
            const float v = difference(t, fullWin);
            if (v < bv) { bv = v; bt = t; }
        }
        const float ym = difference(bt - 1, fullWin), yp = difference(bt + 1, fullWin);
        const float den = ym - 2 * bv + yp;
        period = (float) bt + (std::abs(den) > 1e-12f ? std::clamp(0.5f * (ym - yp) / den, -0.5f, 0.5f) : 0.0f);

        const float hz = sr / period;
        const float midi = 69.0f + 12.0f * std::log2(hz / 440.0f);
        int nearest = -1; float dist = 100;
        for (int c = (int) midi - 3; c <= (int) midi + 4; ++c)
            if (inScale(c) && std::abs((float) c - midi) < dist) { dist = std::abs((float) c - midi); nearest = c; }
        // histéresis para que no salte entre dos notas
        if (note >= 0 && inScale(note) && std::abs((float) note - midi) < dist + 0.2f) nearest = note;
        held = nearest == note ? held + (float) hop / sr : 0.0f;
        note = nearest;
        target = ((float) note - midi) * amount;
        detectedHz = hz; correctionCents = target * 100.0f; noteClass = note % 12;
    }
    void unvoiced() { target = 0; note = -1; held = 0; detectedHz = 0; correctionCents = 0; noteClass = -1; }

    float sr = 44100, delay = 0, oldDelay = 0, period = 0, shift = 0, target = 0, held = 0;
    float retune = 25, human = 0, amount = 1;
    int key = 0, scale = 0, dec = 4, maxP = 0, minP = 0, latency = 0, hop = 0, rp = 0, count = 0, fade = 0, fadeLen = 1, note = -1;
    std::vector<float> ring, frame, small, diff;
    DelayLine lines[2];
    Biquad lp1, lp2;
};
}
