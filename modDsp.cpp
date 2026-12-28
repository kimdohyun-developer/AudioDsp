#include <cmath>
#include <vector>
#include <algorithm>

#define pi 3.1415927f

class LFO{
    private:
        float phase = 0.0f;
        float phaseInc = 0.0f;
        float sampleRate = 48000.0f; //init으 안해도 기본으로 48000이 샘플레이트가 되도록 함.
        float sqOut = 0.0f;

        inline void advancePhase(){
            phase += phaseInc;
            if(phase >= 1.0f){
                phase -= 1.0f; 
            }
        }
        
    public:

        void init(float s){
            sampleRate = s;
        }
        
        void setRate(float freqHz){
            if(freqHz<0.0f) freqHz = 0.0f;

            phaseInc = freqHz/sampleRate;
        }
        
        void resetPhase(){
            phase=0.0f;
            sqOut=0.0f;
        }

        float sine(){
            float out = 0.5f * (1.0f+std::sin(2.0f*pi*phase));
            advancePhase();
            return out;
        }

        float triangle(){
            float out = 0.0f;
            if(phase<0.5f){
                out = phase*2.0f;
            } else {
                out = 2.0f - (phase*2.0f);
            }
            advancePhase();
            return out;
        }

        float square(){
            float out = 0.0f;
            if(phase<0.5f){
                out = 1.0f;
            } else {
                out = 0.0f;
            }
            sqOut += 0.02f*(out-sqOut);
            advancePhase();
            return sqOut;
        }
};

class Tremolo{
    private:
        LFO lfo;
        float rate = 0.1f;
        float depth = 0.5f;
        int waveform = 1;

    public:
        void process(float* in, float* out, int frame){
            lfo.setRate(rate);
            for(int i = 0; i<frame; i++){
                float mod = 0.0f;
                switch(waveform){
                    case 1:
                        mod = lfo.sine();
                        break;
                    case 2:
                        mod = lfo.triangle();
                        break;
                    case 3:
                        mod = lfo.square();
                        break;
                    default:
                        mod = lfo.sine();
                        break;
                }
                
                float result = 1.0f - (depth*mod);
                out[i] = in[i] * result;
            }
        }

        void setSampleRate(float s){
            lfo.init(s);
        }

        void setRate(float r){
            rate = r;
        }

        void setDepth(float d){
            depth = d;
        }

        void setWaveform(int w){
            waveform = w;
        }
};

class Vibrato{
    private:
        LFO lfo;
        float sampleRate = 48000.0f;

        static const int maxBufferSize = 2048;
        float buffer[maxBufferSize] = {0.0f};
        int writeIndex = 0;

        float rate = 5.0f;
        float depth =  0.25f;

        float baseDelayMs = 2.0f;
        float maxModWidthMs = 8.0f;

        inline float readLinear(float delaySamples){
            float readPos = static_cast<float>(writeIndex) - delaySamples;
            while(readPos < 0.0f){
                readPos += static_cast<float>(maxBufferSize);
            }

            int index0 = static_cast<int>(readPos)%maxBufferSize;
            int index1 = (index0+1)%maxBufferSize;
            float frac = readPos - std::floor(readPos);
            
            return buffer[index0]+frac*(buffer[index1]-buffer[index0]);
        }
    public:
        void process(float* in, float* out, int frame){
            lfo.setRate(rate);
            depth = std::clamp(depth,0.0f,1.0f);
            
            for(int i =0; i<frame; i++){
                buffer[writeIndex] = in[i];

                float delayMs = baseDelayMs + (maxModWidthMs*lfo.sine()*depth);
                float delaySamples = (delayMs*0.001f) * sampleRate;
                
                out[i] = readLinear(delaySamples);

                writeIndex++;
                if(writeIndex>=maxBufferSize){
                    writeIndex = 0;
                }
            }

        }

        void setSampleRate(float s){
            sampleRate = s;
            lfo.init(s);
        }

        void setRate(float r){
            rate = r;
        }
        
        void setDepth(float d){
            depth = d;
        }

        void setDelayRange(float baseMs, float widthMs){
            baseDelayMs = baseMs;
            maxModWidthMs = widthMs;
        }

