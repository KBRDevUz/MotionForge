#pragma once
// Original MotionForge bounded, capability-free numeric VM. No filesystem, OS, network,
// native callbacks, object references, heap allocation by scripts or arbitrary host access.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <locale>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace MotionForge::PluginRuntime {
constexpr size_t MaxSource=32768, MaxInstructions=4096, MaxSteps=25000, MaxStack=128,
    MaxLocals=64, MaxFrames=128, MaxFields=32, MaxInputs=384;
inline void check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
inline bool key(std::string_view s) {
    if(s.empty() || s.size()>96 || !((s[0]>='a'&&s[0]<='z')||(s[0]>='A'&&s[0]<='Z')||s[0]=='_'))return false;
    for(char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='_'||c=='-'))return false;
    return true;
}
inline double finite(double v){check(std::isfinite(v)&&std::abs(v)<=1e12,"Runtime numeric limit");return v;}
inline double number(const std::string& s) {
    std::istringstream in(s);in.imbue(std::locale::classic());double v=0;
    in>>std::noskipws>>v;check(!in.fail() && in.eof(),"Invalid runtime number");return finite(v);
}
enum class Op {Push,Read,Present,Load,Store,Add,Sub,Mul,Div,Mod,Neg,Abs,Min,Max,Sin,Cos,Sqrt,
    Floor,Ceil,Round,Clamp,Eq,Ne,Lt,Le,Gt,Ge,Not,And,Or,Pop,Jump,Jz,Set,Frame,Report,Halt};
struct Instruction {Op op; double value=0; std::string name; size_t index=0;};
using Program=std::vector<Instruction>;
struct Output {std::map<std::string,double> fields; std::vector<std::vector<double>> frames; bool reported=false; double report=0;};
using Context=std::map<std::string,double>;
inline const std::map<std::string,Op>& unary() {
    static const std::map<std::string,Op> m{{"neg",Op::Neg},{"abs",Op::Abs},{"sin",Op::Sin},{"cos",Op::Cos},
        {"sqrt",Op::Sqrt},{"floor",Op::Floor},{"ceil",Op::Ceil},{"round",Op::Round},{"not",Op::Not}};return m;
}
inline const std::map<std::string,Op>& binary() {
    static const std::map<std::string,Op> m{{"add",Op::Add},{"sub",Op::Sub},{"mul",Op::Mul},{"div",Op::Div},
        {"mod",Op::Mod},{"min",Op::Min},{"max",Op::Max},{"eq",Op::Eq},{"ne",Op::Ne},{"lt",Op::Lt},{"le",Op::Le},
        {"gt",Op::Gt},{"ge",Op::Ge},{"and",Op::And},{"or",Op::Or}};return m;
}
inline size_t append(Program& p,Op op,double v=0,std::string name={},size_t i=0) {
    check(p.size()<MaxInstructions,"Runtime instruction limit");p.push_back({op,v,std::move(name),i});return p.size()-1;
}
inline Program compileMfs(const std::string& source) {
    check(!source.empty()&&source.size()<=MaxSource,"Runtime source size limit");
    Program p;std::map<std::string,size_t> labels;std::vector<std::pair<size_t,std::string>> jumps;
    std::istringstream in(source);std::string line;
    while(std::getline(in,line)) {
        auto comment=line.find('#');if(comment!=std::string::npos)line.resize(comment);
        std::istringstream row(line);std::string op,arg,extra;if(!(row>>op))continue;
        const bool has=bool(row>>arg);check(!(row>>extra),"Too many MFS operands");
        auto name=[&]{check(has&&key(arg),"Invalid MFS identifier");};
        auto none=[&]{check(!has,"Unexpected MFS operand");};
        if(op=="label"){name();check(labels.size()<MaxInstructions&&labels.emplace(arg,p.size()).second,"Duplicate MFS label");}
        else if(op=="push"){check(has,"Missing MFS number");append(p,Op::Push,number(arg));}
        else if(op=="read"||op=="present"||op=="load"||op=="store"||op=="set"){
            name();append(p,op=="read"?Op::Read:op=="present"?Op::Present:op=="load"?Op::Load:op=="store"?Op::Store:Op::Set,0,arg);
        } else if(op=="jump"||op=="jz"){name();jumps.push_back({append(p,op=="jump"?Op::Jump:Op::Jz),arg});}
        else if(op=="frame"){check(has,"Missing frame width");auto n=number(arg);check(n==std::floor(n)&&n>=2&&n<=17,"Invalid frame width");append(p,Op::Frame,0,{},size_t(n));}
        else if(op=="clamp"||op=="report"||op=="pop"||op=="halt"){
            none();append(p,op=="clamp"?Op::Clamp:op=="report"?Op::Report:op=="pop"?Op::Pop:Op::Halt);
        } else if(auto it=unary().find(op);it!=unary().end()){none();append(p,it->second);}
        else if(auto it=binary().find(op);it!=binary().end()){none();append(p,it->second);}
        else throw std::runtime_error("Unknown MFS instruction: "+op);
    }
    check(!p.empty(),"Empty runtime program");append(p,Op::Halt);
    for(auto& j:jumps){auto it=labels.find(j.second);check(it!=labels.end(),"Unknown MFS label");p[j.first].index=it->second;}
    return p;
}

