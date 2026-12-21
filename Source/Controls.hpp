#pragma once
#include "vendor/pulso/common/include/pm/play/execution.hpp"
#include "vendor/pulso/common/include/pm/dsp/performance.hpp"

#include <array>
#include "Bodies.hpp"
struct Control { const char *name,*symbol,*unit; float low,high,start; };
constexpr Control controls[] = {
    {"Tuning","tuning","%",50,175,100},
    {"Decay","decay","%",20,360,100},
    {"Stick hardness","hardness","%",0,100,72},
    {"Strike position","position","%",0,100,27},
    {"Output","output","dB",-48,6,-6},
    {},{}, // Existing meter and profile IDs
    {"Position variation","variation","%",0,100,35},
    {"Grip","grip","%",0,100,0},
    {"Mallet angle","angle","deg",0,55,0},
    {"Tuning variation","pitch_var","%",0,100,0},
    {"Decay variation","decay_var","%",0,100,0},
    {"Hardness variation","hard_var","%",0,100,35},
    {"Angle variation","angle_var","%",0,100,35},
    {"Grip variation","grip_var","%",0,100,0},
    {"Output variation","output_var","%",0,100,0},{},{},
    {"Stick material preset","stick_material","",0,strikerCount-1,0},
    {"Weight","weight","g",25,120,60},
    {"Diameter","diameter","mm",12,32,20},
    {"Rebound","rebound","%",0,100,0},
    {"Stick wear","stick_wear","%",0,100,0},
    {"Material","body_material","",0,bodyCount-1,0},
    {"Thickness scale","thickness","x",0.6f,2,1},
    {"Stiffness","stiffness","%",55,150,100},
    {"Surface wear","shell_wear","%",0,100,0},
    {"Length","length","%",75,130,100},
    {"Depth","depth","%",70,135,100},
    {"Width","mouth_width","%",70,135,100},
    {"Hand position","hand_position","%",0,100,50},
    {"Pan","pan","%",-100,100,0},
    {"Mic distance","mic_distance","cm",3,150,30},
    {"Mic angle","mic_angle","deg",0,90,0},
    {"Stereo width","stereo_width","%",0,100,0},
    {"Mute","mute","",0,1,0},
    {"Measured modes","measured_modes","",0,1,0},
    {"Nonlinearity","nonlinearity","%",0,100,15},
    {"Trim","trim","dB",-48,6,0},{}
};

