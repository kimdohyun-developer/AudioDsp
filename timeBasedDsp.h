#pragma once

#include "ringBuffer.h"
#define MAX_SAMPLES 48000

class Delay{
    private:
        RingBuffer rbf{MAX_SAMPLES};
        float time; 
        float feedback;
        float mix;

    public:
        void process(float* in, float* out, float ms, float fb, float m, int frame, float sampleRate);
};

class Reverb{
    private:
        RingBuffer comb1{1217}, comb2{1291}, comb3{1381}, comb4{1471}, comb5{1549}, comb6{1621}, comb7{1697}, comb8{1759};
        RingBuffer ap1{607}, ap2{479}, ap3{373}, ap4{241};

    public:
       void process(float* in, float* out, float decay, float mix, int frame);
};