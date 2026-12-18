#include <vector>

class RingBuffer{
    private:
        std::vector<float>buffer;
        int head=0;
        int capacity;

    public:
        RingBuffer(int size):buffer(size,0.0f), capacity(size){}

    void write(float data){
        buffer[head] = data;
        head++;
        if(head>=capacity) head=0; // head가 다시 0으로 순환함. 
    }
    
    float read(int delaySamples){
        
        int readIndex = head-delaySamples;

        if(readIndex <0){
            readIndex += capacity;
        }

        return buffer[readIndex];
    }
};