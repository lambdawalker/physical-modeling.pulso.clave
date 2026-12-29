#pragma once
#include "vendor/pulso/common/include/pm/dsp/studio.hpp"
#include "vendor/pulso/common/include/pm/dsp/radiation.hpp"
#include "vendor/pulso/common/include/pm/dsp/cross_pickup.hpp"
#include <cstdint>
#include <cmath>
#include <chrono>
#include <vector>
#include <algorithm>
constexpr double pi = 3.141592653589793;
#include "Controls.hpp"
#include "Execution.hpp"
#include "Canonical.hpp"
#include "vendor/pulso/common/include/pm/engines/strike/contact.hpp"
#include "vendor/pulso/common/include/pm/engines/strike/excitation.hpp"
#include "vendor/pulso/common/include/pm/engines/strike/aim.hpp"
namespace xy=pm::engines::strike::hand;
#include "Timbre.hpp"
// Spatial order for grip and tangential force along each shell face.
constexpr int modeOrder[]={1,2,2,3,4,3,5,4,6,5,7,6,8,9,10,11};
#include "vendor/pulso/common/include/pm/dsp/resonators.hpp"
using pm::dsp::Resonator;
using pm::dsp::ContactBand;

struct Voice {
    xy::Location contact{}; // Captured once per primary hit including any rebound.
    maderaexec::Envelope opening;
    maderaexec::Recipe execution;
    pm::engines::strike::ContactSequence contacts;
    unsigned nextContact=0,contactAge=0;
    double contactSpan=2,contactScale=1,contactAngle=0,contactHardness=.72,contactFriction=.12;
    double contactWidth=100,contactLength=100,hitHardness=72,hitGain=1,hitFlex=12,hitFriction=12;
    double handX=64,handY=64,handAreaValue=50;