// Deliberately small JavaScript syntax subset: numeric let/assignment, if/else,
// while, arithmetic, logical operators, read/present and typed output intrinsics.
// Not a JavaScript engine: no objects, arrays, prototype, closures, eval, import or strings except literal keys.
class JsCompiler {
    struct Token {std::string text;enum Kind {End,Id,Num,Str,Symbol} kind;};
    std::vector<Token> tokens;size_t pos=0,depth=0;Program out;
    std::set<std::string> vars;
    const Token& peek() const {return tokens[pos];}
    bool take(const char* s){if(peek().text!=s||peek().kind==Token::Str)return false;++pos;return true;}
    void need(const char* s){check(take(s),"Unexpected JS subset token");}
    Token next(){check(peek().kind!=Token::End,"Unexpected end of JS subset source");return tokens[pos++];}
    std::string id(){auto t=next();check(t.kind==Token::Id&&key(t.text)&&t.text.find_first_of(".-")==std::string::npos,"Expected JS subset identifier");return t.text;}
    std::string literal(){auto t=next();check(t.kind==Token::Str&&key(t.text),"Expected literal host key");return t.text;}
    struct Nest {size_t& n;explicit Nest(size_t& x):n(x){check(++n<=64,"Runtime syntax nesting limit");}~Nest(){--n;}};
    static bool letter(char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_';}
    static bool digit(char c){return c>='0'&&c<='9';}
    void lex(const std::string& s){
        check(!s.empty()&&s.size()<=MaxSource,"Runtime source size limit");
        for(size_t i=0;i<s.size();) {
            const char c=s[i];
            if(c==' '||c=='\t'||c=='\r'||c=='\n'){++i;continue;}
            if(c=='/'&&i+1<s.size()&&s[i+1]=='/'){while(i<s.size()&&s[i]!='\n')++i;continue;}
            size_t start=i;
            if(letter(c)){while(i<s.size()&&(letter(s[i])||digit(s[i])))++i;tokens.push_back({s.substr(start,i-start),Token::Id});}
            else if(digit(c)|| (c=='.'&&i+1<s.size()&&digit(s[i+1]))) {
                while(i<s.size()&&(digit(s[i])||s[i]=='.'))++i;
                if(i<s.size()&&(s[i]=='e'||s[i]=='E')){++i;if(i<s.size()&&(s[i]=='+'||s[i]=='-'))++i;while(i<s.size()&&digit(s[i]))++i;}
                tokens.push_back({s.substr(start,i-start),Token::Num});
            } else if(c=='"'||c=='\''){
                ++i;start=i;while(i<s.size()&&s[i]!=c){check(s[i]!='\\'&&s[i]!='\n'&&s[i]!='\r',"Invalid JS subset string");++i;}
                check(i<s.size(),"Unterminated JS subset string");tokens.push_back({s.substr(start,i-start),Token::Str});++i;
            } else {
                check(std::string("+-*/%<>=!&|(){};,").find(c)!=std::string::npos,"Forbidden JS subset token");
                ++i; if(i<s.size()&&((s[i]=='='&&std::string("<>=!").find(c)!=std::string::npos)||
                      (s[i]==c&&(c=='&'||c=='|'))))++i;
                if(i-start==2&&i<s.size()&&s[i]=='='&&(c=='='||c=='!'))++i;
                tokens.push_back({s.substr(start,i-start),Token::Symbol});
            }
            check(tokens.size()<=MaxInstructions*4,"Token limit");
        }
        tokens.push_back({"",Token::End});
    }
    // Pratt parser; logical operators are numeric, eager (no side-effect expressions).
    static int precedence(const std::string& s){
        if(s=="||")return 1;
        if(s=="&&")return 2;
        if(s=="=="||s=="!="||s=="==="||s=="!==")return 3;
        if(s=="<"||s==">"||s=="<="||s==">=")return 4;
        if(s=="+"||s=="-")return 5;
        if(s=="*"||s=="/"||s=="%")return 6;
        return 0;
    }
    void expression(int min=1) {
        Nest guard(depth);
        if(take("-")){expression(7);append(out,Op::Neg);}
        else if(take("!")){expression(7);append(out,Op::Not);}
        else if(take("(")){expression();need(")");}
        else {
            const auto t=next();
            if(t.kind==Token::Num)append(out,Op::Push,number(t.text));
            else if(t.kind==Token::Id) {
                if(t.text=="true"||t.text=="false")append(out,Op::Push,t.text=="true"?1:0);
                else if(take("(")){
                    if(t.text=="read"||t.text=="present"){const auto name=literal();need(")");append(out,t.text=="read"?Op::Read:Op::Present,0,name);}
                    else if(t.text=="clamp"){expression();need(",");expression();need(",");expression();need(")");append(out,Op::Clamp);}
                    else if(auto it=unary().find(t.text);it!=unary().end()){expression();need(")");append(out,it->second);}
                    else if(t.text=="min"||t.text=="max"){expression();need(",");expression();need(")");append(out,t.text=="min"?Op::Min:Op::Max);}
                    else throw std::runtime_error("Unknown JS subset intrinsic");
                } else {check(vars.count(t.text)!=0,"Unknown JS subset variable");append(out,Op::Load,0,t.text);}
            } else throw std::runtime_error("Expected numeric expression");
        }
        static const std::map<std::string,Op> ops{{"+",Op::Add},{"-",Op::Sub},{"*",Op::Mul},{"/",Op::Div},{"%",Op::Mod},
          {"==",Op::Eq},{"===",Op::Eq},{"!=",Op::Ne},{"!==",Op::Ne},{"<",Op::Lt},{"<=",Op::Le},{">",Op::Gt},{">=",Op::Ge},{"&&",Op::And},{"||",Op::Or}};
        for(;;){const auto tok=peek();const int prec=tok.kind==Token::Symbol?precedence(tok.text):0;if(prec<min)break;
            ++pos;expression(prec+1);append(out,ops.at(tok.text));}
    }
    void block(){Nest guard(depth);need("{");while(!take("}")){check(peek().kind!=Token::End,"Unclosed JS subset block");statement();}}
    void statement(){
        Nest guard(depth);
        if(take("let")){
            const auto n=id();check(vars.size()<MaxLocals&&vars.insert(n).second,"Duplicate or excess JS subset variable");
            need("=");expression();need(";");append(out,Op::Store,0,n);
        } else if(take("if")){
            need("(");expression();need(")");const auto branch=append(out,Op::Jz);block();
            if(take("else")){const auto end=append(out,Op::Jump);out[branch].index=out.size();block();out[end].index=out.size();}
            else out[branch].index=out.size();
        } else if(take("while")){
            auto start=out.size();need("(");expression();need(")");const auto branch=append(out,Op::Jz);block();append(out,Op::Jump,0,{},start);out[branch].index=out.size();
        } else if(take("return")){need(";");append(out,Op::Halt);}
        else {
            const auto n=id();
            if(n=="set"){need("(");const auto field=literal();need(",");expression();need(")");need(";");append(out,Op::Set,0,field);}
            else if(n=="frame"){need("(");size_t count=1;expression();while(take(",")){check(++count<=17,"Runtime frame width");expression();}need(")");need(";");check(count>=2,"Runtime frame width");append(out,Op::Frame,0,{},count);}
            else if(n=="report"){need("(");expression();need(")");need(";");append(out,Op::Report);}
            else {check(vars.count(n)!=0,"Unknown JS subset statement");need("=");expression();need(";");append(out,Op::Store,0,n);}
        }
    }
public:
    Program compile(const std::string& source){lex(source);while(peek().kind!=Token::End)statement();check(!out.empty(),"Empty runtime program");append(out,Op::Halt);return out;}
};
inline Program compile(const std::string& language,const std::string& source){
    if(language=="mfs-1")return compileMfs(source);
    if(language=="js-subset-1")return JsCompiler{}.compile(source);
    throw std::runtime_error("Unsupported runtime language");
}
inline Output run(const Program& program,const Context& input) {
    check(!program.empty()&&program.size()<=MaxInstructions&&input.size()<=MaxInputs,"Invalid runtime bounds");
    std::vector<double> stack;stack.reserve(MaxStack);std::map<std::string,double> locals;Output out;
    auto push=[&](double v){check(stack.size()<MaxStack,"Runtime stack limit");stack.push_back(finite(v));};
    auto pop=[&](){check(!stack.empty(),"Runtime stack underflow");auto v=stack.back();stack.pop_back();return v;};
    size_t pc=0,steps=0;
    while(pc<program.size()){
        check(++steps<=MaxSteps,"Runtime instruction budget exceeded");const auto& ins=program[pc++];
        switch(ins.op){
        case Op::Push:push(ins.value);break;
        case Op::Read:{auto it=input.find(ins.name);check(it!=input.end(),"Missing runtime input");push(it->second);break;}
        case Op::Present:push(input.count(ins.name)?1:0);break;
        case Op::Load:{auto it=locals.find(ins.name);check(it!=locals.end(),"Uninitialized runtime variable");push(it->second);break;}
        case Op::Store:check(locals.count(ins.name)||locals.size()<MaxLocals,"Runtime local limit");locals[ins.name]=pop();break;
        case Op::Set:check(out.fields.count(ins.name)||out.fields.size()<MaxFields,"Runtime field output limit");out.fields[ins.name]=pop();break;
        case Op::Frame:{check(ins.index>=2&&ins.index<=17&&out.frames.size()<MaxFrames,"Runtime frame output limit");
            std::vector<double> values(ins.index);for(size_t i=ins.index;i>0;--i)values[i-1]=pop();out.frames.push_back(std::move(values));break;}
        case Op::Report:out.report=pop();out.reported=true;break;
        case Op::Pop:(void)pop();break;
        case Op::Jump:check(ins.index<program.size(),"Invalid runtime jump");pc=ins.index;break;
        case Op::Jz:{const auto v=pop();check(ins.index<program.size(),"Invalid runtime jump");if(v==0)pc=ins.index;break;}
        case Op::Halt:return out;
        case Op::Neg:push(-pop());break;case Op::Abs:push(std::abs(pop()));break;
        case Op::Sin:push(std::sin(pop()));break;case Op::Cos:push(std::cos(pop()));break;
        case Op::Sqrt:push(std::sqrt(pop()));break;case Op::Floor:push(std::floor(pop()));break;
        case Op::Ceil:push(std::ceil(pop()));break;case Op::Round:push(std::round(pop()));break;case Op::Not:push(pop()==0);break;
        case Op::Clamp:{auto hi=pop(),lo=pop(),v=pop();check(lo<=hi,"Invalid runtime clamp");push(std::clamp(v,lo,hi));break;}
        default:{const auto b=pop(),a=pop();double v=0;
            switch(ins.op){
            case Op::Add:v=a+b;break;case Op::Sub:v=a-b;break;case Op::Mul:v=a*b;break;
            case Op::Div:check(b!=0,"Runtime divide by zero");v=a/b;break;
            case Op::Mod:check(b!=0,"Runtime divide by zero");v=std::fmod(a,b);break;
            case Op::Min:v=std::min(a,b);break;case Op::Max:v=std::max(a,b);break;
            case Op::Eq:v=a==b;break;case Op::Ne:v=a!=b;break;case Op::Lt:v=a<b;break;case Op::Le:v=a<=b;break;
            case Op::Gt:v=a>b;break;case Op::Ge:v=a>=b;break;case Op::And:v=a!=0&&b!=0;break;case Op::Or:v=a!=0||b!=0;break;
            default:throw std::runtime_error("Unknown runtime opcode");
            }push(v);break;}
        }
    }
    throw std::runtime_error("Runtime program did not terminate");
}
} // namespace MotionForge::PluginRuntime
