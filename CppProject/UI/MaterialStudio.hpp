#pragma once

#include "EditingDialogs.hpp"
#include "LucideIcons.hpp"
#include <QSlider>
#include <QSignalBlocker>
#include <QImage>
#include <QPalette>
#include <QBuffer>
#include <QColorDialog>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QImageReader>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageBox>
#include <QPixmap>
#include <QSaveFile>
#include <QScrollArea>
#include <QTemporaryDir>
#include <QUuid>
#include <limits>
#include <utility>

namespace MotionForge::EditingUI
{
    // Portable material data only: no external references, scripts or executable content.
    constexpr int MaxTextureBytes = 8 * 1024 * 1024;
    constexpr qint64 MaxMaterialBytes = 36 * 1024 * 1024;
    constexpr int MaxTextureSide = 4096;
    struct MaterialMap
    {
        QByteArray png;
        bool changed = false;
        bool useDefault = false;
        QString name;
    };
    struct Material
    {
        double alpha = 1, roughness = .8, metallic = 0, emission = 0;
        int color = 0xffffff, format = 2;
        std::array<MaterialMap,3> maps{};
    };
    inline bool validMaterialSize(QSize size)
    {
        return size.isValid() && size.width() > 0 && size.height() > 0 &&
            size.width() <= MaxTextureSide && size.height() <= MaxTextureSide;
    }
    inline QByteArray readMaterialImage(const QString& path)
    {
        QFileInfo info(path);
        if (!info.isFile() || info.size() <= 0 || info.size() > MaxTextureBytes) return {};
        QImageReader reader(path);
        reader.setDecideFormatFromContent(true);
        if (!validMaterialSize(reader.size())) return {};
        const QImage image = reader.read();
        if (image.isNull() || !validMaterialSize(image.size())) return {};
        QByteArray png; QBuffer buffer(&png); buffer.open(QIODevice::WriteOnly);
        if (!image.save(&buffer,"PNG") || png.size() > MaxTextureBytes) return {};
        return png;
    }
    inline bool validateMaterialPng(const QByteArray& png)
    {
        if (png.isEmpty() || png.size() > MaxTextureBytes || !png.startsWith(QByteArray::fromHex("89504e470d0a1a0a"))) return false;
        QBuffer buffer; buffer.setData(png); buffer.open(QIODevice::ReadOnly);
        QImageReader reader(&buffer,"PNG");
        if (!validMaterialSize(reader.size())) return false;
        return !reader.read().isNull();
    }
    inline bool materialNumber(const QJsonObject& object,const char* name,double min,double max,double& out)
    {
        const auto item = object.value(QLatin1String(name));
        if (!item.isDouble()) return false;
        const double value = item.toDouble();
        if (!std::isfinite(value) || value < min || value > max) return false;
        out = value; return true;
    }
    inline QJsonObject materialJson(const Material& value)
    {
        QJsonArray maps;
        for (const auto& map:value.maps)
        {
            if (map.useDefault) maps.append(QJsonObject{{"mode","default"}});
            else if (!map.png.isEmpty()) maps.append(QJsonObject{{"mode","embedded"},{"png",QString::fromLatin1(map.png.toBase64())}});
            else maps.append(QJsonObject{{"mode","keep"}});
        }
        return {{"schema","motionforge.material"},{"version",1},{"alpha",value.alpha},
            {"roughness",value.roughness},{"metallic",value.metallic},{"emission",value.emission},
            {"color",value.color},{"mapFormat",value.format},{"maps",maps}};
    }
    inline bool parseMaterial(const QByteArray& data,Material& out)
    {
        if (data.isEmpty() || data.size() > MaxMaterialBytes) return false;
        QJsonParseError error;
        const auto document=QJsonDocument::fromJson(data,&error);
        if (error.error!=QJsonParseError::NoError||!document.isObject()) return false;
        const auto object=document.object();
        if (object.value("schema").toString()!="motionforge.material" || object.value("version")!=QJsonValue(1)) return false;
        Material value;
        double color,format;
        if (!materialNumber(object,"alpha",0,1,value.alpha) ||
            !materialNumber(object,"roughness",0,1,value.roughness) ||
            !materialNumber(object,"metallic",0,1,value.metallic) ||
            !materialNumber(object,"emission",0,10000,value.emission) ||
            !materialNumber(object,"color",0,0xffffff,color) || std::floor(color)!=color ||
            !materialNumber(object,"mapFormat",0,2,format) || std::floor(format)!=format) return false;
        value.color=int(color); value.format=int(format);
        const auto maps=object.value("maps").toArray();
        if (maps.size()!=3) return false;
        for (int i=0;i<3;++i)
        {
            if (!maps[i].isObject()) return false;
            const auto entry=maps[i].toObject(); const auto mode=entry.value("mode").toString();
            auto& map=value.maps[size_t(i)];
            if (mode=="keep") continue;
            if (mode=="default"){map.changed=true;map.useDefault=true;continue;}
            if (mode!="embedded" || !entry.value("png").isString()) return false;
            const auto base64=entry.value("png").toString().toLatin1();
            if(base64.size()>((MaxTextureBytes+2)/3)*4) return false;
            map.png=QByteArray::fromBase64(base64);
            if(map.png.toBase64()!=base64 || !validateMaterialPng(map.png)) return false;
            map.changed=true;map.name="Embedded texture";
        }
        out=std::move(value);return true;
    }
    inline QColor materialColor(int color)
    {return QColor(color&255,(color>>8)&255,(color>>16)&255);}
    inline int materialColorValue(const QColor& color)
    {return color.red() | (color.green()<<8) | (color.blue()<<16);}

