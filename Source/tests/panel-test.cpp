#include "voice.inc"
#include <cassert>
#include <cstring>
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
#include "Art.hpp"
struct MidiDrag {void start(const char*){}};
#include "Panel.hpp"
int main(){
 for(int b=0;b<maxSlots;b++)for(int i=0;i<parameterCount;i++)if(int d=variationFor(b,i);d>=0){assert(!canonical::retired(i)&&!canonical::retired(d));assert(spec(d).low==0&&spec(d).high==100);}
 Workshop w;auto write=[&](int id,float value){if(id>=maderaexec::first)w.executionData[id-maderaexec::first]=maderaexec::clean(id,value);else w.a[id]=value;};
 for(int count=1;count<=maxSlots;count++)for(int height:{ui::keys.h,98,80}){
  w.a[slotsId]=count;w.keyHeight=height;w.pianoOffset=0;auto keyboard=w.keyboardLayout();
  for(int n=60;n<60+count*5;n++){auto action=midiAction(w.a,n);assert(action>=0&&action<phraseBase);assert(noteForAction(w.a,action)==n);auto r=w.book().route(n);assert(r.assigned()&&r.part==action/5);}
  assert(keyboard.limit>=0);
 }
 // Local Art axes are X length, Y height/depth, Z across the block.
 // Both capsules use the same physical cm scale as that rendered body.
 for(int profile:{0,1,12,19}){
  w.a[6]=profile;w.a[33]=0;w.rack=false;
  auto surface=w.book().surface(0,0);auto kind=bells[profile].kind;
  assert(surface.shape==(rod(kind)?pm::execution::SurfaceShape::rectangle:pm::execution::SurfaceShape::superellipse));
  if(!rod(kind))assert(std::abs(surface.exponent-(kind==Temple?2:2/.17))<1e-12);
  auto& mic=w.studioPanel.values.slot[0];mic[pm::dsp::studio::polarA]=mic[pm::dsp::studio::polarB]=1;
  mic[pm::dsp::studio::azA]=mic[pm::dsp::studio::azB]=0;
  for(int elevation:{0,90})for(int cm:{3,30,120}){
   w.a[32]=cm;mic[pm::dsp::studio::cmB]=cm+10;
   mic[pm::dsp::studio::elA]=mic[pm::dsp::studio::elB]=elevation;madera::Pose p;w.shape(p,0);
   auto size=shellSize(w.a);double unitsPerCm=20*p.length/size.length;
   for(int j=0;j<2;j++){
    assert(p.pickup[j].active);
    double clearance=elevation?p.pickup[j].position.y-p.depth:p.pickup[j].position.z-p.width;
    assert(std::abs(clearance-(cm+10*j)*unitsPerCm)<1e-5);
   }
  }
 }
 // Main-map variation is a transient audition override, separate from profiles.
 w.bell=0;auto before=w.book().recipe(0,0);w.editMapVariation(15,23,45);w.editMapVariation(16,61,0);w.editMapVariation(17,1,0);w.strikePoint(0);
 auto mapRecipe=w.surfaceRecipe();assert(mapRecipe[maderaexec::XVar]==23&&mapRecipe[maderaexec::YVar]==45&&mapRecipe[maderaexec::Rotation]==61&&mapRecipe[maderaexec::Shape]==1);
 for(int f=0;f<maderaexec::Fields;f++)assert(w.book().recipe(0,0)[f]==before[f]);
 // The native main dock shares the HTML local audition state and never writes
 // retired variation storage or saved execution profiles.
 {
  Workshop dock;dock.a[6]=1;auto host=std::vector<float>(dock.a,dock.a+parameterCount);
  auto profiles=std::vector<float>(dock.executionData,dock.executionData+maderaexec::size);
  int writes=0;auto put=[&](int,float){writes++;};auto click=[&](ui::Rect r,bool right=false,bool shift=false){assert(dock.click(r.cx(),r.cy(),true,put,right,shift));};
  assert(dock.surfaceMode&&dock.surfaceState().count==1&&dock.surfaceState().geometry.shape==pm::execution::SurfaceShape::superellipse);
  click(dock.surfacePad.face(0));click(dock.surfacePad.tool(1));assert(dock.mapVariation(0).shape==1);
  click(dock.surfacePad.tool(3));assert(!dock.surfacePad.physical&&dock.mapVariation(0).shape==1);
  auto plot=dock.surfacePad.plot();assert(dock.click(plot.x+plot.w/4,plot.y+plot.h/4,true,put));dock.surfacePad.up();
  assert(std::abs(dock.targets[0].aim.point.x-32)<=1&&std::abs(dock.targets[0].aim.point.y-95)<=1);
  auto old=dock.mapVariation(0);click(plot,false,true);assert(dock.surfaceMove(plot.cx()+20,plot.cy()-15));dock.surfacePad.up();
  assert(dock.mapVariation(0).x>old.x&&dock.mapVariation(0).y>old.y);
  click(dock.surfacePad.tool(2));assert(dock.surfacePad.settings);auto angle=dock.surfacePad.dial(2).knob;
  auto rotation=dock.mapVariation(0).rotation;assert(dock.surfaceScroll(angle.cx(),angle.cy(),1));assert(dock.mapVariation(0).rotation==rotation+1);
  click(dock.surfacePad.closeBox());click(plot,true);assert(dock.sendTouch);auto recipe=dock.surfaceRecipe();
  assert(recipe[maderaexec::X]==dock.targets[0].aim.point.x&&recipe[maderaexec::Y]==dock.targets[0].aim.point.y);
  assert(recipe[maderaexec::XVar]==dock.mapVariation(0).x&&recipe[maderaexec::Shape]==1&&recipe[maderaexec::Rotation]==rotation+1);
  assert(!writes&&std::equal(host.begin(),host.end(),dock.a)&&std::equal(profiles.begin(),profiles.end(),dock.executionData));
 }
 w.bell=12;w.clampSelection();
 for(int page=0;page<12;page++)if(page!=6){w.page=page;for(int j=0;j<7;j++){int id=page?w.id(j):w.base()+Workshop::playFields[j];if(canonical::retired(id))continue;assert(!meter(id));auto c=spec(id);assert(c.high>c.low);}}
 w.page=0;for(int j=0;j<7;j++){auto d=ui::playDial(j);assert(w.at(d.knob.cx(),d.knob.cy())==w.base()+Workshop::playFields[j]);}
 w.keyEditor.choose(120,12);w.keyEditor.ensure(w.book());auto original=w.book().recipe(0,12);
 w.keyEditor.draft.edit(maderaexec::Angle,50);w.keyEditor.cancel();assert(w.book().recipe(0,12)[maderaexec::Angle]==original[maderaexec::Angle]);
 w.keyEditor.choose(120,12);w.keyEditor.ensure(w.book());w.keyEditor.draft.edit(maderaexec::Angle,50);assert(w.keyEditor.draft.save(w.book(),write));assert(w.book().recipe(0,12)[maderaexec::Angle]==50);
 auto snapshot=std::vector<float>(w.executionData,w.executionData+maderaexec::size);w.keyEditor.draft.copy=true;w.keyEditor.draft.name="";assert(!w.keyEditor.draft.save(w.book(),write));assert(std::equal(snapshot.begin(),snapshot.end(),w.executionData));
 w.keyEditor.cancel();w.bell=0;w.rack=false;w.a[slotsId]=4;madera::Pose camera;w.scene(camera);madera::Mesh mesh;mesh.capture=true;mesh.build(camera);bool found=false;
 for(auto& patch:mesh.patches)if(patch.part==0){auto v=mesh.triangles[patch.first+2];if(w.tap(camera,ui::stage.cx()+int(std::round(v.x)),ui::stage.cy()-int(std::round(v.y)),false)){assert(w.pending.part==0&&w.sendTouch);found=true;break;}}
 assert(found);assert(!w.encodeMidi(false).empty());
 for(int p=1;p<bellCount;p++)assert(!bellNameLess(bells[bellOrder[p]].name,bells[bellOrder[p-1]].name));
 // Kit104 restores native execution and Studio state; invalid input writes nothing.
 w.a[0]=123;w.executionData[maderaexec::id(0,maderaexec::Angle)-maderaexec::first]=32;
 w.studioPanel.values.set(pm::dsp::studio::tone,4,pm::dsp::studio::microphone);
 Workshop loaded;int writes=0;
 auto load=[&](int id,float value){writes++;if(id>=maderaexec::first)loaded.executionData[id-maderaexec::first]=value;else if(id>=maderaexec::modelStart)loaded.studioPanel.options.set(id-maderaexec::modelStart,value);else if(id>=parameterCount)loaded.studioPanel.values.set(id-parameterCount,value,pm::dsp::studio::microphone);else loaded.a[id]=value;};
 FILE* file=tmpfile();assert(file);w.writeKit(file);rewind(file);loaded.readKit(file,false,load);assert(!std::strcmp(loaded.message,"Kit loaded"));assert(loaded.a[0]==123&&loaded.book().recipe(0)[maderaexec::Angle]==31&&loaded.studioPanel.values.get(pm::dsp::studio::tone)==4);
 writes=0;file=tmpfile();w.studioPanel.values.values[pm::dsp::studio::tone]=1000;w.writeKit(file);rewind(file);loaded.readKit(file,false,load);assert(!writes&&!std::strcmp(loaded.message,"Invalid file"));
 file=tmpfile();fputs("104\nnan\n",file);rewind(file);loaded.readKit(file,false,load);assert(!writes);
 file=tmpfile();fputs("100\n",file);for(int i=0;i<total;i++)fprintf(file,"%.9g\n",i==9?35.f:meter(i)?0.f:spec(i).start);rewind(file);loaded.readKit(file,false,load);assert(!std::strcmp(loaded.message,"Kit loaded"));assert(loaded.book().recipe(0)[maderaexec::Angle]==35);
 file=fopen("fit1.txt","r");assert(file);loaded.readKit(file,true,load);assert(!std::strcmp(loaded.message,"Measured modes loaded"));

}