    float* gesture=nullptr;
    double sensitivity[16]{},muteLoss[16]{};
    void moveGrip(double value){
        opening.takeover(std::clamp(.01*value+gripOffset,0.,1.));
    }
    ContactBand contactBand;
    float *p,*g,*measurement;
    int rise=0,riseLength=0;
    int after=0,afterNote=0;double afterVelocity=0;
    int awake=0,bounce=0,wait=0,pending=0;
    unsigned repeat=0,runLength=0;
    double hand=0,energy=0,previousSample=0,lastVelocity=0,remembered[2]{},memory=0,queuedVelocity=0;
    uint64_t age=0;
    float *ext=nullptr,*all=nullptr;double rebound=0;
    void reset(float* values,int slot){
        gesture=values+gestureId(slot);all=values;ext=values+part(slot);p=values+baseFor(slot);g=values+global;measurement=values+cal;
    }
    double tuneScale=1,timeScale=1,gripOffset=0;
    unsigned response=0,ring=0;
    int profile=0,previous=-1;
    unsigned hitCode=0;
    Resonator bank[16];
    double impacts[512][16]={};
    unsigned cursor=0;
    double coupling[16]={}, damping[16]={};
    double choke=1;
    // Each instance has a reproducible gesture sequence, independent of block size.
    uint32_t seed=0x7a5193du;
    double drift=0;
    int lastNote=56;
    double noise(){
        seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
        return double(seed)/2147483648.-1.;
    }
    void damp(int note,double rate){
        lastNote=note;
        int mount=mountFor(profile,ext);
        double support=mount==0?1.5+.069*ext[tensionId]+.058*ext[padId]:mount==1?2:.35;
        for(int j=0;j<16;j++){
            const double x=.016+.968*handX/127.,across=(handY-64)/63.;
            double shape=rod(bells[profile].kind)?beamShape(j/2,x):std::cos(pi*(j%5+1)*x)*std::cos(pi*.5*(1+j%3)*across);
            double weight=.55+1.42*shape*shape;
            if(rod(bells[profile].kind))weight*=.8+.2*std::cos(2*pi*handY/127.+(j%2?pi/2:0));
            if(j==6||j==7)weight=1.25-.64*x;
            if(j>=8&&j<=10)weight*=.7;
            sensitivity[j]=(32+34*handAreaValue*.01)*weight;
            damping[j]=std::exp(-(support*(.72+.45*weight)+.09*ext[dentId])/rate);
        }
    }
    void excite(int,double position,double angle,double velocity,double hardness){

        auto k=bells[profile].kind;
        double x=.5-.38*position;
        double across=0,theta=0;
        if(contact.face){
            x=contact.x/127.;
            if(rod(k)){
                x=.016+.968*x; // Exclude end caps and bevels.
                theta=xy::tau*(contact.y/127.-.5);
            }else{
                // Project the square onto the rounded or elliptical lid.
                double u=2*x-1, v=1-2*contact.y/127., n=k==Temple?2.:1./.17;
                double scale=std::max(1.,std::pow(std::pow(std::abs(u),n)+std::pow(std::abs(v),n),1/n));
                x=.5+.48*u/scale;
                across=v/scale;
            }
        }
        const double cut=std::sin(angle);
        for(int j=0;j<16;j++){
            int order=j/2;
            double normal;
            if(j==6||j==7){
                // A cupped palm or open slit radiates most with a free strike.
                normal=(.55+.52*std::sin(pi*x));
            }else if(j>=8&&j<=10){
                normal=(.91+.31*std::abs(2*x-1))*(.84+.35*hardness)*std::cos((j-8)*.4+position);
            }else if(rod(k)){
                normal=-1.64*beamShape(order,x);
                if(j%2)normal*=.82+.74*cut;
            }else{
                double tongue=std::sin(pi*x*(1+order));
                double flank=std::cos(pi*x*(1+order));
                normal=j%2?flank+.36*tongue:tongue+.19*flank;
                if(k==Slit&&j==1)normal*=1+.65*std::pow(std::abs(2*x-1),4);
            }
            if(contact.face){
                if(rod(k)){
                    // Resolve radial force onto the two bending planes.
                    // The air and contact bands radiate around the shaft.
                    if(j<6||j>10)normal*=j%2?std::sin(theta):std::cos(theta);
                    else normal*=.85+.15*std::cos((j-5)*theta);
                }else{
                    // Symmetric plate modes peak on the center line. Odd
                    // modes reverse sign on the opposite side of the plate.
                    double phase=pi*.5*(1+j%3)*across;
                    normal*=j%2?.28+.88*std::sin(phase):std::cos(phase);
                }
            }
            bool bright=(j>=2&&j<=5)||j>=9;
            double accent=bright?(.36+.99*velocity*velocity)*(.55+.76*hardness):1.;
            double tangent=std::sin((j+1)*x*pi);
            coupling[j]=accent*(normal*std::cos(angle)+.35*cut*tangent);

        }
    }
    bool spatialMic=false;
    double pickup(int order)const{
        if(spatialMic)return 1;
        return std::sqrt(45/(15+p[32]))/(1+order*(p[33]*.002+(p[32]-30)*.0002));
    }
    double prevGrip=-1;
    double prevHz=0,prevDecay=0,prevRate=0,gain=0;
    void configure(double rate){
        if(previous==profile&&prevHz==p[0]&&prevDecay==p[1]&&prevRate==rate)return;
        previous=profile;prevHz=p[0];prevDecay=p[1];prevRate=rate;
        const auto& b=bells[profile];
        const auto& mat=materials[materialOf(p)];
        const auto& native=materials[b.material];
        const auto& stick=strikers[int(p[18])];
        const bool expanded=materialOf(p)>=CrystalGlass;
        const bool measured=p[36]&&measurement[1]>0;
        const double mass=p[27]*p[29]*p[28]*1e-6*p[24]*mat.density/native.density;
        choke=std::exp(-6.907755/(rate*.014));
        for(int i=0;i<16;++i){
            auto& r=bank[i];
            if(measured&&i>=8){r={};continue;}
            auto m=partial(profile,i);
            bool air=i==6||i==7,beater=i>=8&&i<=10;
            double freq=b.hz*m.ratio;
            double life=b.seconds*m.life*(air?1:mat.life/native.life);
            double amp=b.level*m.amplitude*(i<2||air?1.:mat.brightness);
            // The bored rod radiates strongly through its first flexural
            // overtone. Its short air column leaks faster than the wood rings.
            if(!measured && b.kind==Bore){
                if(i==2 || i==3)amp*=2.7;
                if(air)amp*=.55;
            }
            double shape=shellPitch(p,i);
            if(expanded&&!beater&&!air&&!measured){
                // Progressively stretch or compress flexural overtones. The
                // fundamental and independent air poles keep their tuning.
                double high=std::clamp((m.ratio-1.)*.36,0.,1.);
                shape*=1+mat.dispersion*high;
                life*=1+(mat.trebleLife-1)*high;
            }
            // Helmholtz approximation for cupping or a slot. Bore pitch
            // follows length more strongly than the external palm opening.
            if(air&&!measured){
                double port=gesture[portArea]/50.,volume=gesture[cupVolume]/100.;
                shape*=std::pow(port/volume,b.kind==Bore?.18:.5);
                amp*=std::sqrt(port)*std::pow(volume,.25);
                life*=std::sqrt(volume)/(.74+.26*port);
            }
            if(measured){
                const float* fit=measurement+4*i;
                freq=fit[0];life=fit[2];amp=fit[1];shape=shellPitch(p,0);
            }else if(beater){
                // A metal receiver need not make a wooden striker ring like metal.
                if(expanded||p[18]>=4){
                    life=b.seconds*m.life*stick.life;
                    amp=b.level*m.amplitude*stick.level*native.brightness;
                }
                shape=std::sqrt((p[20]/20.)*(60./p[19]))*stick.speed*(1.-.002*(hitFlex-12));
            }
            double temp=air?.00172:-.00021;
            shape*=1+temp*(all[tempId]-20)+.00032*(ext[asymId]-5)*(i%2?1:-1)
                -.00015*ext[dentId]*(1+i%4)-.00012*p[26]*(i%3)
                +(mountFor(profile,ext)==0?.00012*(ext[tensionId]-45):0.);
            double f=freq*shape*tuneScale*p[0]*.01/rate;
            if(f>=.48){r={};continue;}
            life=std::clamp(life*timeScale*p[1]*.01/(1+p[26]*.012),.003,6.);
            double loss=std::exp(-6.907755/(rate*life));
            r.c=loss*std::cos(2*pi*f);r.s=loss*std::sin(2*pi*f);
            r.drive=amp*pickup(i)*std::min(1.,(.48-f)/.08)/std::sqrt(mass);
        }
        damp(lastNote,rate);
    }
    // Resolve each impact at its own location; geometry changes modal coupling
    // continuously, and a physical separation/return creates any further contact.
    void deposit(const pm::engines::strike::ContactEvent& event,double rate){
        const auto anchor=contact;
        double x=anchor.x+127000*event.x/contactLength;
        double y=anchor.y+127000*event.y/contactWidth;
        if(rod(bells[profile].kind))y=std::fmod(y+127*100,127.);
        if(x<0||x>127||y<0||y>127){nextContact=contacts.count;return;}
        contact.x=uint8_t(std::lround(x));contact.y=uint8_t(std::lround(y));
        const double position=std::abs(2*contact.x/127.-1);
        excite(56,position,contactAngle,lastVelocity,contactHardness);
        double margin=std::min(x,127-x)*contactLength/127.;
        if(!rod(bells[profile].kind))margin=std::min(margin,std::min(y,127-y)*contactWidth/127.);
        const double footprint=.5*p[20]*(1+.35*execution[maderaexec::ContactPoint]);
        const double overlap=std::clamp((footprint+gesture[lipRadius]-margin)/std::max(.1,footprint),0.,1.);
        const double slide=std::tanh(event.tangentSpeed/(event.normalSpeed+.05));
        const double strength=contactScale*event.normalSpeed*.5;
        for(int j=0;j<16;j++){
            coupling[j]*=(1+energy*(j+1)*.086)*(1+overlap*.62*j/15.);
            if(p[36]&&measurement[1]>0&&j<8)coupling[j]=(.95+.22*coupling[j])*(lastVelocity+(1-lastVelocity)*measurement[j*4+3]);
        }
        if(!(p[36]&&measurement[1]>0)){
            const double core=bells[profile].crack*(.098+.11*overlap);
            contactBand.start(rate,strength*pickup(12)*materials[materialOf(p)].brightness*
                (core+.12*slide*contactFriction),contactHardness,position);
            contactBand.decay=std::exp(-1/(rate*(.00165+.002*slide*contactFriction)));
        }
        pm::engines::strike::addPulse(impacts,cursor,coupling,contactSpan,strength,
            contactFriction*slide,[](unsigned j){return j%2?1:-1;});
        contact=anchor;
    }
    void strike(int,double velocity,double rate,bool=false,xy::Location point={}) {
        using namespace maderaexec;
        contacts={};nextContact=contactAge=0;bounce=0;
        const double previous=opening.active?std::clamp(opening.grip+hand,0.,1.):0;
        handX=execution[HandX];handY=execution[HandY];handAreaValue=execution[HandArea];hand=gripOffset=0;
        opening.start(execution,previous);
        if(execution[Action]){
            hitCode=((hitCode^1024u)&1024u)|(4u<<7);contactBand.remaining=0;
            for(auto& frame:impacts)std::fill_n(frame,16,0.);
            damp(60,rate);return;
        }
        contact=point.face?point:xy::Location{xy::head,uint8_t(execution[X]),uint8_t(execution[Y])};
        awake=int(rate*8);age=0;lastVelocity=velocity;++repeat;
        contactAngle=execution[Angle]*pi/180.;
        contactHardness=std::clamp(.01*hitHardness-responseModel.soft,0.,1.);
        energy=velocity*velocity*p[37]*.01;
        response=unsigned(contactHardness*255+.5)|(unsigned(execution[Grip]*2.55+.5)<<8)|(128u<<16);
        ring=unsigned(p[0]+.5)|(unsigned(p[1]*10+.5)<<10);damp(56,rate);
        hitCode=((hitCode^1024u)&1024u)|unsigned(velocity*127+.5)|(unsigned(contact.x)<<11)|
            (unsigned((execution[Angle]+15)*.5+.5)<<18);
        const double soft=1-contactHardness,oblique=std::abs(std::sin(contactAngle));
        const bool measured=p[36]&&measurement[1]>0;
        const double tip=materials[materialOf(p)].contact*(bells[profile].kind==Temple?1.65:.86);
        const double compression=(measured?.00005+.00075*soft*soft:tip*(.000049+.00079*soft*soft)*(1.2-.3*velocity))*
            std::sqrt(p[19]/60.)*std::sqrt(p[20]/20.)*(1+.006*hitFlex)*(1+.32*oblique)*(1+.2*execution[ContactPoint]);
        contactSpan=std::clamp(rate*compression,2.,511.);contactScale=std::sqrt(p[19]/60.)*hitGain;
        contactFriction=hitFriction*.01;
        auto geometry=shellSize(p);contactLength=geometry.length;
        contactWidth=rod(bells[profile].kind)?pi*geometry.width:geometry.width;
        pm::engines::strike::ContactMotion motion;
        motion.normalSpeed=2*velocity;motion.tangentialSpeed=execution[Speed]*.01;
        motion.direction=execution[Direction]*pi/180.;motion.followThrough=execution[Follow];
        motion.withdrawAfter=execution[WithdrawAfter]*.001;motion.withdrawal=execution[Withdraw];
        motion.restitution=.15+.55*contactHardness;motion.friction=contactFriction;motion.contactTime=compression;
        contacts=pm::engines::strike::resolveContacts(motion);
        rise=riseLength=int(rate*(measured?.001*(measurement[32]*velocity+measurement[33]*(1-velocity)):.000075));
        if(contacts.count){deposit(contacts.contacts[0],rate);nextContact=1;}
    }

