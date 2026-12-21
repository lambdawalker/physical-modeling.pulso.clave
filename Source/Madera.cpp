#include <bit>
// SPDX-License-Identifier: MIT
#include "DistrhoPlugin.hpp"
#include "vendor/pulso/common/include/pm/vst3/identity.hpp"
#include "Engine.hpp"
#include "vendor/pulso/common/include/pm/midi/order.hpp"
#include <cstdio>
#include <sstream>
START_NAMESPACE_DISTRHO
class Madera final : public Plugin {
    static constexpr unsigned fxCount=pm::dsp::studio::microphone;
    static constexpr unsigned fxStart=parameterCount;
    static constexpr unsigned modelStart=parameterCount+int(pm::dsp::studio::microphone)+int(pm::dsp::studio::extension(maxSlots));
    Engine engine;
    pm::midi::EventOrder<MidiEvent> midi;
public:
    Madera():Plugin(maderaexec::end,0,1) {
        engine.studio.options.setup(pm::model::wood,modelStart,DISTRHO_PLUGIN_NUM_OUTPUTS>2);
    }
    void initState(uint32_t,State& state) override{
        state.key="pulsoIR";state.label="Room impulse WAV";state.hints=kStateIsFilenamePath;
    }
    void setState(const char* key,const char* value) override{
        if(!std::strcmp(key,"pulsoIR")){engine.studio.measured.load(value,getSampleRate());return;}
        if(!std::strcmp(key,"executionPreview")){
            maderaexec::Audition d;std::istringstream in(value);in>>d.part>>d.velocity;
            if(d.part<0||d.part>=slots(engine.a)||d.velocity<1||d.velocity>127)return;
            for(int f=0;f<maderaexec::Fields;f++){double x;if(!(in>>x)||!std::isfinite(x)||x<maderaexec::specs[f].lo||x>maderaexec::specs[f].hi)return;d.recipe.set(f,x);}
            std::string trailing;if(in>>trailing)return;engine.drafts.push(d);return;
        }
        engine.input.submit(key,value,maxSlots,5);
    }
    const char* getLabel() const override {return "Madera";}
    const char* getMaker() const override {return "Madera";}
    const char* getLicense() const override {return "MIT";}
#ifdef DISTRHO_PLUGIN_TARGET_VST3
    const char* getName() const override {
        static const auto name = pm::vst3::display(DISTRHO_PLUGIN_NAME, getVersion());
        return name.data();
    }
    int64_t getUniqueId() const override {
        return pm::vst3::id(getVersion(), DISTRHO_PLUGIN_NUM_OUTPUTS > 2);
    }
#endif
    uint32_t getVersion() const override {return d_version(1,4,0);}
#ifdef MADERA_MULTI
    void initPortGroup(uint32_t i,PortGroup& g) override{
        const char* names[]={"Slot_1","Slot_2","Slot_3","Slot_4","Room","Slot_5","Slot_6","Slot_7","Slot_8","Slot_9","Slot_10","Slot_11","Slot_12","Slot_13","Mic_B_1","Mic_B_2","Mic_B_3","Mic_B_4","Mic_B_5","Mic_B_6","Mic_B_7","Mic_B_8","Mic_B_9","Mic_B_10","Mic_B_11","Mic_B_12","Mic_B_13"};
        g.name=g.symbol=names[i];
    }
    void initAudioPort(bool,uint32_t i,AudioPort& p) override{
        char name[32];snprintf(name,sizeof name,"Output_%u",i+1);
        p.groupId=i/2;p.name=p.symbol=name;
    }
#endif
    void initParameter(uint32_t i,Parameter& a) override {
        if(i>=maderaexec::first){
            char key[64];std::snprintf(key,sizeof key,"physical_execution_%u",i-maderaexec::first);
            a.name=a.symbol=key;a.hints=kParameterIsAutomatable|kParameterIsHidden;
            a.ranges.min=a.ranges.def=0;a.ranges.max=maderaexec::clean(i,16777215);return;
        }
        if(i>=modelStart){
            auto& control=a;
#include "vendor/pulso/common/include/pm/dsp/model_parameter.inc"
        }
        if(i>=fxStart){
            auto& control=a;
            unsigned field=i-fxStart;
#include "vendor/pulso/common/include/pm/dsp/studio_parameter.inc"
            return;
        }
        // Append output-only meters outside the saved kit and gesture indices.
        auto& executionParam=a;
#include "vendor/pulso/common/include/pm/play/parameter.inc"
        if(i>=Depths::end){
            char label[64],key[40];
            snprintf(label,sizeof label,"Slot %u point shape",i-Depths::end+1);
            snprintf(key,sizeof key,"point_shape_%u",i-Depths::end+1);
            a.name=label;a.symbol=key;
            a.hints=kParameterIsAutomatable|kParameterIsInteger|kParameterIsHidden;
            a.ranges.min=a.ranges.def=0;a.ranges.max=1;
            return;
        }
        if(i>=Depths::first){
            char label[96],key[64];
            bool mapping=Depths::mapping(i);
            int b=Depths::part(i),field=Depths::source(i);
            snprintf(label,sizeof label,"Slot %d %s variation%s",b+1,depthName(field),mapping?" CC":"");
            snprintf(key,sizeof key,"depth_%d_%d%s",b+1,field,mapping?"_cc":"");
            a.name=label;a.symbol=key;a.unit=mapping?"":"%";
            a.hints=kParameterIsAutomatable;
            if(mapping)a.hints|=kParameterIsInteger|kParameterIsHidden;
            if(canonical::retired(i))a.hints|=kParameterIsHidden;
            a.ranges.min=a.ranges.def=0;a.ranges.max=mapping?120:100;
            return;
        }
        if(i>=total){
            char label[40];snprintf(label,sizeof label,"contact_%u",i-total+1);
            a.name=a.symbol=label;
            a.hints=kParameterIsOutput|kParameterIsHidden;
            a.ranges.min=a.ranges.def=0;a.ranges.max=16384;
            return;
        }
        auto k=spec(i);
        char name[80],symbol[80];
        if(i>=gestureStart){
            int b=(i-gestureStart)/gestureFields+1;
            snprintf(name,sizeof name,"Slot %d %s",b,k.name);
            snprintf(symbol,sizeof symbol,"gesture_%d_%s",b,k.symbol);
        }else if(i>=extra&&i<extraGrid){
            snprintf(name,sizeof name,"Slot %d %s",i<extraParts?slotOf(i)+1:5+(int(i)-extraParts)/perBell,k.name);
            snprintf(symbol,sizeof symbol,"rack_%u",i);
        }else if(i>=extension){
            snprintf(name,sizeof name,"%s %u",k.name,i<standId?1+(i-extension)/perBell:i);
            snprintf(symbol,sizeof symbol,"studio_%u",i);
        }else if(i>=cal&&i<legacyMap){
            snprintf(name,sizeof name,"Fit %u %s",(i-cal)/4+1,k.name);
            snprintf(symbol,sizeof symbol,"fit%u_%s",(i-cal)/4+1,k.symbol);
        }else if(i>=stride&&i<global){
            snprintf(name,sizeof name,"Slot %u %s",i/stride+1,k.name);
            snprintf(symbol,sizeof symbol,"slot%u_%s",i/stride+1,k.symbol);
        }else{
            snprintf(name,sizeof name,"%s",k.name);
            snprintf(symbol,sizeof symbol,"%s",k.symbol);
        }
        a.name=name;a.symbol=symbol;a.unit=k.unit;
        a.hints=meter(i)?kParameterIsOutput|kParameterIsHidden:kParameterIsAutomatable;
        if(canonical::retired(i))a.hints|=kParameterIsHidden;
        if(!meter(i)&&(i<gridStart||(i>=slotsId&&i<extraGrid)||i>=gestureStart)&&discrete(i))a.hints|=kParameterIsInteger;
        if((i>=cal&&i<legacyMap)||(i>=chainStart&&i<slotsId)||(i>=extraGrid&&i<gestureStart))a.hints|=kParameterIsHidden;
        a.ranges.min=k.low;a.ranges.max=k.high;a.ranges.def=k.start;
        if(materialSteps(i)>1){
            a.hints&=~kParameterIsInteger;
            const int count=int(k.high)+1;
            a.ranges.max=k.high/materialSteps(i);
            a.enumValues.count=count;a.enumValues.restrictedMode=true;
            auto* items=new ParameterEnumerationValue[count];a.enumValues.values=items;
            for(int j=0;j<count;j++){
                float value=float(j)/materialSteps(i);
                int id=int(fromHost(i,value));
                items[j].value=value;
                items[j].label=fieldOf(i)==23?materials[id].name:strikers[id].name;
            }
        }
        if(i>=gestureStart&&discrete(i)){
            constexpr const char* toggles[]={"Off","On"};
            int field=gestureField(i),count=int(k.high)+1;
            auto labels=field==gestureMode?gestureNames:field==openingCurve?curveNames:field==stickZone?zoneNames:toggles;
            a.enumValues.count=count;a.enumValues.restrictedMode=true;
            auto* items=new ParameterEnumerationValue[count];a.enumValues.values=items;
            for(int j=0;j<count;j++){items[j].value=j;items[j].label=labels[j];}
        }
        if(slotOf(i)>=0&&fieldOf(i)==6){
            a.enumValues.count=bellCount;a.enumValues.restrictedMode=true;
            auto* items=new ParameterEnumerationValue[bellCount];
            a.enumValues.values=items;
            for(int j=0;j<bellCount;j++){items[j].value=bellOrder[j];items[j].label=bells[bellOrder[j]].name;}
        }
    }
    float getParameterValue(uint32_t i) const override{
        if(i>=maderaexec::first)return engine.getParameterValue(i);
        if(i>=modelStart)return engine.studio.options.v[i-modelStart];
        if(i>=fxStart)return engine.studio.get(i-fxStart,fxCount);
        if(i>=Depths::first)return engine.getParameterValue(i);
        if(i>=total)return i<total+maxSlots?engine.voices[i-total].contact.pack():0;
        return toHost(i,engine.getParameterValue(i));
    }
    void setParameterValue(uint32_t i,float v) override{
        if(i>=maderaexec::first){engine.setParameterValue(i,v);return;}
        if(i>=modelStart){if(i<modelStart+pm::model::fields)engine.studio.options.set(i-modelStart,v);return;}
        if(i>=fxStart){engine.studio.set(i-fxStart,v,fxCount);return;}
        if(i<total||i>=Depths::first)engine.setParameterValue(i,fromHost(i,v));}
    void activate() override{engine.activate();}
    void run(const float** in,float** out,uint32_t n,const MidiEvent* events,uint32_t count) override{
        // Preserve the original A/room pair indices. In one-mix mode all
        // additional buses, including the newly appended B pairs, are silent.
        for(unsigned ch=2;ch<DISTRHO_PLUGIN_NUM_OUTPUTS;++ch)std::fill_n(out[ch],n,0.f);
        auto& pos=getTimePosition();auto& b=pos.bbt;
        bool valid=b.valid&&b.ticksPerBeat>0;
        engine.run(in,out,n,midi.prepare(events,count),count,getSampleRate(),valid?b.beatsPerMinute:0,
            valid?(b.bar-1)*b.beatsPerBar+b.beat-1+b.tick/b.ticksPerBeat:0,pos.playing,engine.studio.options.grouped());
        for(int b=0;b<maxSlots;b++)if(engine.migratedSlots&(1u<<b)){requestParameterValueChange(baseFor(b)+4,engine.a[baseFor(b)+4]);requestParameterValueChange(baseFor(b)+2,engine.a[baseFor(b)+2]);for(int f=0;f<maderaexec::migrationWords;f++){int id=maderaexec::migrationId(b,f);requestParameterValueChange(id,engine.getParameterValue(id));}}
        engine.migratedSlots=0;
        for(int b=0;b<maxSlots;b++)if(engine.presetUpdates&(1u<<b))requestParameterValueChange(baseFor(b)+2,engine.a[baseFor(b)+2]);
        engine.presetUpdates=0;
        if(engine.migratedRoom){for(int f:{pm::dsp::studio::space,pm::dsp::studio::impulse,pm::dsp::studio::early})requestParameterValueChange(fxStart+int(pm::dsp::studio::microphone)+f,engine.studio.global[f]);engine.migratedRoom=false;}
        for(int b=0;b<maxSlots;b++)for(unsigned mask=engine.gestureChanges[b];mask;mask&=mask-1){
            int id=gestureId(b,std::countr_zero(mask));
            requestParameterValueChange(id,engine.a[id]);
        }
        for(uint64_t mask=engine.changedCCs;mask;mask&=mask-1){
            int bit=std::countr_zero(mask);
            int id=baseFor(bit/3)+performanceCCs[bit%3].field;
            requestParameterValueChange(id,engine.a[id]);
        }
    }
};
Plugin* createPlugin(){return new Madera;}
END_NAMESPACE_DISTRHO

