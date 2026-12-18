// Local audit for owner-supplied extracted .proj streams. Does not upload them.
#include "../../CppProject/Prisma/PrismaAnimation.hpp"
#include <fstream>
#include <iostream>
#include <cmath>
#include <stdexcept>
using namespace MotionForge::Prisma;
int main(int argc,char** argv){
 if(argc<2){std::cerr<<"Usage: sample_curve_audit path-to-extracted.proj [...]\n";return 2;}
 try{
  for(int i=1;i<argc;++i){
   std::ifstream file(argv[i],std::ios::binary|std::ios::ate);
   const auto size=file.tellg();
   if(size<=0||size>256*1024*1024)throw std::runtime_error("Invalid input size or missing file");
   file.seekg(0);Bytes bytes(static_cast<std::size_t>(size));
   if(!file.read(reinterpret_cast<char*>(bytes.data()),size))throw std::runtime_error("Unable to read project");
   auto animation=readProjectAnimation(bytes);const auto& clip=animation.legacyClip;
   const double frameCount=clip.duration*animation.fps;
   if(!std::isfinite(frameCount)||frameCount<0||frameCount>1000000||!std::isfinite(animation.fps)||animation.fps<=0)
    throw std::runtime_error("Invalid or excessive frame range");
   const int end=static_cast<int>(std::lround(frameCount));
   std::size_t sampled=0,lateChanging=0,curves=0;
   for(const auto& channel:clip.channels)for(const auto& curve:channel.curves)if(!curve.keys.empty()){
    ++curves;bool changed=false;double previous=evaluateCurve(curve,0);
    for(int frame=0;frame<=end;++frame){
     if(++sampled>10000000)throw std::runtime_error("Audit sample budget exceeded");
     const double value=evaluateCurve(curve,frame/animation.fps);
     if(!std::isfinite(value))throw std::runtime_error("Nonfinite curve sample");
     if(frame>end/2&&std::abs(value-previous)>1e-8)changed=true;
     previous=value;
    }
    lateChanging+=changed;
   }
   std::cout<<"Sample "<<i<<": "<<end+1<<" frames at "<<animation.fps<<" fps, "<<curves<<" scalar curves, "<<sampled<<" finite samples, "<<lateChanging<<" curves change in second half\n";
  }
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
