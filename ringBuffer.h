#pragma once
#include <vector>

class RingBuffer{
    private:
        std::vector<float>buffer;
        int head=0;
        int tail=0;
        int capacity;

    public:
        RingBuffer(int size);
        void write(float data);
        float read(int delaySamples);
};