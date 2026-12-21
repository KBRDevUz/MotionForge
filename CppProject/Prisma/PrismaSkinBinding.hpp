#pragma once
#include "PrismaTransform.hpp"
#include <algorithm>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace MotionForge::Prisma {
inline bool usableInverseBind(const TransformMatrix& m){
    for(double v:m)if(!std::isfinite(v))return false;
    if(std::abs(m[3])>1e-5||std::abs(m[7])>1e-5||std::abs(m[11])>1e-5||std::abs(m[15]-1)>1e-5)return false;
    const double det=m[0]*(m[5]*m[10]-m[6]*m[9])-m[4]*(m[1]*m[10]-m[2]*m[9])+m[8]*(m[1]*m[6]-m[2]*m[5]);
    const double scale=std::hypot(m[0],m[1],m[2])*std::hypot(m[4],m[5],m[6])*std::hypot(m[8],m[9],m[10]);
    return std::isfinite(det)&&std::isfinite(scale)&&scale>0&&std::abs(det)>scale*1e-9;
}
struct SkinBinding{
    std::vector<std::string> joints;
    std::vector<TransformMatrix> matrices;
    std::vector<std::size_t> remap;
    unsigned merged=0,distinctDuplicates=0;
};
inline SkinBinding canonicalSkinBinding(const std::vector<std::string>& ids,const std::vector<TransformMatrix>& binds){
    if(ids.empty()||ids.size()!=binds.size()||ids.size()>4096)throw std::invalid_argument("Incompatible inverse bind count");
    SkinBinding out;
    std::map<std::string,std::vector<std::size_t>> seen;
    for(std::size_t i=0;i<ids.size();++i){
        if(ids[i].empty()||!usableInverseBind(binds[i]))throw std::invalid_argument("Missing joint or singular inverse bind");
        auto& candidates=seen[ids[i]];
        auto same=std::find_if(candidates.begin(),candidates.end(),[&](std::size_t j){
            // Only merge mathematically identical references. Different
            // rest transforms of the same joint are valid deformation inputs.
            return out.matrices[j]==binds[i];
        });
        if(same!=candidates.end()){out.remap.push_back(*same);++out.merged;continue;}
        if(!candidates.empty())++out.distinctDuplicates;
        const auto j=out.joints.size();candidates.push_back(j);out.remap.push_back(j);
        out.joints.push_back(ids[i]);out.matrices.push_back(binds[i]);
    }
    return out;
}
inline std::vector<std::pair<std::size_t,double>> canonicalSkinWeights(
    const std::array<int,4>& indices,const std::array<double,4>& weights,const SkinBinding& bind){
    std::map<std::size_t,double> merged;
    double sum=0;
    for(unsigned i=0;i<4;++i){
        const double w=weights[i];
        if(!std::isfinite(w)||w<0||w>1.00001)throw std::invalid_argument("Invalid source skin weight");
        if(w==0)continue;
        if(indices[i]<0||std::size_t(indices[i])>=bind.remap.size())throw std::invalid_argument("Invalid source joint index");
        merged[bind.remap[indices[i]]]+=w;sum+=w;
    }
    std::vector<std::pair<std::size_t,double>> out;
    if(sum>0)for(auto [joint,weight]:merged)out.emplace_back(joint,weight/sum);
    return out;
}
}
