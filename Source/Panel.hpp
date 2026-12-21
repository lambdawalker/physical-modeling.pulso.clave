// SPDX-License-Identifier: MIT
#pragma once
#include "vendor/pulso/common/include/pm/ui/studio.hpp"
#include "EditorLayout.hpp"
#include "Canonical.hpp"
#include "vendor/pulso/common/include/pm/ui/execution_editor.hpp"

struct Workshop {
    pm::ui::StudioPanel studioPanel{parameterCount,ui::stage,false,.55f,1.65f,pm::model::wood,parameterCount+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::extension(maxSlots))};
    bool stripVisible()const{return !picking&&!keyEditor.open();}
    pm::ui::MicStrip micStrip()const{
        int i=part(bell,micId),j=base()+32,k=base()+33;
        return {bell,i,j,k,a[i],a[j],a[k]};
    }

    using Pad=pm::ui::StrikePad;
    using Contact=pm::engines::strike::hand::Location;
    static constexpr int entry=total+2; // After the sequencer's two inline editors.
    Pad pad;
    pm::ui::HandSurface targets[maxSlots];
    struct MapVariation {int x=0,y=0,rotation=0,shape=0;bool edited=false;} mapVariations[maxSlots];
    MapVariation mapVariation(int b)const{
        auto v=mapVariations[b];if(v.edited)return v;
        auto q=book().recipe(maderaexec::Book::legacyProfile(0),b);
        return {int(q[maderaexec::XVar]),int(q[maderaexec::YVar]),int(q[maderaexec::Rotation]),int(q[maderaexec::Shape]),false};
    }
    void editMapVariation(int action,float value,float other){
        auto& v=mapVariations[bell];if(!v.edited)v=mapVariation(bell);v.edited=true;
        if(action==15){v.x=std::clamp(int(std::round(value)),0,100);v.y=std::clamp(int(std::round(other)),0,100);}
        else if(action==16)v.rotation=std::clamp(int(std::round(value)),0,179);
        else if(action==17)v.shape=value!=0;
    }
    maderaexec::Recipe surfaceRecipe()const{
        auto q=book().recipe(maderaexec::Book::legacyProfile(pending.art),pending.part);const auto& v=mapVariations[pending.part];
        q.set(maderaexec::X,pending.aim.point.x);q.set(maderaexec::Y,pending.aim.point.y);
        if(v.edited){q.set(maderaexec::XVar,v.x);q.set(maderaexec::YVar,v.y);q.set(maderaexec::Rotation,v.rotation);q.set(maderaexec::Shape,v.shape);}
        return q;
    }
    bool surfaceMode=true,sendTouch=false;
    pm::engines::strike::hand::Touch pending{};
    void strikePoint(int art){
        auto& target=targets[bell];
        pending={target.aim,bell,art,target.velocity};
        sendTouch=true;
    }
    // Pick against the same projected body in both backends. Caps, bore,
    // stands and microphones occlude the strike surface without playing it.
    bool tap(madera::Pose camera,int x,int y,bool muted){
        scene(camera);
        madera::Mesh mesh;
        mesh.capture=true;mesh.build(camera);
        pm::ui::Hit hit{0,1,0,0};
        const auto& v=mesh.triangles;
        for(std::size_t i=0;i+2<v.size();i+=3)
            pm::ui::hitTriangle(v[i],v[i+1],v[i+2],x-ui::stage.cx(),ui::stage.cy()-y,i,hit);
        pulso::art::blocks::Target t;
        int b=hit.depth<1?mesh.locate(hit.first,hit.u,hit.v,t):-1;
        if(b<0||b>=slots(a))return false;
        bell=b;clampSelection();surfaceMode=true;
        targets[b].set(0,127*t.x);targets[b].set(1,127*t.y);
        bool edge=mesh.articulation(hit.first)%5==2;
        strikePoint(muted?(edge?1:3):(edge?2:0));
        return true;
    }
    void contact(int b,Contact p){
        targets[b].last=p;
        // The host may deliver the position meter after the strike meter.
        auto n=recorded[b];
        if(recording&&n&&n<=take.size())take[n-1].point=p;
        recorded[b]=0;
    }
    bool modeHover=false,rack=true,picking=false,choosingStock=false;
    static constexpr int pickerRows=(bellCount+2)/3, pickerWidth=356, pickerHeight=464/pickerRows;
    madera::Pose group[maxSlots];
    using Time=std::chrono::steady_clock;
    Time::time_point hits[maxSlots]{};
    static constexpr const char* letters="QWERTYUIOPASDFGHJKLZXCVBNM";
    static constexpr const char* strokes[]={"Open center","Damped rim","Open rim","Damped center","Choke"};
    static constexpr const char* instruments[]={"Slot 1","Slot 2","Slot 3","Slot 4","Slot 5","Slot 6","Slot 7","Slot 8","Slot 9","Slot 10","Slot 11","Slot 12","Slot 13"};
    pm::ui::ExecutionEditor<maderaexec::Book,maderaexec::Draft> keyEditor;
    float executionData[maderaexec::size]{};
    maderaexec::Book book()const{return maderaexec::book(a,executionData,slots(a));}
    int pianoOffset=pm::ui::Piano::home(54),grabX=0,grabY=0,grabOffset=0;
    enum PianoDrag {idle,pressed,panning,scrollbar} pianoDrag=idle;
    pm::ui::RackPiano keyboardLayout()const{
        return {54,phraseBase,slots(a),5,pianoOffset,keyHeight,false};
    }
    pm::ui::Slots rackSlots=ui::strip;
    void revealBell(){
        rackSlots.reveal(bell);
        int first=60+5*bell;
        pianoOffset=bell?keyboardLayout().reveal(first,first+4):pm::ui::Piano::home(54);
    }
    int bank()const{return bell/4*4;}
    void clampSelection(){
        bell=std::min(bell,slots(a)-1);
        revealBell();
        if(cell/16<bank()||cell/16>=bank()+4||cell/16>=slots(a))cell=bell*16;
    }
    int letter(unsigned key)const{
        if(key>='a'&&key<='z')key-=32;
        for(int i=0;i<26;i++)if(unsigned(letters[i])==key){
            if(i>=20)return phraseBase+i-20;
            int n=bank()*5+i;return n<slots(a)*5?n:-1;
        }
        return -1;
    }
    int pianoAt(int x,int y)const{return keyboardLayout().actionAt(x,y);}
    Time::time_point played[phraseBase]{};
    int lastKey=-1;
    bool fading=false;
    void announce(int note){
        if(note<0||note>=phraseBase)return;
        played[note]=Time::now();lastKey=note;fading=true;
    }
    float opacity(){
        if(picking){fading=false;return 0;}
        if(lastKey<0)return 0;
        float age=std::chrono::duration<float>(Time::now()-played[lastKey]).count();
        float alpha=std::clamp((.94f-age)/.52f,0.f,1.f);
        fading=alpha>0;
        return alpha*alpha*(3-2*alpha);
    }
    void caption(ui::Painter& g)const{
        g.frame(ui::caption,ui::surface);
        g.text(ui::caption.x+12,ui::caption.y+21,instruments[lastKey/5],ui::teal,ui::mono);
        const char* name=strokes[lastKey%5];
        g.text(ui::caption.x+90,ui::caption.y+21,name,ui::paper,ui::bold);
    }
    pm::ui::SurfacePad surfacePad{{22,644,248,134}};
    pm::ui::SurfacePad::State surfaceState()const{
        auto v=mapVariation(bell);auto q=targets[bell].aim.point;
        return {book().surface(bell,0),0,1,double(q.x),double(q.y),double(v.x),double(v.y),double(v.rotation),bool(v.shape)};
    }
    void surfaceEdit(pm::ui::SurfacePad::Event event,double value,double other){
        using S=pm::ui::SurfacePad;
        switch(event){
        case S::Position:targets[bell].set(0,value);targets[bell].set(1,other);break;
        case S::Variation:editMapVariation(15,value,other);break;
        case S::Rotation:editMapVariation(16,value,0);break;
        case S::Shape:editMapVariation(17,value,0);break;
        case S::Audition:strikePoint(0);break;
        case S::Face:break; // One continuous wood surface.
        }
    }
    bool surfaceDown(int x,int y,bool right,bool shift=false){
        return surfacePad.down(x,y,right,surfaceState(),[&](auto e,double v,double o){surfaceEdit(e,v,o);},shift);
    }
    bool surfaceMove(int x,int y){
        return surfacePad.move(x,y,surfaceState(),[&](auto e,double v,double o){surfaceEdit(e,v,o);});
    }
    bool surfaceScroll(int x,int y,double step){
        return surfacePad.scroll(x,y,step,surfaceState(),[&](auto e,double v,double o){surfaceEdit(e,v,o);});
    }
    void surfaceGesture(ui::Painter& g)const{
        char text[100];auto q=book().recipe(maderaexec::Book::legacyProfile(0),bell);
        std::snprintf(text,sizeof text,"X %.0f / Y %.0f / hold %.0f%%",q[maderaexec::X],q[maderaexec::Y],q[maderaexec::Grip]);
        g.center(pm::ui::dockLabel(1),text,ui::teal);
        g.button(ui::articulationDial.value,"Edit execution");
    }
    pm::ui::PianoLabel pianoLabel(int j)const{
        const auto layout=keyboardLayout();
        auto now=Time::now();
        constexpr const char* codes[]={"C","DR","R","DC","X"};
        int n=layout.action(j);
        if(n<0)return {j,0,nullptr,false,true};
        bool phrase=n>=phraseBase,unused=!phrase&&n>=slots(a)*5;
        bool lit=phrase?int(a[phraseMeter])==n-phraseBase+1:
                        std::chrono::duration<float>(now-played[n]).count()<.19f;
        int index=phrase?20+n-phraseBase:n-bank()*5;
        char key=unused?'+':phrase||(index>=0&&index<20)?letters[index]:0;
        return {noteForAction(a,n),key,phrase||unused?nullptr:codes[n%5],
                phrase,unused,lit,!phrase&&n/5==bell,phrase?-1:n/5};
    }
    void piano(ui::Painter& g)const{
        using namespace ui;
        g.frame(articulation,surface,10);
        if(surfaceMode)surfacePad.paint(g,surfaceState());
        else{g.center(fire,"Audition",paper,bold);surfaceGesture(g);}
        auto layout=keyboardLayout();
        layout.paint(g,[&](int j){return pianoLabel(j);},book(),keyEditor.note,bell,false);
    }
    void strike(int b,unsigned code){
        if(recording&&code){
            take.push_back({std::chrono::duration<double,std::milli>(Time::now()-takeStart).count(),
                            5*b+int((code>>7)&7),int(code&127),targets[b].last});
            recorded[b]=take.size();
        }
        hits[b]=Time::now();announce(5*b+((code>>7)&7));
    }
    bool moving()const{
        if(!rack)return false;
        auto now=Time::now();
        for(auto t:hits)if(std::chrono::duration<float>(now-t).count()<(view==3?2.6f:.85f))return true;
        return false;
    }
    void scene(madera::Pose& camera){
        int selected=keyEditor.open()?keyEditor.selection(book()).part:bell;
        shape(camera,rack?bell:selected);
        camera.count=slots(a);camera.group=rack?group:nullptr;camera.selected=selected;
        if(!rack)return;
        auto now=Time::now();
        for(int b=0;b<slots(a);b++){
            auto& q=group[b];q=camera;q.group=nullptr;
            if(b==bell)continue;
            shape(q,b);
            auto v=a+baseFor(b);
            unsigned code=unsigned(v[5]);int art=(code>>7)&7;
            float t=std::chrono::duration<float>(now-hits[b]).count();
            q.striker=code&&art!=4&&t<(view==3?1.3f:.40f);
            q.hit=q.wavePower=q.vibration=q.flash=0;
            if(code&&t<(view==3?2.6f:.85f)){
                q.contact(code);madera::applyResponse(q,unsigned(v[16]));q.ring(unsigned(v[17]));
                madera::swing(q,t,(code&127)/127.f,art==1||art==3,art==4);
            }
        }
    }
    bool hover(int x,int y){
        bool was=modeHover;modeHover=ui::mode.contains(x,y);return was!=modeHover;
    }
