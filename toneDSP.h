#pragma once

#include <cmath>
#include <vector>
#define pi 3.1415927f

namespace gain{
    void gain(float* in, float* out, int frame, float level);
}

namespace clipping{
    void softClipping(float* in, float* out, int frame , float drive);
    void hardClipping(float* in, float* out, int frame, float gain, float upThreshold, float downThreshold);
    void hardClipping(float* in, float* out, int frame, float gain, float threshold);
}

class Compressor{
    private:
        float envelop = 0.0f;

    public:
    void process(float* in, float* out, int frame, float sampleRate, float threshold, float ratio, float attack, float release, float makeUpGain);
};

class LPF{
    private:
        float prevOut = 0.0f;
    
    public:
        void process(float* in, float* out, float hz, float level, int frame, float sampleRate);
        void reset();
};

class HPF{
    private:
        float prevOut = 0.0f;   
        float prevIn = 0.0f;
    
    public:
        void process(float* in, float* out,float hz, float level, int frame, float sampleRate);
        void reset();
};

class BPF{
    private:
        HPF hpf;    
        LPF lpf;
    
    public:
        void process(float* in, float* out,float lowCutHz, float highCutHz, float level, int frame, float sampleRate);
        void reset();      
};

class EqBoost{
    private:
        BPF bpf;
        std::vector<float>bpfOut; 
    
    public:
        void process(float* in, float* out,float lowCutHz, float highCutHz, float level, int frame, float sampleRate);
        void reset();
};