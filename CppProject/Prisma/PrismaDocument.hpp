#pragma once

// Native Prisma3D MessagePack document reader
#include <cstdint>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>
#include <limits>
#include <utility>
#include <cstring>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <locale>
#include <set>

namespace MotionForge::Prisma
{
    using Bytes = std::vector<std::uint8_t>;
    enum class Kind { Project, Object, Clip };
    struct ObjectRecord
    {
        std::string id, name, parent, position, rotation, scale;
        std::vector<std::string> components;
        std::size_t offset = 0, size = 0;
    };
    struct Document
    {
        bool modern = false;
        std::vector<ObjectRecord> objects;
        std::size_t materials = 0, meshes = 0, clipGroups = 0, trailingRecords = 0;
    };
    struct Token
    {
        enum Type { Scalar, Nil, String, Integer, Array, Map, Boolean, Float, Binary, Extension } type = Scalar;
        std::size_t start = 0, payload = 0, end = 0;
        std::uint64_t count = 0, integer = 0;
        bool signedInteger = false;
        int extensionType = 0;
    };
    class Reader
    {
        const Bytes& bytes;
        std::size_t pos = 4;
        std::uint64_t budget = 32000000;
        struct PositionGuard
        {
            std::size_t& position;
            std::size_t original;
            explicit PositionGuard(std::size_t& p):position(p),original(p) {}
            ~PositionGuard() { position=original; }
        };
        std::uint8_t byte()
        {
            if (pos >= bytes.size()) throw std::runtime_error("Truncated MessagePack");
            return bytes[pos++];
        }
        std::uint64_t number(unsigned n)
        {
            std::uint64_t v = 0;
            while (n--) v = (v << 8) | byte();
            return v;
        }
        void advance(std::uint64_t n)
        {
            if (n > bytes.size() - pos) throw std::runtime_error("Truncated payload");
            pos += static_cast<std::size_t>(n);
        }
        Token scan(unsigned depth)
        {
            if (depth > 96 || !budget) throw std::runtime_error("MessagePack complexity limit");
            --budget;
            Token t; t.start = pos;
            const auto tag = byte();
            if (tag <= 0x7f) { t.type = Token::Integer; t.integer = tag; }
            else if (tag >= 0xe0) { t.type = Token::Integer; t.integer = static_cast<std::uint64_t>(static_cast<std::int64_t>(tag) - 256); t.signedInteger = true; }
            else if ((tag & 0xf0) == 0x90) { t.type = Token::Array; t.count = tag & 15; }
            else if ((tag & 0xf0) == 0x80) { t.type = Token::Map; t.count = tag & 15; }
            else if ((tag & 0xe0) == 0xa0) { t.type = Token::String; t.count = tag & 31; }
            else switch (tag)
            {
                case 0xc0: t.type = Token::Nil; break;
                case 0xc2: case 0xc3: t.type = Token::Boolean; t.integer = tag==0xc3; break;
                case 0xc4: case 0xc5: case 0xc6:
                    t.type = Token::Binary; t.count = number(1u << (tag-0xc4)); break;
                case 0xc7: case 0xc8: case 0xc9:
                {
                    t.type = Token::Extension; t.count = number(1u << (tag-0xc7));
                    const auto type=byte(); t.extensionType=type<128 ? type : int(type)-256;
                    break;
                }
                case 0xca: t.type = Token::Float; advance(4); break;
                case 0xcb: t.type = Token::Float; advance(8); break;
                case 0xcc: case 0xcd: case 0xce: case 0xcf:
                    t.type = Token::Integer; t.integer = number(1u << (tag-0xcc)); break;
                case 0xd0: case 0xd1: case 0xd2: case 0xd3:
                {
                    const unsigned n = 1u << (tag-0xd0);
                    t.type = Token::Integer; t.signedInteger = true; t.integer = number(n);
                    if (n < 8 && (t.integer & (std::uint64_t(1) << (8*n-1))))
                        t.integer |= (~std::uint64_t(0)) << (8*n);
                    break;
                }
                case 0xd4: case 0xd5: case 0xd6: case 0xd7: case 0xd8:
                {
                    t.type = Token::Extension; t.count = 1u << (tag-0xd4);
                    const auto type=byte(); t.extensionType=type<128 ? type : int(type)-256;
                    break;
                }
                case 0xd9: case 0xda: case 0xdb:
                    t.type = Token::String; t.count = number(1u << (tag-0xd9)); break;
                case 0xdc: case 0xdd: t.type = Token::Array; t.count = number(tag==0xdc ? 2 : 4); break;
                case 0xde: case 0xdf: t.type = Token::Map; t.count = number(tag==0xde ? 2 : 4); break;
                default: throw std::runtime_error("Invalid MessagePack tag");
            }
            t.payload = pos;
            if (t.type==Token::String || t.type==Token::Binary || t.type==Token::Extension) advance(t.count);
            if (t.type==Token::Array || t.type==Token::Map)
            {
                const auto n = t.count * (t.type==Token::Map ? 2 : 1);
                if (n > budget || n > bytes.size()-pos) throw std::runtime_error("Invalid container length");
                for (std::uint64_t i=0; i<n; ++i) scan(depth+1);
            }
            t.end = pos;
            return t;
        }
        void check(const Token& t) const
        {
            if (t.start<4 || t.start>=t.end || t.payload<t.start || t.payload>t.end || t.end>bytes.size())
                throw std::runtime_error("Invalid token bounds");
        }
        static std::string numberText(double v)
        {
            if (std::isnan(v)) return "NaN";
            if (std::isinf(v)) return v<0 ? "-Infinity" : "Infinity";
            std::ostringstream stream;
            stream.imbue(std::locale::classic());
            stream << std::setprecision(std::numeric_limits<double>::max_digits10) << v;
            return stream.str();
        }
        static void append(std::string& out,const std::string& s,std::size_t limit)
        {
            if (out.size()>limit || s.size()>limit-out.size()) throw std::runtime_error("JSON preservation budget exceeded");
            out+=s;
        }
        static void quote(std::string& out,const std::string& s,std::size_t limit)
        {
            append(out,"\"",limit);
            static const char hex[]="0123456789abcdef";
            for (unsigned char c:s)
            {
                if (c=='"' || c=='\\') { append(out,"\\",limit); append(out,std::string(1,static_cast<char>(c)),limit); }
                else if (c<32)
                {
                    std::string escaped="\\u00";
                    escaped+=hex[c>>4]; escaped+=hex[c&15]; append(out,escaped,limit);
                }
                else append(out,std::string(1,static_cast<char>(c)),limit);
            }
            append(out,"\"",limit);
        }
        void jsonValue(const Token& t,std::string& out,std::size_t limit,unsigned depth)
        {
            if (depth>96) throw std::runtime_error("JSON preservation depth exceeded");
            check(t);
            switch (t.type)
            {
                case Token::Nil: append(out,"null",limit); break;
                case Token::String: quote(out,value(t),limit); break;
                case Token::Integer: append(out,value(t),limit); break;
                case Token::Boolean: append(out,t.integer ? "true" : "false",limit); break;
                case Token::Float:
                {
                    const double v=numeric(t,false);
                    if (std::isfinite(v)) append(out,numberText(v),limit);
                    else { append(out,"{\"$number\":",limit); quote(out,numberText(v),limit); append(out,"}",limit); }
                    break;
                }
                case Token::Array:
                {
                    append(out,"[",limit);
                    bool comma=false;
                    for (const auto& item:fields(t))
                    {
                        if (comma) append(out,",",limit);
                        comma=true; jsonValue(item,out,limit,depth+1);
                    }
                    append(out,"]",limit);
                    break;
                }
                case Token::Map:
                {
                    const auto items=pairs(t);
                    std::set<std::string> keys;
                    bool object=true;
                    for (const auto& item:items)
                        if (item.first.type!=Token::String || !keys.insert(value(item.first)).second) { object=false; break; }
                    // Non-string or duplicate keys remain an ordered pair list instead of being lost
                    append(out,object ? "{" : "{\"$map\":[",limit);
                    bool comma=false;
                    for (const auto& item:items)
                    {
                        if (comma) append(out,",",limit);
                        comma=true;
                        if (!object) append(out,"[",limit);
                        jsonValue(item.first,out,limit,depth+1);
                        append(out,object ? ":" : ",",limit);
                        jsonValue(item.second,out,limit,depth+1);
                        if (!object) append(out,"]",limit);
                    }
                    append(out,object ? "}" : "]}",limit);
                    break;
                }
                case Token::Binary: case Token::Extension:
                {
                    append(out,t.type==Token::Binary ? "{\"$binary\":\"" : "{\"$extension\":\"",limit);
                    static const char hex[]="0123456789abcdef";
                    for (std::size_t i=t.payload;i<t.end;++i)
                    {
                        std::string s; s+=hex[bytes[i]>>4]; s+=hex[bytes[i]&15]; append(out,s,limit);
                    }
                    append(out,"\"",limit);
                    if (t.type==Token::Extension) append(out,",\"type\":"+std::to_string(t.extensionType),limit);
                    append(out,"}",limit);
                    break;
                }
                default: throw std::runtime_error("Unsupported preserved token");
            }
        }
    public:
        explicit Reader(const Bytes& b):bytes(b)
        {
            if (b.size()<5 || b.size()>128u*1024u*1024u) throw std::runtime_error("Invalid document size");
            // Geometry decoding revisits nested MessagePack tables. Scale the
            // aggregate token budget with real input size without removing the
            // absolute work, depth, byte and per-table limits.
            budget=std::min<std::uint64_t>(256000000,32000000+4ull*b.size());
        }
        Token next() { return scan(0); }
        bool done() const { return pos==bytes.size(); }
        std::vector<Token> fields(const Token& t,std::size_t limit=1000000)
        {
            check(t);
            if (t.type!=Token::Array || t.count>limit) throw std::runtime_error("Unexpected array layout");
            PositionGuard guard(pos); pos=t.payload;
            std::vector<Token> result; result.reserve(static_cast<std::size_t>(t.count));
            for (std::uint64_t i=0;i<t.count;++i) result.push_back(next());
            if (pos!=t.end) throw std::runtime_error("Array size mismatch");
            return result;
        }
        std::vector<std::pair<Token,Token>> pairs(const Token& t,std::size_t limit=1000000)
        {
            check(t);
            if (t.type!=Token::Map || t.count>limit) throw std::runtime_error("Unexpected map layout");
            PositionGuard guard(pos); pos=t.payload;
            std::vector<std::pair<Token,Token>> result; result.reserve(static_cast<std::size_t>(t.count));
            for (std::uint64_t i=0;i<t.count;++i)
            {
                const auto k=next(); const auto v=next(); result.emplace_back(k,v);
            }
            if (pos!=t.end) throw std::runtime_error("Map size mismatch");
            return result;
        }
        double numeric(const Token& t,bool finiteRequired=true) const
        {
            check(t);
            if (t.type==Token::Integer)
            {
                if (t.signedInteger && (t.integer>>63)) return -static_cast<double>(~t.integer+1);
                return static_cast<double>(t.integer);
            }
            const auto tag=bytes.at(t.start);
            double result=0;
            if (tag==0xca)
            {
                std::uint32_t bits=0;
                for (std::size_t i=1;i<=4;++i) bits=(bits<<8)|bytes.at(t.start+i);
                float f; std::memcpy(&f,&bits,sizeof(f)); result=f;
            }
            else if (tag==0xcb)
            {
                std::uint64_t bits=0;
                for (std::size_t i=1;i<=8;++i) bits=(bits<<8)|bytes.at(t.start+i);
                std::memcpy(&result,&bits,sizeof(result));
            }
            else throw std::runtime_error("Expected numeric value");
            if (finiteRequired && !std::isfinite(result)) throw std::runtime_error("Non-finite numeric value");
            return result;
        }
        bool boolean(const Token& t,bool fallback=true) const
        {
            check(t);
            return t.type==Token::Boolean ? t.integer!=0 : fallback;
        }
        std::string value(const Token& t) const
        {
            check(t);
            if (t.type==Token::Nil) return {};
            if (t.type==Token::Integer)
            {
                if (t.signedInteger && (t.integer>>63)) return "-"+std::to_string(~t.integer+1);
                return std::to_string(t.integer);
            }
            if (t.type==Token::Boolean) return t.integer ? "true" : "false";
            if (t.type==Token::Float) return numberText(numeric(t,false));
            if (t.type!=Token::String || t.count>1024u*1024u) throw std::runtime_error("Invalid text field");
            return std::string(reinterpret_cast<const char*>(bytes.data()+t.payload),static_cast<std::size_t>(t.count));
        }
        Bytes raw(const Token& t) const
        {
            check(t);
            return Bytes(bytes.begin()+t.start,bytes.begin()+t.end);
        }
        std::string json(const Token& t,std::size_t limit=16u*1024u*1024u)
        {
            std::string out;
            jsonValue(t,out,limit,0);
            return out;
        }
        std::string propertyValue(const Token& t)
        {
            if(t.type==Token::String || t.type==Token::Integer || t.type==Token::Nil ||
               t.type==Token::Boolean || t.type==Token::Float) return value(t);
            return json(t);
        }
    };
    // 2026 Prisma exports use B5/B6 headers; 8218 and 821B are observed modern variants.
    // Match observed version signatures explicitly instead of accepting arbitrary data.
    inline bool isModernPrismaDocument(const Bytes& bytes)
    {
        return bytes.size()>=4 && bytes[0]==0x14 && bytes[1]==0xd3 &&
            ((bytes[2]==0x82 && (bytes[3]==0x18 || bytes[3]==0x1b)) ||
             (bytes[2]==0x81 && (bytes[3]==0xb5 || bytes[3]==0xb6)));
    }
    // Legacy inline-mesh projects have a versioned little-endian signature.
    // 0x2026 preserves the four-table layout but uses an explicit unset-range sentinel.
    inline bool isLegacyPrismaDocument(const Bytes& bytes)
    {
        return bytes.size()>=4 && (bytes[0]==0x25 || bytes[0]==0x26) &&
            bytes[1]==0x20 && bytes[2]==0 && bytes[3]==0;
    }
    inline bool isLegacy2026PrismaDocument(const Bytes& bytes)
    {
        return isLegacyPrismaDocument(bytes) && bytes[0]==0x26;
    }
    inline Document readDocument(const Bytes& bytes,Kind kind)
    {
        Reader reader(bytes);
        const bool modern=isModernPrismaDocument(bytes);
        const bool legacy=isLegacyPrismaDocument(bytes);
        if (!modern && !legacy) throw std::runtime_error("Unrecognized Prisma3D document version");
        Document doc; doc.modern=modern;
        const auto root=reader.fields(reader.next(),32);
        if (kind==Kind::Clip)
        {
            if (!modern || root.size()!=9 || root[2].type!=Token::Map) throw std::runtime_error("Unsupported clip layout");
            doc.clipGroups=1;
        }
        else
        {
            if (kind==Kind::Object && (!modern || (root.size()!=3 && root.size()!=4))) throw std::runtime_error("Unsupported object layout");
            // New Prisma object exports add an asset-reference table as field 4.
            if (kind==Kind::Object && root.size()==4 && root[3].type!=Token::Array) throw std::runtime_error("Invalid object reference table");
            if (kind==Kind::Project && root.size()!=(modern ? 5u : 4u)) throw std::runtime_error("Unsupported project layout");
            if (kind==Kind::Project)
            {
                if (root[2].type!=Token::Array || root[3].type!=Token::Array) throw std::runtime_error("Invalid project tables");
                doc.materials=static_cast<std::size_t>(root[2].count);
                if (modern) doc.clipGroups=static_cast<std::size_t>(root[3].count);
                else doc.meshes=static_cast<std::size_t>(root[3].count);
            }
            else
            {
                if (root[2].type!=Token::Array) throw std::runtime_error("Invalid object meshes");
                doc.meshes=static_cast<std::size_t>(root[2].count);
            }
            std::set<std::string> ids;
            for (const auto& obj:reader.fields(root[1],100000))
            {
                const auto f=reader.fields(obj,32);
                if (f.size()<4) throw std::runtime_error("Invalid object record");
                ObjectRecord record;
                record.offset=obj.start; record.size=obj.end-obj.start;
                record.id=reader.value(f[0]); record.name=reader.value(f[1]); record.parent=reader.value(f[3]);
                if (record.id.empty() || !ids.insert(record.id).second) throw std::runtime_error("Missing or duplicate object ID");
                for (const auto& comp:reader.fields(f[2],1024))
                {
                    const auto c=reader.fields(comp,32);
                    if (c.size()<2) throw std::runtime_error("Invalid component record");
                    const auto name=reader.value(c[0]); record.components.push_back(name);
                    if (name!="PTransform") continue;
                    for (const auto& field:reader.fields(c[1],1024))
                    {
                        const auto v=reader.fields(field,32);
                        if (v.size()<2) throw std::runtime_error("Invalid transform field");
                        const auto key=reader.value(v[0]);
                        if (key=="localPosition") record.position=reader.propertyValue(v[1]);
                        else if (key=="localEulerAnglesHint") record.rotation=reader.propertyValue(v[1]);
                        else if (key=="localScale") record.scale=reader.propertyValue(v[1]);
                    }
                }
                doc.objects.push_back(std::move(record));
            }
        }
        // Legacy files contain additional valid MessagePack records after the root
        while (!reader.done())
        {
            if (doc.trailingRecords>=100000) throw std::runtime_error("Trailing record budget exceeded");
            reader.next(); ++doc.trailingRecords;
        }
        return doc;
    }
}

