#pragma once

#include "EditingDialogs.hpp"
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

    // Modal edits are staged until Apply; file export never mutates the selected object.
    class MaterialStudio final: public QDialog
    {
        Material value,initial;
        bool texturesEnabled,colorEnabled;
        std::array<QDoubleSpinBox*,4> controls{};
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
        void refresh()
        {
            const std::array<double,4> numbers{value.alpha*100,value.roughness*100,value.metallic*100,value.emission};
            for(size_t i=0;i<4;++i) controls[i]->setValue(numbers[i]);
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
            summary->setText("Packed material maps override scalar roughness/metallic when mapped materials are enabled.\n"
                "Transparency uses the native renderer; glass is not physical refraction.");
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
            const QString path=QFileDialog::getOpenFileName(this,"Open MotionForge material",{},"MotionForge material (*.mfmatreial)");
            if(path.isEmpty())return;
            QFile file(path); Material loaded;
            if(file.size()>MaxMaterialBytes || !file.open(QIODevice::ReadOnly) ||
               !parseMaterial(file.read(MaxMaterialBytes+1),loaded))
            {QMessageBox::warning(this,"Invalid material","The file contains unsupported, invalid or oversized material data.");return;}
            pull();
            for(size_t i=0;i<3;++i)
                if(!texturesEnabled || !loaded.maps[i].changed) loaded.maps[i]=value.maps[i];
            if(!colorEnabled)loaded.color=value.color;
            value=std::move(loaded);refresh();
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
            QString path=QFileDialog::getSaveFileName(this,"Save MotionForge material","Material.mfmatreial","MotionForge material (*.mfmatreial)");
            if(path.isEmpty())return;
            if(!path.endsWith(".mfmatreial",Qt::CaseInsensitive)) path+=".mfmatreial";
            const auto data=QJsonDocument(materialJson(value)).toJson(QJsonDocument::Compact);
            QSaveFile file(path);
            if(data.size()>MaxMaterialBytes || !file.open(QIODevice::WriteOnly) || file.write(data)!=data.size() || !file.commit())
                QMessageBox::warning(this,"Material not saved","Could not write the material file.");
        }
    public:
        MaterialStudio(Material state,bool textures,bool color,QWidget* parent=nullptr):
            QDialog(parent),value(std::move(state)),initial(value),texturesEnabled(textures),colorEnabled(color)
        {
            styleDialog(*this);
            setStyleSheet(styleSheet()+"QDialog#mfEditingDialog QScrollArea,QWidget#mfMaterialBody{background:#17191e;border:none;}");setWindowTitle("Material Studio");resize(660,600);setMinimumSize(420,420);
            auto* layout=new QVBoxLayout(this);layout->setContentsMargins(18,16,18,16);layout->setSpacing(10);
            auto* top=new QHBoxLayout;top->addWidget(label("Material Studio",this,"title"));top->addStretch();
            auto* open=new QPushButton("Open…",this);auto* exportButton=new QPushButton("Save .mfmatreial…",this);
            top->addWidget(open);top->addWidget(exportButton);layout->addLayout(top);
            connect(open,&QPushButton::clicked,this,[this]{load();});connect(exportButton,&QPushButton::clicked,this,[this]{save();});
            auto* settings=new QWidget;settings->setObjectName("mfMaterialBody");auto* body=new QVBoxLayout(settings);body->setContentsMargins(4,4,4,4);body->setSpacing(12);
            auto* presets=new QComboBox(settings);presets->addItems({"Custom","Matte","Glass","Metal","Ceramic","Plastic","Emissive","Fabric","Rubber"});
            body->addWidget(presets);
            auto* panel=new QFrame(settings);panel->setObjectName("surface");auto* grid=new QGridLayout(panel);
            const std::array<const char*,4> names{"Opacity","Roughness","Metallic","Emission"};
            for(size_t i=0;i<4;++i)
            {
                auto* field=new QDoubleSpinBox(panel);controls[i]=field;field->setDecimals(i==3?3:1);
                field->setRange(0,i==3?10000:100);field->setSingleStep(i==3?.1:1);if(i!=3)field->setSuffix(" %");
                grid->addWidget(label(names[i],panel),int(i),0);grid->addWidget(field,int(i),1);
            }
            colorButton=new QPushButton(panel);colorButton->setEnabled(colorEnabled);grid->addWidget(label("Base color",panel),4,0);grid->addWidget(colorButton,4,1);
            connect(colorButton,&QPushButton::clicked,this,[this]{const QColor color=QColorDialog::getColor(materialColor(value.color),this);if(color.isValid()){pull();value.color=materialColorValue(color);refresh();}});
            formatBox=new QComboBox(panel);formatBox->addItems({"No packed PBR","SEUS","LabPBR"});formatBox->setEnabled(texturesEnabled);
            grid->addWidget(label("Packed map format",panel),5,0);grid->addWidget(formatBox,5,1);body->addWidget(panel);
            auto* mapsPanel=new QFrame(settings);mapsPanel->setObjectName("surface");auto* mapsLayout=new QGridLayout(mapsPanel);
            for(size_t i=0;i<3;++i)
            {
                thumbnails[i]=new QLabel(mapsPanel);thumbnails[i]->setFixedSize(44,44);thumbnails[i]->setAlignment(Qt::AlignCenter);
                auto* title=label(channels[i],mapsPanel);statuses[i]=label("",mapsPanel,"secondary");
                auto* choose=new QPushButton("Choose…",mapsPanel);auto* reset=new QPushButton("Default",mapsPanel);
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
                const double settings[8][4]={{1,.86,0,0},{.26,.06,0,0},{1,.16,.95,0},{1,.24,0,0},
                    {1,.36,0,0},{1,.48,0,1},{1,.95,0,0},{1,.72,0,0}};
                const auto* p=settings[index-1];value.alpha=p[0];value.roughness=p[1];value.metallic=p[2];value.emission=p[3];refresh();
            });
            auto* buttons=new QHBoxLayout;auto* reset=new QPushButton("Reset changes",this);
            auto* cancel=new QPushButton("Cancel",this);auto* apply=new QPushButton("Apply material",this);apply->setObjectName("primary");
            buttons->addWidget(reset);buttons->addStretch();buttons->addWidget(cancel);buttons->addWidget(apply);layout->addLayout(buttons);
            connect(reset,&QPushButton::clicked,this,[this,presets]{value=initial;presets->setCurrentIndex(0);refresh();});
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
