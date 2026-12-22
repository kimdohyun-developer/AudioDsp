#include "timeBasedDsp.h"
#include "ringBuffer.h"

#define MAX_SAMPLES 48000 //max sample rate를 48000로 설정해놓았기 떄문에 샘플레이트가 48000인 환경에서는 1000ms까지가 최대임.

class Delay{
    private:
       
        RingBuffer rbf{MAX_SAMPLES};
        float time=330; //엄밀히 말하면 지연되는 샘플수
        float feedback = 0.5;
        float mix=0.5;

    public:
        // ms: 1~999, fb: 0~1, m:0~1
        void process(float* in, float* out, int frame, float sampleRate=48000.0f){
            int samples = static_cast<int>(time*(sampleRate/1000.0f));

            if(samples<1) samples = 1;
            if(samples>=MAX_SAMPLES) samples = MAX_SAMPLES - 1;

            for(int i=0; i<frame; i++){
                float result = rbf.read(samples);
                rbf.write(in[i]+result*feedback);
                out[i]=in[i]*(1.0f-mix)+result*mix;
            }
        }
        
        void setTime(float t){
            time = t;
        }
        
        void setFeedback(float f){
            if(f>0.9) f = 0.9f
            feedback = f;
        }
        
        void setMix(float m){
            mix = m;
        }

};

class Reverb{
    private:
        //콜필터와 올패스 필터를 소수크기만큼으로 작성해서 진짜 리버브 처럼 만듬
        //콜필터
        RingBuffer comb1{1217}, comb2{1291}, comb3{1381}, comb4{1471}, comb5{1549}, comb6{1621}, comb7{1697}, comb8{1759};

        //올패스 필터
        RingBuffer ap1{607}, ap2{479}, ap3{373}, ap4{241};

        float mix = 0.15;
        float fb = 0.83f;

    public:
        // decay:0~1, mix:0~1
        void process(float* in, float* out, int frame){
            

            for(int i = 0; i<frame; i++){
                float input = in[i]  * 0.125f; // 콜필터가 8개라 8분의 1로 해서 0.125를 곱함. 이렇게 해야 클리핑이 안일어남.
            

            //병렬 콜필터 8개 계산
                float c1 = comb1.read(1217);
                float c2 = comb2.read(1291);
                float c3 = comb3.read(1381);
                float c4 = comb4.read(1471);
                float c5 = comb5.read(1549);
                float c6 = comb6.read(1621);
                float c7 = comb7.read(1697);
                float c8 = comb8.read(1759);

                comb1.write(input+c1*fb);
                comb2.write(input+c2*fb);
                comb3.write(input+c3*fb);
                comb4.write(input+c4*fb);
                comb5.write(input+c5*fb);
                comb6.write(input+c6*fb);
                comb7.write(input+c7*fb);
                comb8.write(input+c8*fb);

                float combSum = c1+c2+c3+c4+c5+c6+c7+c8;
                
                //직렬 올패스 필터 4개 계산
                float a1 = ap1.read(607);
                float a2 = ap2.read(479);
                float a3 = ap3.read(373);
                float a4 = ap4.read(241);

                float o1 = -combSum + a1;
                float o2 = -o1+a2;
                float o3 = -o2+a3;
                float o4 = -o3+a4;

                ap1.write(combSum+a1*0.5f);
                ap2.write(o1+a2*0.5f);
                ap3.write(o2+a3*0.5f);
                ap4.write(o3+a4*0.5f);

                out[i] = in[i] * (1.0f-mix) + o4 * mix;
            }
        }

        void setDecay(float d){
            fb = 0.7f+(d*0.26f);
            if(fb>0.96f) fb = 0.96;
            if(fb<0.0f) fb = 0.0f;
        }

        void setMix(float m){
            mix = m;
        }
};
