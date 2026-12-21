#pragma once
// Native timeline-backed rig editor. Imported immutable joint topology is
// preserved; only authored rigid bones support changes to hierarchy.
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGridLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QPushButton>
#include <QScrollArea>
#include <QSet>
#include <QSignalBlocker>
#include <QSplitter>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <array>
#include <cmath>

namespace MotionForge::Ui {
class RigWorkspace final: public QDialog {
    QMap<QString,QJsonObject> joints,targets;
    QMap<QString,QTreeWidgetItem*> items;
    QTreeWidget* hierarchy;
    QLineEdit *search,*name;
    QLabel *state,*limits;
    QComboBox *target,*pole,*parent;
    QDoubleSpinBox *blend,*offset;
    std::array<QDoubleSpinBox*,12> pose{};
    QPushButton *applyPose,*applyIk,*rename,*select,*wrap,*child,*capture,*restore,*mirror,*duplicate,*remove,*reparent;
    QJsonObject command;
    QString selected;
    bool loading=false;
    static QString idOf(const QJsonObject& item){return item.value("id").toString();}
    bool independent(const QString& source,const QString& candidate) const {
        if(candidate.isEmpty())return true;
        QSet<QString> visited;
        QString current=candidate;
        for(int depth=0;depth<2048;++depth){
            if(current.isEmpty())return true;
            if(current==source||visited.contains(current)||!targets.contains(current))return false;
            visited.insert(current);current=targets.value(current).value("parent").toString();
        }
        return false;
    }
    static double number(const QJsonArray& a,int i,double fallback){
        const auto v=a.at(i);return v.isDouble()&&std::isfinite(v.toDouble())?v.toDouble():fallback;
    }
    void returnAction(const QString& action,QJsonObject args={}){
        if(selected.isEmpty()||!joints.contains(selected))return;
        args.insert("action",action);args.insert("id",selected);command=args;accept();
    }
    void fillTargets(QComboBox* box,const QString& prior,bool onlyBones){
        const QSignalBlocker guard(box);
        box->clear();box->addItem(onlyBones?"Scene root":"None",QString());
        const auto& data=onlyBones?joints:targets;
        for(auto it=data.constBegin();it!=data.constEnd();++it){
            if(!independent(selected,it.key()))continue;
            const auto v=it.value();
            if(onlyBones&&(!v.value("rigid").toBool()||v.value("locked").toBool()))continue;
            if(!onlyBones&&!v.value("eligible").toBool())continue;
            box->addItem(v.value("name").toString(),it.key());
        }
        box->setCurrentIndex(std::max(0,box->findData(prior)));
    }
    void setJoint(const QString& id){
        loading=true;
        selected=id;const auto j=joints.value(id);
        const bool valid=!j.isEmpty(),locked=j.value("locked").toBool(),rigid=j.value("rigid").toBool(),
            ik=j.value("ik").toBool(),editable=valid&&!locked;
        name->setText(j.value("name").toString());
        state->setText(valid?j.value("kind").toString()+(locked?" · Locked":" · Editable at playhead"):"Select a joint");
        const auto values=j.value("pose").toArray();
        const auto enabled=j.value("channels").toArray();
        const auto minimum=j.value("bendMin").toArray(),maximum=j.value("bendMax").toArray();
        QStringList limitText;
        for(int i=0;i<12;++i){
            const QSignalBlocker guard(pose[i]);
            const bool available=editable&&enabled.at(i).toBool();
            if(i>=9){
                const double lo=number(minimum,i-9,-180),hi=number(maximum,i-9,180);
                pose[i]->setRange(std::min(lo,hi),std::max(lo,hi));
                if(available)limitText.append(QString("XYZ").mid(i-9,1)+": "+QString::number(lo,'g',6)+"° … "+QString::number(hi,'g',6)+"°");
            }
            pose[i]->setValue(number(values,i,i>=6&&i<9?1:0));
            pose[i]->setEnabled(available);
        }
        limits->setText(limitText.isEmpty()?"No authored bend axes on this joint.":("Authored bend limits: "+limitText.join(" · ")));
        fillTargets(target,j.value("ikTarget").toString(),false);
        fillTargets(pole,j.value("poleTarget").toString(),false);
        fillTargets(parent,j.value("parent").toString(),true);
        blend->setValue(std::clamp(j.value("ikBlend").toDouble()*100,0.,100.));
        offset->setValue(j.value("poleOffset").toDouble());
        target->setEnabled(editable&&ik);pole->setEnabled(editable&&ik);blend->setEnabled(editable&&ik);offset->setEnabled(editable&&ik);
        parent->setEnabled(editable&&rigid);
        select->setEnabled(valid);applyPose->setEnabled(editable);
        applyIk->setEnabled(editable&&ik);rename->setEnabled(editable);
        wrap->setEnabled(editable&&!rigid&&j.value("canWrap").toBool());
        child->setEnabled(editable&&rigid);capture->setEnabled(editable&&rigid);
        restore->setEnabled(editable&&rigid&&j.value("hasRest").toBool());
        mirror->setEnabled(editable&&rigid);
        duplicate->setEnabled(editable&&rigid&&j.value("canDuplicate").toBool());
        remove->setEnabled(editable&&rigid&&j.value("leaf").toBool());
        reparent->setEnabled(editable&&rigid);
        loading=false;
    }
    void filter(){
        const auto query=search->text().trimmed();
        for(auto* item:items)item->setHidden(!item->text(0).contains(query,Qt::CaseInsensitive)&&!item->text(1).contains(query,Qt::CaseInsensitive));
        // Keep ancestors visible even when only a descendant matches.
        for(auto* item:items)if(!item->isHidden())for(auto* p=item->parent();p;p=p->parent())p->setHidden(false);
        if(!query.isEmpty())hierarchy->expandAll();
    }
public:
    explicit RigWorkspace(const QJsonObject& snapshot,QWidget* parentWidget=nullptr):QDialog(parentWidget){
        setObjectName("rigWorkspace");setWindowTitle("Bone Editor · MotionForge");resize(900,630);setMinimumSize(500,400);
        for(const auto& v:snapshot.value("targets").toArray()){
            const auto row=v.toObject();const auto id=idOf(row);
            if(!id.isEmpty()&&!targets.contains(id))targets.insert(id,row);
        }
        for(const auto& v:snapshot.value("joints").toArray()){
            const auto row=v.toObject();const auto id=idOf(row);
            if(!id.isEmpty()&&!joints.contains(id))joints.insert(id,row);
        }
        auto* layout=new QVBoxLayout(this);
        auto* title=new QLabel("Skeleton & pose",this);title->setObjectName("dialogHeading");layout->addWidget(title);
        auto* hint=new QLabel("Frame "+QString::number(snapshot.value("frame").toDouble(),'g',8)+" · Edits use native timeline history. Imported joint topology is preserved.",this);
        hint->setWordWrap(true);layout->addWidget(hint);
        auto* split=new QSplitter(Qt::Horizontal,this);layout->addWidget(split,1);
        auto* left=new QWidget(split);auto* leftLayout=new QVBoxLayout(left);leftLayout->setContentsMargins(0,0,0,0);
        search=new QLineEdit(left);search->setPlaceholderText("Find a bone or model part…");leftLayout->addWidget(search);
        hierarchy=new QTreeWidget(left);hierarchy->setObjectName("rigHierarchy");hierarchy->setHeaderLabels({"Joint","Type"});hierarchy->setUniformRowHeights(true);
        hierarchy->header()->setSectionResizeMode(0,QHeaderView::Stretch);hierarchy->header()->setSectionResizeMode(1,QHeaderView::ResizeToContents);leftLayout->addWidget(hierarchy,1);
        for(auto it=joints.constBegin();it!=joints.constEnd();++it){
            auto* item=new QTreeWidgetItem(QStringList{it.value().value("name").toString(),it.value().value("kind").toString()});
            item->setData(0,Qt::UserRole,it.key());if(it.value().value("locked").toBool())item->setToolTip(0,"Locked");
            items.insert(it.key(),item);
        }
        for(auto it=items.constBegin();it!=items.constEnd();++it){
            const auto par=joints.value(it.key()).value("parent").toString();
            if(items.contains(par)&&independent(it.key(),par))items.value(par)->addChild(it.value());
            else hierarchy->addTopLevelItem(it.value());
        }
        hierarchy->expandToDepth(1);
        auto* scroll=new QScrollArea(split);scroll->setWidgetResizable(true);auto* right=new QWidget(scroll);
        auto* rightLayout=new QVBoxLayout(right);scroll->setWidget(right);
        split->addWidget(left);split->addWidget(scroll);split->setStretchFactor(0,2);split->setStretchFactor(1,3);split->setSizes({310,530});
        state=new QLabel(right);state->setWordWrap(true);rightLayout->addWidget(state);
        auto* form=new QFormLayout;form->setRowWrapPolicy(QFormLayout::WrapLongRows);rightLayout->addLayout(form);
        auto* nameRow=new QHBoxLayout;name=new QLineEdit(right);name->setMaxLength(128);rename=new QPushButton("Rename",right);nameRow->addWidget(name,1);nameRow->addWidget(rename);form->addRow("Name",nameRow);
        auto* transform=new QGridLayout;rightLayout->addLayout(transform);
        for(int i=0;i<3;++i)transform->addWidget(new QLabel(QString("XYZ").mid(i,1),right),0,i+1);
        const QStringList labels={"Position","Rotation","Scale","Bend"};
        for(int r=0;r<4;++r){
            transform->addWidget(new QLabel(labels[r],right),r+1,0);
            for(int c=0;c<3;++c){
                auto* v=new QDoubleSpinBox(right);v->setDecimals(3);v->setRange(-16000000,16000000);v->setSingleStep(r==2?.05:1.);
                v->setKeyboardTracking(false);if(r==1||r==3)v->setSuffix("°");
                v->setAccessibleName(labels[r]+" "+QString("XYZ").mid(c,1));pose[r*3+c]=v;transform->addWidget(v,r+1,c+1);
            }
        }
        limits=new QLabel(right);limits->setWordWrap(true);rightLayout->addWidget(limits);
        applyPose=new QPushButton("Apply pose at playhead",right);applyPose->setObjectName("primaryButton");rightLayout->addWidget(applyPose);
        auto* ikTitle=new QLabel("IK / FK",right);ikTitle->setObjectName("dialogHeading");rightLayout->addWidget(ikTitle);
        auto* ikForm=new QFormLayout;ikForm->setRowWrapPolicy(QFormLayout::WrapLongRows);rightLayout->addLayout(ikForm);
        target=new QComboBox(right);pole=new QComboBox(right);target->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);pole->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        target->setMinimumContentsLength(10);pole->setMinimumContentsLength(10);ikForm->addRow("IK target",target);ikForm->addRow("Pole target",pole);
        blend=new QDoubleSpinBox(right);blend->setRange(0,100);blend->setDecimals(1);blend->setSuffix("%");ikForm->addRow("IK weight",blend);
        offset=new QDoubleSpinBox(right);offset->setRange(-36000,36000);offset->setDecimals(2);offset->setSuffix("°");ikForm->addRow("Pole offset",offset);
        auto* ikMode=new QHBoxLayout;auto* fk=new QPushButton("FK · 0%",right);auto* fullIk=new QPushButton("IK · 100%",right);ikMode->addWidget(fk);ikMode->addWidget(fullIk);rightLayout->addLayout(ikMode);
        applyIk=new QPushButton("Apply IK / FK",right);rightLayout->addWidget(applyIk);
        auto* hierarchyTitle=new QLabel("Rigid hierarchy",right);hierarchyTitle->setObjectName("dialogHeading");rightLayout->addWidget(hierarchyTitle);
        auto* actions=new QGridLayout;rightLayout->addLayout(actions);
        wrap=new QPushButton("Create rig root",right);child=new QPushButton("Add child bone",right);
        capture=new QPushButton("Capture rest pose",right);restore=new QPushButton("Restore rest pose",right);
        mirror=new QPushButton("Mirror local X",right);duplicate=new QPushButton("Duplicate bone branch",right);remove=new QPushButton("Delete empty bone",right);
        const QList<QPushButton*> editButtons={wrap,child,capture,restore,mirror,duplicate,remove};
        for(int i=0;i<editButtons.size();++i)actions->addWidget(editButtons[i],i/2,i%2);
        auto* parentRow=new QHBoxLayout;parent=new QComboBox(right);parent->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);parent->setMinimumContentsLength(10);reparent=new QPushButton("Reparent",right);parentRow->addWidget(parent,1);parentRow->addWidget(reparent);rightLayout->addLayout(parentRow);rightLayout->addStretch();
        auto* footer=new QDialogButtonBox(QDialogButtonBox::Close,this);select=footer->addButton("Select in editor",QDialogButtonBox::ActionRole);layout->addWidget(footer);
        connect(footer,&QDialogButtonBox::rejected,this,&QDialog::reject);
        connect(search,&QLineEdit::textChanged,this,[this]{filter();});
        connect(hierarchy,&QTreeWidget::currentItemChanged,this,[this,fk,fullIk](QTreeWidgetItem* row,QTreeWidgetItem*){
            setJoint(row?row->data(0,Qt::UserRole).toString():QString());fk->setEnabled(blend->isEnabled());fullIk->setEnabled(blend->isEnabled());
        });
        connect(fk,&QPushButton::clicked,this,[this]{if(blend->isEnabled())blend->setValue(0);});
        connect(fullIk,&QPushButton::clicked,this,[this]{if(blend->isEnabled())blend->setValue(100);});
        connect(target,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int){if(!loading&&target->currentData().toString().isEmpty())blend->setValue(0);});
        connect(applyPose,&QPushButton::clicked,this,[this]{
            QJsonArray values;for(auto* item:pose)values.append(item->value());returnAction("pose",{{"pose",values}});
        });
        connect(applyIk,&QPushButton::clicked,this,[this]{
            if(target->currentData().toString().isEmpty())blend->setValue(0);
            returnAction("ik",{{"target",target->currentData().toString()},{"pole",pole->currentData().toString()},{"blend",blend->value()/100},{"offset",offset->value()}});
        });
        connect(rename,&QPushButton::clicked,this,[this]{returnAction("rename",{{"name",name->text().trimmed()}});});
        connect(reparent,&QPushButton::clicked,this,[this]{returnAction("parent",{{"parent",parent->currentData().toString()}});});
        connect(select,&QPushButton::clicked,this,[this]{returnAction("select");});
        const QStringList codes={"wrap","child","capture","restore","mirror","duplicate","delete"};
        for(int i=0;i<editButtons.size();++i)connect(editButtons[i],&QPushButton::clicked,this,[this,codes,i]{returnAction(codes[i]);});
        const auto id=snapshot.value("selected").toString();
        if(items.contains(id))hierarchy->setCurrentItem(items.value(id));
        else if(hierarchy->topLevelItemCount())hierarchy->setCurrentItem(hierarchy->topLevelItem(0));
        else setJoint(QString());
    }
    QString result() const {return command.isEmpty()?QString():QString::fromUtf8(QJsonDocument(command).toJson(QJsonDocument::Compact));}
};
}
