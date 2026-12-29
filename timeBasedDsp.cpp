#include "timeBasedDsp.h"
#include <algorithm>

void Delay::process(float* in, float* out, int frame, float sampleRate) {
    int samples = static_cast<int>(time * (sampleRate / 1000.0f));
    samples = std::clamp(samples, 1, MAX_SAMPLES - 1);

    for (int i = 0; i < frame; ++i) {
        float result = rbf.read(samples);
        rbf.write(in[i] + result * feedback);
        out[i] = in[i] * (1.0f - mix) + result * mix;
    }
}

void Delay::setTime(float t) { time = t; }
void Delay::setFeedback(float f) { feedback = std::clamp(f, 0.0f, 0.9f); }
void Delay::setMix(float m) { mix = std::clamp(m, 0.0f, 1.0f); }

void Reverb::process(float* in, float* out, int frame) {
    for (int i = 0; i < frame; ++i) {
        float input = in[i] * 0.125f;

        float c1 = comb1.read(1217);
        float c2 = comb2.read(1291);
        float c3 = comb3.read(1381);
        float c4 = comb4.read(1471);
        float c5 = comb5.read(1549);
        float c6 = comb6.read(1621);
        float c7 = comb7.read(1697);
        float c8 = comb8.read(1759);

        comb1.write(input + c1 * fb);
        comb2.write(input + c2 * fb);
        comb3.write(input + c3 * fb);
        comb4.write(input + c4 * fb);
        comb5.write(input + c5 * fb);
        comb6.write(input + c6 * fb);
        comb7.write(input + c7 * fb);
        comb8.write(input + c8 * fb);

        float combSum = c1 + c2 + c3 + c4 + c5 + c6 + c7 + c8;
        float a1 = ap1.read(607);
        float a2 = ap2.read(479);
        float a3 = ap3.read(373);
        float a4 = ap4.read(241);

        float o1 = -combSum + a1;
        float o2 = -o1 + a2;
        float o3 = -o2 + a3;
        float o4 = -o3 + a4;

        ap1.write(combSum + a1 * 0.5f);
        ap2.write(o1 + a2 * 0.5f);
        ap3.write(o2 + a3 * 0.5f);
        ap4.write(o3 + a4 * 0.5f);

        out[i] = in[i] * (1.0f - mix) + o4 * mix;
    }
}

void Reverb::setDecay(float d) {
    fb = std::clamp(0.7f + d * 0.26f, 0.0f, 0.96f);
}

void Reverb::setMix(float m) { mix = std::clamp(m, 0.0f, 1.0f); }

