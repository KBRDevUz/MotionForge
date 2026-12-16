#include "../../CppProject/Plugins/PluginRuntime.hpp"
#include "../../CppProject/Plugins/PluginRenderOutput.hpp"
#include <cassert>
#include <iostream>
#include <functional>
using namespace MotionForge::PluginRuntime;
int main(){
    int tests=0;
    auto yes=[&](const std::string& lang,const std::string& source,const Context& input,auto verify){
        auto out=run(compile(lang,source),input);verify(out);++tests;
    };
    auto no=[&](const std::string& lang,const std::string& source,const Context& input=Context{}){
        bool caught=false;try{run(compile(lang,source),input);}catch(const std::exception&){caught=true;}assert(caught);++tests;
    };
    yes("js-subset-1","let t=0; while(t<=4){frame(t, t*t);t=t+1;}",{},[](const auto& o){assert(o.frames.size()==5&&o.frames[4][1]==16);});
    yes("mfs-1","push 0\nstore i\nlabel loop\nload i\nload i\npush 2\nmul\nframe 2\nload i\npush 1\nadd\nstore i\nload i\npush 3\nlt\njz done\njump loop\nlabel done\nhalt",{},[](const auto& o){assert(o.frames.size()==3&&o.frames[2][1]==4);});
    yes("js-subset-1","if(present('project.tempo')){set('gamma', clamp(read('project.tempo')/24,0.2,5));}else{set('gamma',1);}",{{"project.tempo",48}},[](const auto& o){assert(o.fields.at("gamma")==2);});
    yes("js-subset-1","if(present('project.tempo')){report(read('project.tempo'));}else{report(0);}",{},[](const auto& o){assert(o.reported&&o.report==0);});
    yes("js-subset-1","let a=2+3*4; if(a===14 && !false){report(a%5);}",{},[](const auto& o){assert(o.report==4);});
    yes("mfs-1","read selected.audio.volume\npush 0.5\nmul\nset volume\nhalt",{{"selected.audio.volume",.8}},[](const auto& o){assert(o.fields.at("volume")==.4);});
    yes("js-subset-1","report(round(sqrt(9)+sin(0)+cos(0)));",{},[](const auto& o){assert(o.report==4);});
    yes("js-subset-1","report(2);return;report(9);",{},[](const auto& o){assert(o.report==2);});
    no("typescript","report(1);");
    no("js-subset-1","eval('x');");
    no("js-subset-1","fetch('https://example.com');");
    no("js-subset-1","let x=process.env;");
    no("js-subset-1","import x from 'y';");
    no("js-subset-1","let x={a:1};");
    no("js-subset-1","let x=[1,2];");
    no("js-subset-1","let x=0; while(true){x=x+1;}");
    no("js-subset-1","report(1/0);");
    no("js-subset-1","report(1%0);");
    no("js-subset-1","report(sqrt(-1));");
    no("js-subset-1","report(read('missing'));");
    no("js-subset-1","report(1e99);");
    no("js-subset-1","report(1000000000000*2);");
    no("js-subset-1","report(clamp(1,2,0));");
    no("js-subset-1","let x=1; let x=2;");
    no("js-subset-1","report(x);");
    no("js-subset-1","frame(1);");
    no("js-subset-1","let i=0; while(i<129){frame(i,1);i=i+1;}");
    no("js-subset-1","let x=1; if(x){");
    no("js-subset-1","report("+std::string(70,'(')+"1"+std::string(70,')')+");");
    no("mfs-1","jump absent");
    no("mfs-1","label loop\njump loop");
    no("mfs-1","push 1\nadd");
    no("mfs-1","set volume");
    no("mfs-1","push 1 2");
    no("mfs-1","label x\nlabel x\nhalt");
    no("mfs-1","read absent");
    no("mfs-1","exec process");
    no("mfs-1","push 1\nframe 19");
    no("mfs-1",std::string(MaxSource+1,'x'));
    std::string stack;for(size_t i=0;i<MaxStack+1;++i)stack+="push 1\n";no("mfs-1",stack+"halt");
    std::string locals;for(size_t i=0;i<MaxLocals+1;++i)locals+="push 1\nstore v"+std::to_string(i)+"\n";no("mfs-1",locals+"halt");
    std::string fields;for(size_t i=0;i<MaxFields+1;++i)fields+="push 1\nset v"+std::to_string(i)+"\n";no("mfs-1",fields+"halt");
    const auto output=run(compile("js-subset-1","set('r.r',0);set('r.b',1);set('b.b',0);set('b.r',1);"),{});
    const auto matrix=colorTransform(output);
    uint8_t rgba[]={20,30,40,125, 240,5,0,0, 123,124,125,255, 9,8,7,6};
    transformRgba(rgba,3,1,16,matrix);
    assert(rgba[0]==40&&rgba[1]==30&&rgba[2]==20&&rgba[3]==125);
    assert(rgba[4]==0&&rgba[5]==5&&rgba[6]==240&&rgba[7]==0);
    assert(rgba[8]==125&&rgba[9]==124&&rgba[10]==123&&rgba[11]==255);
    assert(rgba[12]==9&&rgba[15]==6);++tests;
    uint8_t ident[]={50,100,150,200};transformRgba(ident,1,1,4,ColorTransform{});assert(ident[0]==50&&ident[1]==100&&ident[2]==150&&ident[3]==200);++tests;
    for(const auto& name:{"gamma","r.r","r.bias","arbitrary"}){
        bool caught=false;try{Output o;o.fields[name]=6;colorTransform(o);}catch(const std::exception&){caught=true;}assert(caught);++tests;
    }
    std::cout<<tests<<" runtime compiler, sandbox, budget and render-output checks passed\n";
}