    unsigned heat() const {
        unsigned code=0;
        for(int j=0;j<4;j++){
            double e=0;
            for(int i=j;i<16;i+=4)e+=bank[i].x*bank[i].x+bank[i].v*bank[i].v;
            code|=unsigned(std::min(63.,63*std::sqrt(std::sqrt(e))))<<(6*j);
        }
        return code;
    }
    pm::model::Emission radiation;
    pm::model::Response responseModel;
    pm::model::Gesture player;
    double tick(double rate,double target){
        radiation={};
        ++age;

        ++contactAge;
        while(nextContact<contacts.count&&contactAge>=contacts.contacts[nextContact].time*rate){
            const auto event=contacts.contacts[nextContact++];deposit(event,rate);
        }
        if(!awake){if(opening.active)opening.advance(1./rate);gain=target;return 0;}
        --awake;
        if(age%128==0&&age<rate*3&&mountFor(profile,ext)==1)damp(lastNote,rate);
        double sum=contactBand.tick();
        radiation={sum,0,0,0};
        double handWeight=0;
        if(opening.active){
            opening.advance(1./rate);
            double grip=std::clamp(opening.grip+hand,0.,1.);
            handWeight=grip*std::sqrt(grip)/rate;

        }
        energy*=1-90/rate;
        for(int i=0;i<16;i++){
            auto& r=bank[i];
            if(i<3)r.v-=energy*.012*r.s*r.x*r.x*r.x/(1+r.x*r.x);
            double decay=damping[i];
            if(opening.active){
                // exp(-x) to third order for small per-sample losses.
                double x=handWeight*sensitivity[i];
                decay*=x<.02?1-x*(1-x*(.5-x/6)):std::exp(-x);
            }
            responseModel.rotate(r.x,r.v,i,r.s);
            double part=r.step(impacts[cursor][i],decay);
            sum+=part;
            if(i<2)radiation.port+=part;
            else if(i<8)radiation.body+=part;
            else radiation.shell+=part;
            impacts[cursor][i]=0;
        }
        cursor=(cursor+1)&511;
        gain+=(target-gain)*200/rate;
        if(cursor==0&&nextContact>=contacts.count){
            double remaining=0;
            for(auto& r:bank)remaining+=std::abs(r.x)+std::abs(r.v);
            if(remaining<1e-8&&age>512)awake=0;
        }
        if(!awake)for(auto& r:bank)r.x=r.v=0;
        double level=gain;
        if(rise>0){level*=1.-double(rise)/riseLength;sum*=1.-double(rise)/riseLength;--rise;}
        radiation=radiation.scaled(level);
        return sum*gain;
    }
};
struct Engine {
    pm::dsp::studio::Rack<maxSlots> studio{.68,.64,1.36};
    pm::acoustic::CrossPickup<maxSlots> crossPickup;
    bool crossDirty=true,migratedRoom=false;
    unsigned presetChanges=0,hardnessWrites=0,presetUpdates=0;
    pm::engines::strike::StickInput input;
    pm::audio::EventQueue<maderaexec::Audition,16> drafts;
    pm::play::Controls displacement;
    float executionData[maderaexec::size]{};
    maderaexec::Book book()const{return maderaexec::book(a,executionData,slots(a));}
    float a[parameterCount]{};
    pm::dsp::Performance randomizer[maxSlots];
    Voice voices[maxSlots];
    // Coalesce UI notifications only. Apply every event at its sample offset.
    unsigned gestureChanges[maxSlots]{};
    uint64_t changedCCs=0;
    void performanceCC(int channel,int cc,int value,double rate){
        // Mod wheel is a live support-hand override; stored recipes stay unchanged.
        if(channel>=slots(a)||cc!=1)return;
        auto& v=voices[channel];v.opening.takeover(value/127.);v.damp(v.lastNote,rate);
    }
    double phrasePhase=0,phraseVelocity=1;
    int phraseStep=-1;
    bool followHost=false;
    void stopPhrase(){
        a[phraseMeter]=0;phrasePhase=0;phraseStep=-1;followHost=false;
        for(auto& v:voices)v.wait=v.after=0;
    }
    // Eight subdivisions per bar. First half is the three side.
    void phraseStroke(int stepIndex,double rate){
        int id=int(a[phraseMeter])-1;
        int n=(stepIndex+((id&1)?0:8))%16;
        for(int b=0;b<(id>=4&&slots(a)>1?2:1);b++){
            if(!b&&!claveBeat(n,id==2||id==3))continue;
            if(b&&n!=2&&n!=5&&n!=9&&n!=14)continue;
            int art=b?(n==2||n==9?2:1):0;
            double vel=phraseVelocity*(b?.66:n==0?1.:n==3?.82:.9);
            auto& v=voices[b];
            int delay=int(rate*.0005*a[170]*(1+v.noise()));
            if(delay){v.wait=delay;v.pending=56+art;v.queuedVelocity=vel;}
            else hit(b,art,vel,rate);
        }
    }
    double phase=0;
    int64_t step=-1;
    Engine(){for(int i=0;i<total;i++)a[i]=spec(i).start;studio.options.instrumentOwned=true;activate();}
    unsigned migratedSlots=0;
    void prepareCross(double rate){
        crossPickup.begin(rate,slots(a),331.3+.606*a[tempId]);
        for(int b=0;b<slots(a);b++){
            const double offset=(b-(slots(a)-1)*.5)*2.2;
            const double span=std::max(1.,slots(a)*1.1-.22);
            const double y=.17+(a[layoutId]==1?(b%2?.2:-.2):a[layoutId]==2?.28*std::abs(offset)/span:0);
            // Art's nominal rack coordinate is 94 mm; placement is in cm.
            pm::acoustic::Vec center{offset*9.4,y*9.4,0};
            auto& one=studio.field.input[b];auto& two=studio.other.input[b];
            crossPickup.place(b,center,one.scene,one.placement,one.cm,one.angle,false,studio.physical(b));
            crossPickup.place(b,center,one.scene,two.placement,two.cm,two.angle,true,studio.slot[b][pm::dsp::studio::polarB]!=0);
        }
        crossPickup.trace();crossDirty=false;
    }
    void freezeLegacy(){
        // A material selection supplies an editable effective-hardness preset.
        // An explicit hardness write in the same block (state recall) wins.
        for(int b=0;b<maxSlots;b++)if((presetChanges&(1u<<b))&&!(hardnessWrites&(1u<<b))&&executionData[maderaexec::migrationId(b)-maderaexec::first]){
            a[baseFor(b)+2]=std::clamp(float(72*strikers[int(a[baseFor(b)+18])].hardness),0.f,100.f);presetUpdates|=1u<<b;
        }
        presetChanges=hardnessWrites=0;
        if(!executionData[maderaexec::migrationId(0)-maderaexec::first]&&a[spaceId]){
            constexpr int types[]={0,1,2,3,0};
            studio.global[pm::dsp::studio::space]=types[int(a[spaceId])];
            studio.global[pm::dsp::studio::impulse]=a[roomId];
            studio.global[pm::dsp::studio::early]=a[roomId]*.5f;migratedRoom=true;
        }
        for(int b=0;b<maxSlots;b++)if(!executionData[maderaexec::migrationId(b)-maderaexec::first]){
            for(int f=0;f<maderaexec::migrationFields;f++){int source=maderaexec::migrationSources[f];
                executionData[maderaexec::migrationId(b,f+1)-maderaexec::first]=a[source>=100?gestureId(b,source-100):baseFor(b)+source];}
            auto* p=a+baseFor(b);p[2]=std::clamp(float(p[2]*strikers[int(p[18])].hardness*(1-.004*p[22])),0.f,100.f);
            a[baseFor(b)+4]=std::clamp(a[baseFor(b)+4]+a[baseFor(b)+38],controls[4].low,controls[4].high);
            executionData[maderaexec::migrationId(b)-maderaexec::first]=1;migratedSlots|=1u<<b;
        }
    }
    void activate(){
        studio.clear();crossPickup.clear();crossDirty=true;
        displacement.reset();
        input.reset();
        stopPhrase();phase=0;step=-1;
        meterFrames=0;peakHold=cpuAvg=0;
        pos=0;bridge=0;
        for(auto& d:delays)std::fill_n(d,2048,0);
        for(int b=0;b<maxSlots;b++){
            auto& v=voices[b];v=Voice{};v.reset(a,b);randomizer[b].seed(0x30c12,b);
            v.profile=int(v.p[6]);v.seed+=b*17239;
            v.gain=v.p[35]?0:std::pow(10.,v.p[4]/20.);
        }
    }
    float getParameterValue(int i)const{
        if(i>=maderaexec::first&&i<maderaexec::end)return executionData[i-maderaexec::first];
        if(i<0||i>=parameterCount)return 0;
        if(slotOf(i)<0||!meter(i))return a[i];
        auto& v=voices[slotOf(i)];
        if(fieldOf(i)==16&&v.opening.active)
            return (v.response&~0xff00u)|(unsigned(255*std::clamp(v.opening.grip+v.hand,0.,1.)+.5)<<8);
        return fieldOf(i)==5?v.hitCode:fieldOf(i)==16?v.response:fieldOf(i)==17?v.ring:v.heat();
    }
    void setParameterValue(int i,float x){
        if(i>=maderaexec::first&&i<maderaexec::end){executionData[i-maderaexec::first]=maderaexec::clean(i,x);return;}
        if(i>=Depths::end&&i<parameterCount){a[i]=std::isfinite(x)?clean(i,x):0;return;}
        if(i>=Depths::first&&i<parameterCount){a[i]=Depths::clean(i,x);return;}
        if(i<0||i>=total||meter(i)||!std::isfinite(x))return;
        if(i==slotsId&&clean(i,x)!=a[i]){
            for(int b=int(clean(i,x));b<slots(a);b++){
                auto& v=voices[b];v.wait=v.after=v.bounce=v.awake=0;v.contactBand.remaining=0;
                v.opening={};v.contacts={};v.nextContact=0;
                for(auto& m:v.bank)m.x=m.v=0;
                for(auto& pulse:v.impacts)std::fill_n(pulse,16,0.);
                std::fill_n(delays[b],2048,0.f);studio.reset(b);v.previousSample=0;
            }
        }
        a[i]=clean(i,x);if(canonical::retired(i))return;crossDirty=true;
        if(slotOf(i)>=0){if(fieldOf(i)==18)presetChanges|=1u<<slotOf(i);if(fieldOf(i)==2)hardnessWrites|=1u<<slotOf(i);}
        if(i>=gestureStart){
            if(gestureField(i)==handArea||gestureField(i)==portArea||gestureField(i)==cupVolume)voices[(i-gestureStart)/gestureFields].prevRate=0;
            return;
        }
        if(slotOf(i)>=0){
            auto& v=voices[slotOf(i)];
            v.profile=int(v.p[6]);v.prevRate=0;
        }else if(i>=cal)for(auto& v:voices)v.prevRate=0;
    }
    void radiation(int i){
        crossDirty=true;
        if(studio.physical(i)){
            auto& v=voices[i];auto size=shellSize(v.p);
            double position=((v.hitCode>>11)&127)/127.;
            auto q=v.contact;
            studio.emit(i,pm::acoustic::wood({size.length/20,size.depth/20,size.width/20},
                rod(bells[v.profile].kind),q.face?q.x/127.:.5-.38*position,q.face?q.y/127.:.5));
        }
    }
    void hit(int b,int art,double vel,double rate,xy::Location point={},const maderaexec::Recipe* authored=nullptr){
        if(b<0||b>=slots(a))return;
        using namespace maderaexec;
        auto recipe=authored?*authored:book().recipe(Book::legacyProfile(art),b);
        if(point.face){recipe.set(X,point.x);recipe.set(Y,point.y);}
        recipe.samplePosition(randomizer[b]);
        recipe.set(Grip,randomizer[b].apply(recipe[Grip],0,100,recipe[GripVar]));
        recipe.set(Angle,randomizer[b].apply(recipe[Angle],0,75,recipe[AngleVar]));
        vel=recipe[Fixed]?recipe[maderaexec::Velocity]/127.:vel;
        vel=randomizer[b].apply(vel,1./127.,1.,recipe[VelocityVar]);
        auto& v=voices[b];
        // Shared body/implement variation has one owner and is sampled once.
        auto vary=[&](int field,int depth){auto c=controls[field];return randomizer[b].apply(v.p[field],c.low,c.high,v.p[depth]);};
        v.tuneScale=vary(0,10)/v.p[0];v.timeScale=vary(1,11)/v.p[1];
        v.hitFlex=randomizer[b].apply(v.ext[flexId],parts[flexId].low,parts[flexId].high,a[Depths::id(200+flexId,b)]);
        v.hitFriction=randomizer[b].apply(v.ext[frictionId],parts[frictionId].low,parts[frictionId].high,a[Depths::id(200+frictionId,b)]);
        v.hitHardness=vary(2,12);v.hitGain=std::pow(10.,(vary(4,15)-v.p[4])/20.);
        v.prevRate=0;v.configure(rate);
        if(!recipe[Action]&&studio.options.kind!=pm::model::legacy){
            v.player=studio.perform(b);v.responseModel=studio.emitters[b].response;
            if(v.responseModel.restart){for(auto& m:v.bank)m.x=m.v=0;for(auto& pulse:v.impacts)std::fill_n(pulse,16,0.);}
            vel=std::clamp(vel*v.player.power*v.responseModel.drive,.001,1.);
            recipe.set(X,v.player.shift(int(recipe[X]),v.player.dx));recipe.set(Y,v.player.shift(int(recipe[Y]),v.player.dy));
        }
        v.execution=recipe;point={xy::head,uint8_t(recipe[X]),uint8_t(recipe[Y])};
        v.strike(recipe[Action]?60:56,vel,rate,false,point);
        if(!recipe[Action])radiation(b);
        if(recipe[Action]||!studio.options.linked()||!a[163])return;
        for(int j=0;j<slots(a);j++)if(j!=b){auto& target=voices[j];target.awake=int(rate*6);
            for(int i=0;i<3;i++){double delta=(v.bank[0].s-target.bank[i].s)*rate/800;
                target.bank[i].v+=target.bank[i].drive*vel*a[163]*.0008/(1+delta*delta);}}
    }
    float delays[maxSlots][2048]{};
    unsigned pos=0;
    double cpuAvg=0,peakHold=0;
    int meterFrames=0;
    double bridge=0;
    void groove(int n,double rate,double lead){
        for(int b=0;b<slots(a);b++){
            auto stroke=score(a,n,b,sectionFor(a,n));
            if(!stroke.velocity)continue;
            auto& v=voices[b];
            double jitter=a[styleId]==1?0:a[170]*.5*(1+v.noise());
            int delay=int(lead+rate*.001*(stroke.ms+jitter));
            if(v.wait&&delay>=v.wait){
                v.after=delay+1-v.wait;v.afterNote=56+stroke.art;v.afterVelocity=stroke.velocity/127.;
            }else if(delay>0){v.wait=delay+1;v.pending=56+stroke.art;v.queuedVelocity=stroke.velocity/127.;}
            else hit(b,stroke.art,stroke.velocity/127.,rate);
        }
    }
    template<class Event>
    void run(const float**,float** out,unsigned frames,const Event* events,unsigned count,
             double rate=48000,double bpm=0,double beat=0,bool playing=true,bool multi=false){
        freezeLegacy();
        changedCCs=0;std::fill_n(gestureChanges,maxSlots,0u);
        auto begin=std::chrono::steady_clock::now();
        double peak=0;
        studio.bpm=bpm>0?bpm:a[161];studio.begin(rate);
        double transfer,master,phraseIncrement,increment;
        double gain[maxSlots],left[maxSlots],right[maxSlots],width[maxSlots];
        bool running;
        // Learned CCs can precede a note in the same block. Refresh the
        // same cached controls as a host write without restarting the clock.
        auto refresh=[&](unsigned frame){
            transfer=double(studio.options.linked())*a[linkId]*.000006*(1-.32*a[standId])*(1-.12*a[layoutId]);
            bool sync=a[162]==2&&bpm>0;
            running=a[162]&&(a[162]!=2||playing);
            phraseIncrement=(bpm>0&&a[162]!=1?bpm:a[161])/(30*rate);
            increment=(sync?bpm:a[161])/(30*rate);
            if(sync){
                double hostPhase=beat*2+frame*increment;
                if(std::abs(phase-hostPhase)>.01&&!a[phraseMeter]){
                    step=-1;for(auto& v:voices)v.wait=v.after=0;
                }
                phase=hostPhase;
            }
            if(!running){phase=0;step=-1;if(!a[phraseMeter])for(auto& v:voices)v.wait=v.after=0;}
            for(int i=0;i<slots(a);i++){
                auto& v=voices[i];
                if(v.spatialMic!=studio.physical(i)){
                    v.spatialMic=studio.physical(i);v.prevRate=0;
                }
                v.configure(rate);
                v.responseModel.update(studio.options,i,rate);
                studio.prepare(i,int(v.ext[micId]),v.p[32],v.p[33],1,i,331.3+.606*a[tempId]);
                radiation(i);
                gain[i]=v.p[35]?0:std::pow(10.,v.p[4]/20.);
                if(!v.awake)v.gain=gain[i];
                left[i]=std::sqrt(1-v.p[31]*.01);right[i]=std::sqrt(1+v.p[31]*.01);
                width[i]=v.p[34]*.01;
            }
            master=.48*std::pow(10.,a[171]/20.);
        };
        if(followHost&&!playing)stopPhrase();
        refresh(0);
        if(frames)drafts.drain([&](const maderaexec::Audition& d){hit(d.part,0,d.velocity/127.,rate,{},&d.recipe);});
        if(frames)input.auditions.drain([&](const xy::Touch& tap){
            if(!tap.velocity||tap.part>=slots(a))return;
            auto& voice=voices[tap.part];
            voice.wait=voice.after=0;
            hit(tap.part,tap.art,tap.velocity/127.,rate,tap.aim.point);
        });
        if(multi)for(int b=slots(a);b<maxSlots;b++){
            int channel=2*(b+(b>=4));
            std::fill_n(out[channel],frames,0.f);std::fill_n(out[channel+1],frames,0.f);
        }
        unsigned e=0;
        for(unsigned t=0;t<frames;t++){
            while(e<count&&events[e].frame<=t){
                auto& ev=events[e++];auto d=ev.data;
                if(ev.size<2)continue;
                int s=d[0]&240,k=d[1],offset=midiAction(a,k);
                if(s==176&&ev.size>=3&&k==121)displacement.receive(book().mode(),d[0]&15,k,0);
                if(s==176&&ev.size>=3&&k==121)input.control(d[0]&15,k,0);
                if(s==176&&ev.size>=3&&k<120){
                    a[ccMeter]=float(((int(a[ccMeter])/16384+1)%1024)*16384+k*128+d[2]);
                    if(int target=Depths::find(a,k);target>=0&&!canonical::retired(target)){
                        setParameterValue(target,(d[2]&127)*100.f/127.f);
                        continue;
                    }
                    bool mapped=false;
                    for(int j=mapStart;j<cpuMeter;j++){
                        int code=int(a[j]),target=learnTarget(code);
                        if(target>=0&&!canonical::retired(target)&&code%128==k){
                            setParameterValue(target,learnedValue(target,d[2]&127));
                            if(target>=gestureStart)
                                gestureChanges[(target-gestureStart)/gestureFields]|=1u<<gestureField(target);
                            mapped=true;
                        }
                    }
                    if(mapped){refresh(t);continue;}
                    displacement.receive(book().mode(),d[0]&15,k,d[2]&127);
                    if(k!=104&&input.control(d[0]&15,k,d[2]&127))continue;
                    performanceCC(d[0]&15,k,d[2]&127,rate);
                }
                if(s==144&&ev.size>=3&&d[2]){
                    auto r=book().route(k);
                    if(r.silent())continue;
                    if(r.assigned()){
                        auto p=book().recipe(r.index,r.part);
                        displacement.select(book().mode());
                        p.set(maderaexec::X,p[maderaexec::X]+displacement.delta(d[0]&15,0));
                        p.set(maderaexec::Y,p[maderaexec::Y]+displacement.delta(d[0]&15,1));
                        voices[r.part].wait=voices[r.part].after=0;
                        hit(r.part,0,(d[2]&127)/127.,rate,{},&p);
                        continue;
                    }
                    if(offset>=phraseBase){
                        stopPhrase();a[phraseMeter]=offset-phraseBase+1;
                        phraseVelocity=d[2]/127.;followHost=playing&&bpm>0&&a[162]!=1;
                        continue;
                    }
                    if(offset<0){if(a[legacyMap]!=1)continue;offset=0;}
                    int b=offset/5;voices[b].wait=voices[b].after=0;
                    hit(b,offset%5,d[2]/127.,rate,input.channels[d[0]&15].point);
                }else if(s==208||(ev.size>=3&&((s==176&&k==64)||s==160))){
                    for(int b=0;b<slots(a);b++)if(s!=160||(offset>=0&&offset<phraseBase&&offset/5==b)){
                        auto& v=voices[b];v.hand=(s==208?k:d[2])/127.;v.damp(v.lastNote,rate);
                    }
                }else if(s==176&&(k==123||k==120)){
                    if(k==120){studio.clear();studio.begin(rate);refresh(t);}
                    stopPhrase();for(int b=0;b<slots(a);b++)hit(b,4,0,rate);
                }
            }
            if(a[phraseMeter]){
                int index=int(phrasePhase+1e-8);
                if(index>=16)stopPhrase();
                else{
                    if(index!=phraseStep){phraseStep=index;phraseStroke(index,rate);}
                    phrasePhase+=phraseIncrement;
                    if(running){step=int64_t(std::floor(phase+1e-8));phase+=increment;}
                }
            }
            if(running&&!a[phraseMeter]){
                int64_t index=int64_t(std::floor(phase+.5));
                if(index!=step){
                    step=index;
                    if(index>=phase-increment*1.01)
                        groove(int((index%26880+26880)%26880),rate,std::max(0.,(index-phase)/increment));
                }
                phase+=increment;
            }
            double l=0,r=0,raw[maxSlots],sum=0,motion=0;pm::model::Emission emissions[maxSlots];
            for(int b=0;b<slots(a);b++){
                auto& v=voices[b];
                if(v.wait&&!--v.wait){
                    hit(b,v.pending-56,v.queuedVelocity,rate);
                    v.wait=v.after;v.after=0;v.pending=v.afterNote;v.queuedVelocity=v.afterVelocity;
                }
                if(transfer&&mountFor(v.profile,v.ext)!=1){
                    double f=transfer*(1-v.ext[padId]*.01);
                    if(std::abs(bridge*f)>1e-8)v.awake=std::max(v.awake,512);
                    v.bank[0].v+=f*(bridge-v.bank[0].v);
                    motion+=v.bank[0].v/std::max(4,slots(a));
                }
                raw[b]=v.tick(rate,gain[b]);
                emissions[b]=studio.source(b,raw[b],v.radiation);raw[b]=emissions[b].sum();sum+=raw[b];
            }
            bridge+=.21*(motion-bridge);if(std::abs(bridge)<1e-20)bridge=0;
            if(crossDirty)prepareCross(rate);crossPickup.push(raw);
            for(int b=0;b<slots(a);b++){
                auto& v=voices[b];auto m=v.ext;
                double x=studio.process(b,raw[b],emissions[b],crossPickup.receive(b,false),crossPickup.receive(b,true),true);
                delays[b][pos&2047]=float(x);
                x=delays[b][(pos-unsigned(rate*m[delayId]*.001))&2047]*(m[invertId]?-1:1);
                double side=(x-v.previousSample)*width[b];v.previousSample=x;
                double dl=(x+side)*left[b],dr=(x-side)*right[b];l+=dl;r+=dr;
                if(multi&&studio.options.split()){
                    const int ch=2*(b+(b>=4)),other=2*(maxSlots+1+b);
                    const double gain=master*(m[invertId]?-1.:1.);
                    auto send=[&](int first,double sample,unsigned lane){
                        double u=sample*gain*left[b],w=sample*gain*right[b];
                        studio.limit(u,w,lane);out[first][t]=float(std::tanh(u));out[first+1][t]=float(std::tanh(w));
                    };
                    send(ch,studio.capsuleA[b],b);send(other,studio.capsuleB[b],maxSlots+1+b);
                }else if(multi){int ch=2*(b+(b>=4));dl*=master;dr*=master;studio.limit(dl,dr,b);out[ch][t]=std::tanh(dl);out[ch+1][t]=std::tanh(dr);}
            }
            ++pos;
            double wetL=0,wetR=0;
            studio.returns(.5*(l+r),wetL,wetR);
            studio.monitor(.5*master*(l+r+wetL+wetR));
            l=(multi?0:l)+wetL;
            r=(multi?0:r)+wetR;
            peak=std::max(peak,master*std::max({std::abs(sum),std::abs(l),std::abs(r)}));
            l*=master;r*=master;studio.limit(l,r);
            out[multi?8:0][t]=float(std::tanh(l));out[multi?9:1][t]=float(std::tanh(r));
        }
        a[stepMeter]=running?1+int(std::fmod(std::max(0.,phase),26880)):0;
        if(frames){
            double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
            cpuAvg+=.05*(100*elapsed*rate/frames-cpuAvg);
            peakHold=std::max(peak,peakHold*std::exp(-2.0*frames/rate));
            meterFrames-=int(frames);
            if(meterFrames<=0){
                meterFrames=int(rate/15);
                a[cpuMeter]=float(std::round(cpuAvg*10)*.1);a[peakMeter]=float(peakHold);
                a[modeMeter]=0;
                for(int b=0;b<slots(a);b++)for(int group=0;group<4;group++){
                    int code=0;
                    for(int j=0;j<4;j++){
                        auto& m=voices[b].bank[4*group+j];
                        double energy=m.v*m.v+m.x*m.x;
                        if(energy>1e-10)a[modeMeter]++;
                        code|=int(std::min(63.,63*std::sqrt(std::sqrt(energy))))<<(j*6);
                    }
                    a[band(b)+group]=float(code);
                }
            }
        }
    }
};


