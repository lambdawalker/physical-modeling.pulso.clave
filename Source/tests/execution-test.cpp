// SPDX-License-Identifier: MIT
#include "voice.inc"
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
#include "Art.hpp"
struct MidiDrag {void start(const char*){}};
#include "Panel.hpp"
#include <cassert>
#include <memory>
using Audio=std::vector<float>;
using namespace maderaexec;
static Audio render(Engine& e,int note=60,int frames=12000,int block=257,int rate=48000){
 Audio left(frames),right(frames);MidiEvent event{0,3,{144,uint8_t(note),110}};
 for(int start=0;start<frames;start+=block){float* out[]={left.data()+start,right.data()+start};e.run(nullptr,out,std::min(block,frames-start),&event,start?0:1,rate);}
 for(float x:left)assert(std::isfinite(x)&&std::abs(x)<=1);return left;
}
static auto make(){auto e=std::make_unique<Engine>();e->setParameterValue(163,0);for(int id:variations)e->setParameterValue(id,0);e->freezeLegacy();return e;}
static void recipe(Engine& e,const Recipe& q,int profile=0){for(int f=0;f<Fields;f++)e.setParameterValue(id(profile,f),float(q[f]+1));}
static double delta(const Audio& a,const Audio& b){double d=0,p=0;assert(a.size()==b.size());for(size_t i=0;i<a.size();i++){d+=(a[i]-b[i])*(a[i]-b[i]);p+=a[i]*a[i]+b[i]*b[i];}return std::sqrt(d/std::max(1e-20,p));}
int main(){
 static_assert(Executions::first==1717); // Released legacy profile storage never moved.
 auto fresh=make();Recipe base=fresh->book().recipe(0);base.set(XVar,0);base.set(YVar,0);
 recipe(*fresh,base);auto original=render(*fresh);
 // Reserved legacy switches and secondary-hit controls are inert after import.
 for(int control:{3,7,8,9,13,14,21,22,30,int(spaceId),int(roomId),int(roomDistance),int(roomWidth),int(roomPan),part(0,bleedId),gestureId(0),gestureId(0,edgeDepth),gestureId(0,pairSensitivity),part(0,doubleId),part(0,glanceId),164,165,166}){
  auto e=make();recipe(*e,base);e->setParameterValue(control,spec(control).high);assert(render(*e)==original);
 }
 // Every independent execution field changes its physically relevant context.
 for(int f:{X,Y,maderaexec::Velocity,Angle,ContactPoint,Speed,Direction,Follow,Withdraw,WithdrawAfter,Grip,HandX,HandY,HandArea,ReleaseTime,CloseTime}){
  auto a=make(),b=make();Recipe lo=base,hi=base;
  if(f==maderaexec::Velocity){lo.set(Fixed,1);hi.set(Fixed,1);}
  if(f>=Grip){lo.set(Grip,85);hi.set(Grip,85);lo.set(ReleaseOn,0);hi.set(ReleaseOn,0);}
  if(f==ReleaseTime){lo.set(ReleaseOn,1);hi.set(ReleaseOn,1);}
  if(f==CloseTime){lo.set(CloseOn,1);hi.set(CloseOn,1);}
  if(f>=Direction&&f<=WithdrawAfter){lo.set(Follow,130);hi.set(Follow,130);lo.set(Speed,100);hi.set(Speed,100);lo.set(WithdrawAfter,65);hi.set(WithdrawAfter,65);}
  if(f==Withdraw){lo.set(WithdrawAfter,10);hi.set(WithdrawAfter,10);}
  lo.set(f,specs[f].lo);hi.set(f,specs[f].hi);
  if(f==Y||f==HandY||f==Direction){lo.set(f,17);hi.set(f,83);}
  recipe(*a,lo);recipe(*b,hi);
  const double d=delta(render(*a),render(*b));if(d<1e-7)std::fprintf(stderr,"Inactive execution: %s %.9g\n",specs[f].name,d);assert(d>1e-7);
 }
 // Shared implement variation has one live owner and changes contact response.
 for(int field:{frictionId,flexId}){auto plain=make(),varied=make();Recipe q=base;q.set(Speed,100);recipe(*plain,q);recipe(*varied,q);varied->setParameterValue(Depths::id(200+field),100);assert(delta(render(*plain),render(*varied))>1e-7);}
 // Native draft edits and audition never write the saved bank. Cancel discards.
 Workshop w;auto b=w.book();auto before=std::vector<float>(w.executionData,w.executionData+size);
 w.keyEditor.choose(60,0);w.keyEditor.ensure(b);w.keyEditor.draft.edit(Angle,42);w.keyEditor.audition=true;
 assert(std::equal(before.begin(),before.end(),w.executionData));w.keyEditor.cancel();assert(std::equal(before.begin(),before.end(),w.executionData));
 // Shared save updates every reference; copy creates a private profile and layout.
 auto put=[&](int n,float value){if(n>=first)w.executionData[n-first]=maderaexec::clean(n,value);else w.a[n]=value;};
 Draft d;d.load(w.book(),60,0);d.edit(Grip,73);d.assign(w.book(),1,d.profile);assert(d.recipe[Grip]==73);int affected=0;d.affected(w.book(),[&](int,int,int){affected++;});assert(affected>1);assert(d.save(w.book(),put));
 assert(w.book().recipe(0)[Grip]==73);d.load(w.book(),60,0);d.copy=true;d.name="Private end";d.copyLayout=true;d.layoutName="Wood session";d.edit(X,17);assert(d.save(w.book(),put));
 auto route=w.book().route(60);assert(route.assigned()&&route.index>=9);assert(w.book().recipe(route.index)[X]==17&&w.book().recipe(0)[X]!=17);
 auto committed=std::vector<float>(w.executionData,w.executionData+size);d.copy=true;d.name="Private end";assert(!d.save(w.book(),put));assert(std::equal(committed.begin(),committed.end(),w.executionData));
 // Authored legacy values are translated once; subsequent automation is reserved.
 auto imported=std::make_unique<Engine>();imported->setParameterValue(9,44);imported->setParameterValue(8,62);imported->freezeLegacy();auto q=imported->book().recipe(0);assert(q[Angle]==44&&q[Grip]==62);imported->setParameterValue(9,5);assert(imported->book().recipe(0)[Angle]==44);
 auto level=std::make_unique<Engine>();level->setParameterValue(4,-12);level->setParameterValue(38,3);level->setParameterValue(18,1);level->setParameterValue(2,80);level->setParameterValue(22,25);level->setParameterValue(spaceId,2);level->setParameterValue(roomId,37);level->freezeLegacy();assert(level->a[4]==-9);assert(std::abs(level->a[2]-80*.49*.9)<1e-4);assert(level->studio.global[pm::dsp::studio::impulse]==37);level->setParameterValue(38,6);level->setParameterValue(roomId,90);level->freezeLegacy();assert(level->a[4]==-9&&level->studio.global[pm::dsp::studio::impulse]==37);
 // Motion resolves dissipative, bounded contacts and keeps block-size equivalence.
 Recipe motion=base;motion.set(Follow,130);motion.set(WithdrawAfter,90);motion.set(Speed,45);motion.set(Direction,34);
 auto a=make(),c=make();recipe(*a,motion);recipe(*c,motion);auto one=render(*a,60,12000,113),two=render(*c,60,12000,512);assert(one==two);
 assert(a->voices[0].contacts.count>1&&a->voices[0].contacts.count<=pm::engines::strike::ContactSequence::capacity);
 for(int model=0;model<bellCount;model++)for(int rate:{32000,44100,48000,96000}){auto e=make();e->setParameterValue(6,model);recipe(*e,motion);auto sound=render(*e,60,rate/20,127,rate);double power=0;for(auto x:sound)power+=x*x;assert(power>1e-8);}
 // Fixed velocity is independent of incoming MIDI; MIDI mode remains responsive.
 auto fixed=make();Recipe f=base;f.set(Fixed,1);f.set(maderaexec::Velocity,60);recipe(*fixed,f);auto low=render(*fixed);fixed->activate();assert(low==render(*fixed));
 std::puts("Canonical execution, migration, draft isolation, shared/copy transactions and physical contact tests passed");
}
