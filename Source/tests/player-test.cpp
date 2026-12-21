#include "voice.inc"
#include <cassert>
#include <memory>
using Audio=std::vector<float>;
static Audio play(bool fixed,int incoming,int variation=0){
 auto e=std::make_unique<Engine>();e->setParameterValue(163,0);for(int i:variations)e->setParameterValue(i,0);
 for(int f=0;f<maderaexec::Fields;f++)e->setParameterValue(maderaexec::id(0,f),maderaexec::specs[f].initial+1);
 e->setParameterValue(maderaexec::id(0,maderaexec::Fixed),fixed+1);e->setParameterValue(maderaexec::id(0,maderaexec::Velocity),65);
 e->setParameterValue(maderaexec::id(0,maderaexec::VelocityVar),variation+1);e->setParameterValue(maderaexec::id(0,maderaexec::XVar),1);e->setParameterValue(maderaexec::id(0,maderaexec::YVar),1);
 Audio l(16000),r(16000);float* out[]={l.data(),r.data()};MidiEvent notes[]={{0,3,{144,60,uint8_t(incoming)}},{7200,3,{144,60,uint8_t(incoming)}}};e->run(nullptr,out,l.size(),notes,2);return l;
}
int main(){assert(play(true,30)==play(true,127));assert(play(false,30)!=play(false,127));assert(play(true,90,50)!=play(true,90,0));assert(play(true,90,50)==play(true,90,50));}
