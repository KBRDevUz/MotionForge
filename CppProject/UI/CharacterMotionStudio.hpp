#pragma once

#include "CharacterMotionJson.hpp"
#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

namespace MotionForge::Ui
{
class CharacterMotionStudio final: public QDialog
{
public:
    CharacterMotionStudio(const QString& preset,const QString& id,const QString& label,double tempo,QWidget* parent=nullptr)
        :QDialog(parent),presetId(preset),targetId(id),fps(std::isfinite(tempo)&&tempo>0?tempo:30)
    {
        setWindowTitle("Character Motion · MotionForge");setObjectName("characterMotionStudio");
        setMinimumWidth(420);resize(530,350);
        auto* root=new QVBoxLayout(this);
        auto* heading=new QLabel("Character Motion",this);heading->setObjectName("dialogHeading");root->addWidget(heading);
        auto* target=new QLabel(label.left(128)+" · editable motion keys at the playhead",this);
        target->setWordWrap(true);target->setObjectName("dialogSubtitle");root->addWidget(target);
        auto* form=new QFormLayout;form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);root->addLayout(form);
        clip=new QComboBox(this);clip->setObjectName("characterMotionClip");
        options=CharacterMotion::clips(preset.toStdString());
        for(const auto& item:options)clip->addItem(item.label,item.id);
        form->addRow("Motion",clip);
        frames=new QSpinBox(this);frames->setObjectName("characterMotionFrames");frames->setRange(4,600);
        form->addRow("Duration (frames)",frames);
        strength=new QDoubleSpinBox(this);strength->setObjectName("characterMotionStrength");
        strength->setDecimals(2);strength->setRange(.05,1);strength->setSingleStep(.05);strength->setValue(.8);
        form->addRow("Strength",strength);
        slot=new QSpinBox(this);slot->setObjectName("characterMotionMouthSlot");slot->setRange(0,15);slot->setValue(8);
        slotLabel=new QLabel("Mouth sheet slot",this);form->addRow(slotLabel,slot);
        description=new QLabel(this);description->setWordWrap(true);root->addWidget(description,1);
        auto* safety=new QLabel("Returns to the original pose. Existing future keys on affected controls are preserved: move the playhead after their last key.",this);
        safety->setWordWrap(true);safety->setObjectName("dialogSubtitle");root->addWidget(safety);
        auto* actions=new QHBoxLayout;root->addLayout(actions);actions->addStretch();
        auto* cancel=new QPushButton("Cancel",this);cancel->setProperty("mfIcon","x");actions->addWidget(cancel);
        add=new QPushButton("Add motion",this);add->setObjectName("primaryButton");add->setProperty("mfIcon","plus");actions->addWidget(add);
        connect(clip,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int){refresh(true);});
        connect(frames,qOverload<int>(&QSpinBox::valueChanged),this,[this](int){refresh(false);});
        connect(strength,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](double){refresh(false);});
        connect(slot,qOverload<int>(&QSpinBox::valueChanged),this,[this](int){refresh(false);});
        connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
        connect(add,&QPushButton::clicked,this,[this]{auto command=request();if(CharacterMotion::validRequest(command,presetId)){approved=command;accept();}});
        refresh(true);
    }
    QJsonObject resultCommand()const{return approved;}
private:
    QString presetId,targetId;
    double fps;
    std::vector<CharacterMotion::Clip> options;
    QComboBox* clip;
    QSpinBox *frames,*slot;
    QDoubleSpinBox* strength;
    QLabel *slotLabel,*description;
    QPushButton* add;
    QJsonObject approved;
    QJsonObject request()const{
        QJsonObject result{{"target",targetId},{"clip",clip->currentData().toString()},
            {"frames",frames->value()},{"strength",strength->value()}};
        if(clip->currentData().toString()=="mouth-slot")result.insert("slot",slot->value());
        return result;
    }
    void refresh(bool reset){
        const int index=clip->currentIndex();
        if(index<0||index>=static_cast<int>(options.size())){add->setEnabled(false);return;}
        const auto& item=options[static_cast<std::size_t>(index)];
        slot->setVisible(item.mouthSlot);slotLabel->setVisible(item.mouthSlot);
        strength->setEnabled(!item.mouthSlot);
        if(reset)frames->setValue(item.defaultFrames);
        description->setText(QString::fromUtf8(item.description)+"\n"+QString::number(frames->value()/fps,'f',2)+" seconds at the current project tempo.");
        add->setEnabled(CharacterMotion::validRequest(request(),presetId));
    }
};
}
