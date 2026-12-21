#include "voice.inc"
#include "vendor/pulso/common/include/pm/midi/order.hpp"
#include <cassert>
#include <memory>
int main(){
 using namespace maderaexec;
 // Support closing and release alter damping continuously at all sample rates.
 Recipe q;q.set(Grip,100);q.set(ReleaseTime,100);q.set(ReleaseCurve,0);Envelope a;a.start(q,0);
 for(int rate:{44100,48000,96000}){Envelope env;env.start(q,0);for(int i=0;i<rate/20;i++)env.advance(1./rate);assert(std::abs(env.grip-.5)<1e-7);double old=env.grip;env.takeover(.9);env.advance(0);assert(env.grip==old);for(int i=0;i<rate/100;i++)env.advance(1./rate);assert(std::abs(env.grip-.9)<1e-7);}
 q.set(CloseOn,1);q.set(CloseDelay,20);q.set(CloseTime,60);q.set(ReleaseOn,0);assert(q.pressure(10)==0&&q.pressure(90)==1);
 auto e=std::make_unique<Engine>();e->setParameterValue(163,0);float left[512]{},right[512]{};float* out[]={left,right};MidiEvent hit{0,3,{144,60,110}};e->run(nullptr,out,512,&hit,1);
 auto before=e->executionData[0];Audition preview;preview.recipe=q;preview.recipe.set(Action,1);e->drafts.push(preview);e->run(nullptr,out,512,&hit,0);assert(e->executionData[0]==before);assert(e->voices[0].contacts.count==0);
 for(auto& pulse:e->voices[0].impacts)for(double force:pulse)assert(force==0);
 // Sample ordering is shared with the plugin adapter.
 pm::midi::EventOrder<MidiEvent> order;MidiEvent unsorted[]={{0,3,{144,60,110}},{0,3,{176,1,127}}};auto sorted=order.prepare(unsorted,2);assert(sorted[0].data[0]==176&&sorted[1].data[0]==144);
 pm::engines::strike::ContactMotion motion;motion.normalSpeed=2;motion.restitution=.5;motion.followThrough=100;auto contacts=pm::engines::strike::resolveContacts(motion);assert(contacts.count>1);
 for(unsigned i=1;i<contacts.count;i++){assert(contacts.contacts[i].time>contacts.contacts[i-1].time);assert(contacts.contacts[i].normalSpeed<=contacts.contacts[i-1].normalSpeed);}
}
