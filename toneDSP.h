#pragma once

namespace gain {
    void gain(float* in, float* out, int frame, float level);
}

namespace clipping {
    void softClipping(float* in, float* out, int frame, float drive);
    void hardClipping(float* in, float* out, int frame, float gain, float upThreshold, float downThreshold);
    void hardClipping(float* in, float* out, int frame, float gain, float threshold);
}

class Compressor{
private:
    float envelope = 0.0f;
    float sampleRate = 48000.0f;
    float threshold = 0.25f;
    float ratio = 4.0f;
    float attack = 15.0f;
    float release = 100.0f;
    float makeUpGain = 1.3f;

public:
    void process(float* in, float* out, int frame);
    void setSampleRate(float s);
    void setThreshold(float t);
    void setRatio(float r);
    void setAttack(float a);
    void setRelease(float r);
    void setMakeUpGain(float m);
};

class LPF{
private:
    float prevOut = 0.0f;
    float hz = 100.0f;
    float level = 1.0f;

public:
    void process(float* in, float* out, int frame, float sampleRate = 48000.0f);
    void setHz(float h);
    void setLevel(float l);
    void reset();
};

class HPF{
private:
    float prevOut = 0.0f;
    float prevIn = 0.0f;
    float hz = 8000.0f;
    float level = 1.0f;

public:
    void process(float* in, float* out, int frame, float sampleRate = 48000.0f);
    void setHz(float h);
    void setLevel(float l);
    void reset();
};

class BPF{
private:
    HPF hpf;
    LPF lpf;

public:
    void process(float* in, float* out, int frame, float sampleRate = 48000.0f);
    void setLowCutHz(float l = 350.0f);
    void setHighCutHz(float h = 1200.0f);
    void setLevel(float l = 0.5f);
    void reset();
};
