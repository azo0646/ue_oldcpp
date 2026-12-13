#pragma once
// centimetres; local X is robot-forward, local Y is robot-right.
namespace SortFront {
inline constexpr double Abs(double x){return x<0?-x:x;}
inline constexpr double Clamp(double x,double lo,double hi){return x<lo?lo:x>hi?hi:x;}
inline constexpr double Max(double a,double b){return a>b?a:b;}
inline constexpr double Min(double a,double b){return a<b?a:b;}
inline constexpr bool FrontContact(double x,double y,double z){
 if(x<26 || x>56 || Abs(z)>40)return false;
 const double dx=x-Clamp(x,26,39),dy=y-Clamp(y,-29,29);
 return dx*dx+dy*dy<=17*17;
}
inline constexpr bool WrongContact(double x,double y,double z){
 return Abs(z)<=40 && x*x+y*y<=46*46 && !FrontContact(x,y,z);
}
// Only the virtual front roller may command a positive forward cup velocity.
inline constexpr double CupForwardCommand(double x,double y,double z,double requested,double current){
 if(requested<=0 || !FrontContact(x,y,z))return current;
 return Max(current,requested+Clamp(8*(48-x),0,100));
}
// Reserve a 38 cm gap, using the measured pre-command cup speed rather than
// assuming the commanded cup velocity survives floor friction/obstacles.
inline constexpr double ChassisForwardLimit(double x,double requested,double measuredCupSpeed,double dt){
 if(requested<=0)return requested;
 return Min(requested,Max(0,measuredCupSpeed)+Max(0,x-38)*0.5/Max(dt,0.001));
}
}
