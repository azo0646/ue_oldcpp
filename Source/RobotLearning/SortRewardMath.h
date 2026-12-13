#pragma once
namespace SortReward {
inline constexpr float Compute(float a,float b,float c,float d,float e,float f,bool waste,bool wall,int outcome){return -.01f+.45f*(a-b)/100.f+1.4f*(c-d)/100.f+.25f*(e-f)/100.f-(waste?1.f:0.f)-(wall?.03f:0.f)+(outcome==1?1.f:0.f)-(outcome==2?1.f:0.f);}
}
