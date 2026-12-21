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
    QCheckBox *ground,*collision;
    QListWidget* tracks;
    QLabel* state;
    QPushButton* bake;
    QJsonObject resultObject;
    int count;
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
            {"ground",ground->isChecked()},{"collision",collision->isChecked()}};
    }
    void refresh(){
        const bool cloth=topology->currentData().toString()=="cloth";
        columns->setEnabled(cloth);
        int fixed=cloth?columns->value():1;
        const bool valid=count>=2&&(!cloth||(count%fixed==0&&count/fixed>=2));
        for(int i=0;i<count;++i){
            auto* item=tracks->item(i);
            item->setIcon(LineIcon(i<fixed?"check":"activity",palette().color(QPalette::Text),16));
            item->setText(item->data(Qt::UserRole).toString()+(i<fixed?" · Anchor":" · Simulated"));
        }
        state->setText(valid?QString("%1 pinned, %2 simulated · %3 frames. Existing anchors unchanged.")
            .arg(fixed).arg(count-fixed).arg(frames->value()+1):"Cloth requires at least two rows and a column count that divides the selected tracks.");
        bake->setEnabled(valid);
    }
public:
    SecondaryMotionStudio(const QStringList& names,bool sceneGround,QWidget* parent=nullptr)
        :QDialog(parent),count(names.size()),frameLimit(std::max(1,std::min(900,4096/std::max(2,count)-1)))
    {
        setWindowTitle("Secondary Motion · MotionForge");setMinimumSize(580,470);resize(790,630);
        auto* root=new QVBoxLayout(this);
        auto* heading=new QLabel("Secondary Motion",this);heading->setObjectName("dialogHeading");root->addWidget(heading);
        auto* explanation=new QLabel("Bake a chain, hair strand or cloth grid from selected root object tracks. Track order defines the links; the first track or first cloth row stays animated.",this);
        explanation->setObjectName("dialogSubtitle");explanation->setWordWrap(true);root->addWidget(explanation);
        auto* body=new QHBoxLayout;root->addLayout(body,1);
        auto* left=new QVBoxLayout;body->addLayout(left,1);
        topology=new QComboBox(this);topology->setObjectName("secondaryTopology");
        topology->addItem("Chain","chain");topology->addItem("Hair strand","hair");topology->addItem("Cloth grid","cloth");left->addWidget(topology);
        tracks=new QListWidget(this);tracks->setObjectName("secondaryTracks");tracks->setAccessibleName("Ordered scene tracks");
        for(const auto& name:names){auto* item=new QListWidgetItem(name.left(256),tracks);item->setData(Qt::UserRole,name.left(256));}
        left->addWidget(tracks,1);
        auto* scroll=new QScrollArea(this);scroll->setWidgetResizable(true);body->addWidget(scroll,2);
        auto* settingsPage=new QWidget(scroll);auto* form=new QFormLayout(settingsPage);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);form->setRowWrapPolicy(QFormLayout::WrapLongRows);scroll->setWidget(settingsPage);
        columns=integral(form,"Cloth columns",settingsPage,2,std::max(2,std::min(16,count/2)),2);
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
        collision=new QCheckBox("Static scene bounds",settingsPage);collision->setChecked(true);form->addRow("",collision);
        thickness=decimal(form,"Particle radius (m)",settingsPage,0,4,.035,.01);
        friction=decimal(form,"Contact friction",settingsPage,0,1,.15);
        iterations=integral(form,"Constraint iterations",settingsPage,2,20,8);
        substeps=integral(form,"Simulation substeps",settingsPage,1,16,6);
        state=new QLabel(this);state->setWordWrap(true);state->setObjectName("secondaryState");root->addWidget(state);
        auto* actions=new QDialogButtonBox(QDialogButtonBox::Cancel,this);
        bake=actions->addButton("Bake to timeline",QDialogButtonBox::AcceptRole);bake->setObjectName("primaryButton");root->addWidget(actions);
        connect(topology,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int){
            const auto mode=topology->currentData().toString();
            bend->setValue(mode=="hair"?.45:mode=="cloth"?.22:.12);
            refresh();
        });
        connect(columns,qOverload<int>(&QSpinBox::valueChanged),this,[this](int){refresh();});
        connect(frames,qOverload<int>(&QSpinBox::valueChanged),this,[this](int){refresh();});
        connect(actions,&QDialogButtonBox::rejected,this,&QDialog::reject);
        connect(actions,&QDialogButtonBox::accepted,this,[this]{if(bake->isEnabled()){resultObject=settings();accept();}});
        refresh();
    }
    QString config()const{return resultObject.isEmpty()?QString():QString::fromUtf8(QJsonDocument(resultObject).toJson(QJsonDocument::Compact));}
};
}
