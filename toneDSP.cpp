#include "toneDSP.h"
#include <cmath>
#include <vector>
#define pi 3.1415927f

namespace gain{
    void gain(float* in, float* out, int frame, float level){
        for(int i=0; i<frame; i++){
            float result=in[i]*level;
            if(result>1) result = 1.0f;
            else if(result<-1) result = -1.0f;
            out[i] = result;
        }
    }
}

namespace clipping{
        void softClipping(float* in, float* out, int frame , float drive){
            for(int i=0; i<frame; i++){
                out[i] = std::tanh(in[i]*drive); //drive의 범위는 1.0f부터 20.0f까지. 
            }
        }

        void hardClipping(float* in, float* out, int frame, float gain, float upThreshold, float downThreshold){
            //threshold들은 0~1, -1~0이여야함, 대칭 클리핑과 비대칭 클리핑을 동시에 구현 가능함.
            for(int i =0; i<frame; i++){
                float boosted = in[i]*gain;
                if(boosted>upThreshold) boosted=upThreshold;
                else if(boosted<downThreshold) boosted=downThreshold;
                out[i]=boosted;
            }
        }

        //위의 하드클리핑 함수를 오버로딩해서 대칭 클리핑도 편하게 쓸 수 있게함. 
        void hardClipping(float* in, float* out, int frame, float gain, float threshold){
            hardClipping(in,out,frame,gain,threshold,-threshold);
        }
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
        void process(float* in, float* out, int frame){

            // threshold: 0.1~0.8, ratio: 2.0~10.0, attack: 1.0~50.0f, release:30.0~300.0
            

            if(attack<=0.0f) attack = 0.0f; //어택 반응 시간이 0이하면 그냥 안전하게 0으로 만들어버림, 0이면 추후에 나올 연산에 오류가 생김
            if(release<=0.0f) release = 0.0f; //릴리즈 반응시간도 0이하면 추후에 오류가 생겨서 방지하기 위해 0을 대입. 


            //샘플 수에 맞춰서 필터계수로 변환
            float attackCoeff = 0.0f;
            if(attack>0.0f){
                attackCoeff = std::exp(-1.0f/(sampleRate*attack*0.001f)); //0.001을 곱하는 건 ms를 초단위로 바꾸기 위함, 예를 들어 10ms면 0.01초로 바뀌는 것.
            }

            float releaseCoeff = 0.0f;
            if(release>0.0f){
                releaseCoeff = std::exp(-1.0f/(sampleRate*release*0.001f));
            }

            for(int i = 0; i<frame; i++){
                float abs = std::fabs(in[i]); //절댓값으로 만드는 과정

                if(abs > envelope){
                    envelope = attackCoeff * (envelope-abs)+abs;
                }else{
                    envelope = releaseCoeff * (envelope-abs)+abs;
                }

                float gain = 1.0f;
                if(envelope>threshold){
                    float over = envelope-threshold;
                    float compressed = threshold+(over/ratio);
                    gain = compressed  / envelope;
                }

                float result = in[i] * gain * makeUpGain;
                if(result>1.0f) result = 1.0f;
                else if(result<-1.0f) result = -1.0;

                out[i]=result;
            }
        }

        void setThreshold(float t){
            threshold = t;
        }

        void setAttack(float a){
            attack = a;
        }

        void setRatio(float r){
            ratio = r;
        }

        void setRelease(float re){
            release = re;
        }
        void setMakeUpGain(float m){
            makeUpGain = m;
        }
};

// level은 0부터 2.0까지의 범위.
class LPF{
    private:
        float prevOut = 0.0f;
        float hz =100.0f
        float level = 1.0;

    
        public:
        void process(float* in, float* out, int frame, float sampleRate = 48000){ //low pass filter -> high cut
            
            if(hz<1.0f) hz = 1.0f;
            if(hz>sampleRate*0.49f) hz = sampleRate * 0.49f;

            float rc = 1.0f/(2.0f*pi*hz);
            float dt = 1.0f/sampleRate;
            float alpha = dt/(rc+dt);
            
            for(int i = 0; i<frame; i++){
                prevOut = prevOut + alpha * (in[i]-prevOut);
                out[i] = prevOut * level;
            }
        }

        void setHz(float h){
            hz = h;
        }
        
        void setLevel(float l){
            level = l;
        }

         void reset(){
            prevOut = 0.0f;
        } 
};

class HPF{
    private:
        float prevOut = 0.0f;
        float prevIn= 0.0f;
        float hz = 8000.0f;
        float level = 1.0f;
    public:
        void process(float* in, float* out, int frame, float sampleRate = 48000){ //high pass filter -> low cut
            if(hz<1.0f) hz = 1.0f;
            if(hz>sampleRate*0.49f) hz = sampleRate * 0.49f;

            float dt = 1.0f/sampleRate;
            float rc = 1.0f/(pi*2*hz);
            float alpha = rc/(rc+dt);

            for(int i=0; i<frame; i++){
                float result = alpha*(prevOut+in[i]-prevIn);
                prevIn = in[i];
                prevOut=result;
                out[i]=result*level;
            }
        }
        
        void setHz(float h){
            hz = h;
        }
        
        void setLevel(float l){
            level = l;
        }
       
        void reset(){
            prevIn = 0.0f;
            prevOut = 0.0f;
        }
};

class BPF{
    private:
        HPF hpf;
        LPF lpf;
        
    
    public:
        void process(float* in, float* out,int frame, float sampleRate=48000.0f){
        
            hpf.process(in,out,frame,sampleRate);
            lpf.process(out,out,frame,sampleRate);
        }

        void setLowCutHz(float l=350.0f){
            hpf.setHz(l);
        }

        void setHighCutHz(float h=1200.0f){
           lpf.setHz(h);
        }

        void setLevel(float le=0.5){
            hpf.setLevel(1.0f);
            lpf.setLevel(le)
        }

        void reset(){
            hpf.reset();
            lpf.reset();
        }
    
};