        void reset(){
            lfo.resetPhase();
            writeIndex = 0;
            for(int i = 0; i<maxBufferSize; i++){
                buffer[i] = 0.0f;
            }
        }
};

class Chorus{
    private:
       Vibrato vibrato;
       float rate = 1.2f;
       float depth = 0.5f;
       float mix = 0.5f;

       float baseDelayMs = 10.0f;
       float maxModWidthMs = 15.0f;

    public: 

    void process(float* in, float* out, int frame){
        mix = std::clamp(mix, 0.0f, 1.0f);

        vibrato.setRate(rate);
        vibrato.setDepth(depth);
        vibrato.setDelayRange(baseDelayMs,maxModWidthMs);
        vibrato.process(in,out,frame);
        
        for(int i = 0; i<frame; i++){
            out[i] = in[i]*(1.0f-mix)+out[i]*mix;
        }
    }

    void setSampleRate(float s){
        vibrato.setSampleRate(s);
    }

    void setRate(float r){
        rate = r;
    }

    void setDepth(float d){
        depth = d;
    }

    void setMix(float m){
        mix = m;
    }

    void setDelayRange(float baseMs, float widthMs){
        baseDelayMs = baseMs;
        maxModWidthMs = widthMs;
    }

    void reset(){
        vibrato.reset();
    }


};

class Flanger{
    private:
        LFO lfo;
        float sampleRate = 48000.0f;

        static const int maxBufferSize = 1024;
        float buffer[maxBufferSize] = {0.0f};
        int writeIndex = 0;

        float rate = 0.4f;
        float depth = 0.7f;
        float feedback = 0.6f;
        float mix = 0.5f;

        float baseDelayMs = 0.5f;
        float maxModWidthMs = 4.0f;

        inline float readLinear(float delaySamples){
            float readPos = static_cast<float>(writeIndex) - delaySamples;
            while(readPos < 0.0f){
                readPos += static_cast<float>(maxBufferSize);
            }

            int index0 = static_cast<int>(readPos)%maxBufferSize;
            int index1 = (index0 + 1)%maxBufferSize;
            float frac = readPos - std::floor(readPos);

            return buffer[index0] + frac * (buffer[index1]-buffer[index0]);
        }
    
    public:
        void process(float* in, float* out, int frame){
            lfo.setRate(rate);
            depth = std::clamp(depth,0.0f,1.0f);
            feedback = std::clamp(feedback, -0.95f, 0.95f);
            mix = std::clamp(mix, 0.0f,1.0f);

            for(int i = 0; i < frame; i++){
                float mod = lfo.triangle();
                float delayMs = baseDelayMs + (maxModWidthMs*mod*depth);
                float delaySamples = (delayMs * 0.001f)*sampleRate;

                float delayedSig = readLinear(delaySamples);

                buffer[writeIndex] = in[i] + (delayedSig*feedback);

                out[i] = in[i]*(1.0f-mix)+delayedSig*float mix =0.5;

                writeIndex++;
                if(writeIndex >= maxBufferSize){
                    writeIndex = 0;
                }
            }
        }

        void setSampleRate(float s){
            sampleRate = s;
            lfo.init(s);
        }

        void setRate(float r){
            rate =r ;
        }

        void setDepth(float d){
            depth = d;
        }

        void setFeedback(float f){
            feedback = f;
        }

        void setMix(float m){
            mix = m;
        }

        void setDelayRange(float baseMs, float widthMs){
            baseDelayMs = baseMs;
            maxModWidthMs = widthMs;
        }

        void reset(){
            lfo.resetPhase();
            writeIndex = 0;
            for(int i = 0; i < maxBufferSizel; i++){
                buffer[i] = 0.0f;
            }
        }
       
};

class Phaser{
    private:
        LFO lfo;

        static constexpr int maxStages = 8;
        float x[maxStages] = {0.0f};
        float y[maxStages] = {0.0f};
        float feedbackState = 0.0f;

