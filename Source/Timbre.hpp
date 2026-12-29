// SPDX-License-Identifier: MIT
#pragma once
// First two flexural branches in two planes. A thick rod has lower upper
// partials than the slender free-free beam limit. Modal amplitudes are
// signed in excite(). 6/7 represent the cup, bore or slot air resonance.
struct Partial {double ratio,amplitude,life;};
inline Partial woodMode(const Instrument& b,int i){
    const auto k=b.kind;
    const bool bar=rod(k),bowl=k==Temple,log=k==Slit,poly=k==Poly;
    const double thickness=b.size.width/b.size.length;
    const double bend=bar?2.756/std::sqrt(1+20*thickness*thickness):bowl?1.54:log?1.21:poly?1.87:2.12;
    double split=bar?1.019:bowl?1.078:log?1.151:1.116;
    double cup=bar?(k==Pair?.207:.46):bowl?.57:log?.58:.36;
    switch(i){
    case 0:return {1,1,1};
    case 1:return {split,bar?.22:.32,.73};
    case 2:return {bend,bar?.56:.41,.56};
    case 3:return {bend*1.036,.22,.42};
    case 4:return {bar?bend*1.65:bowl?2.32:3.27,.29,.32};
    case 5:return {bar?bend*2.12:4.61,.16,.19};
    case 6:return {b.air,cup,log?1.14:.74};
    case 7:return {b.air*(bowl?2.11:1.78),cup*.41,.46};
    case 8:return {b.striker,bar?.51:.21,bar?.62:.29};
    case 9:return {b.striker*(bar?bend:1.87),.22,.23};
    case 10:return {b.striker*1.041,.13,.26};
    case 11:return {bar?1.075:2.63,.17,.39};
    case 12:return {3.42,.12,.17};
    case 13:return {4.45,.14,.13};
    case 14:return {5.87,.11,.1};
    default:return {6.45,.1,.077};
    }
}
inline Partial partial(int profile,int i){
    auto m=woodMode(bells[profile],i);
    // Transverse mode in the other bending plane, two air poles,
    // striking rod and upper bending family. Shared strikes excite both
    // pieces of wood. A long-lived port can carry a polymer block's tail.
    struct Response {
        Partial transverse;
        double airGain,airLife,stickGain,bendRatio,bendGain,upperGain;
    };
    constexpr Response fitted[]={
        {{1.014,.30,1.10},.19,.84,.42,1.08,1.11,.20}, // solid pair
        {{1.173,2.37,1.494},.699,1.117,1.223,1.038,1.706,1.023}, // slotted wood
        {{1.042,.589,.844},1.873,2.458,1.259,1.038,.863,.762}, // polymer
        {{1.277,.72,1.47},.39,.74,1.33,1.426,5.10,.77} // bored rod
    };
    if(profile>=0&&profile<int(std::size(fitted))){
        const auto& fit=fitted[profile];
        if(i==1)return fit.transverse;
        if(i==6||i==7){m.amplitude*=fit.airGain;m.life*=fit.airLife;}
        else if(i>=8&&i<=10)m.amplitude*=fit.stickGain;
        else if(i==2||i==3){m.ratio*=fit.bendRatio;m.amplitude*=fit.bendGain;}
        else if(i>=4)m.amplitude*=fit.upperGain;
        return m;
    }
    // VSCO peaks define resonators only. No recordings are used at runtime.
    if(profile==17){
        if(i==1)return {2058./2002,.71,.94};
        if(i==2)return {4456./2002,.74,.32};
        if(i==3)return {4514./2002,.51,.29};
        if(i==8)return {1852./2002,.83,.91};
        if(i==11)return {2141./2002,.35,.59};
    }
    if(profile==18){
        if(i==2)return {5565./2338,1.46,.71};
        if(i==3)return {5663./2338,1.14,.53};
        if(i==9)return {5712./2338,.62,.49};
    }
    if(profile==19&&i==3)return {2017./280,.46,.21};
    if(profile==20&&i==2)return {1398./319,.68,.39};
    return m;
}
// Free-free transverse displacement at the impact/support point.
// Evaluate only at impact or a control change, never in the inner audio loop.
inline double beamShape(int j,double x){
    constexpr double beta[]={4.730040745,7.853204624,10.995607838,14.137165491};
    double k=beta[j%4],u=k*x;
    double sigma=(std::cosh(k)-std::cos(k))/(std::sinh(k)-std::sin(k));
    return .5*(std::cosh(u)+std::cos(u)-sigma*(std::sinh(u)+std::sin(u)));
}
