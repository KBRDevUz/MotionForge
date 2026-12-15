#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace MotionForge::Blockbench::Math
{
    using Vec3=std::array<double,3>;
    using Matrix=std::array<double,9>;
    constexpr double Pi=3.14159265358979323846;
    inline Matrix multiply(const Matrix& a,const Matrix& b)
    {
        Matrix c{};
        for(unsigned r=0;r<3;++r) for(unsigned col=0;col<3;++col)
            for(unsigned k=0;k<3;++k) c[r*3+col]+=a[r*3+k]*b[k*3+col];
        return c;
    }
    inline Matrix axis(unsigned a,double degrees)
    {
        const double c=std::cos(degrees*Pi/180),s=std::sin(degrees*Pi/180);
        if(a==0) return {1,0,0,0,c,-s,0,s,c};
        if(a==1) return {c,0,s,0,1,0,-s,0,c};
        return {c,-s,0,s,c,0,0,0,1};
    }
    inline Matrix sourceRotation(const Vec3& v,bool xyz=false)
    {
        return xyz?multiply(multiply(axis(0,v[0]),axis(1,v[1])),axis(2,v[2])):
            multiply(multiply(axis(2,v[2]),axis(1,v[1])),axis(0,v[0]));
    }
    inline Vec3 nativeVector(const Vec3& v) { return {v[0],v[2],v[1]}; }
    inline Matrix reflected(const Matrix& m)
    {
        constexpr unsigned index[3]={0,2,1};
        Matrix out{};
        for(unsigned r=0;r<3;++r) for(unsigned c=0;c<3;++c) out[r*3+c]=m[index[r]*3+index[c]];
        return out;
    }
    inline Matrix nativeRotation(const Vec3& v)
    {
        return multiply(multiply(axis(2,-v[2]),axis(0,-v[0])),axis(1,-v[1]));
    }
    inline Vec3 nativeEuler(const Vec3& source,bool xyz=false)
    {
        const auto m=reflected(sourceRotation(source,xyz));
        const double x=std::asin(std::clamp(m[7],-1.,1.));
        const double c=std::cos(x);
        const double z=std::abs(c)>1e-9?std::atan2(-m[1],m[4]):std::atan2(m[3],m[0]);
        const double y=std::abs(c)>1e-9?std::atan2(-m[6],m[8]):0;
        return {-x*180/Pi,-y*180/Pi,-z*180/Pi};
    }
    inline double cubic(double a,double b,double c,double d,double t)
    {
        const double u=1-t;
        return u*u*u*a+3*u*u*t*b+3*u*t*t*c+t*t*t*d;
    }
    inline double bezier(double a,double b,double rightValue,double leftValue,
        double gap,double rightTime,double leftTime,double t)
    {
        const double x1=std::clamp(rightTime,0.,gap)/gap;
        const double x2=1+std::clamp(leftTime,-gap,0.)/gap;
        double lo=0,hi=1;
        for(unsigned i=0;i<48;++i)
        {
            const double middle=(lo+hi)*.5;
            if(cubic(0,x1,x2,1,middle)<t) lo=middle; else hi=middle;
        }
        return cubic(a,a+rightValue,b+leftValue,b,(lo+hi)*.5);
    }
    inline double catmull(double a,double b,double c,double d,double t)
    {
        return .5*((2*b)+(-a+c)*t+(2*a-5*b+4*c-d)*t*t+(-a+3*b-3*c+d)*t*t*t);
    }
}
