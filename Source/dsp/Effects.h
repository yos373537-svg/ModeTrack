#pragma once
#include "Common.h"

namespace mt {
class Gate {
public:
    void prepare(float s) { sr = s; env = 0; gain = 1; hold = 0; open = true; }
    void set(float th, float rng, float att, float rel) {
        openT = dbToGain(th); closeT = dbToGain(th - 3); floorG = dbToGain(rng);
        a = timeCoef(att, sr); r = timeCoef(rel, sr); envR = timeCoef(20, sr);
    }
    float tick(float peak) {
        env = peak > env ? peak : envR * env + (1 - envR) * peak;
        if (env >= openT) { open = true; hold = (int) (0.03f * sr); }
        else if (env < closeT) { if (hold > 0) --hold; else open = false; }
        const float t = open ? 1.0f : floorG, c = t > gain ? a : r;
        return gain = t + c * (gain - t);
    }
private:
    float sr = 44100, env = 0, gain = 1, openT = 0, closeT = 0, floorG = 0, a = 0, r = 0, envR = 0;
    int hold = 0; bool open = true;
};

// Compresor en dB, enlazado en estéreo, rodilla suave de 6 dB.
class Compressor {
public:
    void prepare(float s) { sr = s; red = 0; }
    void set(float th, float ra, float att, float rel) { thresh = th; ratio = ra; a = timeCoef(att, sr); r = timeCoef(rel, sr); }
    static float curve(float inDb, float th, float ratio) {
        const float knee = 6, over = inDb - th, slope = 1.0f / ratio - 1.0f;
        if (2 * over <= -knee) return inDb;
        if (2 * over >= knee) return inDb + slope * over;
        const float x = over + knee / 2;
        return inDb + slope * x * x / (2 * knee);
    }
    float tick(float peak) {
        const float in = gainToDb(peak), want = in - curve(in, thresh, ratio);
        const float c = want > red ? a : r;
        red = want + c * (red - want);
        return dbToGain(-red);
    }
    float reductionDb() const { return red; }
private:
    float sr = 44100, thresh = -18, ratio = 3, a = 0, r = 0, red = 0;
};

// Divide la banda sibilante y atenúa solo esa parte: x - (1-g) * banda.
class DeEsser {
public:
    void prepare(float s) { sr = s; env = 0; red = 0; for (auto& b : bp) b.reset(); }
    void set(float f, float th, float ra, float amount) {
        for (auto& b : bp) b.k = Coefs::make(Coefs::BandPass, sr, f, 1.4f);
        thresh = th; ratio = ra; amt = amount * 0.01f;
        a = timeCoef(0.5f, sr); r = timeCoef(60, sr);
    }
    void tick(float& l, float& rr) {
        const float bl = bp[0].tick(l), br = bp[1].tick(rr);
        const float pk = std::max(std::abs(bl), std::abs(br));
        env = pk + (pk > env ? a : r) * (env - pk);
        red = std::max(0.0f, gainToDb(env) - thresh) * (1 - 1 / ratio) * amt;
        const float cut = 1 - dbToGain(-red);
        l -= cut * bl; rr -= cut * br;
    }
    float red = 0;
private:
    float sr = 44100, env = 0, thresh = -25, ratio = 2, amt = 1, a = 0, r = 0;
    Biquad bp[2];
};

class Stereo {
public:
    void prepare(float s) {
        sr = s; side.prepare((int) (0.02f * sr)); hp.reset();
        hp.k = Coefs::make(Coefs::HighPass, sr, 300, 0.707f);
        width.prepare(sr, 20, 1); bal.prepare(sr, 20, 0); mono.prepare(sr, 10, 0);
    }
    void tick(float& l, float& r, float w, float balance, bool ms, bool monoCheck) {
        const float ww = width.next(w * 0.01f), b = bal.next(balance * 0.01f);
        float m = 0.5f * (l + r), s = 0.5f * (l - r);
        side.push(hp.tick(m));
        // Con width > 100 % se crea lateral a partir del medio (útil con voz mono).
        // Al sumar en mono se cancela.
        s = s * ww + std::max(0.0f, ww - 1) * 0.5f * side.read(0.012f * sr);
        const float gl = std::min(1.0f, 1 - b), gr = std::min(1.0f, 1 + b);
        if (ms) { m *= gl; s *= gr; }
        l = m + s; r = m - s;
        if (!ms) { l *= gl; r *= gr; }
        const float k = mono.next(monoCheck ? 1.0f : 0.0f), sum = 0.5f * (l + r);
        l += k * (sum - l); r += k * (sum - r);
    }
private:
    float sr = 44100; DelayLine side; Biquad hp; Smooth width, bal, mono;
};

// Reverb FDN de 8 líneas con matriz Householder y decaimiento RT60.
class Reverb {
public:
    void prepare(float s) {
        sr = s;
        for (auto& l : lines) l.prepare((int) (0.11f * sr));
        for (auto& p : pre) p.prepare((int) (0.21f * sr));
        for (auto& v : lp) v = 0;
        for (int i = 0; i < 8; ++i) len[i].prepare(sr, 80, base[i] * sr * 0.001f);
        preS.prepare(sr, 50, 0.02f * sr);
    }
    void set(int type, float preMs, float decay) {
        static const float size[3] = { 1.0f, 0.45f, 0.65f }, damp[3] = { 0.35f, 0.45f, 0.1f };
        scale = size[type]; damping = damp[type]; preTarget = std::max(1.0f, preMs * 0.001f * sr);
        for (int i = 0; i < 8; ++i) fb[i] = std::pow(10.0f, -3.0f * base[i] * scale * 0.001f / decay);
    }
    void tick(float inL, float inR, float& outL, float& outR) {
        const float pd = preS.next(preTarget);
        pre[0].push(inL); pre[1].push(inR);
        const float x[2] = { pre[0].read(pd), pre[1].read(pd) };
        float y[8], sum = 0;
        for (int i = 0; i < 8; ++i) {
            const float v = lines[i].read(len[i].next(base[i] * scale * sr * 0.001f));
            lp[i] = v + damping * (lp[i] - v) + 1.0e-20f;
            y[i] = lp[i] * fb[i]; sum += y[i];
        }
        for (int i = 0; i < 8; ++i) lines[i].push(y[i] - sum * 0.25f + x[i & 1] * 0.35f);
        outL = (y[0] - y[2] + y[4] - y[6]) * 0.6f;
        outR = (y[1] - y[3] + y[5] - y[7]) * 0.6f;
    }
private:
    const float base[8] = { 31.3f, 37.9f, 43.7f, 53.1f, 61.7f, 71.9f, 83.3f, 97.1f };
    float sr = 44100, scale = 1, damping = 0.3f, preTarget = 1, fb[8] = {}, lp[8] = {};
    DelayLine lines[8], pre[2]; Smooth len[8], preS;
};

class Delay {
public:
    void prepare(float s) {
        sr = s; for (auto& l : lines) l.prepare((int) (4.1f * sr));
        time.prepare(sr, 120, 0.375f * sr); lp[0] = lp[1] = 0;
    }
    static float syncMs(int div, double bpm) {
        static const float beats[8] = { 0.25f, 0.5f, 0.75f, 1.0f, 2.0f / 3.0f, 1.5f, 2.0f, 4.0f };
        return std::min(4000.0f, beats[div] * (float) (60000.0 / std::max(20.0, bpm)));
    }
    void tick(float inL, float inR, float& outL, float& outR, float ms, float feedback, bool pingPong) {
        const float d = time.next(ms * 0.001f * sr), f = feedback * 0.01f;
        outL = lines[0].read(d); outR = lines[1].read(d);
        lp[0] += 0.55f * (outL - lp[0]) + 1.0e-20f; lp[1] += 0.55f * (outR - lp[1]) + 1.0e-20f;
        if (pingPong) { lines[0].push(0.5f * (inL + inR) + f * lp[1]); lines[1].push(f * lp[0]); }
        else          { lines[0].push(inL + f * lp[0]);               lines[1].push(inR + f * lp[1]); }
    }
private:
    float sr = 44100, lp[2] = {}; DelayLine lines[2]; Smooth time;
};

// Limitador de picos (ataque instantáneo), techo -0.3 dBFS.
class Limiter {
public:
    void prepare(float s) { g = 1; rel = timeCoef(80, s); }
    void tick(float& l, float& r) {
        const float ceil = 0.966f, pk = std::max(std::abs(l), std::abs(r));
        const float want = pk > ceil ? ceil / pk : 1.0f;
        g = want < g ? want : want + rel * (g - want);
        l *= g; r *= g;
    }
private:
    float g = 1, rel = 0;
};
}
