// Exercise the real portable editor without an audio device or a display.
#include "voice.inc"
#include <array>
#include <cassert>
#include <cstring>
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
#include "Art.hpp"
struct MidiDrag { void start(const char*){} };
#include "Panel.hpp"
#include "font.inc"
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "vendor/bgfx/3rdparty/stb/stb_truetype.h"
using namespace madera;
#include "SoftwareCanvas.hpp"

int main(){
    SoftwareCanvas display;
    {
        Workshop editor;Pose camera;editor.rack=false;editor.keyEditor.choose(60,0);editor.keyEditor.ensure(editor.book());
        for(int page=0;page<5;page++){editor.keyEditor.page=page;display.paint({1120,800},editor,camera,-1,true);assert(!display.screen.data.empty());}
        editor.keyEditor.sceneEdit=true;display.paint({1120,800},editor,camera,-1,true);
        assert(editor.keyEditor.guide.visible&&editor.keyEditor.guide.part==0);
        auto at=editor.keyEditor.guide.at(editor.keyEditor.guide.anchorX,editor.keyEditor.guide.anchorY);assert(at.face==0);
        // HTML renders only the mesh. Its picking map must still be rebuilt
        // without drawing native controls over the browser-owned canvas.
        const auto pixels=display.screen.data;editor.keyEditor.guide.clear();
        editor.projectExecution(display,camera,true,false);
        assert(display.screen.data==pixels&&editor.keyEditor.guide.part==0);
        assert(std::any_of(editor.keyEditor.guide.pixels.begin(),editor.keyEditor.guide.pixels.end(),[](auto p){return p.p.face==0;}));
        // Refresh the marker after the non-painting projection.
        display.paint({1120,800},editor,camera,-1,true);
        auto saved=editor.book().recipe(0);int writes=0;auto write=[&](int,float){++writes;};
        const auto& guide=editor.keyEditor.guide;const int x=guide.anchorX,y=guide.anchorY;
        // Both primary and secondary clicks place and audition the isolated draft.
        for(bool right:{false,true}){
            editor.keyEditor.draft.place(0,0);editor.keyEditor.audition=false;
            assert(editor.click(x,y,true,write,right));assert(editor.keyEditor.audition);
            assert(std::abs(editor.keyEditor.draft.recipe[maderaexec::X]-at.x)<=1);
            assert(std::abs(editor.keyEditor.draft.recipe[maderaexec::Y]-at.y)<=1);
            assert(!writes);editor.keyEditor.drag=-1;
        }
        // Empty pixels cannot audition a stale point; idle input passes to the camera.
        int miss=-1;for(int i=0;i<int(guide.pixels.size());i++)if(guide.pixels[i].p.face<0){miss=i;break;}assert(miss>=0);
        editor.keyEditor.audition=false;
        assert(editor.click(guide.view.x+miss%guide.view.w,guide.view.y+miss/guide.view.w,true,write,true));
        assert(!editor.keyEditor.audition&&!writes);
        assert(!editor.keyEditor.move(x,y,editor.book(),write));
        assert(!editor.keyEditor.scroll(x,y,1,false,false,editor.book()));
        editor.keyEditor.cancel();assert(editor.book().recipe(0)[maderaexec::X]==saved[maderaexec::X]);
    }
    Workshop w;
    Pose p;
    for(Canvas size:{Canvas{840,600},Canvas{1344,960},Canvas{1491,923}}){
        w.page=0;
        display.paint(size,w,p,-1,true);
        assert(display.screen.w+size.x()*2<=size.w);
        assert(display.screen.h+size.y()*2<=size.h);
        auto color=[&](int x,int y){return display.screen[display.pixel(y)][display.pixel(x)];};
        assert(color(ui::tab(0).x+10,ui::tab(0).cy())==ui::teal);
        for(int j=0;j<7;j++){
            auto knob=ui::playDial(j).knob;
            int x=knob.cx(),y=knob.cy();
            bool amber=false;
            for(int u=knob.x;u<knob.x+knob.w;++u)
                for(int v=knob.y;v<knob.y+knob.h;++v)amber|=color(u,v)==ui::amber;
            assert(amber);
            int px=size.x()+display.pixel(x),py=size.y()+display.pixel(y);
            assert(w.at(size.localX(px),size.localY(py))==Workshop::playFields[j]);
        }
        for(int b=0;b<slots(w.a);b++){
            auto& hit=display.picks.data;
            assert(std::find(hit.begin(),hit.end(),5*b)!=hit.end());
            assert(std::find(hit.begin(),hit.end(),5*b+2)!=hit.end());
            assert(std::find(hit.begin(),hit.end(),100+b)!=hit.end());
        }
    }
    w.a[slotsId]=maxSlots;w.bell=maxSlots-1;w.clampSelection();
    for(w.page=0;w.page<17;w.page++)display.paint({1120,800},w,p,-1,false);
    w.page=0;
    w.announce(w.bell*5);
    display.paint({1120,800},w,p,0,true);
    assert(display.under.w==ui::caption.w);
    w.picking=true;
    display.paint({1120,800},w,p,-1,true);
    assert(!w.fading);
}


