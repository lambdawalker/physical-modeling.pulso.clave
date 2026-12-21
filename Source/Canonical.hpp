// SPDX-License-Identifier: MIT
#pragma once
#include "Execution.hpp"
namespace canonical {
// Parameter identities remain loadable; only physical ownership changes.
inline bool retired(int id){
 if(id<0)return true;
 if(slotOf(id)>=0){int f=fieldOf(id);for(int old:{3,7,8,9,13,14,21,22,30,38})if(f==old)return true;}
 if(id>=gestureStart&&id<total){int f=gestureField(id);return f!=lipRadius&&f!=portArea&&f!=cupVolume;}
 if((id>=extension&&id<standId)||(id>=extraParts&&id<extraGrid)){int f=(partAlias(id)-extension)%perBell;return f==releaseId||f==doubleId||f==glanceId||f==bleedId;}
 if(id>=spaceId&&id<=roomPan)return true;
 if(id>=164&&id<=169)return true;
 if(Depths::depth(id)||Depths::mapping(id)){int f=Depths::source(id);return f!=200+frictionId&&f!=200+flexId;}
 if(id>=Depths::end&&id<Executions::first)return true;
 return false;
}
}
