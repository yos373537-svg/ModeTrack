#include "../Source/dsp/Chain.h"
#include <chrono>
#include <cstdio>
#include <functional>
using namespace mt;
static int fails = 0;
static void check(bool ok, const char* what, float v) { std::printf("%s  %-44s %.3f\n", ok ? "OK  " : "FAIL", what, v); fails += !ok; }

// Ejecuta la cadena con todos los módulos apagados salvo lo que configure "cfg".
static std::vector<float> run(float sr, int bs, std::function<float(int)> gen, std::function<void(float*)> cfg,
                              float seconds = 2, std::vector<float>* right = nullptr) {
    float p[numParams]; for (int i = 0; i < numParams; ++i) p[i] = paramInfo[i].def;
    for (int id : { p_gateOn, p_tuneOn, p_compOn, p_eqOn, p_deOn, p_stOn, p_dlyOn, p_revOn, p_outOn, p_limiterOn }) p[id] = 0;
    cfg(p);
    Chain c; c.prepare(sr);
    const int n = (int) (sr * seconds);
    std::vector<float> l((size_t) n), r((size_t) n);
    for (int i = 0; i < n; ++i) l[(size_t) i] = r[(size_t) i] = gen(i);
    for (int i = 0; i < n; i += bs) c.process(&l[(size_t) i], &r[(size_t) i], std::min(bs, n - i), p, 120.0);
    if (right) *right = r;
    return l;
}
static float rms(const std::vector<float>& v) { double s = 0; for (size_t i = v.size() / 2; i < v.size(); ++i) s += v[i] * v[i]; return (float) std::sqrt(s / (v.size() / 2)); }
static float freq(const std::vector<float>& v, float sr) { // cruces por cero interpolados
    float first = -1, last = 0; int n = 0;
    for (size_t i = v.size() / 2 + 1; i < v.size(); ++i)
        if (v[i-1] < 0 && v[i] >= 0) { const float t = (float) i - v[i] / (v[i] - v[i-1]); if (first < 0) first = t; else ++n; last = t; }
    return n ? sr * n / (last - first) : 0;
}

int main() {
    for (float sr : { 44100.0f, 48000.0f, 96000.0f, 192000.0f }) for (int bs : { 1, 64, 2048 }) {
        auto sine = [sr](float f, float a) { return [=](int i) { return a * (float) std::sin(2.0 * 3.14159265358979 * f * i / sr); }; };
        std::printf("--- %.0f Hz, buffer %d\n", sr, bs);
        for (float in : { 214.0f, 228.0f, 452.0f }) {
            const float want = in > 300 ? 440.0f : 220.0f;
            const float f = freq(run(sr, bs, sine(in, 0.3f), [](float* p) { p[p_tuneOn] = 1; p[p_tuneRetune] = 0; p[p_tuneHumanize] = 0; p[p_tuneKey] = 9; }), sr);
            check(std::abs(1200 * std::log2(f / want)) < 12, "autotune: Hz de salida", f);
        }
        float g = rms(run(sr, bs, sine(1000, 0.001f), [](float* p) { p[p_gateOn] = 1; })) / (0.001f / std::sqrt(2.0f));
        check(std::abs(gainToDb(g) + 30) < 1, "gate: atenuacion dB", gainToDb(g));
        g = rms(run(sr, bs, sine(1000, 0.5f), [](float* p) { p[p_compOn] = 1; p[p_compMakeup] = 0; })) / (0.5f / std::sqrt(2.0f));
        check(gainToDb(g) < -5 && gainToDb(g) > -12, "compresor: ganancia dB", gainToDb(g));
        g = rms(run(sr, bs, sine(2800, 0.1f), [](float* p) { p[p_eqOn] = 1; p[p_eqHighMid] = 6; })) / (0.1f / std::sqrt(2.0f));
        check(std::abs(gainToDb(g) - 6) < 0.5f, "EQ: +6 dB en 2.8 kHz", gainToDb(g));
        g = rms(run(sr, bs, sine(6000, 0.5f), [](float* p) { p[p_deOn] = 1; })) / (0.5f / std::sqrt(2.0f));
        check(gainToDb(g) < -3, "de-esser: reduccion a 6 kHz", gainToDb(g));
        std::vector<float> R;
        auto L = run(sr, bs, sine(500, 0.3f), [](float* p) { p[p_stOn] = 1; p[p_stWidth] = 180; }, 2, &R);
        float diff = 0, mono = 0; std::vector<float> m(L.size());
        for (size_t i = 0; i < L.size(); ++i) { diff = std::max(diff, std::abs(L[i] - R[i])); m[i] = 0.5f * (L[i] + R[i]); }
        mono = rms(m) / (0.3f / std::sqrt(2.0f));
        check(diff > 0.02f && std::abs(mono - 1) < 0.02f, "stereo: ancho y compatibilidad mono", mono);
        auto burst = [sr](int i) { return i < (int) (0.05f * sr) ? 0.5f * (float) std::sin(i * 6283.0f / sr) : 0.0f; };
        for (int id : { p_revOn, p_dlyOn }) {
            const float t = rms(run(sr, bs, burst, [id](float* p) { p[id] = 1; }, 1.7f));
            check(t > 0.0005f, id == p_revOn ? "reverb: cola" : "delay: ecos", t);
        }
        float pk = 0; for (float v : run(sr, bs, sine(200, 4.0f), [](float* p) { p[p_limiterOn] = 1; })) pk = std::max(pk, std::abs(v));
        check(pk <= 0.967f, "limitador: pico", pk);
    }
    auto t0 = std::chrono::steady_clock::now();
    run(48000, 256, [](int i) { return 0.3f * (float) std::sin(i * 0.0288); }, [](float* p) { for (int i = 0; i < numParams; ++i) p[i] = paramInfo[i].def; }, 10);
    const float cpu = std::chrono::duration<float>(std::chrono::steady_clock::now() - t0).count() * 10;
    check(cpu < 25, "CPU cadena completa, % de un nucleo", cpu);
    std::printf("\n%d fallos\n", fails);
    return fails != 0;
}
