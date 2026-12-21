// SPDX-License-Identifier: MIT
#pragma once
#include "Controls.hpp"
#include "vendor/pulso/common/include/pm/dsp/studio.hpp"
#include <string>
#include <cctype>
#include "vendor/pulso/common/include/pm/play/execution_model.hpp"
namespace maderaexec {
constexpr int modelStart=parameterCount+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::extension(maxSlots));
constexpr int first=modelStart+pm::model::count;
enum Field { X,Y,XVar,YVar,Rotation,Shape,Face,Velocity,VelocityVar,Fixed,
    Angle,AngleVar,ContactPoint,Speed,Direction,Follow,Withdraw,WithdrawAfter,
    Grip,GripVar,HandX,HandY,HandArea,CloseOn,CloseDelay,CloseTime,CloseCurve,
    ReleaseOn,ReleaseDelay,ReleaseTime,Remaining,ReleaseCurve,Action,Fields };
using Spec=pm::execution::Spec;
inline constexpr Spec specs[]={
 {"Length position","",0,127,64,0},{"Around / across","",0,127,64,0},{"X variation","%",0,100,4,0},{"Y variation","%",0,100,6,0},{"Area angle","deg",0,179,0,0},{"Area shape","",0,1,0,0},{"Surface","",0,0,0,0},
 {"Velocity","",1,127,110,1},{"Velocity variation","%",0,100,0,1},{"Velocity source","",0,1,0,1},
 {"Impact angle","deg",0,75,0,1},{"Angle variation","%",0,100,0,1},{"Stick contact point","",0,2,0,1},
 {"Tangential speed","cm/s",0,300,0,2},{"Travel direction","deg",0,359,0,2},{"Follow-through","m/s2",0,200,0,2},{"Withdrawal","m/s2",0,200,100,2},{"Withdraw after","ms",0,120,0,2},
 {"Hold pressure","%",0,100,0,3},{"Hold variation","%",0,100,0,3},{"Support X","",0,127,64,3},{"Support Y","",0,127,64,3},{"Support area","%",1,100,50,3},
 {"Close support hand","",0,1,0,3},{"Closing delay","ms",0,500,0,3},{"Closing time","ms",0,800,18,3},{"Closing curve","",0,2,2,3},
 {"Release support hand","",0,1,1,4},{"Release delay","ms",0,500,0,4},{"Release time","ms",0,800,65,4},{"Remaining pressure","%",0,100,0,4},{"Release curve","",0,2,2,4},{"Press without impact","",0,1,0,3}};
