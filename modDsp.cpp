#include "modDsp.h"
#include <cmath>
#include <algorithm>
#include <iterator>

namespace {
constexpr float pi = 3.1415927f;
}

const int Phaser::maxStages;

void LFO::advancePhase() {
    phase += phaseInc;
    if (phase >= 1.0f) phase -= 1.0f;
    if (phase < 0.0f) phase += 1.0f;
}

void LFO::init(float s) {
    if (s > 0.0f) sampleRate = s;
    else sampleRate = 48000.0f;
}
void LFO::setRate(float freqHz) {
    freqHz = std::max(freqHz, 0.0f);
    if (sampleRate > 0.0f) phaseInc = freqHz / sampleRate;
    else phaseInc = 0.0f;
}
void LFO::resetPhase() { phase = 0.0f; sqOut = 0.0f; }

float LFO::sine() {
    float out = 0.5f * (1.0f + std::sin(2.0f * pi * phase));
    advancePhase();
    return out;
}

float LFO::triangle() {
    float out = 0.0f;
    if (phase < 0.5f) out = phase * 2.0f;
    else out = 2.0f - phase * 2.0f;
    advancePhase();
    return out;
}

float LFO::square() {
    float out = 0.0f;
    if (phase < 0.5f) out = 1.0f;
    else out = 0.0f;
    sqOut += 0.02f * (out - sqOut);
    advancePhase();
    return sqOut;
}

void Tremolo::process(float* in, float* out, int frame) {
    lfo.setRate(rate);
    for (int i = 0; i < frame; ++i) {
        float mod = 0.0f;
        switch (waveform) {
            case 1: mod = lfo.sine(); break;
            case 2: mod = lfo.triangle(); break;
            case 3: mod = lfo.square(); break;
            default: mod = lfo.sine(); break;
        }
        out[i] = in[i] * (1.0f - depth * mod);
    }
}

void Tremolo::setSampleRate(float s) { lfo.init(s); }
void Tremolo::setRate(float r) { rate = r; }
void Tremolo::setDepth(float d) { depth = d; }
void Tremolo::setWaveform(int w) { waveform = w; }

float Vibrato::readLinear(float delaySamples) {
    float readPos = static_cast<float>(writeIndex) - delaySamples;
    while (readPos < 0.0f) readPos += static_cast<float>(maxBufferSize);
    readPos = std::fmod(readPos, static_cast<float>(maxBufferSize));

    int index0 = static_cast<int>(readPos);
    int index1 = (index0 + 1) % maxBufferSize;
    float frac = readPos - std::floor(readPos);
    return buffer[index0] + frac * (buffer[index1] - buffer[index0]);
}

void Vibrato::process(float* in, float* out, int frame) {
    lfo.setRate(rate);
    depth = std::clamp(depth, 0.0f, 1.0f);

    for (int i = 0; i < frame; ++i) {
        buffer[writeIndex] = in[i];
        float delayMs = baseDelayMs + maxModWidthMs * lfo.sine() * depth;
        float delaySamples = delayMs * 0.001f * sampleRate;
        out[i] = readLinear(delaySamples);
        writeIndex = (writeIndex + 1) % maxBufferSize;
    }
}

void Vibrato::setSampleRate(float s) {
    if (s > 0.0f) sampleRate = s;
    else sampleRate = 48000.0f;
    lfo.init(sampleRate);
}
void Vibrato::setRate(float r) { rate = r; }
void Vibrato::setDepth(float d) { depth = d; }
void Vibrato::setDelayRange(float baseMs, float widthMs) {
    baseDelayMs = baseMs;
    maxModWidthMs = widthMs;
}
void Vibrato::reset() {
    lfo.resetPhase();
    writeIndex = 0;
    std::fill(std::begin(buffer), std::end(buffer), 0.0f);
}

void Chorus::process(float* in, float* out, int frame) {
    vibrato.setRate(rate);
    vibrato.setDepth(depth);
    vibrato.setDelayRange(baseDelayMs, maxModWidthMs);
    vibrato.process(in, out, frame);
    float mixValue = std::clamp(mix, 0.0f, 1.0f);
    for (int i = 0; i < frame; ++i) {
        out[i] = in[i] * (1.0f - mixValue) + out[i] * mixValue;
    }
}

void Chorus::setSampleRate(float s) { vibrato.setSampleRate(s); }
void Chorus::setRate(float r) { rate = r; }
void Chorus::setDepth(float d) { depth = d; }
void Chorus::setMix(float m) { mix = m; }
void Chorus::setDelayRange(float baseMs, float widthMs) {
    baseDelayMs = baseMs;
    maxModWidthMs = widthMs;
}
void Chorus::reset() { vibrato.reset(); }

float Flanger::readLinear(float delaySamples) {
    float readPos = static_cast<float>(writeIndex) - delaySamples;
    while (readPos < 0.0f) readPos += static_cast<float>(maxBufferSize);
    readPos = std::fmod(readPos, static_cast<float>(maxBufferSize));

    int index0 = static_cast<int>(readPos);
    int index1 = (index0 + 1) % maxBufferSize;
    float frac = readPos - std::floor(readPos);
    return buffer[index0] + frac * (buffer[index1] - buffer[index0]);
}

