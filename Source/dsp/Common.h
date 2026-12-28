#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <vector>

namespace mt {
constexpr float kPi = 3.14159265358979f;
inline float dbToGain(float db) { return std::pow(10.0f, db * 0.05f); }
inline float gainToDb(float g)  { return 20.0f * std::log10(std::max(g, 1.0e-6f)); }
// Coeficiente de un suavizado exponencial de constante de tiempo "ms".
inline float timeCoef(float ms, float sr) { return std::exp(-1.0f / (std::max(ms, 0.01f) * 0.001f * sr)); }

struct Smooth {
    float z = 0, a = 0;
    void prepare(float sr, float ms, float v) { a = timeCoef(ms, sr); z = v; }
    float next(float target) { return z = target + a * (z - target); }
};

// Línea de retardo con lectura interpolada. Memoria reservada solo en prepare().
struct DelayLine {
    std::vector<float> buf; int w = 0;
    void prepare(int maxSamples) { buf.assign((size_t) maxSamples + 4, 0.0f); w = 0; }
    void push(float x) { buf[(size_t) w] = x; if (++w >= (int) buf.size()) w = 0; }
    // delay >= 1: 1 = última muestra escrita
    float read(float delay) const {
        const int n = (int) buf.size();
        float pos = (float) w - delay;
        while (pos < 0) pos += (float) n;
        int i = (int) pos; const float f = pos - (float) i;
        if (i >= n) i -= n;
        const int j = i + 1 >= n ? 0 : i + 1;
        return buf[(size_t) i] + f * (buf[(size_t) j] - buf[(size_t) i]);
    }
};

// Biquad RBJ, forma directa II transpuesta.
struct Coefs {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    enum Type { LowPass, HighPass, BandPass, Peak, LowShelf, HighShelf };
    static Coefs make(Type t, float sr, float f, float q, float db = 0) {
        f = std::clamp(f, 10.0f, sr * 0.45f);
        const float w = 2 * kPi * f / sr, c = std::cos(w), al = std::sin(w) / (2 * q);
        const float A = std::pow(10.0f, db / 40.0f), s = 2 * std::sqrt(A) * al;
        float b0, b1, b2, a0, a1, a2;
        switch (t) {
            case LowPass:  b0 = (1-c)/2; b1 = 1-c;    b2 = b0; a0 = 1+al; a1 = -2*c; a2 = 1-al; break;
            case HighPass: b0 = (1+c)/2; b1 = -(1+c); b2 = b0; a0 = 1+al; a1 = -2*c; a2 = 1-al; break;
            case BandPass: b0 = al; b1 = 0; b2 = -al;          a0 = 1+al; a1 = -2*c; a2 = 1-al; break;
            case Peak:     b0 = 1+al*A; b1 = -2*c; b2 = 1-al*A; a0 = 1+al/A; a1 = -2*c; a2 = 1-al/A; break;
            case LowShelf:
                b0 = A*((A+1)-(A-1)*c+s); b1 = 2*A*((A-1)-(A+1)*c); b2 = A*((A+1)-(A-1)*c-s);
                a0 = (A+1)+(A-1)*c+s;     a1 = -2*((A-1)+(A+1)*c);  a2 = (A+1)+(A-1)*c-s; break;
            default:
                b0 = A*((A+1)+(A-1)*c+s); b1 = -2*A*((A-1)+(A+1)*c); b2 = A*((A+1)+(A-1)*c-s);
                a0 = (A+1)-(A-1)*c+s;     a1 = 2*((A-1)-(A+1)*c);    a2 = (A+1)-(A-1)*c-s; break;
        }
        return { b0/a0, b1/a0, b2/a0, a1/a0, a2/a0 };
    }
    float magnitude(float sr, float f) const {
        const float w = 2 * kPi * f / sr, c1 = std::cos(w), c2 = std::cos(2*w), s1 = std::sin(w), s2 = std::sin(2*w);
        const float nr = b0 + b1*c1 + b2*c2, ni = b1*s1 + b2*s2, dr = 1 + a1*c1 + a2*c2, di = a1*s1 + a2*s2;
        return std::sqrt((nr*nr + ni*ni) / (dr*dr + di*di));
    }
};
struct Biquad {
    Coefs k; float z1 = 0, z2 = 0;
    float tick(float x) {
        const float y = k.b0*x + z1;
        z1 = k.b1*x - k.a1*y + z2; z2 = k.b2*x - k.a2*y;
        return y;
    }
    void reset() { z1 = z2 = 0; }
};
}
