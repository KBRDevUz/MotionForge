#pragma once
// Safe, backend-agnostic shader material configuration model.
// This does NOT compile or load external GPU shaders.
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
namespace MotionForge::Shaders
{
enum class Shading { Vanilla, Smooth, Stylized };
struct Material {
 Shading shading=Shading::Vanilla;
 double metallic=0;
 double roughness=1;
 double emission=0;
 double normalStrength=1;
 double opacity=1;
 bool doubleSided=false;
};
inline void validate(const Material& m){
 auto unit=[](double n){return std::isfinite(n)&&n>=0&&n<=1;};
 if(!(m.shading==Shading::Vanilla||m.shading==Shading::Smooth||m.shading==Shading::Stylized)
 ||!unit(m.metallic)||!unit(m.roughness)||!unit(m.opacity)
 ||!std::isfinite(m.emission)||m.emission<0||m.emission>64
 ||!std::isfinite(m.normalStrength)||m.normalStrength<0||m.normalStrength>4)
  throw std::invalid_argument("Invalid shader material parameter");
}
inline Material vanilla(){return {};}
inline Material smooth(){Material m;m.shading=Shading::Smooth;m.roughness=.65;return m;}
inline Material stylized(){Material m;m.shading=Shading::Stylized;m.roughness=.9;return m;}
}
