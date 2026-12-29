#pragma once

class LFO {
private:
    float phase = 0.0f;
    float phaseInc = 0.0f;
    float sampleRate = 48000.0f;
    float sqOut = 0.0f;

    void advancePhase();

public:
    void init(float s);
    void setRate(float freqHz);
    void resetPhase();
    float sine();
    float triangle();
    float square();
};

class Tremolo {
private:
    LFO lfo;
    float rate = 0.1f;
    float depth = 0.5f;
    int waveform = 1;

public:
    void process(float* in, float* out, int frame);
    void setSampleRate(float s);
    void setRate(float r);
    void setDepth(float d);
    void setWaveform(int w);
};

class Vibrato {
private:
    static const int maxBufferSize = 2048;
    LFO lfo;
    float buffer[maxBufferSize] = {0.0f};
    int writeIndex = 0;
    float sampleRate = 48000.0f;
    float rate = 5.0f;
    float depth = 0.25f;
    float baseDelayMs = 2.0f;
    float maxModWidthMs = 8.0f;

    float readLinear(float delaySamples);

public:
    void process(float* in, float* out, int frame);
    void setSampleRate(float s);
    void setRate(float r);
    void setDepth(float d);
    void setDelayRange(float baseMs, float widthMs);
    void reset();
};

class Chorus {
private:
    Vibrato vibrato;
    float rate = 1.2f;
    float depth = 0.5f;
    float mix = 0.5f;
    float baseDelayMs = 10.0f;
    float maxModWidthMs = 15.0f;

public:
    void process(float* in, float* out, int frame);
    void setSampleRate(float s);
    void setRate(float r);
    void setDepth(float d);
    void setMix(float m);
    void setDelayRange(float baseMs, float widthMs);
    void reset();
};

class Flanger {
private:
    static const int maxBufferSize = 1024;
    LFO lfo;
    float buffer[maxBufferSize] = {0.0f};
    int writeIndex = 0;
    float sampleRate = 48000.0f;
    float rate = 0.4f;
    float depth = 0.7f;
    float feedback = 0.6f;
    float mix = 0.5f;
    float baseDelayMs = 0.5f;
    float maxModWidthMs = 4.0f;

    float readLinear(float delaySamples);

public:
    void process(float* in, float* out, int frame);
    void setSampleRate(float s);
    void setRate(float r);
    void setDepth(float d);
    void setFeedback(float f);
    void setMix(float m);
    void setDelayRange(float baseMs, float widthMs);
    void reset();
};

class Phaser {
private:
    static const int maxStages = 8;
    LFO lfo;
    float x[maxStages] = {0.0f};
    float y[maxStages] = {0.0f};
    float feedbackState = 0.0f;
    float sampleRate = 48000.0f;
    float rate = 1.0f;
    float depth = 0.5f;
    float feedback = 0.5f;
    float mix = 0.5f;
    int stages = 4;

    float allPassFilter(float in, float coeff, int stage);

public:
    void process(float* in, float* out, int frame);
    void setSampleRate(float s);
    void setRate(float r);
    void setDepth(float d);
    void setFeedback(float f);
    void setMix(float m);
    void setStages(int s);
    void reset();
};

class UniVibe {
private:
    LFO lfo;
    float sampleRate = 48000.0f;
    float x[4] = {0.0f};
    float y[4] = {0.0f};
    float feedbackState = 0.0f;
    float rate = 1.5f;
    float depth = 0.7f;
    float feedback = 0.25f;
    bool mix = false;

    float allPassFilter(float in, float coeff, int stage);

public:
    void process(float* in, float* out, int frame);
    void setSampleRate(float s);
    void setRate(float r);
    void setDepth(float d);
    void setFeedback(float f);
    void setMix(bool m);
    void reset();
};
