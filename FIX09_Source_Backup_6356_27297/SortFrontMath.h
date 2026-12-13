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
// Bounded nonnegative potential. Same 0.99 discount as PPO and CSV.
inline constexpr double Gamma=0.99;
inline constexpr double AlignmentPotential(double behindDistance,double headingCos,double goalHeadingCos){
 return Clamp(1-Max(0,behindDistance)/250,0,1)*
        Clamp(.70*headingCos+.30*goalHeadingCos,-1,1);
}
inline constexpr double Potential(double r,double g,double b,double a){
 return 0.5*(1-Clamp(r/500,0,1))+
        4.5*(1-Clamp(g/600,0,1))+
        2.0*(1-Clamp(b/300,0,1))+
        1.5*Clamp((a+1)/2,0,1);
}
// True terminal states have zero potential. Timeouts are truncations, not terminals.
// With gamma <= 1 and nonnegative potential, a failed episode cannot accumulate
// a positive undiscounted or gamma-discounted return from this reward.
inline constexpr double ShapedReward(double pr,double r,double pg,double g,double pb,double b,double pa,double a,bool waste,bool wall,int outcome,bool wrong){
 const bool failed=wrong||outcome==2;
 const bool success=!failed&&outcome==1;
 const double prev=Potential(pr,pg,pb,pa);
 const double next=(failed||success)?0.:Potential(r,g,b,a);
 return -.01+Gamma*next-prev-(waste?1.:0.)-(wall?.03:0.)+
        (success?12.:0.)-(failed?(wrong?6.:5.):0.);
}
inline constexpr double NextDifficulty(double difficulty,int count,int successes){
 if(count<200||successes*100<80*count)return difficulty;
 return Min(100,static_cast<int>(Clamp(difficulty,0,1)*100+.5)+5)/100.;
}
}
