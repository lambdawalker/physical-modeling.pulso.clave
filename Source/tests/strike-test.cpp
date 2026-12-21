#include "voice.inc"
#include <cassert>
#include <memory>
using Audio=std::vector<float>;
static Audio play(int model,int x,int y,int block){
 auto e=std::make_unique<Engine>();e->setParameterValue(6,model);e->setParameterValue(163,0);for(int i:variations)e->setParameterValue(i,0);
 auto q=e->book().recipe(0);q.set(maderaexec::X,x);q.set(maderaexec::Y,y);q.set(maderaexec::XVar,0);q.set(maderaexec::YVar,0);
 for(int f=0;f<maderaexec::Fields;f++)e->setParameterValue(maderaexec::id(0,f),q[f]+1);
 Audio l(4096),r(4096);MidiEvent note{0,3,{144,60,110}};
 for(int t=0;t<4096;t+=block){float* out[]={l.data()+t,r.data()+t};e->run(nullptr,out,std::min(block,4096-t),&note,t?0:1);}
 assert(e->voices[0].contact.x==x&&e->voices[0].contact.y==y);for(float v:l)assert(std::isfinite(v)&&std::abs(v)<=1);return l;
}
int main(){for(int model=0;model<bellCount;model++){
 auto a=play(model,38,70,113);assert(a==play(model,38,70,512));assert(a!=play(model,65,70,512));assert(a!=play(model,38,105,512));
 if(rod(bells[model].kind)){auto seam=play(model,50,0,256),other=play(model,50,127,256);for(size_t i=0;i<seam.size();i++)assert(std::abs(seam[i]-other[i])<1e-5);}
 }
 maderaexec::Recipe p;p.set(maderaexec::X,64);p.set(maderaexec::Y,64);p.set(maderaexec::XVar,15);p.set(maderaexec::YVar,5);p.set(maderaexec::Rotation,35);
 pm::dsp::Performance random;random.seed(72,0);double theta=35*pi/180;
 for(int n=0;n<1000;n++){auto q=p;q.samplePosition(random);double dx=q[maderaexec::X]-64,dy=q[maderaexec::Y]-64,u=dx*std::cos(theta)+dy*std::sin(theta),v=dy*std::cos(theta)-dx*std::sin(theta);assert(u*u/(19.05*19.05)+v*v/(6.35*6.35)<=1.000001);}
}