constexpr int rows[]={0,1,2,3,9,8,4};
constexpr int variations[]={10,11,12,7,13,14,15};
constexpr bool bellNameLess(const char* a,const char* b){
    auto digit=[](char c){return c>='0'&&c<='9';};
    auto lower=[](char c){return c>='A'&&c<='Z'?c+32:int(c);};
    while(*a&&*b){
        if(digit(*a)&&digit(*b)){
            int x=0,y=0;
            while(digit(*a))x=10*x+(*a++-'0');
            while(digit(*b))y=10*y+(*b++-'0');
            if(x!=y)return x<y;
        }else{
            if(lower(*a)!=lower(*b))return lower(*a)<lower(*b);
            ++a;++b;
        }
    }
    return !*a&&*b;
}
constexpr auto bellOrder=[]{
    std::array<int,bellCount> order{};
    for(int i=0;i<bellCount;i++){
        int j=i;
        while(j&&bellNameLess(bells[i].name,bells[order[j-1]].name)){
            order[j]=order[j-1];
            --j;
        }
        order[j]=i;
    }
    return order;
}();
inline int stepProfile(int profile,int direction){
    for(int i=0;i<bellCount;i++)
        if(bellOrder[i]==profile)return bellOrder[(i+direction+bellCount)%bellCount];
    return bellOrder[0];
}
inline ShellSize shellSize(const float* p){
    auto ref=bells[int(p[6])].size;
    return {ref.length*p[27]/100,ref.width*p[29]/100,ref.depth*p[28]/100,ref.wall*p[24]};
}
inline int materialOf(const float* p){return p[23]?int(p[23]):bells[int(p[6])].material;}
inline double shellPitch(const float* p,unsigned mode){
    const auto& b=bells[int(p[6])];
    double speed=materials[materialOf(p)].tuning/materials[b.material].tuning;
    double l=p[27]*.01,w=p[29]*.01,h=p[28]*.01;
    if(mode==6||mode==7){
        // Bore length, or port area divided by effective cavity volume.
        return b.kind==Bore?1/l:std::sqrt(p[24]/(l*w*h));
    }
    double bending=rod(b.kind)?std::pow(p[24],.35)*std::pow(mode%2?w:h,.65)/(l*l):
        std::pow(p[24],.84)/(std::pow(l,mode%2?.68:1.33)*std::pow(w,mode%2?.94:.44)*std::pow(h,.24));
    return speed*std::sqrt(p[25]*.01)*bending;
}
constexpr int stride=40,global=160,cal=172,legacyMap=206,phraseMeter=207;
#include "Studio.hpp"
constexpr auto executionKind=pm::play::Madera;
// Keep the released storage layout, but export only physically owned pairs.
#define variationFor legacyVariationFor
#include "vendor/pulso/common/include/pm/dsp/rack_variation.inc"
#undef variationFor
constexpr int variationFor(int b,int i){
    for(int f:{0,1,2,4})if(i==baseFor(b)+f)return baseFor(b)+(f==4?15:f+10);
    for(int f:{frictionId,flexId})if(i==part(b,f))return Depths::id(200+f,b);
    return -1;
}
inline int mountFor(int profile,const float* ext){
    const int mode=int(ext[mountId]);
    return mode==0?int(bells[profile].handheld):mode==3?0:mode;
}
constexpr int profiles[]={0,1,2,3,6,5,17,18,12,13,14,15,16};
constexpr Control globals[]={{"Pattern","pattern","",0,13,0},
    {"Tempo","tempo","bpm",45,240,105},
    {"Clock","clock","",0,2,0},
    {"Sympathy","sympathy","%",0,100,16},
    {"Alternation","alternation","%",0,100,0},
    {"Hand drift","hand_drift","%",0,100,0},
    {"Muscle memory","muscle_memory","%",0,100,0},
    {"Momentum","momentum","%",0,100,0},
    {"Accents","accents","%",0,100,0},
    {"Fatigue","fatigue","%",0,100,0},
    {"Microtiming","microtiming","ms",0,25,0},
    {"Master","master","dB",-48,6,0}};
