#pragma once
#include "LucideIcons.hpp"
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
#include <QScrollBar>
#include <QTabWidget>
#include <QTabBar>
#include <QSet>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <array>
#include <cmath>

namespace MotionForge::Ui {
class RigCombo final:public QComboBox {
public:
    explicit RigCombo(QWidget* parent):QComboBox(parent){setObjectName("rigTarget");}
protected:
    void paintEvent(QPaintEvent* event) override {
        QComboBox::paintEvent(event);
        QPainter painter(this);
        const int iconSize=std::max(14,fontMetrics().height());
        const auto color=palette().color(isEnabled()?QPalette::Active:QPalette::Disabled,QPalette::Text);
        LineIcon("chevron-down",color,iconSize).paint(&painter,QRect(width()-iconSize-8,(height()-iconSize)/2,iconSize,iconSize));
    }
};
class RigWorkspace final: public QDialog {
    QMap<QString,QJsonObject> joints,targets;
    QMap<QString,QTreeWidgetItem*> items;
    QTreeWidget* hierarchy=nullptr;
    QSplitter* split=nullptr;
    QTabWidget* editorTabs=nullptr;
    QLineEdit *search,*name;
    QLabel *state,*limits,*ikHint,*offsetLabel;
    QComboBox *target,*pole,*parent;
    QDoubleSpinBox *blend,*offset,*jointLimit;
    std::array<QDoubleSpinBox*,12> pose{};
    QPushButton *applyPose,*applyIk,*bakePose,*applyLimit,*rename,*select,*wrap,*child,*capture,*restore,*mirror,*duplicate,*remove,*reparent;
    QJsonObject command;
    QString selected;
    bool loading=false,chainMode=false;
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
            const auto source=selected;
            if(!independent(source,it.key())||(!onlyBones&&chainMode&&source==it.key()))continue;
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
        chainMode=!ik&&j.value("chainTagged").toBool();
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
        offsetLabel->setText(chainMode?"Chain joint count":"Pole offset");
        offset->setRange(chainMode?2:-36000,chainMode?std::max(2,j.value("chainLength").toInt()):36000);
        offset->setDecimals(chainMode?0:2);offset->setSuffix(chainMode?"":"°");
        offset->setValue(chainMode?std::clamp(j.value("chainDepth").toInt(2),2,std::max(2,j.value("chainLength").toInt())):j.value("poleOffset").toDouble());
        target->setEnabled(editable&&(ik||chainMode));pole->setEnabled(editable&&(ik||chainMode));blend->setEnabled(editable&&(ik||chainMode));offset->setEnabled(editable&&(ik||chainMode));
        ikHint->setText(chainMode?QString("Live IK: choose a target and 2–%1 joints. The weight is keyframed; zero restores authored FK. %2").arg(j.value("chainLength").toInt()).arg(j.value("liveStatus").toString()):
            "Choose independent targets. Blend the existing authored pose with IK at the playhead.");
        jointLimit->setValue(j.value("ikLimit").toDouble(180));
        jointLimit->setEnabled(editable&&chainMode);applyLimit->setEnabled(editable&&chainMode);
        jointLimit->setVisible(chainMode);applyLimit->setVisible(chainMode);
        applyIk->setText(chainMode?"Apply live IK / FK":"Apply IK / FK");
        bakePose->setVisible(chainMode);bakePose->setEnabled(editable&&chainMode&&j.value("chainLength").toInt()>=2&&j.value("ikBlend").toDouble()<=0);
        parent->setEnabled(editable&&rigid);
        select->setEnabled(valid);applyPose->setEnabled(editable);
        applyIk->setEnabled(editable&&(ik||chainMode));rename->setEnabled(editable);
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
        split=new QSplitter(Qt::Horizontal,this);split->setChildrenCollapsible(false);layout->addWidget(split,1);
        auto* left=new QWidget(split);left->setMinimumWidth(126);auto* leftLayout=new QVBoxLayout(left);leftLayout->setContentsMargins(0,0,0,0);
        search=new QLineEdit(left);search->setPlaceholderText("Find a bone or model part…");leftLayout->addWidget(search);
        hierarchy=new QTreeWidget(left);hierarchy->setObjectName("rigHierarchy");hierarchy->setHeaderLabels({"Joint","Type"});hierarchy->setUniformRowHeights(true);
        hierarchy->header()->setSectionResizeMode(0,QHeaderView::Stretch);hierarchy->header()->setSectionResizeMode(1,QHeaderView::ResizeToContents);hierarchy->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);leftLayout->addWidget(hierarchy,1);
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
        auto* editor=new QWidget(split);editor->setMinimumWidth(285);
        auto* editorLayout=new QVBoxLayout(editor);editorLayout->setContentsMargins(0,0,0,0);
        state=new QLabel(editor);state->setWordWrap(true);state->setObjectName("dialogSubtitle");editorLayout->addWidget(state);
        editorTabs=new QTabWidget(editor);editorTabs->setObjectName("rigEditorTabs");editorTabs->setDocumentMode(false);editorTabs->tabBar()->setDrawBase(false);
        editorLayout->addWidget(editorTabs,1);
        split->addWidget(left);split->addWidget(editor);split->setStretchFactor(0,1);split->setStretchFactor(1,3);split->setSizes({210,650});
        const auto page=[&](const QString& title){
            auto* scroll=new QScrollArea(editorTabs);scroll->setWidgetResizable(true);
            scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            auto* contents=new QWidget(scroll);contents->setObjectName("rigInspectorSurface");
            auto* column=new QVBoxLayout(contents);column->setContentsMargins(8,8,8,8);column->setSpacing(8);
            scroll->setWidget(contents);editorTabs->addTab(scroll,title);return contents;
        };
        auto* right=page("Pose");auto* rightLayout=static_cast<QVBoxLayout*>(right->layout());
        auto* nameLabel=new QLabel("Joint name",right);rightLayout->addWidget(nameLabel);
        auto* nameRow=new QHBoxLayout;name=new QLineEdit(right);name->setMaxLength(128);name->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);rename=new QPushButton("Rename",right);
        nameRow->addWidget(name,1);nameRow->addWidget(rename);rightLayout->addLayout(nameRow);
        const auto numberField=[](QDoubleSpinBox* field){
            field->setObjectName("rigNumber");field->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
            field->setMinimumWidth(0);field->setButtonSymbols(QAbstractSpinBox::NoButtons);
            field->setAlignment(Qt::AlignLeft);field->setKeyboardTracking(false);
        };
        const QStringList labels={"Position","Rotation","Scale","Bend"};
        for(int r=0;r<4;++r){
            auto* groupTitle=new QLabel(labels[r],right);groupTitle->setObjectName("sectionTitle");rightLayout->addWidget(groupTitle);
            auto* row=new QHBoxLayout;row->setSpacing(5);rightLayout->addLayout(row);
            for(int c=0;c<3;++c){
                auto* field=new QWidget(right);field->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
                auto* column=new QVBoxLayout(field);column->setContentsMargins(0,0,0,0);column->setSpacing(3);
                auto* axis=new QLabel(QString("XYZ").mid(c,1),field);axis->setObjectName("dialogSubtitle");column->addWidget(axis);
                auto* v=new QDoubleSpinBox(field);v->setDecimals(3);v->setRange(-16000000,16000000);v->setSingleStep(r==2?.05:1.);
                numberField(v);if(r==1||r==3)v->setSuffix("°");
                v->setAccessibleName(labels[r]+" "+QString("XYZ").mid(c,1));pose[r*3+c]=v;column->addWidget(v);row->addWidget(field,1);
            }
        }
        limits=new QLabel(right);limits->setWordWrap(true);limits->setObjectName("dialogSubtitle");rightLayout->addWidget(limits);
        applyPose=new QPushButton("Apply pose at playhead",right);applyPose->setObjectName("primaryButton");rightLayout->addStretch();
        auto* ikPage=page("IK / FK");auto* ikLayout=static_cast<QVBoxLayout*>(ikPage->layout());
        ikHint=new QLabel("Choose independent targets. Blend the existing authored pose with IK at the playhead.",ikPage);ikHint->setWordWrap(true);ikHint->setObjectName("dialogSubtitle");ikLayout->addWidget(ikHint);
        target=new RigCombo(ikPage);pole=new RigCombo(ikPage);
        for(auto* box:{target,pole}){box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);box->setMinimumContentsLength(0);box->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);}
        ikLayout->addWidget(new QLabel("IK target",ikPage));ikLayout->addWidget(target);
        ikLayout->addWidget(new QLabel("Pole target",ikPage));ikLayout->addWidget(pole);
        blend=new QDoubleSpinBox(ikPage);numberField(blend);blend->setRange(0,100);blend->setDecimals(1);blend->setSuffix("%");
        ikLayout->addWidget(new QLabel("IK weight",ikPage));ikLayout->addWidget(blend);
        offset=new QDoubleSpinBox(ikPage);numberField(offset);offset->setRange(-36000,36000);offset->setDecimals(2);offset->setSuffix("°");
        offsetLabel=new QLabel("Pole offset",ikPage);ikLayout->addWidget(offsetLabel);ikLayout->addWidget(offset);
        auto* ikMode=new QHBoxLayout;auto* fk=new QPushButton("FK · 0%",ikPage);auto* fullIk=new QPushButton("IK · 100%",ikPage);ikMode->addWidget(fk);ikMode->addWidget(fullIk);ikLayout->addLayout(ikMode);
        jointLimit=new QDoubleSpinBox(ikPage);numberField(jointLimit);jointLimit->setRange(0,180);jointLimit->setDecimals(1);
        jointLimit->setPrefix("Joint deviation: ");jointLimit->setSuffix("° from FK");ikLayout->addWidget(jointLimit);
        applyLimit=new QPushButton("Set joint angular limit",ikPage);ikLayout->addWidget(applyLimit);
        bakePose=new QPushButton("Bake pose into rotation keys",ikPage);ikLayout->addWidget(bakePose);
        applyIk=new QPushButton("Apply IK / FK",ikPage);applyIk->setObjectName("primaryButton");ikLayout->addStretch();
        auto* hierarchyPage=page("Hierarchy");auto* hierarchyLayout=static_cast<QVBoxLayout*>(hierarchyPage->layout());
        auto* hierarchyTitle=new QLabel("Rigid hierarchy",hierarchyPage);hierarchyTitle->setObjectName("sectionTitle");hierarchyLayout->addWidget(hierarchyTitle);
        auto* hierarchyHint=new QLabel("Editable rigid bones only. Original imported model topology is preserved.",hierarchyPage);hierarchyHint->setObjectName("dialogSubtitle");hierarchyHint->setWordWrap(true);hierarchyLayout->addWidget(hierarchyHint);
        wrap=new QPushButton("Create rig root",hierarchyPage);child=new QPushButton("Add child bone",hierarchyPage);
        capture=new QPushButton("Capture rest pose",hierarchyPage);restore=new QPushButton("Restore rest pose",hierarchyPage);
        mirror=new QPushButton("Mirror local X",hierarchyPage);duplicate=new QPushButton("Duplicate bone branch",hierarchyPage);remove=new QPushButton("Delete empty bone",hierarchyPage);
        remove->setObjectName("dangerButton");
        const QList<QPushButton*> editButtons={wrap,child,capture,restore,mirror,duplicate,remove};
        for(auto* button:editButtons)hierarchyLayout->addWidget(button);
        parent=new RigCombo(hierarchyPage);parent->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);parent->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Fixed);
        reparent=new QPushButton("Reparent",hierarchyPage);hierarchyLayout->addWidget(new QLabel("Parent bone",hierarchyPage));hierarchyLayout->addWidget(parent);hierarchyLayout->addWidget(reparent);hierarchyLayout->addStretch();
        const auto adaptTree=[this]{hierarchy->setColumnHidden(1,hierarchy->viewport()->width()<210);};
        connect(split,&QSplitter::splitterMoved,this,[adaptTree](int,int){adaptTree();});
        auto* footerRow=new QHBoxLayout;layout->addLayout(footerRow);
        auto* actionStack=new QStackedWidget(this);actionStack->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);
        actionStack->addWidget(applyPose);actionStack->addWidget(applyIk);actionStack->addWidget(new QWidget(actionStack));
        connect(editorTabs,&QTabWidget::currentChanged,actionStack,&QStackedWidget::setCurrentIndex);
        actionStack->setCurrentIndex(editorTabs->currentIndex());footerRow->addWidget(actionStack);
        footerRow->addStretch();
        auto* footer=new QDialogButtonBox(QDialogButtonBox::Close,this);
        select=footer->addButton("Select in editor",QDialogButtonBox::ActionRole);
        footerRow->addWidget(footer);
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
            returnAction(chainMode?"livechain":"ik",{{"target",target->currentData().toString()},{"pole",pole->currentData().toString()},{"blend",blend->value()/100},{"offset",offset->value()},{"depth",chainMode?offset->value():0}});
        });
        connect(applyLimit,&QPushButton::clicked,this,[this]{returnAction("jointlimit",{{"limit",jointLimit->value()}});});
        connect(bakePose,&QPushButton::clicked,this,[this]{
            if(target->currentData().toString().isEmpty()||blend->value()<=0)return;
            returnAction("chain",{{"target",target->currentData().toString()},{"pole",pole->currentData().toString()},{"blend",blend->value()/100},{"depth",offset->value()}});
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
protected:
    void resizeEvent(QResizeEvent* event) override {
        QDialog::resizeEvent(event);
        if(hierarchy)hierarchy->setColumnHidden(1,width()<740||hierarchy->viewport()->width()<210);
    }
public:
    QString result() const {return command.isEmpty()?QString():QString::fromUtf8(QJsonDocument(command).toJson(QJsonDocument::Compact));}
};
}
