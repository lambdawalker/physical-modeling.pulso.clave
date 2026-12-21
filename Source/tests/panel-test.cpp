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
