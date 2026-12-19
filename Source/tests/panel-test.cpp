#include "voice.inc"
#include <array>
#include <cassert>
#include <cstring>
#include "vendor/pulso/common/include/pm/ui/storage.hpp"
#include "Art.hpp"
// No native drag or display is needed to exercise the shared input mapping.
struct MidiDrag { void start(const char*){} };
#include "Panel.hpp"


static void checkPiano(){
    Workshop w;
    auto write=[&](int i,float v){w.a[i]=v;};
    for(int count=1;count<=maxSlots;count++)for(int height:{ui::keys.h,98,80}){
        w.a[slotsId]=count;
        w.keyHeight=height;
        w.pianoOffset=0;
        auto layout=w.keyboardLayout();
        assert(layout.keys[0].rect.w>=25&&layout.keys[1].rect.w==20);
        assert(layout.limit>0);
        assert(!w.beginPianoDrag(64,710));
        assert(w.pressPiano(ui::fire.cx(),ui::fire.cy(),write)==5*w.bell);
        for(int j=0;j<layout.count;j++){
            auto k=layout.keys[j];
            int y=k.rect.y+k.rect.h-9;
            w.pianoOffset=std::clamp(k.rect.cx()-ui::keys.cx(),0,layout.limit);
            int x=k.rect.cx()-w.pianoOffset,n=layout.action(j);
            assert(w.pianoAt(x,y)==n);
            if(n>=0&&(n<count*5||n>=phraseBase)){
                assert(midiAction(w.a,noteForAction(w.a,n))==n);
                if(w.beginPianoDrag(x,y))assert(w.endPianoDrag(x+1,y,write)==n);
            }
        }
        assert(w.pianoAt(ui::keys.x-1,ui::keys.y)==-1);
        assert(w.pianoAt(ui::keys.x,ui::keys.y+height)==-1);
        assert(w.pianoAt(60,710)==-1);
        if(layout.limit){
            // Begin on the far right (including unassigned keys), then
            // return from a phrase key without sounding either endpoint.
            assert(w.beginPianoDrag(1088,666));
            assert(w.movePiano(2800)&&w.pianoOffset==0);
            assert(w.endPianoDrag(2800,666,write)==-1);
            assert(w.beginPianoDrag(305,666));
            assert(w.endPianoDrag(-1800,666,write)==-1);
            assert(w.pianoOffset==layout.limit&&slots(w.a)==count);
            auto thumb=w.keyboardLayout().thumb();
            assert(w.beginPianoDrag(thumb.cx(),thumb.cy()));
            assert(w.endPianoDrag(0,thumb.cy(),write)==-1&&w.pianoOffset==0);
            assert(w.scrollPiano(600,700,-30)&&w.pianoOffset==layout.limit);
        }else{
            assert(!w.beginPianoDrag(600,700)&&!w.scrollPiano(600,700,1));
        }
        if(count<maxSlots){
            w.pianoOffset=w.keyboardLayout().reveal(60+count*5,60+count*5);
            auto r=w.keyboardLayout().keys[60+count*5].rect;
            assert(w.pressPiano(r.cx(),r.y+r.h-8,write)==count*5);
            assert(slots(w.a)==count+1);
        }
    }
    w.a[slotsId]=maxSlots;
    for(int b=maxSlots-1;b>=0;b--){
        w.bell=b;w.clampSelection();
        auto layout=w.keyboardLayout();
        for(int j=60+5*b;j<65+5*b;j++){
            auto r=layout.keys[j].rect;
            assert(r.x>=ui::keys.x&&r.x+r.w<=ui::keys.x+ui::keys.w);
        }
        for(int page=0;page<=16;page++){
            w.page=page;
            for(int mode=0;mode<=6;mode++){
                auto dial=ui::articulationDial;
                int id=w.at(dial.knob.cx(),dial.knob.cy());
                assert(id==gestureId(b));
                assert(!w.click(dial.knob.cx(),dial.knob.cy(),true,write));
                assert(w.click(dial.value.cx(),dial.value.cy(),true,write));
                w.type('0'+mode,write);w.type(13,write);
                assert(w.a[id]==mode);
            }
        }
    }
    for(int b=0;b<maxSlots;b++)w.a[gestureId(b)]=0;
    assert(w.click(43,657,true,write)&&w.a[gestureId(0)]==int(AutomaticEdge));
    assert(w.click(245,657,true,write)&&w.a[gestureId(0)]==int(OriginalHit));
    w.learn=-2;
    assert(w.click(52,715,true,write)&&w.learn==gestureId(0));
    w.receive(42*128+90,write);
    assert(w.a[gestureId(0)]==int(HandBloom)&&w.a[gestureId(1)]==int(OriginalHit));
}

