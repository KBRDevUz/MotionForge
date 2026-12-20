// Compile the actual terrain header with the legacy Windows macros in scope.
// windows.h defines near/far as empty tokens; plain Linux builds would miss this.
#ifndef near
#define near
#endif
#ifndef far
#define far
#endif
#include "../../CppProject/Cinematic/Terrain.hpp"
#undef near
#undef far
#include <cassert>
#include <fstream>
#include <iostream>
using namespace MotionForge::Cinematic;
int main(int argc,char** argv) {
    int count=0;
    for(int mode=0;mode<3;++mode)for(unsigned seed:{0u,1u,19u,4294967295u})for(int width:{16,48,128}) {
        TerrainOptions p{width,48,10,seed,WorldStyle(mode)};
        auto a=GenerateTerrain(p),b=GenerateTerrain(p);
        assert(a.blocks==b.blocks&&a.trees==b.trees);
        for(int z=0;z<a.length;++z)for(int x=0;x<a.width;++x) {
            assert(a.at(x,0,z)!=0);int surface=0;
            for(int y=0;y<a.height;++y) {
                assert(a.at(x,y,z)<Palette.size());
                if(a.at(x,y,z)==3||a.at(x,y,z)==4)++surface;
            }
            assert(surface==1);
        }
        if(mode!=2)assert(a.trees==0);
        auto raw=Schematic(a),gzip=Gzip(raw);
        assert(gzip.size()>18&&gzip[0]==31&&gzip[1]==139);
        if(argc>1&&mode==2&&width==48&&seed==19) {
            std::ofstream file(argv[1],std::ios::binary);
            file.write(reinterpret_cast<const char*>(gzip.data()),gzip.size());
        }
        ++count;
    }
    auto a=GenerateTerrain({48,48,10,1,WorldStyle::WinterForest});
    auto b=GenerateTerrain({48,48,10,2,WorldStyle::WinterForest});
    assert(a.blocks!=b.blocks&&a.trees>0);
    bool invalid=false;try{GenerateTerrain({10000,16,0,0,WorldStyle::Stage});}catch(...){invalid=true;}assert(invalid);
    std::cout<<count<<" deterministic real schematic generation cases passed; invalid dimensions rejected\n";
}
