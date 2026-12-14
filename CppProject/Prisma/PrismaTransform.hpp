#pragma once
#include <array>
#include <cmath>

namespace MotionForge::Prisma
{
    using TransformMatrix=std::array<double,16>;

    // Column-major matrices. C maps Unity/Prisma Y-up units to native Z-up blocks
    inline TransformMatrix nativeBindMatrix(const TransformMatrix& source)
    {
        constexpr unsigned axis[4]={0,2,1,3};
        TransformMatrix out{};
        for(unsigned column=0;column<4;++column)
            for(unsigned row=0;row<4;++row)
                out[column*4+row]=source[axis[column]*4+axis[row]]*
                    (row<3?16.:1.)/(column<3?16.:1.);
        return out;
    }
    inline std::array<double,3> nativePosition(const std::array<double,3>& source)
    {
        return {source[0]*16,source[2]*16,source[1]*16};
    }
    inline std::array<double,3> nativeScale(const std::array<double,3>& source)
    {
        return {source[0],source[2],source[1]};
    }
    inline std::array<double,3> nativeEuler(const std::array<double,3>& source)
    {
        // Source Ry(y)Rx(x)Rz(z), reflected through C, becomes the native
        // Rz(-rz)Rx(-rx)Ry(-ry). The swap already supplies the handedness change
        return {source[0],source[2],source[1]};
    }
}