static void checkButtons(){
    Workshop w;
    auto click=[&](ui::Rect r){
        return w.click(r.cx(),r.cy(),true,[&](int i,float v){w.a[i]=v;});
    };
    auto& strip=w.rackSlots;
    assert(click(strip.arrow(1)) && strip.first==1 && w.bell==0);
    auto choose=[&](int index){
        for(int i=0;i<maxSlots;++i){
            if(index>=strip.first && index<strip.first+strip.visible)return click(strip.cell(index));
            assert(w.scrollPiano(strip.bounds.cx(),strip.bounds.cy(),index<strip.first?1:-1));
        }
        return false;
    };
    auto write=[&](int i,float v){w.a[i]=v;};
    auto enter=[&](ui::Rect r,const char* value){
        assert(click(r)&&w.input.active());
        while(*value)w.type(*value++,write);
        w.type(13,write);assert(!w.input.active());
    };
    enter(ui::playDial(6).value,"-7.5");assert(w.a[4]==-7.5f);
    enter(ui::playDial(0,true).value,"25");assert(w.a[10]==25);
    enter(ui::playDial(2).cc,"43");assert(w.controller(2)==43);
    assert(click(ui::playDial(2).cc));w.type(127,write);assert(w.controller(2)<0);
    assert(choose(12)&&w.bell==12&&slots(w.a)==13);
    assert(click(ui::minusBell)&&w.bell==11&&slots(w.a)==12);
    assert(click(ui::plusBell)&&w.bell==12&&slots(w.a)==13);
    for(int page:{1,2}){
        assert(click(ui::tab(page)));
        assert(click(ui::rowButton(0))&&w.choosingStock);
        int field=page==1?23:18;
        for(int j=0;j<(page==1?bodyCount:strikerCount);j++){
            assert(click(ui::materialTile(j))&&w.values()[field]==j);
            assert(w.a[field]==0);
            madera::Pose pose;
            w.shape(pose,w.bell);
            assert((page==1?pose.metal:pose.stick)==(page==1&&!j?materialOf(w.values()):j));
        }
        assert(click(ui::materialTile(0))&&click(ui::sideAction)&&!w.choosingStock);
    }
    assert(click(ui::tab(0)));
    assert(click(ui::focus)&&!w.rack);
    assert(click(ui::mode)&&w.view==2);
    assert(w.flatPad(ui::flatPad(0).cx(),ui::stage.cy(),true)==3);
    assert(w.flatPad(ui::flatPad(1).cx(),ui::stage.cy(),false)==2);
    for(int j=0;j<7;j++){
        int field=variations[j];
        enter(ui::playDial(j,true).value,"0");assert(w.values()[field]==0);
        enter(ui::playDial(j,true).value,"25");assert(w.values()[field]==25);
    }
    assert(w.at(810,125)==-1&&w.at(810,239)==-1);
    for(int j=0;j<7;j++)assert(click(ui::tab(j))&&w.page==j);
    assert(click(ui::tab(7))&&w.page==7);
    for(int j=0;j<7;j++)assert(click(ui::tab(j))&&w.page==j+7);
    assert(click(ui::systemRow(3))&&w.keyHeight==98);
    assert(click(ui::systemRow(6))&&w.compact);
    assert(click(ui::restore)&&!w.compact);
    assert(click(ui::tab(5))&&w.page==12);
    assert(click(ui::gridCell(15,0))&&w.cell==12*16+15&&w.a[grid(w.cell)]);
    assert(click(ui::gridCell(15,0))&&!w.a[grid(w.cell)]);
    enter(ui::stepDial(ui::velocity).value,"97");
    enter(ui::stepDial(ui::timing).value,"-9");
    auto stroke=Stroke::decode(int(w.a[grid(w.cell)]));
    assert(stroke.velocity==97 && stroke.ms==-9);
    assert(click(ui::tab(7))&&w.page==0);
    w.learn=-2;
    assert(click(ui::playDial(2,true).value)&&w.learn==w.base()+variations[2]);
}

static void checkSurfaces(){
    Workshop w;
    madera::Pose p;
    using Pad=Workshop::Pad;
    auto click=[&](pm::ui::Rect r){
        return w.click(r.cx(),r.cy(),true,[](int,float){assert(false);});
    };
    assert(click(ui::surfaceButton)&&w.surfaceMode);
    assert(click(pm::ui::PointPad::number(0))&&w.input.active());
    for(int c:{int('3'),int('1'),13})w.type(c,[](int,float){assert(false);});
    assert(w.targets[0].aim.point.x==31);
    assert(click(Pad::fire)&&w.sendTouch&&w.pending.aim.point.x==31);
    w.sendTouch=false;
    w.bell=1;w.clampSelection();
    assert(click(Pad::fire)&&w.pending.part==1&&w.pending.aim.point.x==64);
    assert(click(ui::surfaceButton)&&!w.surfaceMode);
    for(bool rack:{false,true}){
        w.rack=rack;
        for(int b=0;b<4;b++){
            w.bell=b;
            w.scene(p);
            madera::Mesh mesh;mesh.capture=true;mesh.build(p);
            bool found=false;
            for(auto& q:mesh.patches){
                if(q.part!=b)continue;
                auto v=mesh.triangles[q.first+2];
                if(w.tap(p,ui::stage.cx()+int(std::round(v.x)),ui::stage.cy()-int(std::round(v.y)),true)){
                    assert(w.pending.part==b && w.surfaceMode && w.sendTouch);
                    assert(w.pending.art==1||w.pending.art==3);
                    found=true;break;
                }
            }
            assert(found);
        }
    }
    assert(!w.tap(p,ui::stage.x,ui::stage.y,false));
    w.recording=true;
    w.takeStart=Workshop::Time::now();
    w.strike(2,108);
    auto point=w.targets[0].aim.point;
    w.contact(2,point);
    assert(w.take.size()==1&&w.take[0].point==point);
    w.take.push_back({100,10,92,{}});
    auto bytes=w.encodeMidi(true);
    // Coordinate messages must precede the note on the correct channel.
    unsigned char first[]={0xb2,102,point.x,0,0xb2,103,point.y,0,0x92,70,108};
    unsigned char next[]={0xb2,121,0,0,0x92,70,92};
    auto pos=std::search(bytes.begin(),bytes.end(),std::begin(first),std::end(first));
    assert(pos!=bytes.end()&&std::search(pos,bytes.end(),std::begin(next),std::end(next))!=bytes.end());
    assert(!w.encodeMidi(false).empty());
}