    // Lightweight material swatch: not a renderer replacement. The native shader
    // remains authoritative for packed PBR formats, normals and lighting.
    inline QImage materialPreview(const Material& m, const QImage& texture, int pixels=176)
    {
        pixels=std::clamp(pixels,64,320);
        QImage image(pixels,pixels,QImage::Format_RGB32);
        const QColor tint=materialColor(m.color);
        const double opacity=std::clamp(m.alpha,0.,1.);
        const double rough=std::clamp(m.roughness,0.,1.), metal=std::clamp(m.metallic,0.,1.);
        const double radius=pixels*.44;
        for(int py=0;py<pixels;++py) for(int px=0;px<pixels;++px)
        {
            const int tile=((px/12+py/12)%2)*23+37;
            const double x=(px+.5-pixels/2.)/radius, y=(pixels/2.-py-.5)/radius;
            const double d=x*x+y*y;
            if(d>1){image.setPixel(px,py,qRgb(tile,tile,tile+5));continue;}
            const double z=std::sqrt(1-d);
            const double diffuse=std::max(0.,-.42*x+.56*y+.714*z);
            const double highlight=std::pow(std::max(0.,-.23*x+.35*y+.908*z), 2+130*std::pow(1-rough,3));
            const double spec=highlight*(.17+.65*metal)*(1-.5*rough);
            QColor tex=Qt::white;
            if(!texture.isNull())
            {
                const double u=.5+std::atan2(x,z)/(2*3.14159265358979323846);
                const double v=.5-std::asin(std::clamp(y,-1.,1.))/3.14159265358979323846;
                tex=texture.pixelColor(std::clamp(int(u*texture.width()),0,texture.width()-1),
                    std::clamp(int(v*texture.height()),0,texture.height()-1));
            }
            const double alpha=opacity*tex.alphaF();
            const double emission=std::log1p(std::max(0.,m.emission))*.24;
            auto channel=[&](double c,double t){
                const double base=c*t;
                const double lit=base*(.18+.75*diffuse*(1-.65*metal)+emission)+spec*(metal*base+1-metal);
                const double display=std::clamp(lit,0.,1.)*255;
                return int(std::clamp(display*alpha+tile*(1-alpha),0.,255.));
            };
            image.setPixel(px,py,qRgb(channel(tint.redF(),tex.redF()),channel(tint.greenF(),tex.greenF()),channel(tint.blueF(),tex.blueF())));
        }
        return image;
    }

