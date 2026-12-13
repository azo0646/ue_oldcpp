#include "../Source/RobotLearning/SortRewardMath.h"
#include <cassert>
#include <cmath>
#include <iostream>
int main(){using SortReward::Compute;auto close=[](float a,float b){assert(std::abs(a-b)<1e-5f);};close(Compute(100,100,100,100,100,100,false,false,0),-.01f);assert(Compute(100,90,100,100,100,100,false,false,0)>0);assert(Compute(100,110,100,100,100,100,false,false,0)<0);close(Compute(100,100,100,100,100,100,false,false,1),.99f);close(Compute(100,100,100,100,100,100,false,false,2),-1.01f);close(Compute(100,100,100,100,100,100,true,false,0),-1.01f);close(Compute(100,100,100,100,100,100,false,true,0),-.04f);close(Compute(100,100,100,100,100,100,false,false,3),-.01f);assert(Compute(100,100,100,90,100,100,false,false,0)>Compute(100,90,100,100,100,100,false,false,0));close(Compute(100,90,100,100,100,100,false,false,0)+Compute(90,100,100,100,100,100,false,false,0),-.02f);std::cout<<"10 reward assertions PASS\n";}
