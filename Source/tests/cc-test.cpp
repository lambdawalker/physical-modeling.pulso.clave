#include "voice.inc"
#include <cassert>
#include <cstdio>
static Engine e;
static float l[512],r[512],*out[]={l,r};
int main(){
 e.setParameterValue(slotsId,13);e.freezeLegacy();
 for(int b=0;b<13;b++){
  MidiEvent messages[]={{0,3,{uint8_t(176+b),20,127}},{0,3,{uint8_t(176+b),21,64}},{1,3,{uint8_t(176+b),26,127}}};
  e.run(nullptr,out,512,messages,3);
  for(int i=0;i<13;i++){assert(e.a[baseFor(i)+3]==27);assert(e.a[baseFor(i)+9]==0);assert(e.a[gestureId(i)]==0);}
 }
 auto tail=[](int grip){e.activate();MidiEvent events[]={{0,3,{144,60,100}},{256,3,{176,1,uint8_t(grip)}}};
  e.run(nullptr,out,512,events,2);double sum=0;for(int i=0;i<6;i++){e.run(nullptr,out,512,events,0);for(float x:l)sum+=x*x;}return sum;};
 double open=tail(0);assert(tail(127)<open*.7);assert(e.a[8]==0);
 // Recalled retired mappings cannot consume a live support-hand controller.
 e.setParameterValue(mapStart,(1+8)*128+1);assert(tail(127)<open*.7);assert(e.a[8]==0);e.setParameterValue(mapStart,0);
 e.setParameterValue(Depths::map(Depths::id(Velocity,0)),2);assert(tail(127)<open*.7);assert(e.a[Depths::id(Velocity,0)]==0);
 e.setParameterValue(mapStart,(1+0)*128+20);MidiEvent learned{0,3,{176,20,127}};e.run(nullptr,out,512,&learned,1);assert(e.a[0]==175);
 e.activate();e.setParameterValue(163,0);e.setParameterValue(mapStart,(1+31)*128+12);
 MidiEvent panAndHit[]={{100,3,{176,12,127}},{101,3,{144,60,112}}};e.run(nullptr,out,512,panAndHit,2);
 assert(std::all_of(l,l+512,[](float x){return x==0;}));assert(std::any_of(r+101,r+512,[](float x){return x!=0;}));
 puts("Live support pressure, retired CC inertness and sample-accurate MIDI learn passed");
}
