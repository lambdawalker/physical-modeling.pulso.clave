#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cassert>
#include "voice.inc"

constexpr int rate=48000, frames=rate*4;
static float left[frames],right[frames];
static void render(int profile,int variation,int grip,int angle,bool groove,int note=60){
    Madera voice;
    voice.setParameterValue(163,0); // Compare the struck voice in isolation.
    voice.setParameterValue(6,profile);
    for(int id:variations)voice.setParameterValue(id,0);
    voice.setParameterValue(7,variation);
    voice.setParameterValue(8,grip);
    voice.setParameterValue(9,angle);
    voice.activate();
    MidiEvent hits[16];
    int n=0;
    for(int i=0;i<16;i++){
        if(!groove&&i!=0&&i!=12)continue;
        hits[n++]={unsigned(i*12000),3,{144,(unsigned char)(groove?(i<8?60:61):note),108}};
    }
    float* outputs[]={left,right};
    voice.run(nullptr,outputs,frames,hits,n);
    for(int j=0;j<frames;j++)assert(left[j]==right[j]&&std::isfinite(left[j])&&std::abs(left[j])<1);
}
static double energy(int from,int to){
    double sum=0;
    for(int i=from;i<to;i++)sum+=left[i]*left[i];
    return sum;
}
static void positions(){
    auto bounce=[](int profile,unsigned char x,unsigned char y,int channel=0,int reset=0){
        Madera v;
        v.setParameterValue(6,profile);
        v.activate();
        MidiEvent events[]={{0,3,{176,102,x}},{0,3,{176,103,y}},
            {0,3,{176,(unsigned char)reset,0}},
            {12,3,{(unsigned char)(144+channel),60,104}},{25,3,{176,102,90}}};
        float* stereo[]={left,right};
        v.run(nullptr,stereo,4096,events,5);
        auto p=v.voices[0].contact;
        if(channel||reset)assert(!p.face);
        else assert(p.face&&p.x==x&&p.y==y);
        for(int i=0;i<4096;i++)assert(std::isfinite(left[i]));
        assert(energy(12,4096)>0);
        return std::vector<float>(left,left+4096);
    };
    for(int b=0;b<bellCount;b++){
        auto a=bounce(b,38,70);
        assert(a!=bounce(b,65,70));
        assert(a!=bounce(b,38,105));
        assert(bounce(b,63,30,1)==bounce(b,17,80,0,121));
        if(rod(bells[b].kind)){
            auto seam=bounce(b,50,0),other=bounce(b,50,127);
            for(int i=0;i<4096;i++)assert(std::abs(seam[i]-other[i])<.00001f);
        }
    }
}
int main(){
    {
        Madera e;
        auto r=pm::play::Route{1,0};
        e.setParameterValue(Executions::first+pm::play::Book::keys+126,r.code());
        MidiEvent hit{0,3,{144,126,103}};
        float l[512]{},rr[512]{};float* out[]={l,rr};
        e.run(nullptr,out,512,&hit,1,48000);
        assert(e.voices[1].contact.face&&!e.voices[0].contact.face);
    }
    positions();
    // Check each depth in isolation against a repeated unvaried note.
    for(int variable:variations){
        Madera v;
        for(int id:variations)v.setParameterValue(id,id==variable?100:0);
        v.setParameterValue(8,45);v.setParameterValue(9,25);v.activate();
        MidiEvent hit={0,3,{144,60,110}};
        float* stereo[]={left,right};
        double low=1e6,high=0;
        for(int j=0;j<12;j++){
            v.run(nullptr,stereo,rate,&hit,1);
            double energyHit=energy(0,rate);
            low=std::min(low,energyHit);high=std::max(high,energyHit);
        }
        fprintf(stderr,"%s energy range %.5f to %.5f\n",controls[variable].name,low,high);
        assert(high-low>.0001);
    }
    for(int p=0;p<bellCount;p++){
        for(int note=60;note<64;note++){
            for(int variation:{0,35,100}){
                render(p,variation,0,0,false,note);
                double difference=0;
                for(int j=0;j<960;j++)difference+=std::abs(left[j]-left[3*rate+j]);
                assert(variation?difference>.01:difference<.01);
            }
        }
        render(p,0,0,0,false);
        auto tail=energy(4800,9600),attack=energy(0,480);
        render(p,0,80,0,false);
        assert(energy(4800,9600)<tail*.02);
        render(p,0,0,45,false);
        assert(std::abs(energy(0,480)-attack)>.01);
        render(p,100,100,55,true);
    }
    for(int variation:{0,35,85}){
        render(1,variation,0,0,true);
        fwrite(left,sizeof(float),frames,stdout);
    }
}
