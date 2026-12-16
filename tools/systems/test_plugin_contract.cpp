#include "../../CppProject/Plugins/PluginContract.hpp"
#include <cassert>
#include <set>
#include <string>
#include <tuple>
#include <iostream>
int main()
{
    using namespace MotionForge::Plugins;
    std::set<std::tuple<std::string_view,std::string_view,std::string_view>> names;
    for(const auto& r:ChannelRules)
    {
        assert(r.minimum<=r.maximum);
        assert(!r.name.empty() && !r.target.empty());
        assert(names.emplace(r.target,r.effect,r.name).second);
        assert((r.target=="camera-effect")==!r.effect.empty());
        assert(!r.color || (r.minimum==0 && r.maximum==16777215 && !r.integral));
    }
    assert(names.size()==89);
    assert(std::size(PhysicsRules)==11 && MaxCommands==32 && MaxFrames==128 && MaxChannels==16);
    std::set<std::string_view> physics;
    for(const auto& r:PhysicsRules){assert(physics.insert(r.name).second);assert(r.minimum<=r.maximum);}
    assert(Capabilities.size()==11 && std::size(RenderRules)==23 && std::size(AudioRules)==2 && UiColors.size()==12);
    std::set<std::string_view> render;
    for(const auto& r:RenderRules){assert(render.insert(r.name).second);assert(r.minimum<=r.maximum);}
    std::cout<<render.size()<<" render fields, "<<std::size(AudioRules)<<" audio fields and "<<UiColors.size()<<" palette roles passed\n";
    std::cout<<names.size()<<" native channel rules and "<<physics.size()<<" physics fields passed\n";
}
