// SPDX-License-Identifier: MIT
#include "voice.inc"
#include <cassert>
#include <cstdio>
#include <memory>
#include <array>
using Audio=std::array<float,14400>;
static Audio play(int id,double rate,int block,int note=60){
    auto e=std::make_unique<Engine>();
    for(int i:variations)e->setParameterValue(i,0);
    e->setParameterValue(6,id);
    // Probe away from flexural nodes; this checks resonances, not a named stroke.
    for(int f=0;f<maderaexec::Fields;f++)e->setParameterValue(maderaexec::id(0,f),maderaexec::specs[f].initial+1);
    e->setParameterValue(maderaexec::id(0,maderaexec::X),51);e->setParameterValue(maderaexec::id(0,maderaexec::Y),65);
    e->setParameterValue(maderaexec::id(0,maderaexec::XVar),1);e->setParameterValue(maderaexec::id(0,maderaexec::YVar),1);e->activate();
    Audio l{},r{};
    MidiEvent hit{0,3,{144,(unsigned char)note,110}};
    for(int f=0;f<int(l.size());f+=block){
        float* out[]={l.data()+f,r.data()+f};
        e->run(nullptr,out,std::min(block,int(l.size())-f),&hit,f?0:1,rate);
    }
    return l;
}
static double strength(const Audio& a,double hz){
    double x=0,y=0;
    for(int i=0;i<9600;++i){
        double phi=2*pi*hz*i/48000;
        x+=a[i]*std::cos(phi);y+=a[i]*std::sin(phi);
    }
    return std::hypot(x,y);
}
static double peak(const Audio& a,int lo,int hi){
    int best=lo;
    double gain=0;
    for(int hz=lo;hz<=hi;hz++){
        auto e=strength(a,hz);
        if(e>gain){gain=e;best=hz;}
    }
    assert(gain>1);
    return best;
}
int main(){
    for(int i=0;i<bellCount;i++){
        auto dry=play(i,48000,113);
        assert(dry==play(i,48000,512));
        assert(dry!=play(i,48000,512,62));
        for(int j=0;j<i;j++)assert(dry!=play(j,48000,512));
        for(int sr:{32000,44100,96000}){
            auto a=play(i,sr,257);
            double energy=0;
            for(auto v:a){assert(std::isfinite(v)&&std::abs(v)<1);energy+=v*v;}
            assert(energy>.001);
        }
    }
    // Separate VSCO takes, allowing for room modes and player variation.
    auto amber=play(17,48000,256),spark=play(18,48000,256);
    assert(std::abs(peak(amber,1770,1930)-1852)<16);
    assert(std::abs(peak(amber,1950,2040)-2002)<16);
    assert(std::abs(peak(spark,5400,5800)-5580)<65);
    assert(std::abs(peak(play(19,48000,256),220,360)-280)<10);
    assert(std::abs(peak(play(20,48000,256),220,360)-306)<20);
    assert(bells[5].hz>bells[2].hz&&bells[2].hz>bells[6].hz);
    for(int k:{5,6}){
        const auto a=bells[k].size,b=bells[2].size;
        assert(a.length==b.length&&a.depth==b.depth&&a.width==b.width);
    }
    std::puts("Distinct profiles, sample rates, block sizes and reference bands passed");
}

