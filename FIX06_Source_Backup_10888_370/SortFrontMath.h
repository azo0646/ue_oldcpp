#pragma once
// centimetres; local X is robot-forward, local Y is robot-right.
namespace SortFront {
inline constexpr double Abs(double x){return x<0?-x:x;}
inline constexpr double Clamp(double x,double lo,double hi){return x<lo?lo:x>hi?hi:x;}
// The virtual roller spans X=26..39, Y=-29..29. Cup radius ~16 cm.
inline constexpr bool FrontContact(double x,double y,double z){
 if(x<26 || x>56 || Abs(z)>40)return false;
 const double dx=x-Clamp(x,26,39),dy=y-Clamp(y,-29,29);
 return dx*dx+dy*dy<=17*17;
}
// Forbidden chassis penetration from any direction except the roller corridor.
inline constexpr bool WrongContact(double x,double y,double z){
 return Abs(z)<=40 && x*x+y*y<=46*46 && !FrontContact(x,y,z);
}
// Positive forward acceleration only. No pulling, side or rear propulsion.
inline constexpr double PushAcceleration(double x,double y,double z,double throttle,double speed,double cupForwardSpeed){
 if(throttle<=0 || speed<=0 || !FrontContact(x,y,z))return 0;
 return Clamp(10*(throttle*speed-cupForwardSpeed)+35*Clamp(48-x,0,22),0,2300);
}
}