    // Modal edits are staged until Apply; file export never mutates the selected object.
    class MaterialStudio final: public QDialog
    {
        Material value,initial;
        bool texturesEnabled,colorEnabled;
        QString frozenGlassPath;
        std::array<QDoubleSpinBox*,4> controls{};
        std::array<QSlider*,3> sliders{};
        QLabel* preview=nullptr;
        QComboBox* presets=nullptr;
        QImage previewTexture;
        QByteArray cachedPng;
        bool refreshing=false;
        std::array<QLabel*,3> thumbnails{}, statuses{};
        QPushButton* colorButton=nullptr;
        QComboBox* formatBox=nullptr;
        QLabel* summary=nullptr;
        static constexpr std::array<const char*,3> channels{"Base color","Packed material","Normal"};
        void pull()
        {
            value.alpha=controls[0]->value()/100.; value.roughness=controls[1]->value()/100.;
            value.metallic=controls[2]->value()/100.; value.emission=controls[3]->value();
            value.format=formatBox->currentIndex();
        }
        void refreshPreview()
        {
            if(!preview)return;
            if(cachedPng!=value.maps[0].png)
            {
                cachedPng=value.maps[0].png;
                previewTexture=QImage::fromData(cachedPng,"PNG");
                if(!previewTexture.isNull())previewTexture=previewTexture.scaled(256,256,Qt::KeepAspectRatio,Qt::SmoothTransformation).convertToFormat(QImage::Format_ARGB32);
            }
            // A transparent-centered border is best inspected as a flat swatch,
            // not wrapped around the middle of a preview sphere.
            if(!previewTexture.isNull() && previewTexture.pixelColor(previewTexture.width()/2,previewTexture.height()/2).alpha()==0
                && (previewTexture.pixelColor(0,0).alpha()>0||previewTexture.pixelColor(previewTexture.width()-1,0).alpha()>0)){
                const QImage tex=previewTexture.scaled(176,176,Qt::KeepAspectRatio,Qt::FastTransformation);
                QImage flat(176,176,QImage::Format_RGB32);
                const QColor tint=materialColor(value.color);
                const int ox=(176-tex.width())/2,oy=(176-tex.height())/2;
                for(int y=0;y<176;++y)for(int x=0;x<176;++x){
                    const int checker=(((x/12)+(y/12))%2)*23+37;
                    const QColor pixel=tex.valid(x-ox,y-oy)?tex.pixelColor(x-ox,y-oy):QColor(0,0,0,0);
                    const double a=std::clamp(value.alpha*pixel.alphaF(),0.,1.);
                    auto blend=[&](int src,int mul){return int(std::clamp(src*(mul/255.)*a+checker*(1-a),0.,255.));};
                    flat.setPixel(x,y,qRgb(blend(pixel.red(),tint.red()),blend(pixel.green(),tint.green()),blend(pixel.blue(),tint.blue())));
                }
                preview->setPixmap(QPixmap::fromImage(flat));
            }else preview->setPixmap(QPixmap::fromImage(materialPreview(value,previewTexture)));
        }
        void markCustom()
        {
            if(refreshing)return;
            pull(); if(presets){QSignalBlocker block(presets);presets->setCurrentIndex(0);}
            if(summary)summary->setText(value.format==0 ? "Scalar roughness and metallic are used. Normal maps remain independent." :
                "Packed PBR maps take precedence over scalar values when mapped rendering is enabled. The preview approximates scalar lighting.");
            refreshPreview();
        }
        void refresh()
        {
            refreshing=true;
            const std::array<double,4> numbers{value.alpha*100,value.roughness*100,value.metallic*100,value.emission};
            for(size_t i=0;i<4;++i) controls[i]->setValue(numbers[i]);
            for(size_t i=0;i<3;++i) sliders[i]->setValue(int(std::round(numbers[i]*10)));
            formatBox->setCurrentIndex(value.format);
            const QColor color=materialColor(value.color);
            colorButton->setText(color.name().toUpper());
            colorButton->setStyleSheet(QString("background:%1;color:%2;").arg(color.name(),color.lightness()>128?"#14161b":"#ffffff"));
            for(size_t i=0;i<3;++i)
            {
                const auto& map=value.maps[i];
                if(!map.png.isEmpty())
                {
                    QPixmap pixmap;pixmap.loadFromData(map.png,"PNG");
                    thumbnails[i]->setPixmap(pixmap.scaled(44,44,Qt::KeepAspectRatio,Qt::SmoothTransformation));
                }
                else {thumbnails[i]->setPixmap(QPixmap());thumbnails[i]->setText("—");}
                statuses[i]->setText(!texturesEnabled?"Not supported by this object":
                    map.useDefault?"Object default":!map.png.isEmpty()?(map.name.isEmpty()?"Embedded texture":map.name):
                    (!map.name.isEmpty()?"Existing texture retained (not embedded)":"Keep assigned / model default"));
            }
            summary->setText(value.format == 0 ? "Scalar roughness and metallic are used. Normal maps remain independent." :
                "Packed PBR maps take precedence over scalar values when mapped rendering is enabled. The preview approximates scalar lighting.");
            refreshing=false;
            refreshPreview();
        }
        void chooseTexture(int index)
        {
            if(!texturesEnabled)return;
            const QString path=QFileDialog::getOpenFileName(this,"Choose texture",{},"Images (*.png *.jpg *.jpeg *.bmp *.tga *.webp);;All files (*)");
            if(path.isEmpty())return;
            QByteArray png=readMaterialImage(path);
            if(png.isEmpty()){QMessageBox::warning(this,"Texture not loaded","Use a supported image up to 4096 × 4096 and 8 MiB (including encoded PNG).");return;}
            pull();
            value.maps[size_t(index)]={std::move(png),true,false,QFileInfo(path).fileName()};
            refresh();
        }
        void load()
        {
            const QString path=QFileDialog::getOpenFileName(this,"Open MotionForge material",{},"MotionForge material (*.mfmatreial *.mfmaterial)");
            if(path.isEmpty())return;
            QFile file(path); Material loaded;
            if(file.size()>MaxMaterialBytes || !file.open(QIODevice::ReadOnly) ||
               !parseMaterial(file.read(MaxMaterialBytes+1),loaded))
            {QMessageBox::warning(this,"Invalid material","The file contains unsupported, invalid or oversized material data.");return;}
            pull();
            for(size_t i=0;i<3;++i)
                if(!texturesEnabled || !loaded.maps[i].changed) loaded.maps[i]=value.maps[i];
            if(!colorEnabled)loaded.color=value.color;
            value=std::move(loaded);presets->setCurrentIndex(0);refresh();
        }
        void save()
        {
            pull();
            for(const auto& map:value.maps)
                if(!map.name.isEmpty() && map.png.isEmpty() && !map.useDefault)
                {
                    if(QMessageBox::question(this,"Texture not embedded",
                       "Some assigned textures exceed the portable material limits or cannot be decoded. Save scalar values and available textures anyway?")!=QMessageBox::Yes)return;
                    break;
                }
            QString path=QFileDialog::getSaveFileName(this,"Save MotionForge material","Material.mfmatreial","MotionForge material (*.mfmatreial *.mfmaterial)");
            if(path.isEmpty())return;
            if(!path.endsWith(".mfmatreial",Qt::CaseInsensitive) && !path.endsWith(".mfmaterial",Qt::CaseInsensitive)) path+=".mfmatreial";
            const auto data=QJsonDocument(materialJson(value)).toJson(QJsonDocument::Compact);
            QSaveFile file(path);
            if(data.size()>MaxMaterialBytes || !file.open(QIODevice::WriteOnly) || file.write(data)!=data.size() || !file.commit())
                QMessageBox::warning(this,"Material not saved","Could not write the material file.");
        }
    public:
        MaterialStudio(Material state,bool textures,bool color,QString frostPath,QWidget* parent=nullptr):
            QDialog(parent),value(std::move(state)),initial(value),texturesEnabled(textures),colorEnabled(color),frozenGlassPath(std::move(frostPath))
        {
            styleDialog(*this);
            setWindowTitle("Material Studio");resize(790,680);setMinimumSize(500,420);
            auto* layout=new QVBoxLayout(this);layout->setContentsMargins(18,16,18,16);layout->setSpacing(10);
            auto* top=new QHBoxLayout;top->addWidget(label("Material Studio",this,"title"));top->addStretch();
            auto* open=new QPushButton("Open…",this);auto* exportButton=new QPushButton("Save .mfmatreial…",this);
            open->setProperty("mfIcon","folder-open");exportButton->setProperty("mfIcon","save");
            top->addWidget(open);top->addWidget(exportButton);layout->addLayout(top);
            connect(open,&QPushButton::clicked,this,[this]{load();});connect(exportButton,&QPushButton::clicked,this,[this]{save();});
            auto* settings=new QWidget;settings->setObjectName("mfMaterialBody");auto* body=new QVBoxLayout(settings);body->setContentsMargins(4,4,4,4);body->setSpacing(12);
            presets=new QComboBox(settings);presets->setObjectName("mfMaterialPreset");presets->addItems({"Custom","Matte","Glass","Metal","Ceramic","Plastic","Emissive","Fabric","Rubber"});
            if(texturesEnabled)presets->addItem("Frozen glass overlay");
            auto* previewCard=new QFrame(settings);previewCard->setObjectName("surfaceCard");
            auto* previewRow=new QHBoxLayout(previewCard);previewRow->setContentsMargins(12,12,12,12);previewRow->setSpacing(16);
            preview=new QLabel(previewCard);preview->setAlignment(Qt::AlignCenter);preview->setMinimumSize(176,176);
            previewRow->addWidget(preview,0,Qt::AlignTop);
            auto* previewInfo=new QVBoxLayout;previewInfo->addWidget(label("Material preview",previewCard,"sectionTitle"));
            previewInfo->addWidget(label("Approximate sphere shading",previewCard,"secondary"));
            previewInfo->addWidget(label("Preset",previewCard));previewInfo->addWidget(presets);previewInfo->addStretch();
            previewRow->addLayout(previewInfo,1);body->addWidget(previewCard);
            auto* panel=new QFrame(settings);panel->setObjectName("surface");auto* grid=new QGridLayout(panel);
            const std::array<const char*,4> names{"Opacity","Roughness","Metallic","Emission"};
            for(size_t i=0;i<4;++i)
            {
                auto* field=new QDoubleSpinBox(panel);controls[i]=field;field->setDecimals(i==3?3:1);
                field->setRange(0,i==3?10000:100);field->setSingleStep(i==3?.1:1);if(i!=3)field->setSuffix(" %");
                grid->addWidget(label(names[i],panel),int(i),0);
                if(i<3)
                {
                    auto* slider=new QSlider(Qt::Horizontal,panel);sliders[i]=slider;
                    slider->setRange(0,1000);slider->setAccessibleName(QString::fromLatin1(names[i]));
                    grid->addWidget(slider,int(i),1);grid->addWidget(field,int(i),2);
                    connect(slider,&QSlider::valueChanged,this,[this,i,field](int v){if(!refreshing)field->setValue(v/10.);});
                    connect(field,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this,i,slider](double v){
                        QSignalBlocker block(slider);slider->setValue(int(std::round(v*10)));markCustom();
                    });
                }
                else
                {
                    grid->addWidget(field,int(i),1,1,2);
                    connect(field,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](double){markCustom();});
                }
            }
            colorButton=new QPushButton(panel);colorButton->setEnabled(colorEnabled);grid->addWidget(label("Base color",panel),4,0);grid->addWidget(colorButton,4,1,1,2);
            connect(colorButton,&QPushButton::clicked,this,[this]{const QColor color=QColorDialog::getColor(materialColor(value.color),this);if(color.isValid()){pull();value.color=materialColorValue(color);markCustom();refresh();}});
            formatBox=new QComboBox(panel);formatBox->addItems({"No packed PBR","SEUS","LabPBR"});formatBox->setEnabled(texturesEnabled);
            grid->addWidget(label("Packed map format",panel),5,0);grid->addWidget(formatBox,5,1,1,2);grid->setColumnStretch(1,1);body->addWidget(panel);
            connect(formatBox,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int){markCustom();});
            auto* mapsPanel=new QFrame(settings);mapsPanel->setObjectName("surface");auto* mapsLayout=new QGridLayout(mapsPanel);
            for(size_t i=0;i<3;++i)
            {
                thumbnails[i]=new QLabel(mapsPanel);thumbnails[i]->setFixedSize(44,44);thumbnails[i]->setAlignment(Qt::AlignCenter);
                auto* title=label(channels[i],mapsPanel);statuses[i]=label("",mapsPanel,"secondary");
                auto* choose=new QPushButton("Choose…",mapsPanel);auto* reset=new QPushButton("Default",mapsPanel);
                choose->setProperty("mfIcon","folder-open");reset->setProperty("mfIcon","rotate-ccw");
                choose->setEnabled(texturesEnabled);reset->setEnabled(texturesEnabled);
                auto* details=new QVBoxLayout;details->addWidget(title);details->addWidget(statuses[i]);
                mapsLayout->addWidget(thumbnails[i],int(i),0);mapsLayout->addLayout(details,int(i),1);
                mapsLayout->addWidget(choose,int(i),2);mapsLayout->addWidget(reset,int(i),3);
                connect(choose,&QPushButton::clicked,this,[this,i]{chooseTexture(int(i));});
                connect(reset,&QPushButton::clicked,this,[this,i]{pull();value.maps[i]={{},true,true,{}};refresh();});
            }
            mapsLayout->setColumnStretch(1,1);body->addWidget(mapsPanel);
            summary=label("",settings,"secondary");body->addWidget(summary);body->addStretch();
            auto* scroll=new QScrollArea(this);scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);scroll->setWidget(settings);
            layout->addWidget(scroll,1);
            connect(presets,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int index){
                if(index<=0)return;pull();
                if(index==9){
                    const auto png=readMaterialImage(frozenGlassPath);
                    if(png.isEmpty()){
                        QMessageBox::warning(this,"Frozen glass","The bundled frost texture is missing or unreadable. No material changes were applied.");
                        QSignalBlocker block(presets);presets->setCurrentIndex(0);return;
                    }
                    value.alpha=1;value.roughness=.72;value.metallic=0;value.emission=0;value.format=0;
                    if(colorEnabled)value.color=0xffffff;
                    value.maps[0]={png,true,false,"FrozenGlass.png"};
                    // An explicit overlay preset uses its alpha texture and scalar
                    // material values, not an unrelated previous packed/normal map.
                    value.maps[1]={QByteArray(),true,true,QString()};
                    value.maps[2]={QByteArray(),true,true,QString()};
                    refresh();
                    summary->setText("Apply to an overlay surface just in front of your glass pane. The crystal texture has a transparent center; normal and packed maps are reset.");
                    return;
                }
                if(index>8)return;
                const double settings[8][4]={{1,.86,0,0},{.26,.06,0,0},{1,.16,.95,0},{1,.24,0,0},
                    {1,.36,0,0},{1,.48,0,1},{1,.95,0,0},{1,.72,0,0}};
                const auto* p=settings[index-1];value.alpha=p[0];value.roughness=p[1];value.metallic=p[2];value.emission=p[3];refresh();
            });
            auto* buttons=new QHBoxLayout;auto* reset=new QPushButton("Reset changes",this);
            auto* cancel=new QPushButton("Cancel",this);auto* apply=new QPushButton("Apply material",this);apply->setObjectName("primary");
            reset->setProperty("mfIcon","rotate-ccw");cancel->setProperty("mfIcon","x");apply->setProperty("mfIcon","check");
            buttons->addWidget(reset);buttons->addStretch();buttons->addWidget(cancel);buttons->addWidget(apply);layout->addLayout(buttons);
            connect(reset,&QPushButton::clicked,this,[this]{value=initial;presets->setCurrentIndex(0);refresh();});
            connect(cancel,&QPushButton::clicked,this,&QDialog::reject);connect(apply,&QPushButton::clicked,this,[this]{pull();accept();});refresh();
        }
        Material materialResult() const
        {
            Material result=value;
            if(texturesEnabled && result.format!=initial.format && !result.maps[1].png.isEmpty())
                result.maps[1].changed=true;
            return result;
        }
    };
}

