#pragma once
#include "WeightPaintCodec.hpp"
#include "WeightPaintPreview.hpp"
#include <QByteArray>
#include <QCryptographicHash>
#include <QStringList>
#include <cstring>
#include <set>

namespace MotionForge::WeightPaint
{
struct Source
{
    std::vector<Vec3> positions;
    std::vector<std::array<double,2>> uv;
    std::vector<Mat4> inverseBinds;
    QStringList names;
    Rows imported;
    std::vector<Vec3> pivots;
    QByteArray signature;
};
inline QByteArray asByteArray(const Bytes& bytes)
{
    return QByteArray(reinterpret_cast<const char*>(bytes.data()),static_cast<int>(bytes.size()));
}
inline void appendBits(QByteArray& out,std::uint64_t bits)
{
    for(unsigned byte=0;byte<8;++byte)out.append(static_cast<char>((bits>>(byte*8))&255u));
}
inline void appendNumber(QByteArray& out,double value)
{
    Rig::check(std::isfinite(value),"Nonfinite mesh signature value");
    if(value==0)value=0; // canonicalize negative zero
    std::uint64_t bits=0;
    static_assert(sizeof(bits)==sizeof(value),"64-bit IEEE double required");
    std::memcpy(&bits,&value,sizeof(value));
    appendBits(out,bits);
}
inline void prepareSource(Source& source)
{
    const auto n=source.positions.size(),b=source.inverseBinds.size();
    Rig::check(n>=3&&n<=CornerLimit&&n%3==0&&source.uv.size()==n&&source.imported.size()==n,"Unsupported skin topology");
    Rig::check(b>=1&&b<=BoneLimit&&source.names.size()==static_cast<int>(b),"Invalid skin joint table");
    source.pivots.clear();source.pivots.reserve(b);
    QByteArray canonical("motionforge.skin.source.v1",25);
    appendBits(canonical,n);appendBits(canonical,b);
    std::set<QString> names;
    for(std::size_t i=0;i<b;++i)
    {
        const QString& name=source.names[static_cast<int>(i)];
        Rig::check(!name.isEmpty()&&name.size()<=512&&names.insert(name).second,"Missing or duplicate skin joint name");
        const auto utf8=name.toUtf8();appendBits(canonical,utf8.size());canonical.append(utf8);
        Vec3 pivot;
        Rig::check(bindPivot(source.inverseBinds[i],pivot),"Singular or invalid inverse bind transform");
        source.pivots.push_back(pivot);
        for(double number:source.inverseBinds[i])appendNumber(canonical,number);
    }
    canonical.reserve(canonical.size()+static_cast<int>(n*40));
    for(std::size_t i=0;i<n;++i)
    {
        const auto p=source.positions[i];weldKey(p);
        appendNumber(canonical,p.x);appendNumber(canonical,p.y);appendNumber(canonical,p.z);
        appendNumber(canonical,source.uv[i][0]);appendNumber(canonical,source.uv[i][1]);
        source.imported[i]=normalize(std::move(source.imported[i]),b);
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    hash.addData(canonical);
    hash.addData(asByteArray(encodeWeights(source.imported,b)));
    source.signature=hash.result().toHex();
}
inline QString storeOverride(const Source& source,const Rows& rows)
{
    Rig::check(source.signature.size()==64&&rows.size()==source.positions.size(),"Invalid override source");
    return QString::fromLatin1("MFW1:"+source.signature+":"+asByteArray(encodeWeights(rows,source.inverseBinds.size())).toBase64());
}
inline Rows loadOverride(const Source& source,const QString& encoded)
{
    Rig::check(source.signature.size()==64,"Invalid source fingerprint");
    const std::size_t binarySize=EncodedHeaderBytes+EncodedCornerBytes*source.positions.size();
    const std::size_t base64Size=4*((binarySize+2)/3);
    Rig::check(encoded.size()==static_cast<int>(70+base64Size),"Malformed weight override length");
    const QByteArray prefix="MFW1:"+source.signature+":";
    const QByteArray text=encoded.toLatin1();
    Rig::check(text.startsWith(prefix),"Weight override source changed");
    const auto payload=text.mid(prefix.size());
    const auto data=QByteArray::fromBase64(payload);
    Rig::check(data.size()==static_cast<int>(binarySize)&&data.toBase64()==payload,"Malformed weight override encoding");
    const auto* begin=reinterpret_cast<const std::uint8_t*>(data.constData());
    return decodeWeights(Bytes(begin,begin+data.size()),source.positions.size(),source.inverseBinds.size());
}
}
