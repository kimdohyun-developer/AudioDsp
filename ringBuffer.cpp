#include "ringBuffer.h"

RingBuffer::RingBuffer(int size)
    : buffer(size, 0.0f), capacity(size) {}

void RingBuffer::write(float data) {
    buffer[head] = data;
    head++;
    if (head >= capacity) head = 0;
}

float RingBuffer::read(int delaySamples) {
    int readIndex = head - delaySamples;
    if (readIndex < 0) readIndex += capacity;
    return buffer[readIndex];
}
