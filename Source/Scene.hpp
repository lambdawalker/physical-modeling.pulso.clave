// SPDX-License-Identifier: MIT
#pragma once
#include <bgfx/bgfx.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <mutex>
#include "Shaders.h"
#include "Bodies.hpp"

namespace madera {
constexpr int W=604,H=376;
struct Vertex {float x,y,z; uint32_t color;};
struct Pose {
    int layout=0,standType=0,mount=0,mic=0;
    bool exploded=false;
    float dent=0,asym=0;
    const Pose* group=nullptr;
    int selected=0,count=4;
    bool striker=true;
    float micDistance=30,micAngle=0;
    int mode=1,metal=0,stick=0,kind=0;
    unsigned paint=0xa96644;
    unsigned heat=0;
    float hand=50,length=1,width=1,depth=1,diameter=1,thickness=1,wear=0,scuff=0;
    static constexpr float initialYaw=-.28f,initialPitch=.41f;
    float yaw=initialYaw, pitch=initialPitch, zoom=1.f, hit=0, position=.27f, angle=0;
    void resetView(){yaw=initialYaw;pitch=initialPitch;zoom=1.f;}
    bool vibrate=true;
    float waveAge=0,wavePower=0,ringEnergy=0;
    float pitchRatio=1,decayRatio=1;
    float hardness=.72f,grip=0,level=0,hz=540,decay=.65f,vibration=0,flash=0;
    void response(unsigned code){
        hardness=(code&255)/255.f;grip=((code>>8)&255)/255.f;level=(code>>16)*.05f-6;
    }
    void ring(unsigned code){hz=code&1023;decay=(code>>10)*.1f;}
    void contact(unsigned code){
        position=float((code>>11)&127)/127;
        angle=(float(code>>18)*2-15)*.017453293f;
    }
    float lip=0,slide=0,aperture=.5f;
    bool body=false,bloom=false;
};
// A fast approach, a brief contact frame and a damped return.
// Evaluate from elapsed time so the trajectory is independent of frame rate.
inline void swing(Pose& p,float t,float velocity,bool muted,bool choke){
    p.hit=p.flash=p.vibration=p.wavePower=p.waveAge=p.ringEnergy=0;
    if(choke)return;
    if(p.mode==3)t*=.32f;
    float energy=std::clamp(velocity*powf(10,p.level/20.f),0.f,1.25f);
    float attack=.052f-.022f*std::min(1.f,energy);
    float release=attack+.023f+.022f*(1-p.hardness);
    if(t<attack){
        float u=t/attack;
        p.hit=u*u*(2-u);
    }else{
        float age=t-attack;
        float loss=6.91f/std::max(.04f,p.decay*p.decayRatio)+46*p.grip*p.grip+(muted&&!p.bloom?60:0);
        float envelope=energy*expf(-age*loss);
        // Time-stretch the visible wave so its individual crests remain legible.
        p.waveAge=age;
        p.wavePower=std::min(1.f,energy*1.24f)*expf(-age*(2.f+.20f*loss))
                    *std::clamp((.46f-age)*10,0.f,1.f);
        p.flash=std::min(1.f,energy*1.5f)*std::clamp(1.f-age/(muted?.145f:.23f),0.f,1.f);
        // Slow visual proxy for the much faster shell vibration.
        if(p.vibrate){
            p.ringEnergy=envelope;
            float phase=age*std::clamp(22.f+.032f*p.hz*p.pitchRatio,25.f,62.f);
            float wave=.78f*sinf(phase)+.22f*sinf(phase*1.49f);
            p.vibration=(p.mode==3?.145f:.064f)*envelope*wave*(p.body?.68f:1.f)*cosf(p.angle);
        }
        float u=std::clamp((t-release)/(.18f+.12f*energy),0.f,1.f);
        float rebound=(muted?1.6f:2.6f)+1.8f*p.hardness*energy;
        p.hit=(1-u)*(1-u)*(1-rebound*u);
    }
}
struct Mesh {
    std::vector<Vertex> triangles;
    Pose pose;
    bool rack=false;
    float offsetX=0,offsetY=0;
    struct Range{size_t start,lip,end,marker,stop,mic,finish;bool body;} ranges[13];
    size_t micBegin=0,lipBegin=0,lipEnd=0,markerBegin=0,markerEnd=0;
    int articulation(size_t i)const{
        if(rack){
            for(int b=0;b<pose.count;b++){
                const auto& r=ranges[b];
                if(i>=r.mic&&i<r.finish)return 100+b;
                if(i>=r.start&&i<r.mic)
                    return b*5+((i>=r.lip&&i<r.end)||(i>=r.marker&&i<r.stop&&!r.body)?0:2);
            }
            return -1;
        }
        if(i>=micBegin)return 100+pose.selected;
        return (i>=lipBegin&&i<lipEnd)||(i>=markerBegin&&i<markerEnd&&!pose.body)?0:2;
    }
    static unsigned byte(float x){return unsigned(std::clamp(x,0.f,255.f));}
    Vertex point(float x,float y,float z,float,float,float,int){
        x+=offsetX;y+=offsetY;
        float c=cosf(pose.yaw),s=sinf(pose.yaw);
        float u=x*c+z*s,v=z*c-x*s;
        float a=cosf(pose.pitch),b=sinf(pose.pitch);
        float h=y*a-v*b,d=y*b+v*a;
        float fit=rack?std::min(1.22f,4.1f/pose.count):1.f;
        float scale=pose.zoom*(rack?61.f*fit:84.f)/(1-.035f*d*fit);
        return {u*scale,(h+(rack?.26f:-.03f))*scale,.5f-d*.066f*fit,0xff000000};
    }
    void quad(Vertex a,Vertex b,Vertex c,Vertex d){
        triangles.insert(triangles.end(),{a,b,c,a,c,d});
    }
    struct Vec {
        float x,y,z;
        Vec operator+(Vec b)const{return {x+b.x,y+b.y,z+b.z};}
        Vec operator-(Vec b)const{return {x-b.x,y-b.y,z-b.z};}
        Vec operator*(float k)const{return {x*k,y*k,z*k};}
        Vec cross(Vec b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
        Vec unit()const{return *this*(1/sqrtf(x*x+y*y+z*z+1e-12f));}
    };
    void tube(Vec from,Vec to,float radius,int finish=0){
        Vec axis=(to-from).unit();
        Vec u=axis.cross(fabsf(axis.x)<.85f?Vec{1,0,0}:Vec{0,1,0}).unit(),v=axis.cross(u);
        auto side=[&](Vec center,int j){
            float a=j*.62831853f;
            Vec n=u*cosf(a)+v*sinf(a),q=center+n*radius;
            auto vert=point(q.x,q.y,q.z,0,0,0,3);
            float light=std::clamp(.46f-.36f*n.x+.43f*n.y+.45f*n.z,0.f,1.f);
            float specular=powf(std::max(0.f,1-std::abs(light-.86f)*4),3);
            float k=finish==1?16+32*light+68*specular:finish==2?174+81*light:
                    12+46*light+190*specular+158*powf(light,28);
            vert.color=0xff000000|byte(k)|(byte(k*(finish==2?.65f:1.04f))<<8)|(byte(k*(finish==2?.35f:1.09f))<<16);
            return vert;
        };
        for(int j=0;j<10;j++)quad(side(from,j),side(to,j),side(to,j+1),side(from,j+1));
    }
    static constexpr float micRail=-1.67f;
    void build(Pose p){
        triangles.clear();rack=p.group!=nullptr;offsetX=offsetY=0;
        if(!rack){single(p);return;}
        pose=p;
        const float length=std::max(1.f,p.count*1.1f-.22f);
        for(float y:{-.61f,micRail})
            tube({-length,y,-.48f},{length,y,-.48f},y==micRail?.042f:.066f);
        for(float side:{-1.f,1.f}){
            float x=side*length*.77f;
            tube({x,-.53f,-.48f},{x,-2.1f,-.48f},.052f);
            tube({x,-1.24f,-.48f},{x,-2.12f,-.48f},.075f,1);
            for(float y:{-.61f,-1.24f,micRail}){
                tube({x,y-.065f,-.48f},{x,y+.065f,-.48f},.115f,1);
                tube({x,y,-.48f},{x+.16f,y,-.48f},.032f);
            }
            for(float z:{-.97f,.97f}){
                Vec a{x,-1.79f,-.48f},b{x+side*.34f,-2.36f,z-.48f};
                tube(a,b,.064f);tube(b,b+(a-b)*.17f,.085f,1);
            }
        }
        for(int b=0;b<p.count;b++){
            Pose q=p.group[b];q.yaw=p.yaw;q.pitch=p.pitch;q.zoom=p.zoom;q.count=p.count;
            pose=q;offsetX=(b-(p.count-1)*.5f)*2.2f;
            offsetY=.17f+(q.layout==1?(b%2?.2f:-.2f):q.layout==2?.28f*fabsf(offsetX)/length:0);
            float y=-.61f-offsetY;
            tube({0,y,-.48f},{0,y,0},.055f);
            tube({0,y,-.48f},{0,y,-.26f},.107f,b==p.selected?2:1);
            tube({0,y,0},{0,-q.depth-.08f,0},q.mount==2?.018f:.045f);
            float span=q.length*(q.kind<=1?.55f:.45f);
            float top=-q.depth-.1f;
            tube({-span,top,0},{span,top,0},.038f,1);
            for(float x:{-span,span})tube({x,top-.03f,0},{x,top+.106f,0},.066f,1);
            size_t begin=triangles.size();
            single(q);
            ranges[b]={begin,lipBegin,lipEnd,markerBegin,markerEnd,micBegin,triangles.size(),q.body};
        }
    }
    void microphone(){
        micBegin=triangles.size();
        // Offset the capsule toward the player, below the opening and
        // outside the striking path. Compress long distances for display.
        Vec target{-.14f,-.12f,pose.width*.74f};
        Vec radial=Vec{-.41f,-.67f,.63f}.unit();
        Vec tangent=radial.cross({0,0,1}).unit();
        float angle=pose.micAngle*.017453293f;
        Vec axis=radial*cosf(angle)+tangent*sinf(angle);
        Vec across=tangent*cosf(angle)-radial*sinf(angle);
        Vec normal=axis.cross(across);
        float distance=(pose.exploded?.72f:.29f)+.245f*logf(pose.micDistance/3.f);
        Vec capsule=target+radial*distance;
        if(rack){
            Vec clip=capsule+axis*.48f;
            float mount=micRail-offsetY;
            Vec elbow{clip.x,mount,clip.z};
            tube({-.09f,mount,-.48f},{.09f,mount,-.48f},.078f,1);
            tube({0,mount,-.48f},elbow,.033f,1);
            tube(elbow,clip,.037f,1);
            tube(elbow,elbow+Vec{0,0,.13f},.06f,1);
            tube(clip-axis*.045f,clip+axis*.045f,.105f,1);
        }
        float cy=cosf(pose.yaw),sy=sinf(pose.yaw);
        float cp=cosf(pose.pitch),sp=sinf(pose.pitch);
        enum Surface { grille,chrome,paint,band,rubber };
        struct Ring {float t,r;Surface finish;};
        // Lathed capsule, polished retaining rings, tapered barrel and cable boot.
        constexpr Ring profile[]={
            {0,0,grille},{.007f,.055f,grille},{.026f,.098f,grille},
            {.052f,.124f,grille},{.085f,.137f,grille},{.111f,.14f,chrome},
            {.115f,.145f,chrome},{.135f,.145f,chrome},{.139f,.14f,grille},
            {.17f,.136f,grille},{.201f,.122f,grille},{.219f,.102f,paint},
            {.229f,.112f,paint},{.252f,.112f,band},{.267f,.112f,paint},
            {.28f,.108f,paint},{.31f,.095f,paint},{.641f,.072f,chrome},
            {.653f,.073f,paint},{.674f,.071f,paint},{.684f,.059f,rubber},
            {.69f,.044f,rubber},{.751f,.037f,rubber},{.766f,.021f,rubber},
            {.79f,.018f,rubber},{.79f,0,rubber}
        };
        int sides=rack?14:24;
        for(unsigned j=1;j<std::size(profile);j++){
            auto l=profile[j-1],r=profile[j];
            float slope=atan2f(l.r-r.r,r.t-l.t);
            float axial=sinf(slope),radial=cosf(slope);
            auto vertex=[&](Ring q,int i){
                float f=i*6.2831853f/sides;
                float u=cosf(f),v=sinf(f);
                Vec outward=across*u+normal*v;
                Vec pos=capsule+axis*q.t+outward*(q.r*(pose.mic==2?.74f:pose.mic==3?1.16f:1.f));
                Vertex result=point(pos.x,pos.y,pos.z,0,0,0,3);
                Vec n=axis*axial+outward*radial;
                float nx=n.x,ny=n.y,nz=n.z;
                float dx=nx*cy+nz*sy,dz=nz*cy-nx*sy;
                float light=std::clamp(.37f-.44f*dx+.5f*(cp*ny-sp*dz)+.4f*(sp*ny+cp*dz),0.f,1.f);
                float shine=powf(light,12);
                float value=18+48*light+26*shine;
                switch(l.finish){
                case grille:value=23+light*(((i+j)&1)?72:26)+22*shine;break;
                case chrome:value=32+92*light+110*shine;break;
                case rubber:value=12+24*light;break;
                case band:value=125+128*light;break;
                case paint:break;
                }
                bool gold=l.finish==band;
                result.color=0xff000000u|byte(value*(gold?1:.93f))|
                    (byte(value*(gold?.66f:1))<<8)|(byte(value*(gold?.32f:1.09f))<<16);
                return result;
            };
            for(int i=0;i<sides;i++)
                quad(vertex(l,i),vertex(l,i+1),vertex(r,i+1),vertex(r,i));
        }
        // Route a flexible lead away from the instrument with a tangent at the boot.
        Vec boot=capsule+axis*.78f,prev=boot;
        Vec end=rack?Vec{0,micRail-offsetY,-.48f}:Vec{-3.6f,-3.2f,0};
        for(int i=1;i<=8;i++){
            float t=i/8.f;
            Vec next=boot+(end-boot)*(t*t)+axis*(1.05f*t*(1-t));
            tube(prev,next,.018f,1);prev=next;
        }
    }
    Vertex finish(Vec pos,Vec n,unsigned rgb,float tint=1,Finish surface=Finish::Grain){
        float h=std::clamp(.78f*n.y-.36f*n.x+.49f*n.z,-1.f,1.f);
        float light=.56f+.46f*h+.12f*fabsf(n.z);
        float shine=38*powf(std::max(0.f,.61f*n.y-.28f*n.x+.74f*n.z),16);
        if(surface==Finish::Metal){
            float reflection=.8f*n.y+.6f*n.z;
            light=.49f+.36f*h+.19f*cosf(11*reflection);
            shine=2.3f*shine+94*powf(std::max(0.f,reflection),34);
        }else if(surface==Finish::Crystal){
            float rim=1-std::abs(n.z);
            light=.36f+.36f*h+.28f*rim;
            shine=2.8f*shine+96*rim*rim*rim;
        }else if(surface==Finish::Mineral){
            light+=.07f*sinf(161*pos.x+43*pos.y)*cosf(81*pos.z);
            shine*=.38f;
        }else if(surface==Finish::Grain){
            float grain=123*pos.y+35*pos.z+2*sinf(6*pos.x+13*pos.y);
            light+=.057f*sinf(grain)+.038f*sinf(grain*3.6f+2*pos.x)+.046f*cosf(52*pos.z+5*pos.x);
            shine*=.7f;
        }
        float value=light*tint;
        auto v=point(pos.x,pos.y,pos.z,0,0,0,3);
        float r=rgb>>16,g=rgb>>8&255,b=rgb&255;
        if(pose.mode==2){
            float power=0;
            for(int i=0;i<4;i++)power+=((pose.heat>>(6*i))&63)*fabsf(sinf(pos.x*3*(i+1)+pos.y*(i+1)));
            r=41+power*2;g=96+power;b=186-power*.8f;
        }
        v.color=0xff000000u|byte(value*r+shine)|(byte(value*g+shine)<<8)|(byte(value*b+shine)<<16);
        return v;
    }
    // Turn a profile around an arbitrary axis. End-grain disks and the
    // bore are part of the mesh so both ends remain playable when rotated.
    void turned(Vec a,Vec b,float radius,unsigned colour,float bore=0,bool receiver=false,Finish surface=Finish::Grain){
        Vec u=(b-a).unit(),v=u.cross({0,0,1}).unit(),w=u.cross(v);
        int sides=rack?14:28;
        auto join=[&](float t,float r,float tt,float rr,float shade){
            auto make=[&](float f,float h,int j){
                float phi=6.2831853f*j/sides;
                Vec side=v*cosf(phi)+w*sinf(phi);
                Vec norm=(side*(tt-t)-u*((rr-r)*.44f)).unit();
                Vec p=a+(b-a)*f+side*(h*radius);
                if(receiver){
                    p.y+=pose.vibration*cosf(6.28f*f);
                    p.z*=pose.width/pose.depth;
                }
                return finish(p,norm,colour,shade,surface);
            };
            for(int j=0;j<sides;j++)
                quad(make(t,r,j),make(tt,rr,j),make(tt,rr,j+1),make(t,r,j+1));
        };
        if(bore>0)join(1,bore,0,bore,.28f);
        join(0,bore,0,.82f,.77f);join(1,.82f,1,bore,.77f);
        join(0,.82f,.016f,1,1);join(.984f,1,1,.82f,1);
        join(.016f,1,.19f,1,1);join(.81f,1,.984f,1,1);
        if(receiver)lipBegin=triangles.size();
        int steps=rack?5:12;
        for(int j=0;j<steps;j++)
            join(.19f+.62f*j/steps,1,.19f+.62f*(j+1)/steps,1,1-pose.wear*.002f);
        if(receiver)lipEnd=triangles.size();
    }
    void block(){
        const float l=pose.length,d=pose.depth,w=pose.width;
        const bool bowl=pose.kind==4;
        // Rounded-rectangle sections with a recessed dark slot. The two
        // tongues are separate solids, opening up in the exploded view.
        int sides=bowl?24:16;
        float cut=d*std::clamp(.17f+.25f*pose.aperture-pose.thickness*.01f,.05f,.32f);
        auto layer=[&](float y,float radius,float yy,float rr,float tint){
            auto vertex=[&](float h,float s,int j){
                float t=6.2831853f*j/sides+.19635f;
                auto round=[&](float x){return bowl?x:std::copysign(powf(std::abs(x),.17f),x);};
                float x=l*s*round(cosf(t)),z=w*s*round(sinf(t));
                float top=h+(h>0?pose.vibration*(1-x*x/l/l):0);
                top+=(pose.exploded?(h>0?.18f:-.18f):0)+pose.asym*.04f*x;
                if(h>0)top-=.066f*pose.dent*expf(-9*x*x);
                auto normal=Vec{cosf(t)*(yy-y),-(rr-radius)*d,sinf(t)*(yy-y)}.unit();
                return finish({x,top,z},normal,pose.paint,tint,materials[pose.metal].finish);
            };
            for(int j=0;j<sides;j++)
                quad(vertex(y,radius,j),vertex(y,radius,j+1),vertex(yy,rr,j+1),vertex(yy,rr,j));
        };
        float foot=bowl?.33f:.91f;
        layer(-d,0,-d,foot,.85f);
        layer(-d,foot,-d*.79f,bowl?.73f:.99f,1);
        layer(-d*.79f,bowl?.73f:.99f,-cut,1,1);
        layer(-cut,1,-cut,.75f,.35f);
        layer(-cut,.75f,cut,.75f,.18f);
        layer(cut,.75f,cut,1,.4f);
        layer(cut,1,d*.8f,bowl?.92f:1,1);
        layer(d*.8f,bowl?.92f:1,d,bowl?.68f:.93f,1);
        lipBegin=triangles.size();
        for(int j=0;j<5;j++){
            float span=bowl?.68f:.93f;
            layer(d,span*(5-j)/5,d,span*(4-j)/5,1-pose.wear*.002f);
        }
        lipEnd=triangles.size();
        if(!bowl)for(float side:{-1.f,1.f}){
            float x=side*.87f*l;
            tube({x,d*.43f,0},{x,d+.01f,0},.035f,1);
        }
    }
    void single(Pose p){
        pose=p;
        bool bar=p.kind<=1;
        if(bar){
            float hole=p.kind==1?std::clamp(1.f-p.thickness/(95*p.depth),.22f,.78f):0;
            turned({-p.length,0,0},{p.length,0,0},p.depth,p.paint,hole,true,materials[p.metal].finish);
        }else block();
        float hitX=(p.body?.92f-.32f*p.position:.76f*p.position);
        hitX+=p.lip*(.89f-hitX);
        float x=hitX*p.length;
        float h=p.depth+(p.exploded&&!bar?.18f:0)+p.vibration*(bar?-cosf(3.14f*hitX):1-hitX*hitX);
        float z=p.kind==5?.32f*p.width:0.f;
        markerBegin=triangles.size();
        if((p.mode==1||p.mode==3)&&p.flash>.01f){
            for(int k=0;k<3;k++){
                auto mark=[&](int j,float edge){
                    float a=j*.2617994f,r=.08f+.09f*k+p.waveAge*1.53f+edge;
                    auto v=point(x+r*cosf(a),h+.018f+.055f*sinf(18*r-35*p.waveAge)*p.flash,z+r*sinf(a),0,0,0,3);
                    v.color=0xff000000u|byte(255*p.flash)|(byte((226-34*k)*p.flash)<<8)|(byte(96*p.flash)<<16);
                    return v;
                };
                for(int j=0;j<24;j++)quad(mark(j,0),mark(j+1,0),mark(j+1,.021f*p.flash),mark(j,.021f*p.flash));
            }
        }
        markerEnd=triangles.size();
        if(p.striker){
            float lift=1-p.hit,rad=(bar&&p.kind==0?p.depth:.101f)*p.diameter;
            Vec contact{x-.24f*lift+p.slide*.23f*lift,h+lift*.45f+rad,z};
            Vec direction=Vec{.46f+.25f*p.slide,.06f+.59f*lift+.39f*p.angle,-.87f}.unit();
            const auto& stick=strikers[p.stick];
            unsigned color=bar&&!p.stick&&p.metal<CrystalGlass?p.paint:stick.color;
            if(bar){
                Vec start=contact-direction*(.52f*p.length),end=contact+direction*(1.36f*p.length);
                turned(start,end,rad,color,0,false,stick.finish);
                for(float t:{.81f,.85f}){
                    Vec band=start+(end-start)*t;
                    tube(band,band+direction*.017f,rad*1.018f,2);
                }
            }
            else{
                turned(contact,contact+direction*1.96f,rad*.47f,0xdfa767);
                turned(contact-direction*.092f,contact+direction*.092f,rad,color,0,false,stick.finish);
                auto start=contact+direction*1.37f;
                tube(start,start+direction*.49f,rad*.55f,1);
                tube(start,start+direction*.032f,rad*.59f,2);
            }
        }
        microphone();
    }
};
// One offscreen context per loaded plugin library. All calls run on the UI side.
class Renderer {
    std::mutex guard;
    int clients=0;
    bool initialized=false,ready=false;
public:
    // Each editor owns its targets. Differently sized windows can share
    // the renderer without reallocating textures on every frame.
    struct Surface {
        bgfx::FrameBufferHandle target=BGFX_INVALID_HANDLE;
        bgfx::TextureHandle staging=BGFX_INVALID_HANDLE;
        int w=0,h=0;
        void release(){
            if(bgfx::isValid(target))bgfx::destroy(target);
            if(bgfx::isValid(staging))bgfx::destroy(staging);
            *this=Surface{};
        }
        bool resize(int width,int height){
            if(w==width&&h==height)return true;
            release();
            auto limit=bgfx::getCaps()->limits.maxTextureSize;
            if(width<1||height<1||unsigned(width)>limit||unsigned(height)>limit)return false;
            using F=bgfx::TextureFormat;
            bgfx::TextureHandle attachments[]={
                bgfx::createTexture2D(width,height,false,1,F::BGRA8,BGFX_TEXTURE_RT),
                bgfx::createTexture2D(width,height,false,1,F::D24S8,BGFX_TEXTURE_RT)};
            if(bgfx::isValid(attachments[0])&&bgfx::isValid(attachments[1]))
                target=bgfx::createFrameBuffer(2,attachments,true);
            if(!bgfx::isValid(target)){
                for(auto handle:attachments)if(bgfx::isValid(handle))bgfx::destroy(handle);
                return false;
            }
            staging=bgfx::createTexture2D(width,height,false,1,F::BGRA8,BGFX_TEXTURE_BLIT_DST|BGFX_TEXTURE_READ_BACK);
            if(!bgfx::isValid(staging)){release();return false;}
            w=width;h=height;return true;
        }
    };
private:
    Surface fallback;
    bgfx::ProgramHandle program=BGFX_INVALID_HANDLE;
    bgfx::VertexLayout layout;
    Mesh mesh;
public:
    const char* backend="Unavailable";
    void open(){
        std::lock_guard<std::mutex> lock(guard);
        if(clients++)return;
        bgfx::Init init;
        init.type=bgfx::RendererType::Vulkan;
        init.swapChain.width=init.swapChain.height=0;
        init.limits.maxEncoders=1;
        init.limits.minTransientVbSize=4096*1024;
        init.limits.minTransientIbSize=16384;
        init.limits.numDrawCalls=64;
        if(!bgfx::init(init))return;
        initialized=true;
        auto api=bgfx::getRendererType();
        bool vk=api==bgfx::RendererType::Vulkan;
        if(!vk && api!=bgfx::RendererType::OpenGL)return;
        layout.begin().add(bgfx::Attrib::Position,3,bgfx::AttribType::Float)
            .add(bgfx::Attrib::Color0,4,bgfx::AttribType::Uint8,true).end();
        auto shader=[](const auto& bytes){return bgfx::createShader(bgfx::copy(bytes,sizeof(bytes)));};
        program=bgfx::createProgram(vk?shader(spirv_vs):shader(glsl_vs),
                                     vk?shader(spirv_fs):shader(glsl_fs),true);
        ready=bgfx::isValid(program);
        if(ready)backend=bgfx::getRendererName(api);
    }
    void close(Surface* surface=nullptr){
        std::lock_guard<std::mutex> lock(guard);
        if(surface)surface->release();
        if(--clients || !initialized)return;
        if(bgfx::isValid(program))bgfx::destroy(program);
        fallback.release();
        program=BGFX_INVALID_HANDLE;
        bgfx::shutdown();
        initialized=ready=false;backend="Unavailable";
    }
    bool draw(Pose pose,uint32_t* pixels,int width=W,int height=H,Surface* surface=nullptr){
        std::lock_guard<std::mutex> lock(guard);
        if(!ready)return false;
        Surface& frame=surface?*surface:fallback;
        if(!frame.resize(width,height))return false;
        auto target=frame.target;
        auto staging=frame.staging;
        mesh.build(pose);
        auto count=uint32_t(mesh.triangles.size());
        if(bgfx::getAvailTransientVertexBuffer(count,layout)<count)return false;
        bgfx::TransientVertexBuffer buffer;
        bgfx::allocTransientVertexBuffer(&buffer,count,layout);
        auto dst=reinterpret_cast<Vertex*>(buffer.data);
        for(auto v:mesh.triangles){
            v.x*=2.f/W; v.y*=2.f/H;
            *dst++=v;
        }
        bgfx::setViewFrameBuffer(0,target);
        bgfx::setViewRect(0,0,0,width,height);
        bgfx::setViewClear(0,BGFX_CLEAR_COLOR|BGFX_CLEAR_DEPTH,0u,1.f);
        bgfx::setVertexBuffer(0,&buffer);
        bgfx::setState(BGFX_STATE_WRITE_RGB|BGFX_STATE_WRITE_A|BGFX_STATE_WRITE_Z|BGFX_STATE_DEPTH_TEST_LESS);
        bgfx::submit(0,program);
        bgfx::blit(1,{.handle=staging},{.handle=bgfx::getTexture(target)});
        bgfx::frame();
        auto done=bgfx::read({.handle=staging},pixels);
        while(int32_t(bgfx::frame()-done)<0){}
        if(bgfx::getCaps()->originBottomLeft)
            for(int y=0;y<height/2;y++)std::swap_ranges(pixels+y*width,pixels+(y+1)*width,pixels+(height-1-y)*width);
        return true;
    }
};
}