void Flanger::process(float* in, float* out, int frame) {
    lfo.setRate(rate);
    depth = std::clamp(depth, 0.0f, 1.0f);
    feedback = std::clamp(feedback, -0.95f, 0.95f);
    mix = std::clamp(mix, 0.0f, 1.0f);

    for (int i = 0; i < frame; ++i) {
        float mod = lfo.triangle();
        float delayMs = baseDelayMs + maxModWidthMs * mod * depth;
        float delaySamples = delayMs * 0.001f * sampleRate;
        float delayedSig = readLinear(delaySamples);

        buffer[writeIndex] = in[i] + delayedSig * feedback;
        out[i] = in[i] * (1.0f - mix) + delayedSig * mix;
        writeIndex = (writeIndex + 1) % maxBufferSize;
    }
}

void Flanger::setSampleRate(float s) {
    if (s > 0.0f) sampleRate = s;
    else sampleRate = 48000.0f;
    lfo.init(sampleRate);
}
void Flanger::setRate(float r) { rate = r; }
void Flanger::setDepth(float d) { depth = d; }
void Flanger::setFeedback(float f) { feedback = f; }
void Flanger::setMix(float m) { mix = m; }
void Flanger::setDelayRange(float baseMs, float widthMs) {
    baseDelayMs = baseMs;
    maxModWidthMs = widthMs;
}
void Flanger::reset() {
    lfo.resetPhase();
    writeIndex = 0;
    std::fill(std::begin(buffer), std::end(buffer), 0.0f);
}

float Phaser::allPassFilter(float in, float coeff, int stage) {
    float out = coeff * (in - y[stage]) + x[stage];
    x[stage] = in;
    y[stage] = out;
    return out;
}

void Phaser::process(float* in, float* out, int frame) {
    lfo.setRate(rate);
    feedback = std::clamp(feedback, -0.95f, 0.95f);
    stages = std::clamp(stages, 2, maxStages);

    const float minFreq = 200.0f;
    const float maxFreq = 2000.0f;
    for (int i = 0; i < frame; ++i) {
        float mod = lfo.sine();
        float sweepFreq = minFreq + (maxFreq - minFreq) * mod * depth;
        float tanVal = std::tan(pi * sweepFreq / sampleRate);
        float coeff = (tanVal - 1.0f) / (tanVal + 1.0f);
        float sig = in[i] + feedbackState * feedback;

        for (int p = 0; p < stages; ++p) sig = allPassFilter(sig, coeff, p);
        feedbackState = sig;
        out[i] = in[i] * (1.0f - mix) + sig * mix;
    }
}

void Phaser::setSampleRate(float s) {
    if (s > 0.0f) sampleRate = s;
    else sampleRate = 48000.0f;
    lfo.init(sampleRate);
}
void Phaser::setRate(float r) { rate = r; }
void Phaser::setDepth(float d) { depth = d; }
void Phaser::setFeedback(float f) { feedback = f; }
void Phaser::setMix(float m) { mix = m; }
void Phaser::setStages(int s) { stages = s; }
void Phaser::reset() {
    lfo.resetPhase();
    feedbackState = 0.0f;
    std::fill(std::begin(x), std::end(x), 0.0f);
    std::fill(std::begin(y), std::end(y), 0.0f);
}

float UniVibe::allPassFilter(float in, float coeff, int stage) {
    float out = coeff * (in - y[stage]) + x[stage];
    x[stage] = in;
    y[stage] = out;
    return out;
}

void UniVibe::process(float* in, float* out, int frame) {
    lfo.setRate(rate);
    feedback = std::clamp(feedback, -0.85f, 0.85f);

    const float stageRatios[4] = {1.0f, 1.45f, 2.15f, 3.3f};
    const float minFreq = 120.0f;
    const float maxFreq = 1400.0f;

    for (int i = 0; i < frame; ++i) {
        float bulbMod = std::pow(lfo.sine(), 2.2f);
        float baseFreq = minFreq * std::pow(maxFreq / minFreq, bulbMod * depth);
        float sig = in[i] + feedbackState * feedback;

        for (int p = 0; p < 4; ++p) {
            float stageFreq = std::min(baseFreq * stageRatios[p], sampleRate * 0.45f);
            float tanVal = std::tan(pi * stageFreq / sampleRate);
            float coeff = (tanVal - 1.0f) / (tanVal + 1.0f);
            sig = allPassFilter(sig, coeff, p);
        }

        feedbackState = sig;
        if (mix) out[i] = sig;
        else out[i] = in[i] * 0.5f + sig * 0.5f;
    }
}

void UniVibe::setSampleRate(float s) {
    if (s > 0.0f) sampleRate = s;
    else sampleRate = 48000.0f;
    lfo.init(sampleRate);
}
void UniVibe::setRate(float r) { rate = r; }
void UniVibe::setDepth(float d) { depth = d; }
void UniVibe::setFeedback(float f) { feedback = f; }
void UniVibe::setMix(bool m) { mix = m; }
void UniVibe::reset() {
    lfo.resetPhase();
    feedbackState = 0.0f;
    std::fill(std::begin(x), std::end(x), 0.0f);
    std::fill(std::begin(y), std::end(y), 0.0f);
}
