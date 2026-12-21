#include "../../CppProject/Prisma/PrismaSkinBinding.hpp"
#include "../../CppProject/Render/MeshSkin.hpp"
#include <cassert>
#include <iostream>
using namespace MotionForge::Prisma;
int main(){
    TransformMatrix identity={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    auto distinct=identity;distinct[12]=5;
    auto mirrored=identity;mirrored[0]=-1;
    assert(usableInverseBind(identity)&&usableInverseBind(mirrored));
    auto singular=identity;singular[0]=0;assert(!usableInverseBind(singular));
    auto near=identity;near[4]=1;near[5]=1e-12;assert(!usableInverseBind(near));
    auto binding=canonicalSkinBinding({"A","A","B","A"},{identity,identity,mirrored,distinct});
    assert(binding.joints.size()==3&&binding.merged==1&&binding.distinctDuplicates==1);
    assert((binding.remap==std::vector<std::size_t>{0,0,1,2}));
    const auto weights=canonicalSkinWeights({0,1,2,3},{.1,.2,.3,.2},binding);
    assert(weights.size()==3&&std::abs(weights[0].second-.375)<1e-10&&std::abs(weights[1].second-.375)<1e-10&&std::abs(weights[2].second-.25)<1e-10);
    assert(canonicalSkinWeights({-1,-1,-1,-1},{0,0,0,0},binding).empty());
    // Canonicalization must not alter actual skinned geometry even
    // when a single joint has a genuinely different inverse bind slot.
    using namespace MotionForge::MeshSkin;
    const std::vector<Matrix> sourceMatrices={identity,identity,mirrored,distinct};
    const Influence sourceInfluences[]={{0,.1},{1,.2},{2,.3},{3,.2}};
    std::vector<Influence> canonical;
    for(auto [joint,w]:weights)canonical.push_back({joint,w});
    Point p{1,2,3},before,after;
    assert(deformPosition(p,sourceInfluences,4,sourceMatrices,before));
    assert(deformPosition(p,canonical.data(),canonical.size(),binding.matrices,after));
    for(int i=0;i<3;i++)assert(std::abs(before[i]-after[i])<1e-10);
    bool invalid=false;try{canonicalSkinBinding({"A"},{singular});}catch(const std::invalid_argument&){invalid=true;}assert(invalid);
    std::cout<<"PASS: inverse-bind validation, duplicate slot canonicalization, separate distinct binds and normalized skin weights\n";
}
