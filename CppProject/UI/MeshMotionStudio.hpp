#pragma once
#include "../SecondaryMotion/MeshMotionCache.hpp"
#include <QDialog>
#include <QComboBox>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QPushButton>
#include <QLabel>

namespace MotionForge::Ui {
class MeshMotionStudio final:public QDialog{
    QComboBox *mode,*axis,*side;
    QCheckBox *island,*ground,*collision,*self;
    QSpinBox *frames,*steps,*iterations;
    QDoubleSpinBox *pin,*stretch,*bend,*gravity,*damping,*thickness,*friction,*wind[3];
    QDoubleSpinBox* scalar(QFormLayout* f,const QString& label,double lo,double hi,double value){
        auto* w=new QDoubleSpinBox(this);w->setDecimals(3);w->setRange(lo,hi);w->setValue(value);f->addRow(label,w);return w;
    }
    QSpinBox* integer(QFormLayout* f,const QString& label,int lo,int hi,int value){
        auto* w=new QSpinBox(this);w->setRange(lo,hi);w->setValue(value);f->addRow(label,w);return w;
    }
public:
    MeshMotionStudio(const QString& label,bool hasGround,QWidget* parent=nullptr):QDialog(parent){
        setWindowTitle("Cloth & hair mesh simulation");resize(520,650);
        auto* layout=new QVBoxLayout(this);
        auto* title=new QLabel("Mesh deformation · "+label.left(120),this);title->setWordWrap(true);title->setObjectName("dialogHeading");layout->addWidget(title);
        auto* hint=new QLabel("Simulate real welded mesh vertices. Choose the attachment side in source-local coordinates. Hair uses connected polygon cards; each card can attach independently. The bake samples current animated bone and host transforms.",this);hint->setWordWrap(true);layout->addWidget(hint);
        auto* f=new QFormLayout;layout->addLayout(f);
        mode=new QComboBox(this);mode->addItem("Cloth / garment","cloth");mode->addItem("Hair cards / ribbons","hair");f->addRow("Mesh type",mode);
        axis=new QComboBox(this);axis->addItems({"Local X","Local Y","Local Z"});axis->setCurrentIndex(2);f->addRow("Attachment axis",axis);
        side=new QComboBox(this);side->addItems({"Highest coordinates","Lowest coordinates"});f->addRow("Attachment side",side);
        pin=scalar(f,"Pinned fraction",0,.9,.12);island=new QCheckBox("Pin each connected island separately",this);island->setChecked(true);f->addRow(island);
        frames=integer(f,"Bake frames",1,MeshMotion::FrameLimit,60);steps=integer(f,"Substeps",1,16,5);iterations=integer(f,"Iterations",1,20,6);
        stretch=scalar(f,"Stretch resistance",0,1,.96);bend=scalar(f,"Bend resistance",0,1,.2);
        gravity=scalar(f,"Gravity multiplier",0,5,1);damping=scalar(f,"Damping",0,1,.04);thickness=scalar(f,"Thickness (blocks)",0,1,.015);friction=scalar(f,"Collision friction",0,1,.25);
        auto* windRow=new QWidget(this);auto* row=new QHBoxLayout(windRow);row->setContentsMargins(0,0,0,0);
        for(int i=0;i<3;i++){wind[i]=new QDoubleSpinBox(windRow);wind[i]->setRange(-20,20);wind[i]->setDecimals(2);wind[i]->setPrefix(QString("XYZ").mid(i,1)+" ");row->addWidget(wind[i]);}f->addRow("Wind (blocks/s²)",windRow);
        ground=new QCheckBox("Ground contact",this);ground->setChecked(hasGround);f->addRow(ground);
        collision=new QCheckBox("Use explicit scene collision proxies",this);collision->setChecked(true);f->addRow(collision);
        self=new QCheckBox("Self contact (small meshes: up to 128 welded vertices)",this);f->addRow(self);
        auto* buttons=new QDialogButtonBox(QDialogButtonBox::Cancel,this);auto* bake=buttons->addButton("Bake deformed mesh",QDialogButtonBox::AcceptRole);bake->setObjectName("primaryButton");layout->addWidget(buttons);
        connect(buttons,&QDialogButtonBox::accepted,this,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
        connect(mode,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int i){bend->setValue(i?.5:.2);damping->setValue(i?.08:.04);});
    }
    QString config()const{
        return QString::fromUtf8(QJsonDocument(QJsonObject{{"mode",mode->currentData().toString()},{"axis",axis->currentIndex()},
            {"high",side->currentIndex()==0},{"perIsland",island->isChecked()},{"pin",pin->value()},{"frames",frames->value()},
            {"substeps",steps->value()},{"iterations",iterations->value()},{"stretch",stretch->value()},{"bend",bend->value()},
            {"gravity",gravity->value()},{"damping",damping->value()},{"thickness",thickness->value()},{"friction",friction->value()},
            {"wind",QJsonArray{wind[0]->value(),wind[1]->value(),wind[2]->value()}},{"ground",ground->isChecked()},
            {"collision",collision->isChecked()},{"self",self->isChecked()}}).toJson(QJsonDocument::Compact));
    }
};
}
