// SPDX-License-Identifier: MIT
// Write headless mono comparison strikes as float32 at 48 kHz.
#include "voice.inc"
#include <cstdio>
#include <memory>
int main(){
 for(int id=0;id<bellCount;id++){
    for(int art=0;art<4;art++){
        auto v=std::make_unique<Engine>();
        v->setParameterValue(6,id);
        for(int j:variations)v->setParameterValue(j,0);
        v->activate();
        MidiEvent on{0,3,{144,(unsigned char)(60+art),110}};
        float left[24000],right[24000];
        float* out[]={left,right};
        v->run(nullptr,out,24000,&on,1);
        fwrite(left,sizeof(float),24000,stdout);
    }
 }
}
