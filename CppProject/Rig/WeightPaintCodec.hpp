#pragma once
// Versioned, bounded binary skin override. The engine binds this to the
// immutable source mesh fingerprint before consuming any edited weights.
// Four 16-bit joint/weight pairs per corner, with an exact 65535 total.
#include "WeightPaintCore.hpp"
#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace MotionForge::WeightPaint
{
using Bytes = std::vector<std::uint8_t>;
constexpr std::size_t EncodedCornerBytes = 17;
constexpr std::size_t EncodedHeaderBytes = 12;
constexpr std::uint32_t WeightUnit = 65535;

inline void append16(Bytes& out,std::uint32_t number)
{
    out.push_back(static_cast<std::uint8_t>(number));
    out.push_back(static_cast<std::uint8_t>(number >> 8));
}
inline void append32(Bytes& out,std::uint32_t number)
{
    append16(out,number & 65535u);
    append16(out,number >> 16);
}
inline std::uint32_t read16(const std::uint8_t* input)
{
    return static_cast<std::uint32_t>(input[0]) |
        (static_cast<std::uint32_t>(input[1]) << 8);
}
inline std::uint32_t read32(const std::uint8_t* input)
{
    return read16(input) | (read16(input+2) << 16);
}

// Deterministic largest-remainder quantization. Distributes rounding error
// without changing the total and never creates a fifth influence.
inline std::vector<std::pair<std::size_t,std::uint32_t>> quantize(const Row& input,std::size_t bones)
{
    const Row row=normalize(input,bones);
    std::vector<std::pair<std::size_t,std::uint32_t>> result;
    if(row.empty()) return result;
    std::array<double,4> remainder{};
    std::uint32_t assigned=0;
    for(std::size_t i=0;i<row.size();++i)
    {
        const double exact=std::clamp(row[i].weight,0.,1.)*WeightUnit;
        const auto base=static_cast<std::uint32_t>(std::floor(exact));
        result.emplace_back(row[i].bone,base);
        remainder[i]=exact-base;
        assigned+=base;
    }
    Rig::check(assigned<=WeightUnit,"Weight quantization overflow");
    while(assigned<WeightUnit)
    {
        std::size_t best=0;
        for(std::size_t i=1;i<result.size();++i)
            if(remainder[i]>remainder[best]) best=i;
        ++result[best].second;
        remainder[best]=-1;
        ++assigned;
    }
    result.erase(std::remove_if(result.begin(),result.end(),[](const auto& value){return value.second==0;}),result.end());
    return result;
}

inline Bytes encodeWeights(const Rows& rows,std::size_t bones)
{
    Rig::check(bones>0&&bones<=BoneLimit,"Invalid override bone count");
    Rig::check(rows.size()>=3&&rows.size()<=CornerLimit&&rows.size()%3==0,"Invalid override corner count");
    Bytes out;
    out.reserve(EncodedHeaderBytes+EncodedCornerBytes*rows.size());
    out.insert(out.end(),{'M','F','W','1'});
    append32(out,static_cast<std::uint32_t>(rows.size()));
    append32(out,static_cast<std::uint32_t>(bones));
    for(const auto& row:rows)
    {
        const auto values=quantize(row,bones);
        out.push_back(static_cast<std::uint8_t>(values.size()));
        for(std::size_t i=0;i<4;++i)
        {
            append16(out,i<values.size()?static_cast<std::uint32_t>(values[i].first):0);
            append16(out,i<values.size()?values[i].second:0);
        }
    }
    return out;
}

inline Rows decodeWeights(const Bytes& data,std::size_t corners,std::size_t bones)
{
    Rig::check(corners>=3&&corners<=CornerLimit&&corners%3==0&&bones>0&&bones<=BoneLimit,"Invalid expected skin dimensions");
    Rig::check(data.size()==EncodedHeaderBytes+EncodedCornerBytes*corners,"Invalid weight override length");
    Rig::check(std::memcmp(data.data(),"MFW1",4)==0,"Unsupported weight override version");
    Rig::check(read32(data.data()+4)==corners&&read32(data.data()+8)==bones,"Weight override belongs to another mesh");
    Rows rows;
    rows.reserve(corners);
    for(std::size_t i=0;i<corners;++i)
    {
        const auto* cursor=data.data()+EncodedHeaderBytes+EncodedCornerBytes*i;
        const auto count=cursor[0];
        Rig::check(count<=4,"Invalid influence count");
        Row row;
        std::array<std::uint32_t,4> seen{};
        std::uint32_t total=0;
        for(std::size_t j=0;j<4;++j)
        {
            const auto bone=read16(cursor+1+j*4);
            const auto amount=read16(cursor+3+j*4);
            if(j>=count)
            {
                Rig::check(bone==0&&amount==0,"Unexpected unused influence data");
                continue;
            }
            Rig::check(bone<bones&&amount!=0,"Invalid encoded influence");
            for(std::size_t k=0;k<j;++k) Rig::check(seen[k]!=bone,"Duplicate encoded influence");
            seen[j]=bone;
            total+=amount;
            row.push_back({bone,static_cast<double>(amount)/WeightUnit});
        }
        Rig::check(total==(count?WeightUnit:0),"Invalid encoded weight sum");
        rows.push_back(std::move(row));
    }
    return rows;
}
}