int main(){
    checkSurfaces();
    checkPiano();
    checkButtons();
    Workshop w;
    w.a[slotsId]=maxSlots;
    w.bell=2;
    auto click=[&](int x,int y){return w.click(x,y,true,[&](int i,float v){
        assert(i==baseFor(2)+6);w.a[i]=v;
    });};
    assert(!std::strcmp(bells[bellOrder.front()].name,"African Hollow"));
    assert(!std::strcmp(bells[bellOrder.back()].name,"Temple Treble"));
    assert(bellNameLess("Block 8","Block 10"));
    assert(stepProfile(0,1)==7); // LP261 -> LP597
    for(int i=0;i<bellCount;i++){
        int id=bellOrder[i];
        if(i)assert(bellNameLess(bells[bellOrder[i-1]].name,bells[id].name));
        assert(stepProfile(id,1)==bellOrder[(i+1)%bellCount]);
        assert(stepProfile(id,-1)==bellOrder[(i+bellCount-1)%bellCount]);
        assert(click(235,27)&&w.picking);
        auto tile=w.choice(i);
        assert(click(tile.cx(),tile.cy()));
        assert(!w.picking&&w.values()[6]==id);
    }
    assert(click(235,27)&&click(5,100)&&!w.picking&&w.values()[6]==bellOrder.back());
    assert(click(ui::profile.x+6,27)&&w.values()[6]==bellOrder[bellCount-2]);
    assert(click(ui::profile.x+ui::profile.w-6,27)&&w.values()[6]==bellOrder.back());
    assert(click(ui::profile.x+ui::profile.w-6,27)&&w.values()[6]==bellOrder.front());
    auto write=[&](int id,float value){w.a[id]=value;};
    for(int j=0;j<3;j++){
        auto tab=ui::gestureTab(j);
        assert(w.click(tab.cx(),tab.cy(),true,write)&&w.page==14+j);
        assert(w.click(ui::gestureSelect.cx(),ui::gestureSelect.cy(),true,write));
        assert(w.a[gestureId(2)]==j+1);
    }
    w.learn=-2;
    assert(w.click(794,ui::row(5).cy(),true,write));
    w.receive(72*128+127,write);
    assert(w.a[gestureId(2,pairSensitivity)]==100);
    assert(learnTarget(int(w.a[mapStart]))==gestureId(2,pairSensitivity));
    auto endpoints=[&](int id,pm::ui::Dial dial){
        int x=dial.knob.cx()+(dial.ring==2?dial.knob.w/2-4:0),y=dial.knob.cy();
        assert(w.at(x,y)==id && w.beginTurn(id,y)==id);
        auto c=spec(id);
        assert(std::abs(w.turned(id,y+200)-c.low)<.0001);
        assert(std::abs(w.turned(id,y-200)-c.high)<.0001);
        auto u=w.units(id);
        assert(std::abs(u.stored(u.display(c.start))-c.start)<.0001);
    };
    for(w.bell=0;w.bell<maxSlots;w.bell++){
        for(w.page=0;w.page<17;w.page++){
            if(w.page==6||w.page==12||w.page==13)continue;
            for(int j=0;j<7;j++){
                if(!w.page){
                    endpoints(w.base()+rows[j],ui::playDial(j));
                    endpoints(w.base()+variations[j],ui::playDial(j,true));
                    continue;
                }
                int i=w.id(j);
                assert(!meter(i));
                if(discrete(i))continue;
                for(int p=0;p<(w.page==1?bellCount:1);p++){
                    w.values()[6]=p;
                    int var=variationFor(w.bell,i);
                    endpoints(i,var<0?ui::rowDial(ui::row(j)):pm::ui::pairedRow(ui::row(j),false));
                    if(var>=0)endpoints(var,pm::ui::pairedRow(ui::row(j),true));
                }
            }
        }
    }
}
