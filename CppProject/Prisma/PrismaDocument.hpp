#pragma once

// Native Prisma3D MessagePack document reader. No scene conversion is implied.
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>
#include <limits>
#include <utility>
#include <cstring>
#include <cmath>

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
        enum Type { Scalar, Nil, String, Integer, Array, Map } type = Scalar;
        std::size_t start = 0, payload = 0, end = 0;
        std::uint64_t count = 0, integer = 0;
        bool signedInteger = false;
    };
    class Reader
    {
        const Bytes& bytes;
        std::size_t pos = 4;
        std::uint64_t budget = 32000000;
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
                case 0xc2: case 0xc3: break;
                case 0xc4: advance(number(1)); break;
                case 0xc5: advance(number(2)); break;
                case 0xc6: advance(number(4)); break;
                case 0xc7: { auto n = number(1); advance(n + 1); break; }
                case 0xc8: { auto n = number(2); advance(n + 1); break; }
                case 0xc9: { auto n = number(4); advance(n + 1); break; }
                case 0xca: advance(4); break;
                case 0xcb: advance(8); break;
                case 0xcc: case 0xcd: case 0xce: case 0xcf:
                    t.type = Token::Integer; t.integer = number(1u << (tag - 0xcc)); break;
                case 0xd0: case 0xd1: case 0xd2: case 0xd3:
                {
                    const unsigned n = 1u << (tag - 0xd0);
                    t.type = Token::Integer; t.signedInteger = true; t.integer = number(n);
                    if (n < 8 && (t.integer & (std::uint64_t(1) << (8*n-1))))
                        t.integer |= (~std::uint64_t(0)) << (8*n);
                    break;
                }
                case 0xd4: advance(2); break;
                case 0xd5: advance(3); break;
                case 0xd6: advance(5); break;
                case 0xd7: advance(9); break;
                case 0xd8: advance(17); break;
                case 0xd9: case 0xda: case 0xdb:
                    t.type = Token::String; t.count = number(1u << (tag-0xd9)); break;
                case 0xdc: case 0xdd: t.type = Token::Array; t.count = number(tag == 0xdc ? 2 : 4); break;
                case 0xde: case 0xdf: t.type = Token::Map; t.count = number(tag == 0xde ? 2 : 4); break;
                default: throw std::runtime_error("Invalid MessagePack tag");
            }
            t.payload = pos;
            if (t.type == Token::String) advance(t.count);
            if (t.type == Token::Array || t.type == Token::Map)
            {
                const auto n = t.count * (t.type == Token::Map ? 2 : 1);
                if (n > budget || n > bytes.size() - pos) throw std::runtime_error("Invalid container length");
                for (std::uint64_t i=0; i<n; ++i) scan(depth+1);
            }
            t.end = pos;
            return t;
        }
    public:
        explicit Reader(const Bytes& b): bytes(b)
        {
            if (b.size() < 5 || b.size() > 128u*1024u*1024u) throw std::runtime_error("Invalid document size");
        }
        Token next() { return scan(0); }
        bool done() const { return pos == bytes.size(); }
        std::vector<Token> fields(const Token& t, std::size_t limit = 1000000)
        {
            if (t.type != Token::Array || t.count > limit) throw std::runtime_error("Unexpected array layout");
            const auto old = pos;
            pos = t.payload;
            std::vector<Token> result; result.reserve(static_cast<std::size_t>(t.count));
            for (std::uint64_t i=0; i<t.count; ++i) result.push_back(next());
            if (pos != t.end) throw std::runtime_error("Array size mismatch");
            pos = old;
            return result;
        }
        double numeric(const Token& t) const
        {
            if (t.type == Token::Integer)
            {
                if (t.signedInteger && (t.integer >> 63))
                    return -static_cast<double>(~t.integer + 1);
                return static_cast<double>(t.integer);
            }
            const auto tag=bytes.at(t.start);
            double value=0;
            if (tag==0xca)
            {
                std::uint32_t bits=0;
                for (std::size_t i=1;i<=4;++i) bits=(bits<<8)|bytes.at(t.start+i);
                float f; std::memcpy(&f,&bits,sizeof(f)); value=f;
            }
            else if (tag==0xcb)
            {
                std::uint64_t bits=0;
                for (std::size_t i=1;i<=8;++i) bits=(bits<<8)|bytes.at(t.start+i);
                std::memcpy(&value,&bits,sizeof(value));
            }
            else throw std::runtime_error("Expected numeric value");
            if (!std::isfinite(value)) throw std::runtime_error("Non-finite geometry value");
            return value;
        }
        bool boolean(const Token& t, bool fallback=true) const
        {
            const auto tag=bytes.at(t.start);
            return tag==0xc2 ? false : tag==0xc3 ? true : fallback;
        }
        std::string value(const Token& t) const
        {
            if (t.type == Token::Nil) return {};
            if (t.type == Token::Integer)
            {
                if (t.signedInteger && (t.integer >> 63))
                    return "-" + std::to_string(~t.integer + 1);
                return std::to_string(t.integer);
            }
            if (t.type != Token::String || t.count > 1024u*1024u) throw std::runtime_error("Invalid text field");
            return std::string(reinterpret_cast<const char*>(bytes.data()+t.payload), static_cast<std::size_t>(t.count));
        }
    };
    inline Document readDocument(const Bytes& bytes, Kind kind)
    {
        Reader reader(bytes);
        const bool modern = bytes[0]==0x14 && bytes[1]==0xd3 && bytes[2]==0x82 && bytes[3]==0x18;
        const bool legacy = bytes[0]==0x25 && bytes[1]==0x20 && bytes[2]==0 && bytes[3]==0;
        if (!modern && !legacy) throw std::runtime_error("Unrecognized Prisma3D document version");
        Document doc; doc.modern = modern;
        const auto root = reader.fields(reader.next(), 32);
        if (kind == Kind::Clip)
        {
            if (!modern || root.size()!=9 || root[2].type!=Token::Map) throw std::runtime_error("Unsupported clip layout");
            doc.clipGroups = 1;
        }
        else
        {
            if (kind == Kind::Object && (!modern || root.size()!=3)) throw std::runtime_error("Unsupported object layout");
            if (kind == Kind::Project && root.size()!=(modern ? 5u : 4u)) throw std::runtime_error("Unsupported project layout");
            if (kind == Kind::Project)
            {
                if (root[2].type!=Token::Array || root[3].type!=Token::Array) throw std::runtime_error("Invalid project tables");
                doc.materials = static_cast<std::size_t>(root[2].count);
                if (modern) doc.clipGroups = static_cast<std::size_t>(root[3].count);
                else doc.meshes = static_cast<std::size_t>(root[3].count);
            }
            else
            {
                if (root[2].type!=Token::Array) throw std::runtime_error("Invalid object meshes");
                doc.meshes = static_cast<std::size_t>(root[2].count);
            }
            for (const auto& obj : reader.fields(root[1], 100000))
            {
                auto f = reader.fields(obj, 32);
                if (f.size() < 4) throw std::runtime_error("Invalid object record");
                ObjectRecord record;
                record.offset = obj.start; record.size = obj.end - obj.start;
                record.id = reader.value(f[0]); record.name = reader.value(f[1]); record.parent = reader.value(f[3]);
                if (record.id.empty()) throw std::runtime_error("Missing object ID");
                for (const auto& comp : reader.fields(f[2], 1024))
                {
                    auto c = reader.fields(comp, 32);
                    if (c.size() < 2) throw std::runtime_error("Invalid component record");
                    auto name = reader.value(c[0]); record.components.push_back(name);
                    if (name != "PTransform") continue;
                    for (const auto& field : reader.fields(c[1], 1024))
                    {
                        auto v = reader.fields(field, 32);
                        if (v.size()<2) throw std::runtime_error("Invalid transform field");
                        auto key = reader.value(v[0]);
                        if (key=="localPosition") record.position = reader.value(v[1]);
                        else if (key=="localEulerAnglesHint") record.rotation = reader.value(v[1]);
                        else if (key=="localScale") record.scale = reader.value(v[1]);
                    }
                }
                doc.objects.push_back(std::move(record));
            }
        }
        while (!reader.done()) { reader.next(); ++doc.trailingRecords; }
        return doc;
    }
}
