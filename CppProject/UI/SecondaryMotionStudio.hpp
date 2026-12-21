#pragma once
#include "../SecondaryMotion/TrackBakeJson.hpp"
#include "LucideIcons.hpp"
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QVBoxLayout>

namespace MotionForge::Ui
{
// Native editor options for baking the selected *real scene tracks*.
// A cloth grid here is particles/track origins, not soft mesh deformation.
class SecondaryMotionStudio final:public QDialog
{
    QComboBox* topology;
    QSpinBox *columns,*frames,*iterations,*substeps;
    QDoubleSpinBox *gravity,*windX,*windY,*windZ,*damping,*stiffness,*bend,*thickness,*friction;
    QCheckBox *ground,*collision,*selfCollision;
    QListWidget* tracks;
    QLabel *state,*columnLabel;
    bool loading=false;
    QPushButton* bake;
    QJsonObject resultObject;
    int count;
    bool defaultGround;
    const int frameLimit;
    QDoubleSpinBox* decimal(QFormLayout* form,const QString& label,QWidget* parent,double min,double max,double initial,double step=.05)
    {
        auto* spin=new QDoubleSpinBox(parent);spin->setRange(min,max);spin->setDecimals(3);spin->setSingleStep(step);spin->setValue(initial);
        form->addRow(label,spin);return spin;
    }
    QSpinBox* integral(QFormLayout* form,const QString& label,QWidget* parent,int min,int max,int initial)
    {
        auto* spin=new QSpinBox(parent);spin->setRange(min,max);spin->setValue(initial);form->addRow(label,spin);return spin;
    }
    QJsonObject settings()const{
        return {{"mode",topology->currentData().toString()},{"columns",columns->value()},{"frames",frames->value()},
            {"gravity",gravity->value()},{"wind",QJsonArray{windX->value(),windY->value(),windZ->value()}},
            {"damping",damping->value()},{"stiffness",stiffness->value()},{"bend",bend->value()},
            {"thickness",thickness->value()},{"friction",friction->value()},
            {"iterations",iterations->value()},{"substeps",substeps->value()},
            {"ground",ground->isChecked()},{"collision",collision->isChecked()},{"selfCollision",selfCollision->isChecked()}};
    }
    QString preferenceKey()const{return "SecondaryMotion/"+topology->currentData().toString();}
    void rememberSettings(){
        QSettings preferences("MotionForge","Editor");
        preferences.setValue(preferenceKey(),QJsonDocument(settings()).toJson(QJsonDocument::Compact));
    }
    void loadSettings(bool reset=false){
        loading=true;
        const auto mode=topology->currentData().toString();
        QSettings preferences("MotionForge","Editor");
        if(reset)preferences.remove(preferenceKey());
        const auto stored=QJsonDocument::fromJson(preferences.value(preferenceKey()).toByteArray()).object();
        auto read=[&](const char* key,double fallback){const auto value=stored.value(key);return value.isDouble()&&std::isfinite(value.toDouble())?value.toDouble():fallback;};
        const auto wind=stored.value("wind").toArray();
        auto windValue=[&](int i){return i<wind.size()&&wind[i].isDouble()&&std::isfinite(wind[i].toDouble())?wind[i].toDouble():0.;};
        const bool cloth=mode=="cloth",chain=mode=="chain";
        columns->setRange(cloth?2:1,std::max(cloth?2:1,std::min(16,count/2)));
        columns->setValue(static_cast<int>(std::clamp(read("columns",cloth?2:1),1.,16.)));
        if(chain)columns->setValue(1);
        frames->setValue(static_cast<int>(std::clamp(read("frames",std::min(frameLimit,90)),1.,900.)));
        gravity->setValue(read("gravity",1));windX->setValue(windValue(0));windY->setValue(windValue(1));windZ->setValue(windValue(2));
        stiffness->setValue(read("stiffness",.95));bend->setValue(read("bend",mode=="hair"?.45:cloth?.22:.12));
        damping->setValue(read("damping",.025));thickness->setValue(read("thickness",.035));friction->setValue(read("friction",.15));
        iterations->setValue(static_cast<int>(std::clamp(read("iterations",8),2.,20.)));
        substeps->setValue(static_cast<int>(std::clamp(read("substeps",6),1.,16.)));
        ground->setChecked(stored.value("ground").isBool()?stored.value("ground").toBool():defaultGround);
        collision->setChecked(stored.value("collision").isBool()?stored.value("collision").toBool():true);
        selfCollision->setChecked(stored.value("selfCollision").isBool()&&stored.value("selfCollision").toBool());
        loading=false;refresh();
    }
    void refresh(){
        if(loading)return;
        const auto mode=topology->currentData().toString();
        const bool cloth=mode=="cloth",hair=mode=="hair";
        columns->setEnabled(cloth||hair);
        columnLabel->setText(hair?"Hair strands":"Cloth columns");
        const int fixed=(cloth||hair)?columns->value():1;
        const bool thicknessValid=!selfCollision->isChecked()||thickness->value()>0;
        const bool valid=thicknessValid&&count>=2&&(!(cloth||hair)||(fixed>=1&&count%fixed==0&&count/fixed>=2));
        for(int i=0;i<count;++i){
            auto* item=tracks->item(i);
            item->setIcon(LineIcon(i<fixed?"check":"activity",palette().color(QPalette::Text),16));
            item->setText(item->data(Qt::UserRole).toString()+(i<fixed?" · Anchor":" · Simulated"));
            item->setToolTip(item->text());
        }
        state->setText(!thicknessValid?"Self-collision requires a positive particle radius.":valid?QString("%1 pinned, %2 simulated · %3 frames. Existing anchors unchanged.")
            .arg(fixed).arg(count-fixed).arg(frames->value()+1):"Choose a strand or column count that divides the selection into at least two rows.");
        bake->setEnabled(valid);
    }
public:
    SecondaryMotionStudio(const QStringList& names,bool sceneGround,QWidget* parent=nullptr)
        :QDialog(parent),count(names.size()),defaultGround(sceneGround),frameLimit(std::max(1,std::min(900,4096/std::max(2,count)-1)))
    {
        setObjectName("secondaryMotionWorkspace");setWindowTitle("Secondary Motion · MotionForge");setMinimumSize(580,470);resize(790,630);
        auto* root=new QVBoxLayout(this);
        auto* heading=new QLabel("Secondary Motion",this);heading->setObjectName("dialogHeading");root->addWidget(heading);
        auto* explanation=new QLabel("Bake a chain, independent hair strands or a cloth grid from selected root tracks. Timeline order is row-major; the first track or first row stays animated.",this);
        explanation->setObjectName("dialogSubtitle");explanation->setWordWrap(true);root->addWidget(explanation);
        auto* body=new QHBoxLayout;root->addLayout(body,1);
        auto* left=new QVBoxLayout;body->addLayout(left,1);
        topology=new QComboBox(this);topology->setObjectName("secondaryTopology");
        topology->addItem("Chain","chain");topology->addItem("Hair strands","hair");topology->addItem("Cloth grid","cloth");left->addWidget(topology);
        tracks=new QListWidget(this);tracks->setObjectName("secondaryTracks");tracks->setAccessibleName("Ordered scene tracks");tracks->setTextElideMode(Qt::ElideRight);tracks->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        for(const auto& name:names){auto* item=new QListWidgetItem(name.left(256),tracks);item->setData(Qt::UserRole,name.left(256));}
        left->addWidget(tracks,1);
        auto* scroll=new QScrollArea(this);scroll->setWidgetResizable(true);body->addWidget(scroll,2);
        auto* settingsPage=new QWidget(scroll);settingsPage->setObjectName("secondaryMotionControls");settingsPage->setAttribute(Qt::WA_StyledBackground,true);auto* form=new QFormLayout(settingsPage);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);form->setRowWrapPolicy(QFormLayout::WrapLongRows);scroll->setWidget(settingsPage);
        columnLabel=new QLabel("Cloth columns",settingsPage);
        columns=new QSpinBox(settingsPage);columns->setRange(1,std::max(2,std::min(16,count/2)));form->addRow(columnLabel,columns);
        frames=integral(form,"Bake frames",settingsPage,1,frameLimit,std::min(frameLimit,90));
        columns->setObjectName("secondaryColumns");frames->setObjectName("secondaryFrames");
        gravity=decimal(form,"Gravity scale",settingsPage,0,5,1);
        windX=decimal(form,"Wind X (m/s²)",settingsPage,-100,100,0,.5);
        windY=decimal(form,"Wind Y (m/s²)",settingsPage,-100,100,0,.5);
        windZ=decimal(form,"Wind Z (m/s²)",settingsPage,-100,100,0,.5);
        stiffness=decimal(form,"Stretch stiffness",settingsPage,0,1,.95);
        bend=decimal(form,"Bending stiffness",settingsPage,0,1,.12);
        damping=decimal(form,"Damping / substep",settingsPage,0,1,.025,.01);
        ground=new QCheckBox("Ground plane",settingsPage);ground->setChecked(sceneGround);form->addRow("Collisions",ground);
        collision=new QCheckBox("Static and animated scene bounds",settingsPage);collision->setChecked(true);form->addRow("",collision);
        selfCollision=new QCheckBox("Strand / cloth self-contact",settingsPage);selfCollision->setObjectName("secondarySelfCollision");
        selfCollision->setToolTip("Separate unlinked particles and test strand segments or cloth triangles. Adjacent topology is excluded; increases bake cost.");form->addRow("",selfCollision);
        thickness=decimal(form,"Particle radius (m)",settingsPage,0,4,.035,.01);thickness->setObjectName("secondaryRadius");
        friction=decimal(form,"Contact friction",settingsPage,0,1,.15);
        iterations=integral(form,"Constraint iterations",settingsPage,2,20,8);
        substeps=integral(form,"Simulation substeps",settingsPage,1,16,6);
        state=new QLabel(this);state->setWordWrap(true);state->setObjectName("secondaryState");root->addWidget(state);
        auto* actions=new QDialogButtonBox(QDialogButtonBox::Cancel,this);
        auto* reset=actions->addButton("Reset settings",QDialogButtonBox::ResetRole);
        bake=actions->addButton("Bake to timeline",QDialogButtonBox::AcceptRole);bake->setObjectName("primaryButton");root->addWidget(actions);
        connect(topology,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int){loadSettings();});
        connect(reset,&QPushButton::clicked,this,[this]{loadSettings(true);});
        connect(columns,qOverload<int>(&QSpinBox::valueChanged),this,[this](int){refresh();});
        connect(frames,qOverload<int>(&QSpinBox::valueChanged),this,[this](int){refresh();});
        connect(thickness,qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this](double){refresh();});
        connect(selfCollision,&QCheckBox::toggled,this,[this](bool){refresh();});
        connect(actions,&QDialogButtonBox::rejected,this,&QDialog::reject);
        connect(actions,&QDialogButtonBox::accepted,this,[this]{if(bake->isEnabled()){resultObject=settings();rememberSettings();accept();}});
        loadSettings();
    }
    QString config()const{return resultObject.isEmpty()?QString():QString::fromUtf8(QJsonDocument(resultObject).toJson(QJsonDocument::Compact));}
};
}
