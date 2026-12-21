#include "voice.inc"
#include <cassert>
#include <cstring>
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
#include "Art.hpp"
struct MidiDrag {void start(const char*){}};
#include "Panel.hpp"
int main(){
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
}