inline int midiBase(const float* parameters){return parameters[legacyMap]==1?56:60;}
// Logical actions 0..19 are single strokes, 20..25 are two-bar phrases.
inline int splitMapAction(int key){
    return key<5?key:key<11?key+15:key-6;
}
inline int splitMapKey(int action){
    return action<5?action:action>=20?action-15:action+6;
}
inline int noteForAction(const float* p,int action){
    if(p[legacyMap]==3)return action>=phraseBase?54+action-phraseBase:60+action;
    int old=action>=phraseBase?20+action-phraseBase:action>=20?action+6:action;
    return midiBase(p)+(p[legacyMap]||old>=26?old:splitMapKey(old));
}
inline int midiAction(const float* p,int note){
    int key=note-midiBase(p);
    if(p[legacyMap]==3)return key>=-6&&key<0?phraseBase+key+6:key>=0&&key<slots(p)*5?key:-1;
    if(key<0||key>=71)return -1;
    int old=p[legacyMap]||key>=26?key:splitMapAction(key);
    int action=old<20?old:old<26?phraseBase+old-20:old-6;
    return action>=phraseBase||action<slots(p)*5?action:-1;
}
inline bool meter(int i){if(i>=total)return i<Depths::first;if((i>=cpuMeter&&i<slotsId)||(i>=extraBands&&i<gestureStart))return true;if(i==phraseMeter)return true;int j=fieldOf(i);return slotOf(i)>=0&&(j==5||j==16||j==17||j==39);}
inline bool discrete(int i){
 if(i>=Depths::first)return i>=Depths::route;
 if(i>=gestureStart){
    int f=gestureField(i);return f==gestureMode||f==openingCurve||f==stickZone||f==gestureCCs;
 }
 if(i==slotsId||i>=extraGrid)return true;
 if(slotOf(i)>=4)i=fieldOf(i);
 if(i>=extension)return studioDiscrete(partAlias(i));
 if(i>=global)return i==160||i==162||i==legacyMap;
 int j=i%stride;return j==6||j==18||j==23||j==35||j==36;
}
inline Control spec(int i){
 if(i>=Executions::first)return {"Execution","execution","",0,float(Executions::high(i)),0};
 if(i>=Depths::end)return {"Point shape","point_shape","",0,1,0};
 if(i>=Depths::first)return {"Variation","depth","%",0,Depths::mapping(i)?120.f:100.f,0};
 if(i>=gestureStart)return gestureControls[gestureField(i)];
 if(i==slotsId)return {"Slot count","count","",1,13,4};
 if(i>=extraBands)return studioSpec(cpuMeter);
 if(i>=extraGrid)return studioSpec(gridStart);
 if(slotOf(i)>=4){if(fieldOf(i)==6)return {"Profile","slot_profile","",0,bellCount-1,float(profiles[slotOf(i)])};i=fieldOf(i);}
 if(i>=extension)return studioSpec(partAlias(i));
 if(i==legacyMap)return {"MIDI layout","legacy_map","",0,3,3};
 if(i==phraseMeter)return {"Phrase playing","phrase_playing","",0,6,0};
 if(i>=cal){
    constexpr Control measured[]={{"Frequency","hz","Hz",40,18000,500},{"Strength","amp","",0,1,0},{"Lifetime","t60","s",.01f,6,1},{"Soft ratio","soft","",0,4,1},{"Attack","attack","ms",.05f,6,.3f},{"Soft attack","soft_attack","ms",.05f,6,.6f}};
    return measured[i<204?(i-cal)%4:i-200];
 }
 if(i>=global)return globals[i-global];
 int j=i%stride;
 if(j==6)return {"Profile","slot_profile","",0,bellCount-1,float(profiles[i/stride])};
 if(meter(i))return {"Feedback",j==5?"strike_feedback":j==16?"contact_feedback":j==17?"ring_feedback":"energy","",0,16777215,0};
 return controls[j];
}
inline float clean(int i,float x){
 if(i>=Executions::first)return Executions::clean(i,x);
 auto k=spec(i);x=std::clamp(x,k.low,k.high);return discrete(i)?float(int(x+.5f)):x;
}

// Kits store sequential integer IDs. VST3 additionally has to preserve both
// the old plain values in state chunks and normalized DAW automation. Insert
// the new choices at exact subdivisions between the original values.
constexpr int materialSteps(int i){
    return fieldOf(i)==23?2:fieldOf(i)==18?4:1;
}
static_assert(bodyCount==8*2+1 && strikerCount==3*4+1);
inline float toHost(int i,float v){
    const int steps=materialSteps(i);
    if(steps==1)return v;
    const int original=int(spec(i).high)/steps+1;
    const int j=int(v)-original;
    return j<0?v:float(j/(steps-1))+(j%(steps-1)+1)/float(steps);
}
inline float fromHost(int i,float v){
    const int steps=materialSteps(i);
    if(steps==1||!std::isfinite(v))return v;
    const int high=int(spec(i).high);
    const int tick=int(std::clamp(v*steps,0.f,float(high))+.5f);
    return tick%steps ? high/steps+tick-tick/steps : tick/steps;
}

// MIDI Learn uses the same order as host automation, including the original
// 1/8 and 1/3 landmarks on controllers already mapped to material selectors.
inline float learnedValue(int i,int value){
    if(i>=gestureStart)return gestureCCValue(gestureField(i),value);
    auto k=spec(i);
    return fromHost(i,k.low+(k.high-k.low)*value/(127.f*materialSteps(i)));
}

// Factory performance CCs. MIDI channel n controls rack position n.
struct PerformanceCC {int number,field;};
constexpr PerformanceCC performanceCCs[]={{20,3},{21,9},{1,8}};

