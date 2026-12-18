// SPDX-License-Identifier: MIT
#include "voice.inc"
#include <cassert>
#include <cstdio>
#include <memory>

// Keep integer kit IDs, VST3 state and normalized automation in agreement.
static void control(int field,int original,int count){
    for(int slot=0;slot<maxSlots;slot++){
        const int i=baseFor(slot)+field;
        assert(spec(i).high==count-1);
        for(int j=0;j<count;j++){
            const float plain=toHost(i,j);
            assert(plain>=0&&plain<=original&&fromHost(i,plain)==j);
            if(j<=original)assert(plain==j);
            float normalized=plain/original;
            assert(std::abs(std::round(normalized*(count-1))-normalized*(count-1))<1e-5);
            assert(fromHost(i,normalized*original)==j);
            assert(learnedValue(i,int(std::round(127*normalized)))==j);
        }
    }
}

using Take=std::vector<float>;
static Take strike(int profile,int stock,int stick,int rate,int frames){
    auto e=std::make_unique<Engine>();
    e->setParameterValue(6,profile);
    e->setParameterValue(23,stock);
    e->setParameterValue(18,stick);
    for(int j:variations)e->setParameterValue(j,0);
    e->activate();
    Take left(frames),right(frames);
    float* out[]={left.data(),right.data()};
    MidiEvent hit{0,3,{144,60,110}};
    e->run(nullptr,out,frames,&hit,1,rate);
    double sum=0;
    for(auto channel:out)for(int j=0;j<frames;j++){
        assert(std::isfinite(channel[j])&&std::abs(channel[j])<=1);
        sum+=channel[j]*channel[j];
    }
    assert(sum>1e-7);
    return left;
}

static double power(const Take& a,int first=0){
    double sum=0;
    for(int j=first;j<int(a.size());j++)sum+=a[j]*a[j];
    return sum;
}

static void compare(bool body){
    std::vector<Take> takes;
    for(int k=body?1:0;k<(body?bodyCount:strikerCount);k++){
        auto now=strike(0,body?k:0,body?0:k,48000,14400);
        double e=power(now);
        std::printf("%s peak %.3f late fraction %.5f\n",
            body?materials[k].name:strikers[k].name,*std::max_element(now.begin(),now.end()),power(now,2400)/e);
        for(auto& previous:takes){
            double dot=0;
            for(unsigned j=0;j<now.size();j++)dot+=now[j]*previous[j];
            // Reject identical hits, including copies with a gain change.
            assert(std::abs(dot)/std::sqrt(e*power(previous))<.999);
        }
        takes.push_back(now);
    }
    if(body){
        auto late=[&](int id){auto& t=takes[id-1];return power(t,2400)/power(t);};
        for(int id:{CrystalGlass,Steel,Brass,Bronze,Aluminum})assert(late(id)>late(Bone));
    }
}

int main(){
    control(23,8,bodyCount);
    control(18,3,strikerCount);
    compare(true);
    compare(false);
    for(int rate:{44100,48000,96000}){
        for(int profile=0;profile<bellCount;profile++)
            for(int stock=CrystalGlass;stock<bodyCount;stock++)
                strike(profile,stock,4+stock-CrystalGlass,rate,rate/40);
    }
}