        inline float allPassFilter(float in, float coeff, int stage){
            float out = coeff * (in - y[stage])+x[stage];
            x[stage] = in;
            y[stage] = out;
            return out;
        }
        float sampleRate = 48000.0f;
        float rate = 1.0f;
        float depth = 0.5f;
        float feedback = 0.5f;
        float mix =0.5;
        int stages = 4;

    public:

        //stage를 2, 4, 8로 고르르 수가 있음. 
        void process(float* in, float* out, int frame){
            lfo.setRate(rate);
            feedback = std::clamp(feedback, -0.95f, 0.95f);
            stages = std::clamp(stages, 2, maxStages);

            const float minFreq = 200.0f;
            const float maxFreq = 2000.0f;

            for(int i=0; i<frame; i++){
                float mod = lfo.sine();
                float sweepFreq = minFreq+(maxFreq-minFreq)*(mod*depth);

                float tanVal = std::tan(pi*sweepFreq/sampleRate);
                float coeff = (tanVal - 1.0f)/(tanVal+1.0f);

                float sig = in[i]+(feedbackState*feedback);

                for(int p = 0; p<stages; p++){
                    sig = allPassFilter(sig,coeff,p);
                }

                feedbackState = sig;
                out[i] = in[i] * (1.0f - mix)+sig*mix;
            }
        }
        void setSampleRate(float s){
            sampleRate = s;
            lfo.init(s);
        }

        void setRate(float r){
            rate = r;
        }
    
        void setDepth(float d){
            depth = d;
        }
        
        void setFeedback(float f){
            feedback = f;
        }

        void setMix(float m){
            mix = m;
        }

        void setStages(int s){
            stages = s;
        }

        void reset(){
            lfo.resetPhase();
            feedbackState = 0.0f;
            for(int i =0; i<maxStages; i++){
                x[i] = 0.0f;
                y[i] = 0.0f;
            }
        }
};


class UniVibe{
    private:
        LFO lfo;
        float sampleRate = 48000.0f;

        //유니바이브는 전구하나에 포토셀이 4개인게 특징임.
        float x[4]={0.0f};
        float y[4]={0.0f};
        float feedbackState = 0.0f;

        inline float allPassFilter(float in, float coeff, int stage){
            float out = coeff * (in-y[stage])+x[stage];
            x[stage] = in;
            y[stage] = out;
            return out;
        }

        float rate = 1.5f;
        float depth = 0.7f;
        float feedback = 0.25f;
        bool mix = false;

    public:
        void process(float* in, float * out, int frame){
            lfo.setRate(rate);
            feedback = std::clamp(feedback, -0.85f, 0.85f);

            const float stageRatios[4] = {1.0f, 1.45f, 2.15f, 3.3f};
            const float minFreq = 120.0f;
            const float maxFreq = 1400.0f;

            for(int i = 0; i<frame; i++){
                float bulbMod = std::pow(lfo.sine(),2.2f);
                float baseFreq = minFreq * std::pow(maxFreq/minFreq,bulbMod*depth);

                float sig = in[i]+(feedbackState*feedback);

                for(int p =0; p<4; p++){
                    float stageFreq = std::min(baseFreq*stageRatios[p], sampleRate*0.45f);
                    float tanVal = std::tan(pi*stageFreq/sampleRate);
                    float coeff = (tanVal - 1.0f)/(tanVal+1.0f);

                    sig = allPassFilter(sig, coeff, p);
                }

                feedbackState = sig;

                if(mix){
                    out[i] = sig;
                }else{
                    out[i] = (in[i]*0.5f)+(sig*0.5f); //반반 섞는것.
                }
            }
        }

        void setSampleRate(float s){
            sampleRate = s;
            lfo.init(s);
        }

        void setRate(float r){
            rate = r;
        }

        void setDepth(float d){
            depth = d;
        }

        void setFeedback(float f){
            feedback = f;
        }

        void setMix(bool m){
            mix = m;  //ture면 비브라토로 작동, false면 코러스로 작동.
        }
        
        void reset(){
            lfo.resetPhase();
            feedbackState = 0.0f;
            for(int i =0; i<4; i++){
                x[i] = 0.0f;
                y[i] = 0.0f;
            }
        }
};
