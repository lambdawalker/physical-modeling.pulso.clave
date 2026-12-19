#pragma once
#include "vendor/pulso/common/include/pm/dsp/studio.hpp"
#include "vendor/pulso/common/include/pm/dsp/radiation.hpp"
#include <cstdint>
#include <cmath>
#include <chrono>
#include <vector>
#include <algorithm>
constexpr double pi = 3.141592653589793;
#include "Controls.hpp"
#include "vendor/pulso/common/include/pm/engines/strike/aim.hpp"
namespace xy=pm::engines::strike::hand;
#include "Timbre.hpp"
// Spatial order for grip and tangential force along each shell face.
constexpr int modeOrder[]={1,2,2,3,4,3,5,4,6,5,7,6,8,9,10,11};
#include "vendor/pulso/common/include/pm/dsp/resonators.hpp"
using pm::dsp::Resonator;
using pm::dsp::ContactBand;
#include "vendor/pulso/common/include/pm/dsp/rack_gestures.inc"
struct Voice {
    xy::Location contact{}; // Captured once per primary hit including any rebound.
    Opening opening;
    LipContact edge;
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
        bool held=note==57||note==59;
        int mount=mountFor(profile,ext);
        double support=mount==0?1.5+.069*ext[tensionId]+.058*ext[padId]:
            mount==1?2+20*std::exp(-double(age)/(.001*rate*ext[releaseId])):.35;
        double grip=std::clamp(p[8]*.01+gripOffset+hand,0.,1.);
        for(int j=0;j<16;j++){
            double x=.08+.38*p[30]*.01;
            double shape=rod(bells[profile].kind)?beamShape(j/2,x):std::cos(pi*(j%5+1)*x);
            double weight=.55+1.42*shape*shape;
            if(j==6||j==7)weight=1.25-.64*x;
            if(j>=8&&j<=10)weight*=.7;
            double loss=support*(.72+.45*weight)+.09*ext[dentId];
            const double stop=(j==6||j==7?190:145)*(.74+.4*weight);
            if(opening.active){
                double area=gesture[handArea]*.01;
                sensitivity[j]=(32+34*area)*weight;
                muteLoss[j]=stop*(.19+.27*area);
            }else loss+=76*weight*grip*grip+(held?stop:0.);
            damping[j]=note==60?choke:std::exp(-loss/rate);
        }
    }
    void excite(int note,double position,double angle,double velocity,double hardness){
        bool rim=note==57||note==58;
        bool muted=note==57||note==59;
        auto k=bells[profile].kind;
        double x=rim?.04+.16*position:.5-.38*position;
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
                normal=(.55+.52*std::sin(pi*x))*(muted?.28:1.)*(1-.5*p[8]*.01);
            }else if(j>=8&&j<=10){
                normal=(rim?1.22:.91)*(.84+.35*hardness)*std::cos((j-8)*.4+position);
            }else if(rod(k)){
                normal=-1.64*beamShape(order,x);
                if(j%2)normal*=.82+.74*cut;
            }else{
                double tongue=std::sin(pi*x*(1+order));
                double flank=std::cos(pi*x*(1+order));
                normal=j%2?flank+.36*tongue:tongue+.19*flank;
                if(k==Slit&&rim&&j==1)normal*=1.65;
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
            if(muted)coupling[j]*=bright?1.07:.76;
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
        if(prevGrip==p[8]&&previous==profile&&prevHz==p[0]&&prevDecay==p[1]&&prevRate==rate)return;
        previous=profile;prevGrip=p[8];prevHz=p[0];prevDecay=p[1];prevRate=rate;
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
                shape=std::sqrt((p[20]/20.)*(60./p[19]))*stick.speed*(1.-.002*(ext[flexId]-12));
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
    void strike(int note,double velocity,double rate,bool secondary=false,xy::Location point={}) {
        if(!secondary)contact=note==60?xy::Location{}:point;
        awake=int(rate*8);
        double forceGain=1;
        if(!secondary){
            bounce=0;
            if(note!=60){
                // A rest lets the arm recover, but does not switch which
                // stroke comes next. Chokes and mallet bounces don't count.
                if(age>rate*.65)runLength=0;
                ++repeat;
                double speed=std::max(0.,1-age/(rate*.55));
                double fatigue=g[9]*.004*std::min(1.,runLength/31.);
                ++runLength;
                double alternating=g[4]*((repeat&1)?.001:-.0045);
                double momentum=g[7]*.0035*speed*lastVelocity;
                double accent=g[8]*.010*(velocity-.6);
                age=0;
                // Keep the velocity used for contact time and UI in range.
                // Preserve excess impulse even at maximum MIDI velocity.
                double impulse=velocity*(1+alternating)*(1+momentum)*(1+accent)*(1-fatigue);
                velocity=std::clamp(impulse,.001,1.);
                forceGain=impulse/velocity;
                lastVelocity=velocity;
                memory=.8*memory+.2*noise();
                rebound=p[21]*.003;
                if(ext[doubleId]&&noise()+1<ext[doubleId]*.02){
                    rebound=.38+.11*noise();bounce=int(rate*(.043+.012*noise()));
                }else if(p[21]>0)bounce=int(rate*(.018+.00032*p[19]+.00015*p[22]));
            }
        }
        energy=velocity*velocity*p[37]*.01;
        auto vary=[&](int field,int depth,double draw){
            const auto& k=controls[field];
            return pm::dsp::varied(p[field],k.low,k.high,note==60?0.:p[depth],draw);
        };
        // Preserve the correlation between adjacent placements.
        if(note!=60) drift=.68*drift+.32*noise();
        double position=std::clamp(.01*vary(3,7,.62*drift+.38*noise())+player.dy/127.,0.,1.);
        position+=memory*g[5]*.005+((repeat&1)?-1:1)*g[4]*.0012;
        // Blend each alternating stroke toward its preceding placement error.
        double& bias=remembered[repeat&1];
        if(repeat>2)position+=(p[3]*.01+bias-position)*g[6]*.009;
        position=std::clamp(position,0.,1.);
        if(contact.face)position=std::abs(2*contact.x/127.-1);
        else if(!secondary&&note!=60)bias=position-p[3]*.01;

        const double angle=vary(9,13,noise())*pi/180.+player.tilt;
        // Consume independent random draws even when a depth is zero.
        double hardness=std::clamp(.01*vary(2,12,noise())-responseModel.soft,0.,1.);
        hardness=std::min(1.,hardness*strikers[int(p[18])].hardness*(1-.004*p[22]));
        double hitDb=vary(4,15,noise())-p[4];
        if(note!=60){
            double pitch=vary(0,10,noise())/p[0];
            double duration=vary(1,11,noise())/p[1];
            gripOffset=(vary(8,14,noise())-p[8])*.01;
            if(tuneScale!=pitch||timeScale!=duration){
                tuneScale=pitch;timeScale=duration;
                prevRate=0;
                configure(rate);
            }
        }
        if(!secondary){
            opening.active=false;
            edge={};
            if(note!=60){
                if(hasBloom(int(gesture[gestureMode]))){
                    double draw=gesture[openingVar]?noise():0.;
                    opening.start(gesture,std::clamp(.01*p[8]+gripOffset,0.,1.),draw,note==57||note==59);
                }
                edge.prepare(gesture,ext,position,angle,velocity);
            }
        }
        double grip=std::clamp(p[8]*.01+gripOffset+hand,0.,1.);
        response=unsigned(hardness*255+.5)|(unsigned(grip*255+.5)<<8)|
            (unsigned(128+std::lround(hitDb*127/54))<<16);
        ring=unsigned(p[0]*tuneScale+.5)|(unsigned(p[1]*timeScale*10+.5)<<10);
        damp(note,rate);
        // Pack the actual contact position and angle into the hidden UI meter.
        hitCode=((hitCode^1024u)&1024u) | ((note>=56 && note<=60 ? note-56 : 0)<<7)
                | unsigned(velocity*127+.5) | (unsigned(position*127+.5)<<11)
                | (unsigned((angle*180/pi+15)*.5+.5)<<18);
        contactBand.remaining=0;
        if(note==60){
            for(auto& frame:impacts)for(double& f:frame)f=0;
            return;
        }
        excite(note,position,angle,velocity,hardness);
        bool measured=p[36]&&measurement[1]>0;
        for(int j=0;j<16;j++){
            coupling[j]*=1+energy*(j+1)*.086;
            if(measured&&j<8){
                // Normalize the reference open stroke at the default placement.
                double ref=1.;
                coupling[j]=(.95+.22*coupling[j])*(velocity+(1-velocity)*measurement[j*4+3])/std::max(.34,std::abs(ref));
            }
        }
        double onset=.000075;
        const bool body=note==57||note==58;
        if(measured)onset=.001*(measurement[32]*velocity+measurement[33]*(1-velocity));

        rise=riseLength=int(rate*onset);
        const double soft=1.-hardness;
        // Flexible sticks broaden the contact. A sliding tip excites
        // tangential modes, including a small slip on a straight strike.
        double glance=ext[glanceId]*.01,oblique=std::abs(std::sin(angle));
        double shear=ext[frictionId]*.01*(.16+.38*glance+.46*oblique);
        const double contact=(1+.006*ext[flexId]+.4*glance)*(1.+.32*oblique);
        // Shorter contact preserves upper modes in the original shell designs.
        const double tip=materials[materialOf(p)].contact*(bells[profile].kind==Temple?1.65:.86);
        double duration=measured?.00005+.00075*soft*soft:tip*(.000049+.00079*soft*soft)*(1.2-.3*velocity);
        double samples=std::clamp(rate*std::sqrt(p[19]/60.)*std::sqrt(p[20]/20.)*duration*contact,2.,511.);
        const double scale=std::sqrt(p[19]/60.)*forceGain*velocity*std::pow(10.,hitDb/20.);
        const double core=measured?0.:bells[profile].crack*(body?.174:.098);
        if(edge.depth>0){
            // The very short high band is the residual of unresolved lip
            // resonances and a longer friction sound on a sliding contact.
            double friction=ext[frictionId]*.01;
            double level=.14+.20*edge.sharp+.15*edge.wear+edge.slide*(.22+.52*friction);
            contactBand.start(rate,scale*pickup(12)*materials[materialOf(p)].brightness*
                (core+(level-core)*edge.depth),hardness,position);
            contactBand.decay=std::exp(-1/(rate*(.007+.007*edge.depth*edge.slide)));
            double gain=1.-edge.depth*edge.slide*.22;
            edge.add(impacts,cursor,coupling,samples,rate,scale*gain*edge.depth,position,friction);
            if(edge.depth>=1.)return;
        }else if(!measured){
            contactBand.start(rate,scale*core*pickup(12)*materials[materialOf(p)].brightness,hardness,position);
            contactBand.decay=std::exp(-1/(rate*(.00165+.002*glance)));
        }
        for(int j=1;j<16;j++)
            coupling[j]*=1+shear*std::min(1.,j*.25)*(j%2?1:-1);
        // Keep overlapping contact pulses tied to their individual strike locations.
        // Integrate the half-sine across each sample. Fractional pulse
        // lengths keep small flex, hardness and diameter changes audible.
        double start=1.;
        for(int i=0;i<samples;i++){
            double end=i+1>=samples?-1.:std::cos(pi*(i+1)/samples);
            double force=(1-edge.depth)*scale*.5*(start-end);
            auto& frame=impacts[(cursor+i)&511];
            double slide=shear*.5*(start+end);
            start=end;
            for(int j=0;j<16;j++)frame[j]+=force*coupling[j]*(1+slide*(j%2?1:-1));
        }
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

        if(bounce&&!--bounce)strike(lastNote,lastVelocity*rebound,rate,true);
        if(!awake){gain=target;return 0;}
        --awake;
        if(age%128==0&&age<rate*3&&mountFor(profile,ext)==1)damp(lastNote,rate);
        double sum=contactBand.tick();
        radiation={sum,0,0,0};
        double handWeight=0,closedWeight=0;
        if(opening.active){
            opening.advance(1./rate);
            double grip=std::clamp(opening.grip+hand,0.,1.);
            handWeight=grip*std::sqrt(grip)/rate;
            closedWeight=opening.closed*opening.closed/rate;
        }
        energy*=1-90/rate;
        for(int i=0;i<16;i++){
            auto& r=bank[i];
            if(i<3)r.v-=energy*.012*r.s*r.x*r.x*r.x/(1+r.x*r.x);
            double decay=damping[i];
            if(opening.active){
                // exp(-x) to third order for small per-sample losses.
                double x=handWeight*sensitivity[i]+closedWeight*muteLoss[i];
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
        if(cursor==0&&!bounce){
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
    pm::engines::strike::StickInput input;
    pm::play::Controls displacement;
    pm::play::Book book()const{return Executions::book(a,slots(a));}
    float a[parameterCount]{};
    pm::dsp::Performance randomizer[maxSlots];
    Voice voices[maxSlots];
    // Coalesce UI notifications only. Apply every event at its sample offset.
    unsigned gestureChanges[maxSlots]{};
    uint64_t changedCCs=0;
    void performanceCC(int channel,int cc,int value,double rate){
        if(channel>=slots(a))return;
        if(cc>=22&&cc<=26&&a[gestureId(channel,gestureCCs)]){
            int field=gestureCCFields[cc-22],id=gestureId(channel,field);
            for(int i=mapStart;i<cpuMeter;i++)if(learnTarget(int(a[i]))==id)return;
            a[id]=gestureCCValue(field,value);
            gestureChanges[channel]|=1u<<field;
            return;
        }
        for(int j=0;j<3;j++){
            auto mapping=performanceCCs[j];
            if(mapping.number!=cc)continue;
            int id=baseFor(channel)+mapping.field;
            for(int i=mapStart;i<cpuMeter;++i)if(learnTarget(int(a[i]))==id)return;
            auto c=controls[mapping.field];
            float next=c.low+(c.high-c.low)*value/127.f;
            if(mapping.field==8)voices[channel].moveGrip(next);
            if(next==a[id])return;
            a[id]=next;
            changedCCs|=uint64_t(1)<<(3*channel+j);
            // Position and angle are sampled at impact. Grip changes loss
            // immediately without resetting the ringing shell's state.
            auto& v=voices[channel];
            if(mapping.field==8){v.prevGrip=next;v.damp(v.lastNote,rate);}
            return;
        }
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
    Engine(){for(int i=0;i<total;i++)a[i]=spec(i).start;activate();}
    void activate(){
        studio.clear();
        displacement.reset();
        input.reset();
        stopPhrase();phase=0;step=-1;
        meterFrames=0;peakHold=cpuAvg=0;
        std::fill(room.begin(),room.end(),0);pos=0;bridge=0;
        for(auto& d:delays)std::fill_n(d,2048,0);
        tail[0]=tail[1]=0;
        for(int b=0;b<maxSlots;b++){
            auto& v=voices[b];v=Voice{};v.reset(a,b);randomizer[b].seed(0x30c12,b);
            v.profile=int(v.p[6]);v.seed+=b*17239;
            v.gain=v.p[35]?0:std::pow(10.,(v.p[4]+v.p[38])/20.);
        }
    }
    float getParameterValue(int i)const{
        if(slotOf(i)<0||!meter(i))return a[i];
        auto& v=voices[slotOf(i)];
        if(fieldOf(i)==16&&v.opening.active)
            return (v.response&~0xff00u)|(unsigned(255*std::clamp(v.opening.grip+v.hand,0.,1.)+.5)<<8);
        return fieldOf(i)==5?v.hitCode:fieldOf(i)==16?v.response:fieldOf(i)==17?v.ring:v.heat();
    }
    void setParameterValue(int i,float x){
        if(i>=Depths::end&&i<parameterCount){a[i]=std::isfinite(x)?clean(i,x):0;return;}
        if(i>=Depths::first&&i<parameterCount){a[i]=Depths::clean(i,x);return;}
        if(i<0||i>=total||meter(i)||!std::isfinite(x))return;
        if(i==slotsId&&clean(i,x)!=a[i]){
            for(int b=int(clean(i,x));b<slots(a);b++){
                auto& v=voices[b];v.wait=v.after=v.bounce=v.awake=0;v.contactBand.remaining=0;
                v.opening={};v.edge={};
                for(auto& m:v.bank)m.x=m.v=0;
                for(auto& pulse:v.impacts)std::fill_n(pulse,16,0.);
                std::fill_n(delays[b],2048,0.f);studio.reset(b);v.previousSample=0;
            }
        }
        if(slotOf(i)>=0&&fieldOf(i)==8&&a[i]!=clean(i,x))voices[slotOf(i)].moveGrip(clean(i,x));
        a[i]=clean(i,x);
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
        if(studio.physical(i)){
            auto& v=voices[i];auto size=shellSize(v.p);
            double position=((v.hitCode>>11)&127)/127.;
            auto q=v.contact;
            studio.emit(i,pm::acoustic::wood({size.length/20,size.width/20,size.depth/20},
                rod(bells[v.profile].kind),q.face?q.x/127.:.5-.38*position,q.face?q.y/127.:.5));
        }
    }
    void hit(int b,int art,double vel,double rate,xy::Location point={},const pm::play::Profile* profile=nullptr){
        if(b>=slots(a))return;
        if(art!=4&&studio.options.kind!=pm::model::legacy){
            auto& v=voices[b];
            v.player=studio.perform(b);
            v.responseModel=studio.emitters[b].response;
            if(v.responseModel.restart){
                for(auto& m:v.bank)m.x=m.v=0;
                for(auto& pulse:v.impacts)std::fill_n(pulse,16,0.);
                v.bounce=0;
            }
            vel=std::clamp(vel*v.player.power*v.responseModel.drive,.001,1.);
        }
        varyContact(voices[b],a,b,art,point,vel,randomizer[b],[&]{
            auto& hand=voices[b].player;
            if(point.face){point.x=hand.shift(point.x,hand.dx);point.y=hand.shift(point.y,hand.dy);}
            if(point.face)point.face=xy::head; // One continuous chart per body.
            voices[b].strike(56+art,vel,rate,false,point);
        },profile);
        if(art!=4)radiation(b);
        if(art==4||!studio.options.linked()||!a[163])return;
        for(int j=0;j<slots(a);j++)if(j!=b){
            auto& v=voices[j];v.awake=int(rate*6);
            for(int i=0;i<3;i++){
                double delta=(voices[b].bank[0].s-v.bank[i].s)*rate/800;
                v.bank[i].v+=v.bank[i].drive*vel*a[163]*.0008/(1+delta*delta);
            }
        }
    }
    std::vector<float> room=std::vector<float>(262144);
    float delays[maxSlots][2048]{};
    unsigned pos=0;
    double cpuAvg=0,peakHold=0;
    int meterFrames=0;
    double bridge=0,tail[2]{};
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
        changedCCs=0;std::fill_n(gestureChanges,maxSlots,0u);
        auto begin=std::chrono::steady_clock::now();
        double peak=0;
        constexpr double times[]={0,.017,.031,.063,.081},feedback[]={0,.38,.56,.72,.08};
        studio.bpm=bpm>0?bpm:a[161];studio.begin(rate);
        int environment;
        unsigned early,late,wide;
        double roomL,roomR,transfer,master,phraseIncrement,increment;
        double gain[maxSlots],left[maxSlots],right[maxSlots],width[maxSlots];
        bool running;
        // Learned CCs can precede a note in the same block. Refresh the
        // same cached controls as a host write without restarting the clock.
        auto refresh=[&](unsigned frame){
            environment=int(a[spaceId]);
            double distance=a[roomDistance]/343.,spread=a[roomWidth]/34300.;
            early=unsigned(rate*distance);late=unsigned(rate*(distance+times[environment]));wide=unsigned(rate*spread);
            double send=environment?a[roomId]*.017/std::sqrt(a[roomDistance]):0;
            roomL=send*std::sqrt(1-a[roomPan]*.01);roomR=send*std::sqrt(1+a[roomPan]*.01);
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
                gain[i]=v.p[35]?0:std::pow(10.,(v.p[4]+v.p[38])/20.);
                if(!v.awake)v.gain=gain[i];
                left[i]=std::sqrt(1-v.p[31]*.01);right[i]=std::sqrt(1+v.p[31]*.01);
                width[i]=v.p[34]*.01;
            }
            master=.48*std::pow(10.,a[171]/20.);
        };
        if(followHost&&!playing)stopPhrase();
        refresh(0);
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
                    if(int target=Depths::find(a,k);target>=0){
                        setParameterValue(target,(d[2]&127)*100.f/127.f);
                        continue;
                    }
                    bool mapped=false;
                    for(int j=mapStart;j<cpuMeter;j++){
                        int code=int(a[j]),target=learnTarget(code);
                        if(target>=0&&code%128==k){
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
                        auto p=displacement.strike(book(),r,d[0]&15,randomizer[r.part]);
                        xy::Location point{xy::head,(unsigned char)p[pm::play::X],(unsigned char)p[pm::play::Y]};
                        voices[r.part].wait=voices[r.part].after=0;
                        hit(r.part,p[pm::play::Gesture],(d[2]&127)/127.,rate,point,&p);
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
            double l=0,r=0,raw[maxSlots],sum=0,motion=0;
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
                raw[b]=v.tick(rate,gain[b]);sum+=raw[b];
            }
            bridge+=.21*(motion-bridge);if(std::abs(bridge)<1e-20)bridge=0;
            for(int b=0;b<slots(a);b++){
                auto& v=voices[b];auto m=v.ext;
                double x=raw[b]+(v.p[35]?0:(sum-raw[b])*m[bleedId]*.003);
                x=studio.process(b,x,v.radiation);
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
            auto tap=[&](unsigned d){return room[(pos-d)&262143];};
            double reflection=tap(late),other=tap(late+wide*2);
            tail[0]+=.32*(reflection-tail[0]);tail[1]+=.28*(other-tail[1]);
            if(std::abs(tail[0])<1e-20)tail[0]=0;
            if(std::abs(tail[1])<1e-20)tail[1]=0;
            room[pos&262143]=float(environment?.5*sum+feedback[environment]*.5*(tail[0]+tail[1]):0);
            ++pos;
            double wetL=0,wetR=0;
            studio.returns(.5*(l+r),wetL,wetR);
            studio.monitor(.5*master*(l+r+wetL+wetR));
            l=(multi?0:l)+wetL+roomL*(.48*tap(early)+tail[0]);
            r=(multi?0:r)+wetR+roomR*(.48*tap(early+wide)+tail[1]);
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