static_assert(std::size(specs)==Fields);
inline const char* choice(int f,int v){
 static constexpr const char* surface[]={"Wood surface"},*shape[]={"Ellipse","Rectangle"},*curves[]={"Linear","Fast","S-curve"},*velocity[]={"From MIDI","Fixed"},*action[]={"Strike","Choke / press"};
 if(f==Face)return surface[0];
 if(f==ContactPoint){static const char* zones[]={"Tip","Shoulder","Shaft"};return zones[std::clamp(v,0,2)];}
 if(f==Shape)return shape[std::clamp(v,0,1)];
 if(f==CloseCurve||f==ReleaseCurve)return curves[std::clamp(v,0,2)];
 if(f==Fixed)return velocity[std::clamp(v,0,1)];
 if(f==Action)return action[std::clamp(v,0,1)];
 return nullptr;
}
constexpr int nameWords=8,words=Fields+nameWords,layoutWords=128+nameWords;
constexpr int layoutStart=1+16*words,legacyStart=layoutStart+8*layoutWords;
// Hidden authored-state migration snapshots, one per physical rack slot. These
// are immutable once imported; retired automation can no longer drive a hit.
constexpr int migrationFields=19,migrationWords=1+migrationFields,size=legacyStart+maxSlots*migrationWords,end=first+size;
inline int migrationId(int part,int field=0){return first+legacyStart+part*migrationWords+field;}
inline constexpr int migrationSources[]={3,7,8,9,13,14,30,100+openingMs,100+openingDelay,100+endGrip,100+openingCurve,100+handArea,100+gestureMode,100+slideSpeed,21,100+edgeDepth,100+openingVar,100+stickZone,100+pairSensitivity};
inline int id(int p,int f){return first+1+p*words+f;}
inline int layoutId(int l,int f){return first+layoutStart+(l-5)*layoutWords+f;}
inline float clean(int i,float v){
 if(!std::isfinite(v))return 0;
 int j=i-first;
 if(j==0)return std::clamp(std::round(v),0.f,8.f);
 if(j<1||j>=size)return 0;
 if(j>=legacyStart)return std::clamp(v,0.f,1000.f);
 if(j<layoutStart){int f=(j-1)%words;return f<Fields?float(std::clamp(double(std::round(v)),0.,specs[f].hi+1)):std::clamp(std::round(v),0.f,16777215.f);}
 return std::clamp(std::round(v),0.f,(j-layoutStart)%layoutWords<128?209.f:16777215.f);
}
inline double curve(double u,int k){u=std::clamp(u,0.,1.);return k==1?1-std::pow(1-u,3):k==2?u*u*(3-2*u):u;}
struct Recipe {
 double v[Fields];Recipe(){for(int f=0;f<Fields;f++)v[f]=specs[f].initial;}
 double operator[](int f)const{return v[f];}
 bool enabled(int f)const{
  if(f>=CloseDelay&&f<=CloseCurve)return v[CloseOn]!=0;
  if(f>=ReleaseDelay&&f<=ReleaseCurve)return v[ReleaseOn]!=0;
  if(f==Velocity)return !v[Action]&&v[Fixed];
  if(f==VelocityVar||f==Fixed||(f>=Angle&&f<=WithdrawAfter))return !v[Action];
  return true;
 }
 void set(int f,double x){if(f>=0&&f<Fields&&std::isfinite(x))v[f]=std::clamp(std::round(x),specs[f].lo,specs[f].hi);}
 void project(){v[Face]=0;v[X]=std::clamp(v[X],0.,127.);v[Y]=std::clamp(v[Y],0.,127.);}
 void samplePosition(pm::dsp::Performance& rng){
  project();double cx=v[X],cy=v[Y],a=v[Rotation]*.017453292519943295,c=std::cos(a),s=std::sin(a),rx=v[XVar]*1.27,ry=v[YVar]*1.27;
  for(int j=0;j<32;j++){
   double u=rx?rng.draw():0,w=ry?rng.draw():0;if(!v[Shape]&&u*u+w*w>1)continue;
   int x=int(std::round(cx+c*u*rx-s*w*ry)),y=int(std::round(cy+s*u*rx+c*w*ry));
   if(x<0||x>127||y<0||y>127)continue;
   double dx=c*(x-cx)+s*(y-cy),dy=c*(y-cy)-s*(x-cx);
   if(std::abs(dx)>rx+(rx?1e-8:.501)||std::abs(dy)>ry+(ry?1e-8:.501))continue;
   if(!v[Shape]&&rx&&ry&&dx*dx/(rx*rx)+dy*dy/(ry*ry)>1.00000001)continue;
   v[X]=x;v[Y]=y;break;
  }
 }
 double pressure(double ms,double initial=0)const{
  double target=v[Grip]*.01,closeEnd=v[CloseOn]?v[CloseDelay]+v[CloseTime]:0;
  if(v[CloseOn]&&ms<closeEnd)return ms<v[CloseDelay]?initial:initial+(target-initial)*curve(v[CloseTime]?(ms-v[CloseDelay])/v[CloseTime]:1,int(v[CloseCurve]));
  if(!v[ReleaseOn]||ms<closeEnd+v[ReleaseDelay])return target;
  return target*(1+(v[Remaining]*.01-1)*curve(v[ReleaseTime]?(ms-closeEnd-v[ReleaseDelay])/v[ReleaseTime]:1,int(v[ReleaseCurve])));
 }
};
struct Envelope {
 Recipe recipe;bool active=false;double elapsed=0,grip=0,initial=0;
 void start(const Recipe& q,double previous){recipe=q;initial=std::clamp(previous,0.,1.);elapsed=0;active=true;advance(0);}
 void advance(double dt){elapsed+=dt;grip=recipe.pressure(elapsed*1000,initial);}
 void takeover(double value){recipe.set(Grip,std::clamp(value,0.,1.)*100);recipe.set(CloseOn,1);recipe.set(CloseDelay,0);recipe.set(CloseTime,5);recipe.set(ReleaseOn,0);initial=grip;elapsed=0;}
};
// Named techniques are recipes only: no name or gesture reaches the solver.
inline Recipe preset(int art){
 Recipe q;art=std::clamp(art,0,4);
 // Conventional labels are authored geometry and support-hand recipes only.
 if(art==1||art==2){q.set(X,21);q.set(Y,64);}
 if(art==1||art==3){q.set(Grip,85);q.set(ReleaseOn,0);}
 if(art==4){q.set(Action,1);q.set(Grip,100);q.set(CloseOn,1);q.set(ReleaseOn,0);}
 return q;
}
inline void decode(const float* d,char* s){int n=0;for(int i=0;i<nameWords;i++){unsigned w=unsigned(d[i]);for(int j=0;j<3;j++,w>>=8)if((w&255)>=32&&(w&255)<127)s[n++]=char(w&255);}s[n]=0;}
struct Book:pm::play::Book {
 const float* extra;
 int layout()const{return extra[0]?4+int(extra[0]):pm::play::Book::layout();}
 int routeId(int l,int n)const{return l<5?base+keys+l*128+n:layoutId(l,n);}
 pm::play::Route routeAt(int l,int n)const{
  if(n<0||n>127)return {};
  if(l<5){// Base routing needs only a different layout selector.
   int code=int(data[keys+l*128+n]);if(code)return code==1?pm::play::Route{-2}:((code-2)/16<slots?pm::play::Route{(code-2)/16,(code-2)%16}:pm::play::Route{-2});
   if(l==0){int action=midiAction(data-base,n);if(action>=0&&action<slots*5)return {action/5,legacyProfile(action%5)};return {};}
   // Resolve factory layout without modifying stored state.
   static constexpr int patterns[4][12]={{0x11,0x16,0x02,0x03,0x00,0x10,0x12,0x01,0x13,0x07,0x06,0x05},{0x00,0x07,0x04,0x06,0x05,0x10,0x13,0x01,0x02,0x20,0x03,0x21},{0x04,0x07,0x05,0x06,0x02,0x00,0x03,0x10,0x12,0x11,0x20,0x21},{0x01,0x13,0x02,0x06,0x05,0x03,0x12,0x00,0x14,0x11,0x20,0x07}};
   int j=n-60;if(j<0||j>=12)return {};int c=patterns[l-1][j];return {(c>>4)%slots,c&15};
  }
  int c=int(extra[routeId(l,n)-first]);return c<2?pm::play::Route{c==1?-2:-1}:((c-2)/16<slots?pm::play::Route{(c-2)/16,(c-2)%16}:pm::play::Route{-2});
 }
 static int legacyProfile(int art){constexpr int p[]={0,2,1,6,8};return p[std::clamp(art,0,4)];}
 pm::play::Route route(int n)const{return routeAt(layout(),n);}
 Recipe recipe(int p,int part=0)const{
  Recipe q;
  auto old=pm::play::Book::read({part,p});
  q.set(X,old[pm::play::X]);q.set(Y,old[pm::play::Y]);q.set(XVar,old[pm::play::SpreadX]/1.27);q.set(YVar,old[pm::play::SpreadY]/1.27);
  q.set(Grip,old[pm::play::Pressure]);q.set(ReleaseTime,old[pm::play::Release]);
  if(p==8&&!legacyAuthored(p))q=preset(4);
  if(data[start({part,p})+pm::play::Gesture]){int art=old[pm::play::Gesture];if(art==4)q=preset(4);}
  // Read legacy authored state only until a canonical recipe has been stored.
  const float* legacy=data-base+baseFor(part);
  const bool frozen=extra[migrationId(part)-first]!=0;
  auto imported=[&](int source){for(int j=0;j<migrationFields;j++)if(migrationSources[j]==source)return frozen?extra[migrationId(part,j+1)-first]:(source>=100?(data-base)[gestureId(part,source-100)]:legacy[source]);return 0.f;};
  if(!extra[id(p,X)-first]){
   for(auto pair:{std::pair{Angle,9},{Grip,8},{GripVar,14},{AngleVar,13}})
    if(imported(pair.second)!=::controls[pair.second].start)q.set(pair.first,imported(pair.second));
   if(imported(3)!=::controls[3].start)q.set(X,127*(.5-.38*imported(3)*.01));
   if(imported(7)!=::controls[7].start)q.set(XVar,imported(7)*.38);
   if(imported(30)!=::controls[30].start)q.set(HandX,imported(30)*1.27);
   for(auto pair:{std::pair{ReleaseTime,openingMs},{ReleaseDelay,openingDelay},{Remaining,endGrip},{ReleaseCurve,openingCurve},{HandArea,handArea}})
    if(imported(100+pair.second)!=::gestureControls[pair.second].start)q.set(pair.first,imported(100+pair.second));
   // Glancing legacy intent becomes tangential travel; explicit extra hits are not imported.
   if(int(imported(100+gestureMode))==GlancingEdge)q.set(Speed,imported(100+slideSpeed)*2);
  }
  // Only import authored legacy values; canonical factory recipes own defaults.
  for(auto pair:{std::pair{X,pm::play::X},{Y,pm::play::Y},{Rotation,pm::play::Rotation},{Shape,pm::play::Shape},{Face,pm::play::Face},{Grip,pm::play::Pressure},{GripVar,pm::play::PressureSpread},{ReleaseTime,pm::play::Release}})
   if(data[start({part,p})+pair.second])q.set(pair.first,old[pair.second]);
  if(data[start({part,p})+pm::play::SpreadX])q.set(XVar,old[pm::play::SpreadX]/1.27);
  if(data[start({part,p})+pm::play::SpreadY])q.set(YVar,old[pm::play::SpreadY]/1.27);
  for(int f=0;f<Fields;f++)if(float raw=extra[id(p,f)-first])q.set(f,raw-1);
  return q;
 }
 void name(pm::play::Route r,char* s)const{decode(extra+id(r.index,Fields)-first,s);if(!*s&&legacyAuthored(r.index)){pm::play::Book::name(r,s);return;}if(!*s){constexpr const char* names[]={"Center","End","Damped","Rim","Low tap","Side","Ghost","High tap","Hold"};if(r.index<9)std::snprintf(s,25,"%s",names[r.index]);else std::snprintf(s,25,"User %d",r.index-8);}}
 bool legacyAuthored(int p)const{for(int j=0;j<pm::play::Book::words;j++)if(data[start({0,p})+j])return true;return false;}
 bool used(int p)const{if(legacyAuthored(p))return true;for(int f=0;f<words;f++)if(extra[id(p,f)-first])return true;for(int l=0;l<13;l++)if(layoutUsed(l))for(int n=0;n<128;n++){auto r=routeAt(l,n);if(r.assigned()&&r.index==p)return true;}return false;}
 int profileCount()const{return 16;}
 int layoutCount()const{return 13;}
 std::string partName(int part)const{char label[128];const int index=int((data-base)[baseFor(part)+6]);std::snprintf(label,sizeof label,"%d: %s",part+1,bells[std::clamp(index,0,int(bellCount)-1)].name);return label;}
 // Match Art's captured lid UVs without changing stored execution coordinates.
 // Rods unwrap their circumference; Temple lids use a symmetric disk and
 // block lids use cos(t)^.17 / sin(t)^.17 rounded corners.
 pm::execution::Surface surface(int part,int)const{
  const auto kind=bells[int((data-base)[baseFor(part)+6])].kind;
  pm::execution::Surface out;
  if(!rod(kind)){out.shape=pm::execution::SurfaceShape::superellipse;out.exponent=kind==Temple?2:2/.17;}
  return out;
 }
 pm::execution::Schema schema(int part)const{
  static const char* const groups[]={"Impact position","Impact","Motion","Support hand","Release"};
  static const auto descriptors=[](){std::array<Spec,Fields> out{};std::copy_n(specs,Fields,out.begin());
   static const char* const velocity[]={"From MIDI","Fixed"},*const shapes[]={"Ellipse","Rectangle"},*const curves[]={"Linear","Fast","S-curve"},*const zones[]={"Tip","Shoulder","Shaft"},*const actions[]={"Impact","Hold only"};
   static const char* const surfaces[]={"Wood surface"};
   out[Face].group=-1;out[Face].choices=surfaces;out[Face].choiceCount=1;
   out[X].variation=XVar;out[Y].variation=YVar;out[Velocity].variation=VelocityVar;out[Velocity].selector=Fixed;out[Grip].variation=GripVar;out[Angle].variation=AngleVar;
   out[Fixed].choices=velocity;out[Fixed].choiceCount=2;out[Shape].choices=shapes;out[Shape].choiceCount=2;
   out[ContactPoint].choices=zones;out[ContactPoint].choiceCount=3;out[Action].choices=actions;out[Action].choiceCount=2;
   for(int f:{CloseCurve,ReleaseCurve}){out[f].choices=curves;out[f].choiceCount=3;}
   for(int f:{CloseOn,ReleaseOn})out[f].toggle=true;
   return out;}();
  static const auto round=[](){auto out=descriptors;out[Y].name="Around circumference";out[HandY].name="Support around";return out;}();
  const auto& selected=rod(bells[int((data-base)[baseFor(part)+6])].kind)?round:descriptors;
  return {selected.data(),Fields,groups,5,{X,Y,XVar,YVar,Rotation,Shape,Face},Action,"A stick strikes a clave or block while the supporting hand controls its loss."};
 }
 pm::execution::Preview preview(const Recipe& q)const{
  const double duration=std::max(100.,(q[CloseOn]?q[CloseDelay]+q[CloseTime]:0)+(q[ReleaseOn]?q[ReleaseDelay]+q[ReleaseTime]:0));
  pm::execution::Preview out{"Support-hand pressure","Time (ms)","Pressure (%)",duration,100};
  for(int i=0;i<=100;i++)out.points.push_back({duration*i/100,q.pressure(duration*i/100)*100});
  return out;
 }
 bool layoutUsed(int l)const{if(l<5)return true;for(int f=0;f<layoutWords;f++)if(extra[layoutId(l,f)-first])return true;return false;}
 void layoutName(int l,char* s)const{if(l<5)std::snprintf(s,25,"%s",pm::play::layouts[l]);else{decode(extra+layoutId(l,128)-first,s);if(!*s)std::snprintf(s,25,"New layout");}}
};
inline Book book(const float* legacy,const float* extra,int count){return {{pm::play::Madera,Executions::first,count,legacy+Executions::first},extra};}
struct Draft {
 int note=-1,part=0,profile=0,layout=0,mode=0;Recipe recipe;bool copy=false,copyLayout=false,dirty=false,silent=false;std::string name,layoutName,error;
 void load(Book b,int n,int selected){note=n;layout=b.layout();mode=b.mode();auto r=b.route(n);silent=r.silent();part=r.assigned()?r.part:selected;select(b,r.assigned()?r.index:0);copy=copyLayout=dirty=false;error.clear();char text[25];b.layoutName(layout,text);layoutName=text;}
 void select(Book b,int p){profile=std::clamp(p,0,15);recipe=b.recipe(profile,part);char text[25];b.name({part,profile},text);name=text;dirty=true;}
 void edit(int f,double value){recipe.set(f,value);
 if(f==X||f==Y||f==Face)recipe.project();
 dirty=true;}
 void place(double x,double y){recipe.set(X,x);recipe.set(Y,y);recipe.project();dirty=true;}
 void assign(Book b,int nextPart,int nextProfile){part=std::clamp(nextPart,0,b.slots-1);if(nextProfile!=profile)select(b,nextProfile);dirty=true;}
 template<class Fn>void affected(Book b,Fn fn)const{
  int destination=layout;if(copyLayout)for(int l=5;l<13;l++)if(!b.layoutUsed(l)){destination=l;break;}
  if(!copy)for(int l=0;l<13;l++)if(b.layoutUsed(l))for(int n=0;n<128;n++){auto r=b.routeAt(l,n);if(r.assigned()&&r.index==profile&&!(l==destination&&n==note))fn(l,n,r.part);}
  if(copyLayout&&!copy)for(int n=0;n<128;n++)if(n!=note){auto r=b.routeAt(layout,n);if(r.assigned()&&r.index==profile)fn(destination,n,r.part);}
  fn(destination,note,part);
 }
 static bool valid(const std::string& s){return !s.empty()&&s.size()<=24&&std::all_of(s.begin(),s.end(),[](unsigned char c){return c>=32&&c<127;});}
 template<class Write>bool save(Book b,Write write){
  error.clear();for(int f=0;f<Fields;f++)if(!std::isfinite(recipe[f])||recipe[f]<specs[f].lo||recipe[f]>specs[f].hi){error="Invalid physical recipe";return false;}int p=profile,l=layout;if(note<0||note>127||part<0||part>=b.slots){error="Select an active wood instrument and MIDI key";return false;}
  if(copy){if(!valid(name)){error="Enter a profile name (1-24 characters)";return false;}char text[25];for(int j=0;j<16;j++){b.name({part,j},text);if(name==text){error="Profile name already exists";return false;}}p=-1;for(int j=9;j<16;j++)if(!b.used(j)){p=j;break;}if(p<0){error="All seven user profiles are in use";return false;}}
  if(copyLayout){if(!valid(layoutName)){error="Enter a layout name";return false;}l=-1;char text[25];for(int j=0;j<13;j++)if(b.layoutUsed(j)){b.layoutName(j,text);if(layoutName==text){error="Layout name already exists";return false;}}for(int j=5;j<13;j++)if(!b.layoutUsed(j)){l=j;break;}if(l<0){error="All user layouts are in use";return false;}}
  auto put=[&](int id,const std::string& s){for(int i=0;i<nameWords;i++){unsigned w=0;for(int j=0;j<3;j++)if(i*3+j<int(s.size()))w|=unsigned(s[i*3+j])<<(8*j);write(id+i,float(w));}};
  if(copyLayout){for(int n=0;n<128;n++)write(layoutId(l,n),b.routeAt(layout,n).code());put(layoutId(l,128),layoutName);}
  if(!silent){for(int f=0;f<Fields;f++)write(id(p,f),recipe[f]+1);if(copy)put(id(p,Fields),name);}
  write(b.base+pm::play::Book::modeId,mode);write(b.routeId(l,note),silent?1:pm::play::Route{part,p}.code());write(first,l<5?0:l-4);if(l<5)write(b.base,l);
  dirty=false;return true;
 }
};
struct Audition {int part=0,velocity=112;Recipe recipe;};
}

