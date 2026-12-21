#pragma once
// Renderer-independent orthographic weight preview. Actual triangle corners
// are deformed by MeshSkin; depth-tested picking prevents back-surface paint.
#include "WeightPaintCore.hpp"
#include "../Render/MeshSkin.hpp"
#include <array>
#include <cstdint>
#include <limits>

namespace MotionForge::WeightPaint
{
using Mat4=MeshSkin::Matrix;
inline Mat4 identityMatrix()
{
    return {1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
}
inline bool bindPivot(const Mat4& inverseBind,Vec3& result)
{
    Mat4 inverseTranspose;
    if(!MeshSkin::validMatrix(inverseBind)||!MeshSkin::normalMatrix(inverseBind,inverseTranspose))return false;
    const auto& m=inverseTranspose;
    const auto& b=inverseBind;
    result={-(m[0]*b[12]+m[1]*b[13]+m[2]*b[14]),
            -(m[4]*b[12]+m[5]*b[13]+m[6]*b[14]),
            -(m[8]*b[12]+m[9]*b[13]+m[10]*b[14])};
    return Rig::finite(result)&&std::max({std::abs(result.x),std::abs(result.y),std::abs(result.z)})<=1e8;
}
inline std::vector<Vec3> deformCorners(const Mesh& mesh,const std::vector<Mat4>& matrices)
{
    Rig::check(matrices.size()==mesh.pivots.size(),"Missing preview skin matrices");
    for(const auto& matrix:matrices)Rig::check(MeshSkin::validMatrix(matrix),"Invalid preview skin matrix");
    std::vector<Vec3> result;
    result.reserve(mesh.corners.size());
    for(std::size_t i=0;i<mesh.corners.size();++i)
    {
        const auto p=mesh.corners[i];const auto& row=mesh.rows[i];
        std::array<MeshSkin::Influence,4> influences{};
        Rig::check(row.size()<=4,"Invalid preview influence count");
        for(std::size_t j=0;j<row.size();++j)influences[j]={row[j].bone,row[j].weight};
        MeshSkin::Point output;
        Rig::check(MeshSkin::deformPosition({p.x,p.y,p.z},influences.data(),row.size(),matrices,output),"Preview skin deformation failed");
        result.push_back({output[0],output[1],output[2]});
    }
    return result;
}

struct Bounds
{
    Vec3 center{};
    double radius=1;
};
inline Bounds bounds(const std::vector<Vec3>& points)
{
    Rig::check(!points.empty(),"Empty preview mesh");
    Vec3 lo=points.front(),hi=lo;
    for(auto p:points)
    {
        Rig::check(Rig::finite(p),"Invalid preview point");
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    return {(lo+hi)*.5,std::max(1e-5,Rig::norm(hi-lo)*.5)};
}
struct ScreenVertex {double x=0,y=0,z=0;};
struct Camera
{
    int width=640,height=480;
    double yaw=.55,pitch=.35,zoom=1,panX=0,panY=0;
    Bounds fit{};
    double scale()const
    {
        return .43*std::min(width,height)*zoom/std::max(fit.radius,1e-5);
    }
    ScreenVertex project(Vec3 p)const
    {
        const double c=std::cos(yaw),s=std::sin(yaw),a=std::cos(pitch),b=std::sin(pitch);
        const Vec3 right{c,s,0},up{-s*b,c*b,a},toward{s*a,-c*a,b};
        p=p-fit.center;
        const double k=scale();
        return {width*.5+panX+Rig::dot(p,right)*k,height*.5+panY-Rig::dot(p,up)*k,-Rig::dot(p,toward)};
    }
};
inline std::uint32_t heat(double value)
{
    // Color-safe sequential gradient: dark blue -> cyan -> gold -> orange.
    static constexpr std::array<std::array<int,3>,4> stops{{
        {{31,55,112}},{{30,174,194}},{{242,215,87}},{{246,89,53}}
    }};
    const double t=std::clamp(value,0.,1.)*3;
    const int low=std::min(2,static_cast<int>(t));
    const double f=t-low;
    auto channel=[&](int i){return static_cast<std::uint32_t>(std::lround(stops[low][i]*(1-f)+stops[low+1][i]*f));};
    return 0xff000000u|(channel(0)<<16)|(channel(1)<<8)|channel(2);
}
inline double edge(double ax,double ay,double bx,double by,double x,double y)
{
    return (x-ax)*(by-ay)-(y-ay)*(bx-ax);
}
struct Raster
{
    int width=0,height=0;
    bool complete=true;
    std::uint64_t pixelTests=0;
    static constexpr std::uint64_t PixelBudget=32000000;
    std::vector<float> depth;
    std::vector<std::uint32_t> pixels;
    std::vector<std::int32_t> triangle;
    Raster()=default;
    Raster(int w,int h):width(w),height(h)
    {
        Rig::check(w>=1&&w<=1024&&h>=1&&h<=1024,"Invalid weight viewport size");
        const std::size_t count=static_cast<std::size_t>(w)*static_cast<std::size_t>(h);
        depth.assign(count,std::numeric_limits<float>::infinity());
        pixels.assign(count,0xff171a21u);
        triangle.assign(count,-1);
    }
    std::size_t index(int x,int y)const{return static_cast<std::size_t>(y)*width+x;}
    void draw(const ScreenVertex& a,const ScreenVertex& b,const ScreenVertex& c,
              double wa,double wb,double wc,std::int32_t face)
    {
        if(!complete)return;
        if(!std::isfinite(a.x)||!std::isfinite(a.y)||!std::isfinite(a.z)||
           !std::isfinite(b.x)||!std::isfinite(b.y)||!std::isfinite(b.z)||
           !std::isfinite(c.x)||!std::isfinite(c.y)||!std::isfinite(c.z))return;
        const double area=edge(a.x,a.y,b.x,b.y,c.x,c.y);
        if(std::abs(area)<1e-10||!std::isfinite(area))return;
        const double x0=std::max(0.,std::floor(std::min({a.x,b.x,c.x})));
        const double y0=std::max(0.,std::floor(std::min({a.y,b.y,c.y})));
        const double x1=std::min(static_cast<double>(width-1),std::ceil(std::max({a.x,b.x,c.x})));
        const double y1=std::min(static_cast<double>(height-1),std::ceil(std::max({a.y,b.y,c.y})));
        if(x0>x1||y0>y1)return;
        const auto work=static_cast<std::uint64_t>(x1-x0+1)*static_cast<std::uint64_t>(y1-y0+1);
        if(work>PixelBudget-pixelTests){complete=false;return;}
        pixelTests+=work;
        for(int y=static_cast<int>(y0);y<=static_cast<int>(y1);++y)
            for(int x=static_cast<int>(x0);x<=static_cast<int>(x1);++x)
            {
                const double u=edge(b.x,b.y,c.x,c.y,x+.5,y+.5)/area;
                const double v=edge(c.x,c.y,a.x,a.y,x+.5,y+.5)/area;
                const double w=1-u-v;
                if(u< -1e-8||v< -1e-8||w< -1e-8)continue;
                const auto i=index(x,y);
                const double z=u*a.z+v*b.z+w*c.z;
                if(z>=depth[i])continue;
                depth[i]=static_cast<float>(z);
                triangle[i]=face;
                pixels[i]=heat(u*wa+v*wb+w*wc);
            }
    }
    bool visible(const ScreenVertex& point,double tolerance)const
    {
        if(!complete||point.x< -1||point.x>width||point.y< -1||point.y>height)return false;
        const int cx=static_cast<int>(std::floor(point.x)),cy=static_cast<int>(std::floor(point.y));
        // Vertex centers lie on triangle boundaries; allow nearby covered
        // pixels, but never an unobstructed empty background as a hit.
        for(int y=std::max(0,cy-1);y<=std::min(height-1,cy+1);++y)
            for(int x=std::max(0,cx-1);x<=std::min(width-1,cx+1);++x)
            {
                const auto i=index(x,y);
                if(triangle[i]>=0&&point.z<=depth[i]+tolerance)return true;
            }
        return false;
    }
};
inline std::vector<std::pair<std::size_t,double>> brushHits(
    const Mesh& mesh,const std::vector<ScreenVertex>& screen,const Raster& raster,
    double x,double y,double radius,double strength,double tolerance,bool through=false)
{
    Rig::check(screen.size()==mesh.corners.size()&&std::isfinite(x)&&std::isfinite(y)&&
        std::isfinite(radius)&&radius>0&&std::isfinite(strength)&&strength>=0&&strength<=1&&
        std::isfinite(tolerance)&&tolerance>=0,"Invalid projected brush");
    std::map<std::size_t,double> hits;
    if(!raster.complete)return {};
    for(std::size_t i=0;i<screen.size();++i)
    {
        const auto& point=screen[i];
        const double dx=point.x-x,dy=point.y-y;
        if(std::abs(dx)>radius||std::abs(dy)>radius)continue;
        const double distance=std::hypot(dx,dy);
        if(distance>=radius||(!through&&!raster.visible(point,tolerance)))continue;
        const double t=1-distance/radius;
        const double amount=strength*t*t*(3-2*t);
        hits[mesh.group[i]]=std::max(hits[mesh.group[i]],amount);
    }
    return {hits.begin(),hits.end()};
}
}
