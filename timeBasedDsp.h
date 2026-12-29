#pragma once

#include "ringBuffer.h"
#define MAX_SAMPLES 48000

class Delay{
private:
    RingBuffer rbf{MAX_SAMPLES};
    float time = 330.0f;
    float feedback = 0.5f;
    float mix = 0.5f;

public:
    void process(float* in, float* out, int frame, float sampleRate = 48000.0f);
    void setTime(float t);
    void setFeedback(float f);
    void setMix(float m);
};

class Reverb{
private:
    RingBuffer comb1{1217}, comb2{1291}, comb3{1381}, comb4{1471};
    RingBuffer comb5{1549}, comb6{1621}, comb7{1697}, comb8{1759};
    RingBuffer ap1{607}, ap2{479}, ap3{373}, ap4{241};
    float mix = 0.15f;
    float fb = 0.83f;

public:
    void process(float* in, float* out, int frame);
    void setDecay(float d);
    void setMix(float m);
};
