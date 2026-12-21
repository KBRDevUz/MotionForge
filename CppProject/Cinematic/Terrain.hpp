#pragma once

// Original, deterministic terrain authoring. Sponge schematic v2 is used
// as the transfer format so the existing native scenery importer owns the
// resulting scene and its texture/resource pack resolution.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>
#include <zlib.h>

namespace MotionForge::Cinematic
{
    enum class WorldStyle { Stage = 0, Hills = 1, WinterForest = 2 };
    struct TerrainOptions {
        int width = 48, length = 48, amplitude = 6;
        std::uint32_t seed = 1;
        WorldStyle style = WorldStyle::WinterForest;
    };
    struct Terrain {
        int width = 0, length = 0, height = 0, trees = 0;
        // Schematic order: x + z*Width + y*Width*Length (Minecraft y is up).
        std::vector<std::uint8_t> blocks;
        std::size_t index(int x,int y,int z) const {
            return std::size_t(x) + std::size_t(z)*width + std::size_t(y)*width*length;
        }
        std::uint8_t at(int x,int y,int z) const {
            return blocks.at(index(x,y,z));
        }
    };
    inline const std::array<const char*,7> Palette = {
        "minecraft:air","minecraft:stone","minecraft:dirt","minecraft:grass_block[snowy=false]",
        "minecraft:snow_block","minecraft:spruce_log[axis=y]","minecraft:spruce_leaves[distance=1,persistent=true,waterlogged=false]"
    };
    inline std::uint32_t Mix(std::uint32_t a) {
        a ^= a >> 16; a *= 0x7feb352du; a ^= a >> 15; a *= 0x846ca68bu; return a ^ (a >> 16);
    }
    inline double Random(std::uint32_t seed,int x,int z,std::uint32_t stream) {
        return double(Mix(seed ^ Mix(std::uint32_t(x)*0x9e3779b9u) ^ Mix(std::uint32_t(z)*0x85ebca6bu) ^ Mix(stream))) / 4294967296.0;
    }
    inline double Noise(std::uint32_t seed,double x,double z,std::uint32_t stream) {
        int ix=int(std::floor(x)),iz=int(std::floor(z));
        double u=x-ix,v=z-iz; u=u*u*(3-2*u); v=v*v*(3-2*v);
        auto a=Random(seed,ix,iz,stream),b=Random(seed,ix+1,iz,stream);
        auto c=Random(seed,ix,iz+1,stream),d=Random(seed,ix+1,iz+1,stream);
        return (a+(b-a)*u)*(1-v)+(c+(d-c)*u)*v;
    }
    inline Terrain GenerateTerrain(const TerrainOptions& opt) {
        if(opt.width<16||opt.width>128||opt.length<16||opt.length>128||
           opt.amplitude<0||opt.amplitude>20||int(opt.style)<0||int(opt.style)>2)
            throw std::invalid_argument("Terrain dimensions, elevation or style are outside supported limits.");
        Terrain t;
        t.width=opt.width;t.length=opt.length;
        t.height=opt.style==WorldStyle::Stage?4:opt.amplitude+20;
        t.blocks.assign(std::size_t(t.width)*t.length*t.height,0);
        std::vector<int> surfaces(std::size_t(t.width)*t.length);
        const auto set=[&](int x,int y,int z,std::uint8_t value,bool airOnly=false){
            if(x<0||z<0||y<0||x>=t.width||z>=t.length||y>=t.height)return;
            auto& b=t.blocks[t.index(x,y,z)];
            if(!airOnly||b==0)b=value;
        };
        for(int z=0;z<t.length;++z)for(int x=0;x<t.width;++x) {
            const double n=.68*Noise(opt.seed,x/24.,z/24.,11)+.32*Noise(opt.seed,x/8.,z/8.,23);
            const int y=opt.style==WorldStyle::Stage?2:3+int(std::lround(opt.amplitude*n));
            surfaces[x+z*t.width]=y;
            for(int h=0;h<=y;++h)
                set(x,h,z,h==y?(opt.style==WorldStyle::WinterForest?4:3):(h>=y-2?2:1));
        }
        if(opt.style==WorldStyle::WinterForest) {
            // Stable, jittered forest cells with 7-block minimum separation.
            std::vector<std::array<int,2>> trees;
            for(int cz=0;cz<t.length;cz+=9)for(int cx=0;cx<t.width;cx+=9) {
                int x=cx+2+int(Random(opt.seed,cx,cz,41)*5);
                int z=cz+2+int(Random(opt.seed,cx,cz,42)*5);
                if(x<3||z<3||x>=t.width-3||z>=t.length-3||Random(opt.seed,cx,cz,43)<.27)continue;
                bool tooCloseToExistingTree=false;
                for(const auto& p:trees)if((p[0]-x)*(p[0]-x)+(p[1]-z)*(p[1]-z)<49){tooCloseToExistingTree=true;break;}
                if(tooCloseToExistingTree)continue;
                int base=surfaces[x+z*t.width]+1;
                int trunk=5+int(Random(opt.seed,x,z,44)*4);
                // Individual genuine log and leaf blocks, not a baked mesh.
                for(int y=0;y<trunk;++y)set(x,base+y,z,5);
                for(int y=2;y<=trunk;++y) {
                    const int radius=y>=trunk-1?1:(y%2==0?2:1);
                    for(int dz=-radius;dz<=radius;++dz)for(int dx=-radius;dx<=radius;++dx) {
                        if(std::abs(dx)+std::abs(dz)>radius+1)continue;
                        set(x+dx,base+y,z+dz,6,true);
                    }
                }
                set(x,base+trunk+1,z,6,true);
                trees.push_back({x,z});++t.trees;
            }
        }
        return t;
    }
    // Minimal standard big-endian NBT serializer; the palette uses single-byte
    // VarInts. No generated scripts or executable content are included.
    inline void U16(std::vector<std::uint8_t>& b,std::uint16_t v){b.push_back(v>>8);b.push_back(v&255);}
    inline void U32(std::vector<std::uint8_t>& b,std::uint32_t v){for(int s=24;s>=0;s-=8)b.push_back((v>>s)&255);}
    inline void String(std::vector<std::uint8_t>& b,const std::string& s){
        if(s.size()>65535)throw std::invalid_argument("NBT string too long.");
        U16(b,std::uint16_t(s.size()));b.insert(b.end(),s.begin(),s.end());
    }
    inline void Tag(std::vector<std::uint8_t>& b,std::uint8_t type,const std::string& name){b.push_back(type);String(b,name);}
    inline std::vector<std::uint8_t> Schematic(const Terrain& t) {
        if(t.width<1||t.length<1||t.height<1||t.width>128||t.length>128||t.height>40||
           t.blocks.size()!=std::size_t(t.width)*t.length*t.height||
           std::any_of(t.blocks.begin(),t.blocks.end(),[](auto v){return v>=Palette.size();}))
            throw std::invalid_argument("Invalid terrain palette or size.");
        std::vector<std::uint8_t> b; b.reserve(t.blocks.size()+512);
        Tag(b,10,"Schematic");
        Tag(b,3,"Version");U32(b,2);
        Tag(b,3,"DataVersion");U32(b,3465); // Current block IDs are also valid in older flattened palettes
        Tag(b,2,"Width");U16(b,t.width);
        Tag(b,2,"Length");U16(b,t.length);
        Tag(b,2,"Height");U16(b,t.height);
        Tag(b,11,"Offset");U32(b,3);U32(b,0);U32(b,0);U32(b,0);
        Tag(b,3,"PaletteMax");U32(b,Palette.size());
        Tag(b,10,"Palette");
        for(std::size_t i=0;i<Palette.size();++i){Tag(b,3,Palette[i]);U32(b,std::uint32_t(i));}
        b.push_back(0);
        Tag(b,7,"BlockData");U32(b,std::uint32_t(t.blocks.size()));b.insert(b.end(),t.blocks.begin(),t.blocks.end());
        Tag(b,9,"BlockEntities");b.push_back(10);U32(b,0);
        Tag(b,9,"Entities");b.push_back(10);U32(b,0);
        b.push_back(0);
        return b;
    }
    inline std::vector<std::uint8_t> Gzip(const std::vector<std::uint8_t>& b) {
        z_stream z{};
        if(deflateInit2(&z,Z_BEST_SPEED,Z_DEFLATED,15+16,8,Z_DEFAULT_STRATEGY)!=Z_OK)
            throw std::runtime_error("Unable to initialize schematic compression.");
        std::vector<std::uint8_t> out(deflateBound(&z,uLong(b.size())));
        z.next_in=const_cast<Bytef*>(b.data());z.avail_in=uInt(b.size());
        z.next_out=out.data();z.avail_out=uInt(out.size());
        const int status=deflate(&z,Z_FINISH);const auto size=z.total_out;
        deflateEnd(&z);
        if(status!=Z_STREAM_END)throw std::runtime_error("Schematic compression failed.");
        out.resize(size);return out;
    }
}