#include "Performance.hpp"
    int bell=0,page=0,slot=1,view=1;
    const char* message="Shared files in ~/.madera";
    float a[parameterCount]{};
    Workshop(){for(int i=0;i<total;i++)a[i]=spec(i).start;studioPanel.options.instrumentOwned=true;}
    int base()const{return baseFor(bell);}
    float* values(){return a+base();}
    int id(int row)const{
        constexpr int map[][7]={{},{23,24,25,26,27,28,29},{18,19,20,2,21,22,30},
            {164,165,166,167,168,169,170},{4,31,32,33,34,35,171},{160,161,162,163,170,36,4},{},
            {208,209,210,211,standId,layoutId,linkId},{212,213,214,221,215,216,tempId},
            {217,32,33,218,219,220,4},{spaceId,roomId,roomDistance,roomWidth,roomPan,34,171},
            {claveId,fillId,styleId,sequenceMode,chainLength,161,162}};
        if(page==2){const int implement[]={base()+18,base()+19,base()+20,base()+2,part(bell,flexId),part(bell,frictionId),-1};return implement[row];}
        if(page==8){const int texture[]={part(bell,frictionId),part(bell,flexId),gestureId(bell,lipRadius),gestureId(bell,portArea),gestureId(bell,cupVolume),part(bell,dentId),part(bell,asymId)};return texture[row];}
        if(page>=14){
            const int extraRows[][7]={
                {base()+8,gestureId(bell,openingMs),gestureId(bell,openingDelay),gestureId(bell,endGrip),
                    gestureId(bell,openingCurve),gestureId(bell,handArea),part(bell,releaseId)},
                {gestureId(bell,edgeDepth),gestureId(bell,lipRadius),gestureId(bell,stickZone),base()+9,
                    gestureId(bell,slideSpeed),gestureId(bell,lipStiffness),gestureId(bell,lipWear)},
                {base()+30,gestureId(bell,portArea),gestureId(bell,cupVolume),part(bell,flexId),
                    part(bell,frictionId),gestureId(bell,pairSensitivity),gestureId(bell,gestureCCs)}
            };
            return extraRows[page-14][row];
        }
        int k=map[page][row];return k<global?base()+k:k>=extension&&k<standId?part(bell,k-extension):k;
    }
    pm::ui::Entry input;
    pm::ui::Turn turn;
    int controller(int i)const{
        if(canonical::retired(i))return -1;
        if(Depths::depth(i))return int(a[Depths::map(i)])-1;
        int cc=-1;
        for(auto m:performanceCCs)if(i==base()+m.field)cc=m.number;
        if(i>=gestureStart&&a[gestureId(bell,gestureCCs)]){
            int k=gestureCCNumber(gestureField(i));
            if(k)cc=k;
        }
        for(int j=mapStart;j<cpuMeter;++j){
            int code=int(a[j]);
            if(!code||canonical::retired(learnTarget(code)))continue;
            if(learnTarget(code)==i)return code%128;
            if(code%128==cc)cc=-1;
        }
        return cc;
    }
    template<class Write>void assign(int i,int cc,Write write){
        Depths::clear(a,cc,write);
        if(Depths::depth(i)){
            for(int j=mapStart;j<cpuMeter;++j)if(a[j]&&int(a[j])%128==cc)write(j,0);
            write(Depths::map(i),cc+1);
        }else pm::ui::assignCC(a,mapStart,cpuMeter,nextMap,i,learnKey(i),cc,learnTarget,write);
        learn=-1;message=cc<0?"Controller reset":"Controller assigned";
    }
    template<class Write>void type(unsigned key,Write write){
        if(keyEditor.type(key,input,book(),write))return;
        input.key(key,[&](int i,float v){
            if(Depths::depth(i)){write(i,clean(i,v));return;}
            if(i>=entry)targets[pad.part].set(i-entry,v);
            else if(i<total)write(i,clean(i,v));
            else write(stepTarget,stepValue(i-total,v));
        },[&](int i,int cc){assign(i,cc,write);});
    }
    int at(int x,int y)const{int id=atRaw(x,y);return canonical::retired(id)?-1:id;}
    int atRaw(int x,int y)const{
        if(picking)return -1;
        if(!compact&&!page&&pm::ui::auditionDial(true).contains(x,y))return Depths::id(Velocity,bell);
        if(surfaceMode&&Pad::frame.contains(x,y)){
            if(pm::ui::dockChoice().contains(x,y))return gestureId(bell);
            if(pm::ui::dockDial(3).contains(x,y))return base()+8;
            if(pm::ui::dockDial(3,true).contains(x,y))return base()+14;
            return -1;
        }
        if(ui::articulationDial.contains(x,y))return gestureId(bell);
        if(!surfaceMode)for(int j=1;j<=3;++j){
            int i=base()+(j==1?3:j==2?9:8);
            if(pm::ui::dockDial(j).contains(x,y))return i;
            if(pm::ui::dockDial(j,true).contains(x,y))return variationFor(bell,i);
        }
        if(compact||choosingStock||page==13||page==6||!ui::side.contains(x,y))return -1;
        if(page==12){
            if(ui::stepDial(ui::velocity).contains(x,y))return total;
            if(ui::stepDial(ui::timing).contains(x,y))return total+1;
            return -1;
        }
        for(int j=0;j<7;++j){
            if(page){
                if(ui::row(j).contains(x,y)){
                    int i=id(j),v=variationFor(bell,i);
                    return v>=0&&pm::ui::pairedRow(ui::row(j),true).contains(x,y)?v:i;
                }
            }else{
                int id=base()+playFields[j],variation=variationFor(bell,id);
                if(variation>=0&&!canonical::retired(variation)&&ui::playDial(j,true).contains(x,y))return variation;
                if(ui::playDial(j).contains(x,y))return id;

            }
        }
        return -1;
    }
    int stepTarget=0,stepField=0;
    int stepValue(int field,float v)const{
        auto h=Stroke::decode(int(a[stepTarget]));
        if(!h.velocity)h.velocity=100;
        if(field)h.ms=int(std::round(std::clamp(v,-40.f,40.f)));
        else h.velocity=int(std::round(std::clamp(v,1.f,127.f)));
        return h.pack();
    }
    int beginTurn(int i,int y){
        if(i>=total&&i<Depths::first){
            stepTarget=grid(cell);stepField=i-total;
            auto h=Stroke::decode(int(a[stepTarget]));
            turn={y,float(stepField?h.ms:h.velocity)};
            return stepTarget;
        }
        turn={y,a[i]};return i;
    }
    float turned(int i,int y)const{
        if(i==stepTarget&&stepTarget)
            return stepValue(stepField,stepField?turn.value(y,-40,40):turn.value(y,1,127));
        auto k=spec(i);
        return clean(i,turn.value(y,k.low,k.high));
    }
    pm::ui::Scale units(int i)const{
        auto k=spec(i);
        if(i==gestureId(bell))return {};
        if(i==base()||i==base()+1){
            auto ratios=profileRatios(bell);
            if(i==base())return {"Hz",1,ratios[0]};
            return {"s",2,ratios[1]};
        }
        if(page==1){
            auto ref=bells[int(a[base()+6])].size;
            switch(fieldOf(i)){
                case 24:return {"mm",2,ref.wall};
                case 27:return {"mm",1,ref.length*.01};
                case 28:return {"mm",1,ref.depth*.01};
                case 29:return {"mm",1,ref.width*.01};
            }
        }
        int digits=k.high<=2||i==part(bell,delayId)||i==gestureId(bell,lipRadius)?2:
                   i==base()+4||i==171||i==base()+38?1:0;
        return {k.unit,digits};
    }
    void shape(madera::Pose& p,int b){
        auto v=a+baseFor(b);auto size=shellSize(v);p.mode=view;p.layout=int(a[layoutId]);p.standType=int(a[standId]);p.exploded=exploded;
        auto e=a+part(b);p.mount=mountFor(int(v[6]),e);p.dent=e[dentId]*.01f;p.asym=e[asymId]*.01f;p.mic=int(e[micId]);
        const auto& model=bells[int(v[6])];
        auto point=[](Contact q){
            return pulso::art::blocks::Target{bool(q.face),q.x/127.f,q.y/127.f};
        };
        p.preview=point(!keyEditor.open()&&surfaceMode&&b==bell?targets[b].aim.point:Contact{});
        float age=std::chrono::duration<float>(Time::now()-hits[b]).count();
        p.impact=point(age<(view==3?2.6f:.85f)?targets[b].last:Contact{});
        p.kind=model.kind;p.aperture=a[gestureId(b,portArea)]*.01f;
        float scale=std::max(94.,size.length/(rack?1.92:2.65));
        p.length=size.length/(2*scale);
        p.width=size.width/(2*scale);
        p.depth=size.depth/(2*scale);
        p.paint=!v[23]&&model.paint?model.paint:materials[materialOf(v)].color;
        p.metal=materialOf(v);p.diameter=v[20]/20;p.stick=int(v[18]);p.thickness=size.wall;
        madera::setAppearance(p);
        auto recipe=book().recipe(0,b);
        if(keyEditor.open()){keyEditor.ensure(book());if(keyEditor.draft.part==b)recipe=keyEditor.draft.recipe;}
        p.position=std::abs(2*recipe[maderaexec::X]/127.-1);p.angle=recipe[maderaexec::Angle]*.017453293;
        p.grip=recipe[maderaexec::Grip]*.01;p.hand=recipe[maderaexec::HandX]*100/127.;
        p.lip=std::clamp(float((v[20]*.5+a[gestureId(b,lipRadius)]-std::min(recipe[maderaexec::X],127-recipe[maderaexec::X])*size.length/127.)/std::max(1.f,v[20]*.5f)),0.f,1.f);
        p.slide=recipe[maderaexec::Speed]/300.;p.bloom=recipe[maderaexec::ReleaseOn];
        p.micDistance=v[32];p.micAngle=v[33];
        studioPanel.placePhysical(p,b,v[33],v[32],p.mic,
            {size.length/20,size.depth/20,size.width/20},10./scale);
        p.heat=unsigned(v[39]);p.wear=v[26];p.scuff=v[22];
        auto ratios=profileRatios(b);
        p.pitchRatio=ratios[0];p.decayRatio=ratios[1];
    }
    std::array<double,2> profileRatios(int b)const{
        auto v=a+baseFor(b);
        int profile=int(v[6]);
        bool fit=v[36]&&a[cal+1];
        int main=cal;
        for(int i=cal+4;i<204;i+=4)if(a[i+1]>a[main+1])main=i;
        double hz=(fit?a[main]:bells[profile].hz)/100.*
            shellPitch(v,0);
        double seconds=materials[materialOf(v)].life/materials[bells[profile].material].life*(fit?a[main+2]:bells[profile].seconds)/(100*(1+v[26]*.012));
        return {hz,seconds};
    }
    static bool storedValueValid(int i,float value){
        if(!std::isfinite(value))return false;
        if(i>=maderaexec::first)return value==maderaexec::clean(i,value);
        if(i>=maderaexec::modelStart){int f=i-maderaexec::modelStart;
            if(f>=pm::model::fields)return value>=0&&value<=(f==pm::model::peakHz?24000:1);
            const auto& k=pm::model::specs[f];bool integer=pm::model::toggle(f)||k.choices||f==pm::model::restSlot||f==pm::model::mode;
            return value>=k.low&&value<=(f==pm::model::restSlot?float(maxSlots):k.high)&&(!integer||value==std::round(value));
        }
        namespace fx=pm::dsp::studio;int f=i-parameterCount;
        if(f<fx::microphone){const auto& k=fx::specs[f];return value>=k.lo&&value<=k.hi&&(f!=fx::bypass||value==std::round(value));}
        f-=fx::microphone;const auto& k=f<fx::globalCount?fx::extra[f]:fx::strip[(f-fx::globalCount)%fx::localCount];
        return value>=k.lo&&value<=k.hi&&(!(k.toggle||k.choices)||value==std::round(value));
    }
    void writeKit(FILE* f)const{
        fprintf(f,"104\n");
        for(int i=0;i<total;i++)fprintf(f,"%.9g\n",meter(i)?0.:a[i]);
        for(int i=Depths::first;i<parameterCount;++i)fprintf(f,"%.9g\n",a[i]);
        for(int i=parameterCount;i<maderaexec::first;i++)fprintf(f,"%.9g\n",i>=studioPanel.options.base?studioPanel.options.v[i-studioPanel.options.base]:studioPanel.read(i));
        for(float v:executionData)fprintf(f,"%.9g\n",v);
    }
    template<class Write>void readKit(FILE* f,bool fit,Write write){
        int start=fit?cal:0;
        float data[maderaexec::end]{};int version=0;
        bool ok=fscanf(f,"%d",&version)==1&&(fit?version==221:version==100||version==101||version==102||version==103||version==104);
        int end=fit?legacyMap:total;
        for(int i=start;ok&&i<end;i++){
            auto k=spec(i);
            ok=fscanf(f,"%f",data+i)==1&&std::isfinite(data[i])&&data[i]>=k.low&&data[i]<=k.high;
        }
        if(version==101||version==102||version==103||version==104)for(int i=Depths::first;ok&&i<(version==101?Depths::end:version==102?Executions::first:parameterCount);++i)
            ok=fscanf(f,"%f",data+i)==1&&std::isfinite(data[i])&&data[i]==clean(i,data[i]);
        if(version==104)for(int i=parameterCount;ok&&i<maderaexec::end;i++)
            ok=fscanf(f,"%f",data+i)==1&&std::isfinite(data[i])&&storedValueValid(i,data[i]);
        if(ok){int tail;do{tail=fgetc(f);}while(tail!=EOF&&std::isspace(static_cast<unsigned char>(tail)));ok=tail==EOF;}
        fclose(f);
        if(!ok){message="Invalid file";return;}
        for(int i=start;i<end;i++)if(!meter(i))write(i,data[i]);
        if(!fit){for(int i=Depths::first;i<parameterCount;++i)write(i,data[i]);
            if(version==104)for(int i=parameterCount;i<maderaexec::first;i++)write(i,data[i]);
            for(int i=maderaexec::first;i<maderaexec::end;i++)write(i,version==104?data[i]:0);
        }
        clampSelection();
        if(fit)write(base()+36,1);
        message=fit?"Measured modes loaded":"Kit loaded";
    }
    template<class Write>void library(int row,Write write){
        if(row==0){slot=slot%8+1;return;}
        if(row==5||row==6){
            for(int i=0;i<total;i++)if(!meter(i))write(i,spec(i).start);
            for(int i=Depths::first;i<parameterCount;++i)write(i,0);
            for(int i=maderaexec::first;i<maderaexec::end;i++)write(i,0);
            if(row==5){
                bell=0;
                write(6,0);write(160,4);write(163,24);write(171,-5);
                for(int i=164;i<=169;i++)write(i,35);
                write(170,7);
                for(int b=0;b<4;b++)write(stride*b+31,float(b*23-34));
            }
            clampSelection();message=row==5?"Salsa kit ready. Start on Groove.":"Defaults restored";return;
        }
        bool fit=row==3;
        if(row==4){write(base()+36,0);message="Factory modes active";return;}
#ifdef _WIN32
        auto home=std::getenv("USERPROFILE");
#else
        auto home=std::getenv("HOME");
#endif
        if(!home){message="Home folder unavailable";return;}
        char dir[2048],path[2100];
        if(snprintf(dir,sizeof dir,"%s/.madera",home)>=int(sizeof dir)){message="Path too long";return;}
#ifdef _WIN32
        _mkdir(dir);
#else
        mkdir(dir,0700);
#endif
        snprintf(path,sizeof path,"%s/%s%d.txt",dir,fit?"fit":"kit",slot);
        bool save=row==1;
        FILE* f=fopen(path,save?"w":"r");
        if(!f){message=save?"Cannot save slot":"File missing or unreadable";return;}
        int start=fit?cal:0;
        if(save){
            writeKit(f);
            message=fclose(f)?"Save failed":"Kit saved";return;
        }
        readKit(f,fit,write);
    }
    static ui::Rect choice(int i){
        return {28+i/pickerRows*pickerWidth,86+i%pickerRows*pickerHeight,pickerWidth-6,pickerHeight-4};
    }
    static int flatPad(int x,int y,bool right){
        if(ui::flatPad(0).contains(x,y))return right?3:0;
        if(ui::flatPad(1).contains(x,y))return right?1:2;
        return -1;
    }
    template<class Write>int pressPiano(int x,int y,Write write){
        if(ui::fire.contains(x,y))return bell*5;
        int note=keyboardLayout().indexAt(x,y);
        int n=pianoAt(x,y);
        if(n>=0)note=noteForAction(a,n);
        auto r=book().route(note);
        if(r.silent())return -1;
        if(r.assigned())return 128+note;
        if(n>=slots(a)*5&&n<phraseBase)write(slotsId,n/5+1);
        return n;
    }
    // Only defer a tap when the keyboard can pan. Dragging over a pattern
    // or an unused key must never trigger a phrase or extend the rack.
    bool beginPianoDrag(int x,int y){
        if(!ui::keyboard.contains(x,y))return false;
        auto layout=keyboardLayout();
        if(!layout.limit)return false;
        grabX=x;grabY=y;grabOffset=layout.offset;
        if(ui::rail.contains(x,y)){
            pianoDrag=scrollbar;
            auto r=layout.thumb();
            if(!r.contains(x,y)){
                grabX=r.cx();
                movePiano(x);
            }
        }else pianoDrag=pressed;
        return true;
    }
    bool movePiano(int x){
        if(pianoDrag==idle)return false;
        int dx=x-grabX;
        if(pianoDrag==pressed&&std::abs(dx)>=5)pianoDrag=panning;
        if(pianoDrag!=pressed)pianoOffset=keyboardLayout().drag(grabOffset,dx,pianoDrag==scrollbar);
        return true;
    }
    template<class Write>int endPianoDrag(int x,int y,Write write){
        movePiano(x);
        bool tap=pianoDrag==pressed&&ui::keys.contains(x,y)&&std::abs(y-grabY)<6;
        pianoDrag=idle;
        return tap?pressPiano(grabX,grabY,write):-1;
    }
    bool scrollPiano(int x,int y,double steps){
        if(!picking&&rackSlots.scroll(x,y,steps))return true;
        if(!ui::keyboard.contains(x,y)||picking)return false;
        auto layout=keyboardLayout();
        if(!layout.limit)return false;
        pianoOffset=layout.wheel(steps);
        return true;
    }
    template<class Write>bool click(int x,int y,bool threeD,Write write,bool reverse=false,bool shift=false){
        if(choosingStock){
            if((page==1||page==2)&&ui::side.contains(x,y)){
                for(int j=0;j<(page==1?bodyCount:strikerCount);++j){
                    if(ui::materialTile(j).contains(x,y))write(id(0),j);
                }
                return true;
            }
            if(ui::sideAction.contains(x,y)){choosingStock=false;return true;}
            if(!ui::keyboard.contains(x,y)&&!ui::stage.contains(x,y))choosingStock=false;
        }
        if(!picking){
            auto piano=keyboardLayout();
            if(int key=piano.configAt(x,y);key>=0){
                auto action=piano.action(key);
                keyEditor.choose(action<0?key:noteForAction(a,action),action>=0&&action<5*slots(a)?action/5:bell);
                surfacePad.settings=false;return true;
            }
            bool viewControl=ui::focus.contains(x,y)||ui::resetView.contains(x,y)||
                ui::mode.contains(x,y)||ui::model.contains(x,y)||ui::vibration.contains(x,y);
            if(keyEditor.down(x,y,reverse,input,book(),write,viewControl))return true;
        }
        if(picking){
            picking=false;
            for(int i=0;i<bellCount;i++)if(choice(i).contains(x,y))write(base()+6,bellOrder[i]);
            return true;
        }
        if(surfaceMode&&surfaceDown(x,y,reverse,shift))return true;
        if(false&&!page&&!compact){
            int id=Depths::id(Velocity,bell);
            auto outer=pm::ui::auditionDial(true);
            if(outer.contains(x,y)){
                if(learn==-2){learn=id;message="Move a MIDI controller";return true;}
                return outer.start(input,id,x,y,{"%"});
            }
            auto dial=pm::ui::auditionDial();
            if(dial.contains(x,y)){
                pad.part=bell;
                if(!dial.start(input,entry+2,x,y)){
                    if(reverse)targets[bell].set(2,pm::ui::HandSurface{}.velocity);
                    else{pad.drag=2;pad.turn={y,float(targets[bell].velocity)};}
                }
                return true;
            }
        }
        if(surfaceMode&&Pad::frame.contains(x,y)){
            int i=at(x,y);
            if(i>=0){
                if(learn==-2){learn=i;message="Move a MIDI controller";return true;}
                if(i==gestureId(bell))return true;
                if(i==base()+8||i==base()+14)return pm::ui::dockDial(3,i==base()+14).start(input,i,x,y,{"%"});
            }
        }
        if(false&&!surfaceMode&&Pad::frame.contains(x,y))for(int j=1;j<=3;++j){
            bool depth=pm::ui::dockDial(j,true).contains(x,y);
            auto dial=pm::ui::dockDial(j,depth);
            if(dial.contains(x,y)){
                int i=at(x,y);
                if(learn==-2){learn=i;message="Move a MIDI controller";return true;}
                return dial.start(input,i,x,y,units(i));
            }
        }
        if(ui::surfaceButton.contains(x,y)){
            input.cancel();surfacePad.settings=false;surfaceMode=!surfaceMode;
            return true;
        }
        if(surfaceMode&&Pad::frame.contains(x,y)){
            input.cancel();
            if(Pad::fire.contains(x,y))strikePoint(reverse?3:0);
            return true;
        }
        if((!page&&ui::Rect{826,482,244,55}.contains(x,y))||ui::articulationDial.contains(x,y)||ui::gestureTab(0).contains(x,y)){
            keyEditor.choose(noteForAction(a,bell*5),bell);keyEditor.ensure(book());return true;
        }
        if(ui::profileName.contains(x,y)){picking=true;return true;}
        if(ui::profile.contains(x,y)){
            int direction=reverse||x<ui::profileName.x?-1:1;
            write(base()+6,stepProfile(int(values()[6]),direction));
            return true;
        }
        if(ui::minusBell.contains(x,y)||ui::plusBell.contains(x,y)){
            int n=std::clamp(slots(a)+(ui::minusBell.contains(x,y)?-1:1),1,int(maxSlots));
            if(n>slots(a))bell=n-1;
            write(slotsId,n);
            if(a[160]!=4&&(int(a[160])>=5?int(a[160])-1:int(a[160]))>=n)write(160,0);
            clampSelection();return true;
        }
        if(int b=rackSlots.hit(x,y);b!=-1){
            if(b<0)return true;
            bell=b;
            if(b>=slots(a))write(slotsId,b+1);
            clampSelection();return true;
        }
        if(threeD&&ui::focus.contains(x,y)){rack=!rack;return true;}
        if(threeD&&ui::mode.contains(x,y)){view=(view+1)%4;return true;}
        if(compact){
            if(ui::tabs.contains(x,y)||ui::restore.contains(x,y)){compact=false;return true;}
            if(ui::transport.contains(x,y)){write(162,a[162]?0:1);return true;}
            return false;
        }
        for(int j=0;j<8;j++)if(ui::tab(j).contains(x,y)){
            surfacePad.settings=false;bool more=page>=7&&page<14;page=j==7?(more?0:7):j+(more?7:0);
            if(page==3){studioPanel.open=studioPanel.expanded=true;studioPanel.sectionIndex=2;page=0;}
            else if(page==10){studioPanel.open=true;studioPanel.expanded=false;studioPanel.page=pm::ui::StudioPanel::space;page=0;}
            return true;
        }
        if(page==12){
            int i=at(x,y);
            if(i>=total&&i<Depths::first){
                stepTarget=grid(cell);
                auto dial=ui::stepDial(i==total?ui::velocity:ui::timing);
                return dial.start(input,i,x,y);
            }
        }
        if(studioClick(x,y,write))return true;
        if(page==5&&ui::sideAction.contains(x,y)){
            write(legacyMap,(int(a[legacyMap])+1)%4);return true;
        }
        if(page==1&&ui::sideAction.contains(x,y)){
            for(int j=23;j<=29;j++)write(base()+j,controls[j].start);
            return true;
        }
        if(page==6){
            for(int j=0;j<7;j++)if(ui::rowButton(j).contains(x,y)){library(j,write);return true;}
        }
        int i=at(x,y);
        if(i<0)return false;
        if(learn==-2&&!meter(i)){learn=i;message="Move a MIDI controller";return true;}
        if(!page){
            for(int j=0;j<7;++j){
                auto dial=ui::playDial(j,i==variationFor(bell,base()+playFields[j]));
                if(dial.contains(x,y))return dial.start(input,i,x,y,units(i));
            }
        }
        for(int j=0;j<7;++j)if(ui::row(j).contains(x,y)){
            auto r=ui::row(j);
            if(!discrete(i)){
                int v=variationFor(bell,id(j));
                auto dial=v>=0?pm::ui::pairedRow(r,i==v):ui::rowDial(r);
                return !dial.contains(x,y)||dial.start(input,i,x,y,units(i));
            }
            if(ui::choiceCC(j).contains(x,y)){
                input.begin(i,pm::ui::Entry::Controller);return true;
            }
        }
        if(materialSteps(i)>1){
            if(reverse)write(i,a[i]>0?a[i]-1:spec(i).high);
            else choosingStock=true;
            return true;
        }
        if(discrete(i)){
#ifdef SDL_MAIN_HANDLED
            if(i==162){write(i,a[i]?0:1);return true;}
#endif
            if(fieldOf(i)==36&&!a[cal+1]){page=6;message="Load a fit file first";return true;}
            float next=a[i]>=spec(i).high?spec(i).low:a[i]+1;
            if(i==160){
                if(next<4&&next>=slots(a))next=4;
                if(next>4&&next>slots(a))next=0;
                if(next!=4){bell=int(next)-(next>4);clampSelection();}
            }
            write(i,next);return true;
        }
        return false;
    }
    // Keep conditional settings editable even when their source is silent.
    const char* context(int i)const{
        auto v=a+base();
        auto ext=a+part(bell);
        int mount=mountFor(int(v[6]),ext);
        if(page==3){
            constexpr const char* hints[]={"Strong / light","Shifts aim","Recalls aim","Fast repeats",
                                           "Dynamics","Long runs","Patterns only"};
            return hints[i-164];
        }
        if(page>=14){
            if(i==gestureId(bell,pairSensitivity))return "Double / Auto";
        }
        if(i==base()+30&&!v[8]&&!v[14])return "Add grip";
        if(i==part(bell,releaseId)&&mount!=1)return "Handheld only";
        if(i==part(bell,tensionId)&&mount!=0)return "Clamped only";
        if(i==part(bell,padId)&&mount!=0&&!(mount==2&&a[linkId]))return "Use clamp";
        if(i==linkId&&!a[linkId])return "No transfer";
        if(i==part(bell,bleedId)||i==163)return "Other slots";
        if(i>=roomId&&i<=roomPan&&!a[spaceId])return "Room off";
        if(i==161&&a[162]==2)return "Host tempo";
        return nullptr;
    }
    void background(ui::Painter& g,int active,bool threeD)const{
        using namespace ui;
        g.fill({0,0,Canvas::width,Canvas::height},backgroundColor);
        g.frame(viewport,well,13);
        if(!threeD)for(int i=0;i<2;i++){
            auto r=ui::flatPad(i);
            bool lit=active==2*i||active==(i?1:3);
            g.frame(r,lit?amber:raised,10,lit?amber:edge);
            g.center({r.x,r.cy()-26,r.w,30},i?"RIM":"CENTER",lit?ink:paper,title);
            g.center({r.x,r.cy()+4,r.w,30},i?"High tap":"Low accent",lit?ink:sand,regular);
        }
    }
    void header(ui::Painter& g)const{
        using namespace ui;
        pm::ui::brand(g,"MADERA",bells[int(a[base()+6])].name);
        g.button(minusBell,"-");g.button(plusBell,"+");
        rackSlots.arrows(g);
        for(int b=rackSlots.first;b<rackSlots.first+rackSlots.visible;++b){
            auto v=a+baseFor(b);
            float energy=(unsigned(v[39])&63)/63.f;
            rackSlots.draw(g,b,bell,slots(a),codes[int(v[6])],energy);
        }
    }
    void toolbar(ui::Painter& g,const madera::Pose& pose,bool threeD)const{
        using namespace ui;
        g.button(gestureTab(0),"Execution",keyEditor.open());
        g.frame({28,86,threeD?121:82,39},surface,7);
        g.fill(model,threeD?teal:raised,4);
        g.fill(vibration,pose.vibrate?teal:raised,4);
        unsigned cube=threeD?ink:teal;
        int x=model.cx(),y=model.cy();
        for(int sign:{-1,1}){
            g.line(x,y-6,x+sign*5,y-3,cube);
            g.line(x,y,x+sign*5,y-3,cube);
            g.line(x+sign*5,y-3,x+sign*5,y+3,cube);
            g.line(x,y+6,x+sign*5,y+3,cube);
        }
        g.line(x,y,x,y+6,cube);
        constexpr int heights[]={2,4,7,4,2};
        for(int i=0;i<5;i++){
            x=vibration.cx()+(i-2)*3;
            g.line(x,y-heights[i],x,y+heights[i],pose.vibrate?ink:teal);
        }
        if(threeD){
            g.fill(mode,raised,4);x=mode.cx();
            if(view==0){
                for(int s:{-1,1})for(int d:{-1,1})g.line(x+d*7,y,x,y+4*s,teal);
            }else if(view==1){
                for(int i=0;i<8;i++){
                    int u=int(std::lround(7*std::cos(i*.785398))),v=int(std::lround(7*std::sin(i*.785398)));
                    g.line(x+u/2,y+v/2,x+u,y+v,teal);
                }
            }else{
                g.fill({x-7,y-7,14,14},teal,7);g.fill({x-5,y-5,10,10},raised,5);
                if(view==3){g.line(x,y,x,y-3,teal);g.line(x,y,x+3,y+2,teal);}
            }
            if(view!=3)g.fill({x-2,y-2,4,4},teal,2);
            constexpr const char* styles[]={"Natural","Impact","Resonance","Slow motion"};
            if(modeHover)g.text(28,561,styles[view],teal,regular);
            g.frame(focus,raised,8);
            g.center({focus.x+14,focus.y,focus.w-14,focus.h},rack?"Focus slot":"Show kit",paper);
            x=focus.x+16;y=focus.cy();
            for(int u:{-5,5})for(int v:{-5,5}){
                g.line(x+u,y+v,x+u/2,y+v,amber);
                g.line(x+u,y+v,x+u,y+v/2,amber);
            }
            g.fill({x-2,y-2,4,4},amber,2);
            g.frame(resetView,surface,8);
            g.center(resetView,"Reset view",sand,regular);
        }
        g.fill({28,523,604,1},edge);
        if(threeD&&keyEditor.open()){
            keyEditor.legend(g,book(),543);
            g.text(32,562,"Click plays draft / Drag edits / MMB orbit / Shift+MMB pan / Wheel zoom",sand);
            return;
        }
        g.text(28,543,threeD?"MMB orbit  /  Shift + MMB pan  /  Ctrl + MMB or wheel zoom":"Click to play  /  Right-click to mute",sand);
        char status[24];
        snprintf(status,sizeof status,"SLOT %d %s",bell+1,a[base()+35]?"MUTED":"ACTIVE");
        g.right(505,562,status,a[base()+35]?amber:teal);
        g.button(surfaceButton,"Surface",surfaceMode);
        if(surfaceMode&&!modeHover)g.text(28,562,rod(bells[int(a[base()+6])].kind)?
            "X along shaft   /   Y around shaft":"X left to right   /   Y near to far",teal);
    }
    inline static constexpr int playFields[]={0,1,2,4,19,20,37};
    void playPanel(ui::Painter& g,const madera::Pose&,bool)const{
        using namespace ui;
        g.frame({660,120,444,452},surface,11);g.text(675,100,"BODY AND IMPLEMENT / Shared by assigned keys",teal,bold);
        for(int j=0;j<7;j++){int i=base()+playFields[j];auto k=spec(i);pm::ui::pairTitle(g,j,k.name);
            playDial(j).paint(g,input,i,a[i],k.low,k.high,units(i),controller(i));
            int var=variationFor(bell,i);if(var>=0&&!canonical::retired(var))playDial(j,true).paint(g,input,var,a[var],0,100,{"%"},controller(var));}
        g.button({826,482,244,55},"Edit key execution");
    }
    void projectExecution(ui::Painter& g,madera::Pose& camera,bool modelView,bool paint=true){
        if(keyEditor.open()&&keyEditor.sceneEdit&&modelView&&!picking){
            auto b=book();keyEditor.ensure(b);keyEditor.guide.begin(ui::stage,keyEditor.draft.part);
            madera::Mesh mesh;mesh.capture=true;mesh.build(camera);
            keyEditor.guide.patches(mesh,b.type(keyEditor.draft.part));
            if(paint)keyEditor.guide.paint(g,keyEditor.point(b));
        }else keyEditor.guide.clear();
    }
    void draw(ui::Painter& g,madera::Pose& camera,bool activeNote,bool modelView){
        projectExecution(g,camera,modelView);
        drawContent(g,camera,activeNote,modelView);
        if(stripVisible())studioPanel.paint(g,micStrip());
    }
    void drawContent(ui::Painter& g,madera::Pose& pose,bool active,bool threeD){
        using namespace ui;
        header(g);
        piano(g);
        constexpr const char* names[]={"Play","Body","Mallet","Player","Mix","Groove","Library","Mount","Texture","Mics","Room","Arrange","Steps","System"};
        int start=page>=7&&page<14?7:0;
        g.frame(tabs,well,8);
        if(compact)g.button(tabs.inset(5),"Restore controls",true);
        else for(int j=0;j<8;j++){
            bool on=page==j+start&&j<7;
            g.fill(tab(j),on?teal:surface,4);
            g.center(tab(j),j==7?(start?"Back":"More"):names[j+start],on?ink:paper);
        }
        if(picking){
            g.frame({16,73,1088,486},well,12);
            for(int i=0;i<bellCount;i++){
                auto r=choice(i);
                int id=bellOrder[i];
                bool on=int(values()[6])==id;
                g.frame(r,on?teal:raised,6,on?teal:edge);
                g.text(r.x+11,r.cy()+5,bells[id].name,on?ink:paper,bold);
                g.right(r.x+r.w-11,r.cy()+5,familyName(bells[id].kind),on?ink:amber);
            }
            return;
        }
        toolbar(g,pose,threeD);
        if(keyEditor.open()){keyEditor.paint(g,input,book());return;}
        if(!page&&!compact){playPanel(g,pose,active);return;}
        g.frame(side,surface,12);
        if(compact){
            g.text(664,89,"PERFORMANCE",sand);
            g.button(restore,"Restore controls");
            for(int i=0;i<4&&bank()+i<slots(a);i++){
                int y=220+68*i;
                g.text(672,y,instruments[bank()+i],paper,bold);
                for(int j=0;j<4;j++){
                    int peak=(unsigned(a[baseFor(bank()+i)+39])>>(6*j))&63;
                    g.fill({772+j*80,y-13,70,14},well,3);
                    g.fill({772+j*80,y-13,peak*70/63,14},teal,3);
                }
            }
            g.button(transport,a[162]?"Stop":"Start",a[162]);return;
        }
        if(choosingStock&&(page==1||page==2)){
            const bool body=page==1;
            const int selected=int(a[id(0)]);
            g.text(664,90,body?"BODY MATERIAL":"STICK MATERIAL",teal,smallBold);
            g.button(sideAction,"Done");
            for(int j=0;j<(body?bodyCount:strikerCount);++j){
                auto r=materialTile(j);
                bool on=j==selected;
                const auto& model=bells[int(values()[6])];
                unsigned color=body?materials[j?j:model.material].color:strikers[j].color;
                if(body&&!j&&model.paint)color=model.paint;
                g.frame(r,on?teal:raised,6,on?teal:edge);
                g.frame({r.x+10,r.cy()-9,18,18},color,9,well);
                g.text(r.x+36,r.cy()+4,body?materials[j].name:strikers[j].name,on?ink:paper,smallBold);
            }
            g.text(674,520,"Play a note to compare. Choose Done to return.",sand);
            return;
        }
        if(page==12||page==13){studioDraw(g);return;}
        if(page>=14){
            keyEditor.choose(noteForAction(a,bell*5),bell);keyEditor.ensure(book());keyEditor.paint(g,input,book());return;
        }
        if(page==5)g.button(sideAction,a[legacyMap]==3?"Patterns 54-59":a[legacyMap]==1?"Legacy MIDI 56":a[legacyMap]==0?"Split MIDI 60":"C4  /  MIDI 60");
        if(page==1)g.button(sideAction,"Reset body");
        if(page<14)g.text(664,90,learn!=-1||page==6?message:page==3?"PLAYER   /   All slots    -    Repeat Q to compare":page==5?"GROOVE   /   Two bars in 4/4":bells[int(values()[6])].tone,teal);
        for(int j=0;j<7;j++){
            int y=row(j).y+19;char s[80];
            if(page==6){
                const char* actions[]={"Slot  %d   >","Save kit%d.txt","Load kit%d.txt","Import fit%d.txt   /   Shared measurement","Use factory modes on this slot","Factory salsa kit","Reset all slots"};
                snprintf(s,sizeof s,actions[j],slot);g.button(rowButton(j),s);continue;
            }
            int i=id(j);if(canonical::retired(i))continue;auto k=spec(i);float v=a[i];
            if(discrete(i)){
                const char* options[]={"Off","On","Off","Off","Off"};
                const char* clocks[]={"Stopped","Internal","Host"};
                const char* choice=i==gestureId(bell,openingCurve)?curveNames[int(v)]:
                    i==gestureId(bell,stickZone)?zoneNames[int(v)]:i==gestureId(bell,gestureCCs)?options[int(v)]:
                    i==part(bell,mountId)&&v==0?(bells[int(values()[6])].handheld?"Handheld (profile)":"Clamped (profile)"):i==160?sectionNames[int(v)+(v>4?3:0)]:i==162?clocks[int(v)]:
                    fieldOf(i)==18?strikers[int(v)].name:fieldOf(i)==23?materials[materialOf(values())].name:
                    slotOf(i)>=0?options[int(v)]:studioOption(partAlias(i),int(v));
                snprintf(s,sizeof s,"%s     /     %s%s    >",k.name,choice,fieldOf(i)==23&&!v?" (profile)":"");
                auto r=rowButton(j);r.w-=76;
                g.button(r,s,i==162&&v);
                input.badge(g,choiceCC(j),i,controller(i));continue;
            }
            int field=fieldOf(i);
            bool estimated=true;
            const char* name=page==1&&field==24?(rod(bells[int(values()[6])].kind)?"Bending thickness":estimated?"Thickness (est.)":"Thickness"):
                page==1&&field==28?(estimated?"Depth (est.)":"Depth"):
                page==1&&field==29&&estimated?"Width (est.)":k.name;
            auto hint=context(i);
            g.text(672,y+(hint?0:10),name,paper,bold);
            if(hint)g.text(672,y+19,hint,sand);
            int var=variationFor(bell,i);
            auto dial=var>=0?pm::ui::pairedRow(row(j),false):rowDial(row(j));
            dial.paint(g,input,i,v,k.low,k.high,units(i),controller(i));
            if(var>=0)pm::ui::pairedRow(row(j),true).paint(g,input,var,a[var],0,100,{"%"},controller(var));
        }
    }
};


