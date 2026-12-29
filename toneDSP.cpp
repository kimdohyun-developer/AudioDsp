#include "toneDSP.h"
#include <cmath>
#include <algorithm>

namespace gain {
void gain(float* in, float* out, int frame, float level) {
    for (int i = 0; i < frame; ++i) {
        out[i] = std::clamp(in[i] * level, -1.0f, 1.0f);
    }
}
}

namespace clipping {
void softClipping(float* in, float* out, int frame, float drive) {
    for (int i = 0; i < frame; ++i) {
        out[i] = std::tanh(in[i] * drive);
    }
}

void hardClipping(float* in, float* out, int frame, float gainValue,
                  float upThreshold, float downThreshold) {
    for (int i = 0; i < frame; ++i) {
        float boosted = in[i] * gainValue;
        boosted = std::clamp(boosted, downThreshold, upThreshold);
        out[i] = boosted;
    }
}

void hardClipping(float* in, float* out, int frame, float gainValue, float threshold) {
    hardClipping(in, out, frame, gainValue, threshold, -threshold);
}
}

void Compressor::process(float* in, float* out, int frame) {
    float attackCoeff = 0.0f;
    if (attack > 0.0f) {
        attackCoeff = std::exp(-1.0f / (sampleRate * attack * 0.001f));
    }

    float releaseCoeff = 0.0f;
    if (release > 0.0f) {
        releaseCoeff = std::exp(-1.0f / (sampleRate * release * 0.001f));
    }

    for (int i = 0; i < frame; ++i) {
        float absValue = std::fabs(in[i]);
        if (absValue > envelope) {
            envelope = attackCoeff * (envelope - absValue) + absValue;
        } else {
            envelope = releaseCoeff * (envelope - absValue) + absValue;
        }

        float gainValue = 1.0f;
        if (envelope > threshold) {
            float over = envelope - threshold;
            float compressed = threshold + over / ratio;
            gainValue = compressed / envelope;
        }

        float result = std::clamp(in[i] * gainValue * makeUpGain, -1.0f, 1.0f);
        out[i] = result;
    }
}

void Compressor::setSampleRate(float s) {
    if (s > 0.0f) sampleRate = s;
    else sampleRate = 48000.0f;
}
void Compressor::setThreshold(float t) { threshold = t; }
void Compressor::setRatio(float r) {
    if (r > 0.0f) ratio = r;
    else ratio = 1.0f;
}
void Compressor::setAttack(float a) { attack = std::max(a, 0.0f); }
void Compressor::setRelease(float r) { release = std::max(r, 0.0f); }
void Compressor::setMakeUpGain(float m) { makeUpGain = m; }

void LPF::process(float* in, float* out, int frame, float sampleRate) {
    hz = std::clamp(hz, 1.0f, sampleRate * 0.49f);
    float rc = 1.0f / (2.0f * 3.1415927f * hz);
    float dt = 1.0f / sampleRate;
    float alpha = dt / (rc + dt);

    for (int i = 0; i < frame; ++i) {
        prevOut += alpha * (in[i] - prevOut);
        out[i] = prevOut * level;
    }
}

void LPF::setHz(float h) { hz = h; }
void LPF::setLevel(float l) { level = l; }
void LPF::reset() { prevOut = 0.0f; }

void HPF::process(float* in, float* out, int frame, float sampleRate) {
    hz = std::clamp(hz, 1.0f, sampleRate * 0.49f);
    float dt = 1.0f / sampleRate;
    float rc = 1.0f / (2.0f * 3.1415927f * hz);
    float alpha = rc / (rc + dt);

    for (int i = 0; i < frame; ++i) {
        float result = alpha * (prevOut + in[i] - prevIn);
        prevIn = in[i];
        prevOut = result;
        out[i] = result * level;
    }
}

void HPF::setHz(float h) { hz = h; }
void HPF::setLevel(float l) { level = l; }
void HPF::reset() { prevIn = 0.0f; prevOut = 0.0f; }

void BPF::process(float* in, float* out, int frame, float sampleRate) {
    hpf.process(in, out, frame, sampleRate);
    lpf.process(out, out, frame, sampleRate);
}

void BPF::setLowCutHz(float l) { hpf.setHz(l); }
void BPF::setHighCutHz(float h) { lpf.setHz(h); }
void BPF::setLevel(float l) {
    hpf.setLevel(1.0f);
    lpf.setLevel(l);
}
void BPF::reset() { hpf.reset(); lpf.reset(); }
