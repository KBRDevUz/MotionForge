#pragma once
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QTableWidget>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QPalette>
#include <QScrollArea>
#include <QMessageBox>
#include <QListWidget>
#include <QSignalBlocker>
#include <QSizePolicy>
#include <QSettings>
#include "LucideIcons.hpp"

namespace MotionForge::Ui
{
    // The dialog is a request editor, not a scene database. Every result goes
    // back to the native editor for type/selection validation and history.
    class CinematicStudio final : public QDialog {
        QJsonObject data, reply;
        QString mode;
        QVBoxLayout* page = nullptr;
        QTableWidget* table = nullptr;
        QJsonArray rows;
        QLabel* count = nullptr;
        QCheckBox* unresolvedOnly = nullptr;
        QLineEdit* search = nullptr;
        QHBoxLayout* actions = nullptr;
        QFormLayout* form = nullptr;
        QListWidget* navigation = nullptr;

        QJsonObject row() const {
            if(!table||table->currentRow()<0)return {};
            auto* item=table->item(table->currentRow(),0);
            if(!item||table->isRowHidden(table->currentRow())||!item->isSelected())return {};
            const int i=item->data(Qt::UserRole).toInt();
            return i>=0&&i<rows.size()?rows.at(i).toObject():QJsonObject();
        }
        static QString str(const QJsonValue& v){
            if(v.isString())return v.toString();
            if(v.isBool())return v.toBool()?QString("Yes"):QString("No");
            if(v.isDouble())return QString::number(v.toDouble(),'f',v.toDouble()==int(v.toDouble())?0:2);
            return {};
        }
        void send(QString action,QJsonObject v={}) {
            v.insert("action",action);v.insert("mode",mode);reply=v;accept();
        }
        QPushButton* button(const QString& label,const QString& icon,QHBoxLayout* layout=nullptr){
            auto* b=new QPushButton(LineIcon(icon,palette().color(QPalette::ButtonText)),label,this);
            b->setMinimumHeight(32);
            (layout?layout:actions)->addWidget(b);return b;
        }
        template<class F> QPushButton* command(const QString& label,const QString& icon,F f,QHBoxLayout* layout=nullptr){
            auto* b=button(label,icon,layout);connect(b,&QPushButton::clicked,this,f);return b;
        }
        QSpinBox* integer(const QString& label,int lo,int hi,int val){
            auto* box=new QSpinBox(this);box->setRange(lo,hi);box->setValue(val);form->addRow(label,box);return box;
        }
        QDoubleSpinBox* number(const QString& label,double lo,double hi,double val,int decimals=2){
            auto* box=new QDoubleSpinBox(this);box->setRange(lo,hi);box->setDecimals(decimals);box->setValue(val);form->addRow(label,box);return box;
        }
        QComboBox* combo(const QString& label,const QStringList& labels,int index=0){
            auto* box=new QComboBox(this);box->addItems(labels);box->setCurrentIndex(index);form->addRow(label,box);return box;
        }
        QCheckBox* check(const QString& label,bool checked){
            auto* box=new QCheckBox(label,this);box->setChecked(checked);form->addRow(box);return box;
        }
        void section(const QString& label){
            auto* l=new QLabel(label,this);auto f=l->font();f.setBold(true);l->setFont(f);page->addWidget(l);
        }
        void hint(const QString& text){
            auto* l=new QLabel(text,this);l->setWordWrap(true);l->setTextInteractionFlags(Qt::TextSelectableByMouse);page->addWidget(l);
        }
        void formArea(){
            form=new QFormLayout;form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
            form->setLabelAlignment(Qt::AlignLeft);form->setSpacing(8);page->addLayout(form);
        }
        void actionArea(){actions=new QHBoxLayout;actions->setSpacing(6);page->addLayout(actions);}
        void listing(const QStringList& labels,const QStringList& keys,const QJsonArray& items){
            rows=items; search=new QLineEdit(this);search->setPlaceholderText("Search…");search->setAccessibleName("Filter scene items");page->addWidget(search);
            table=new QTableWidget(rows.size(),labels.size(),this);
            table->setHorizontalHeaderLabels(labels);table->verticalHeader()->hide();
            table->setSelectionBehavior(QAbstractItemView::SelectRows);table->setSelectionMode(QAbstractItemView::SingleSelection);
            table->setEditTriggers(QAbstractItemView::NoEditTriggers);table->setAlternatingRowColors(true);
            table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
            table->horizontalHeader()->setStretchLastSection(true);
            table->setMinimumHeight(168);
            for(int i=0;i<rows.size();++i){
                const auto obj=rows.at(i).toObject();
                for(int j=0;j<keys.size();++j) {
                    const QString value=str(obj.value(keys.at(j)));
                    auto* cell=new QTableWidgetItem(value);
                    cell->setToolTip(value);cell->setData(Qt::UserRole,i);table->setItem(i,j,cell);
                }
            }
            table->resizeColumnsToContents();
            for(int j=0;j<keys.size()-1;++j)table->setColumnWidth(j,qMin(220,qMax(76,table->columnWidth(j))));
            page->addWidget(table,1);
            count=new QLabel(QString("%1 items").arg(rows.size()),this);page->addWidget(count);
            connect(search,&QLineEdit::textChanged,this,[this](const QString&){refilter();});
        }
        void refilter(){
            const auto q=search->text().trimmed();int visible=0,first=-1;
            for(int i=0;i<table->rowCount();++i){
                bool match=q.isEmpty();
                for(int j=0;j<table->columnCount()&&!match;++j)match=table->item(i,j)->text().contains(q,Qt::CaseInsensitive);
                if(unresolvedOnly&&unresolvedOnly->isChecked())match=match&&rows.at(i).toObject().value("status").toString()!="Ready";
                table->setRowHidden(i,!match);if(match){++visible;if(first<0)first=i;}
            }
            if(first>=0&&(table->currentRow()<0||table->isRowHidden(table->currentRow())||table->selectedItems().isEmpty()))table->selectRow(first);
            if(first<0){table->clearSelection();table->setCurrentCell(-1,-1);}
            count->setText(QString("%1 / %2 items").arg(visible).arg(rows.size()));
        }
        void director(){
            section("Shots and camera cuts");
            listing({"Shot / marker","Start","End (exclusive)","Camera"},{"name","start","end","cameraName"},data.value("shots").toArray());
            formArea();
            auto* name=new QLineEdit("New shot",this);name->setMaxLength(128);form->addRow("Shot name",name);
            const int cursor=data.value("frame").toInt(),span=qMax(1,int(data.value("tempo").toDouble(20)*3));
            auto* start=integer("Start frame",0,1000000,cursor);
            auto* end=integer("End frame (exclusive)",1,1000000,qMin(1000000,cursor+span));
            auto* camera=new QComboBox(this);camera->addItem("Ordinary marker (no camera)",QString());
            for(const auto& value:data.value("cameras").toArray()){
                const auto c=value.toObject();camera->addItem(c.value("name").toString(),c.value("id").toString());
            }
            if(camera->count()>1)camera->setCurrentIndex(1);
            form->addRow("Render camera",camera);
            actionArea();
            auto* create=command("Add shot","plus",[=]{
                if(camera->currentData().toString().isEmpty()||end->value()<=start->value()){
                    QMessageBox::warning(this,"Shot range","Select a camera and an end frame later than the start.");return;
                }
                send("shot-save",{{"id",""},{"name",name->text()},{"start",start->value()},{"end",end->value()},{"camera",camera->currentData().toString()}});
            });
            Q_UNUSED(create);
            auto* update=command("Apply edit","save",[=]{
                const auto id=row().value("id").toString();if(id.isEmpty())return;
                if(!camera->currentData().toString().isEmpty()&&end->value()<=start->value())return;
                send("shot-save",{{"id",id},{"name",name->text()},{"start",start->value()},{"end",end->value()},{"camera",camera->currentData().toString()}});
            });
            actionArea();
            auto* jump=command("Go to","arrow-right",[=]{const auto r=row();if(!r.isEmpty())send("shot-jump",{{"id",r.value("id")}});});
            auto* render=command("Export shot","download",[=]{const auto r=row();if(!r.isEmpty())send("shot-export",{{"id",r.value("id")}});});
            auto* remove=command("Delete","trash",[=]{
                const auto r=row();if(!r.isEmpty()&&QMessageBox::question(this,"Delete timeline marker","Remove this marker and its camera assignment? Undo is available.")==QMessageBox::Yes)
                    send("shot-delete",{{"id",r.value("id")}});
            });
            const auto selected=[=]{
                const auto r=row();const bool valid=!r.isEmpty();
                update->setEnabled(valid);remove->setEnabled(valid);jump->setEnabled(valid);
                render->setEnabled(valid&&r.value("end").toInt()>r.value("start").toInt()&&!r.value("camera").toString().isEmpty());
                if(!valid)return;
                name->setText(r.value("name").toString());start->setValue(r.value("start").toInt());
                end->setValue(qMax(start->value()+1,r.value("end").toInt()));
                int i=camera->findData(r.value("camera").toString());camera->setCurrentIndex(qMax(0,i));
            };
            connect(table,&QTableWidget::itemSelectionChanged,this,selected);selected();
            section("Camera movement");
            formArea();
            auto* move=combo("Move",{"Dolly in","Dolly out","Truck left","Truck right","Crane up","Orbit left","Orbit right","Follow existing path"});
            auto* seconds=number("Duration (seconds)",.1,30,3,1);
            auto* distance=number("Distance (scene units)",.01,100000,32);
            actionArea();
            auto* apply=command("Insert camera move","plus",[=]{
                if(camera->currentData().toString().isEmpty())return;
                send("camera-move",{{"camera",camera->currentData().toString()},{"start",start->value()},{"preset",move->currentIndex()},{"seconds",seconds->value()},{"distance",distance->value()}});
            });
            apply->setEnabled(camera->count()>1);
            hint("Shot ranges switch the native render camera. Existing animation keys are never overwritten by camera moves.");
        }
        void audio(){
            section("Scene audio clips");
            listing({"Track","Source","Frame","Length (frames)","Volume %","Ready"},{"name","file","frame","length","volume","ready"},data.value("audio").toArray());
            formArea();
            auto* vol=number("Volume (%)",0,100,100,1);
            auto* pitch=number("Pitch (%)",50,200,100,1);
            auto* trim=number("Start offset (seconds)",0,3600,0,3);
            auto* adjust=number("End adjustment (seconds)",-3600,3600,0,3);
            auto* detail=new QLabel(this);detail->setWordWrap(true);form->addRow(detail);
            actionArea();
            auto* apply=command("Apply mix","save",[=]{auto r=row();if(!r.isEmpty())send("audio-edit",{{"id",r.value("id")},{"frame",r.value("frame")},{"volume",vol->value()},{"pitch",pitch->value()},{"trim",trim->value()},{"adjust",adjust->value()}});});
            auto* mute=command("Set volume to zero","x",[=]{vol->setValue(0);});
            auto* jump=command("Go to clip","arrow-right",[=]{auto r=row();if(!r.isEmpty())send("audio-jump",{{"id",r.value("id")},{"frame",r.value("frame")}});});
            actionArea();
            command("Add audio","folder-open",[=]{send("audio-import");});
            command("Minecraft sounds","search",[=]{send("audio-library");});
            auto changed=[=]{const auto r=row();bool valid=!r.isEmpty()&&!r.value("locked").toBool()&&r.value("ready").toBool();apply->setEnabled(valid);mute->setEnabled(valid);jump->setEnabled(!r.isEmpty());if(r.isEmpty()){detail->clear();return;}vol->setValue(r.value("volume").toDouble());pitch->setValue(r.value("pitch").toDouble());trim->setValue(r.value("trim").toDouble());adjust->setValue(r.value("adjust").toDouble());detail->setText(r.value("locked").toBool()?"Track locked":!r.value("ready").toBool()?"Missing source: use Asset Manager to relink.":"Changes update the exact native audio keyframe.");};
            connect(table,&QTableWidget::itemSelectionChanged,this,changed);changed();
        }
        void assets(){
            section("Project assets");
            listing({"Resource","Path / reference","Status","Uses"},{"name","path","status","uses"},data.value("assets").toArray());
            unresolvedOnly=new QCheckBox("Show unresolved files only",this);page->addWidget(unresolvedOnly);
            connect(unresolvedOnly,&QCheckBox::toggled,this,[this](bool){refilter();});
            actionArea();
            auto* relink=command("Relink / replace","folder-open",[=]{auto r=row();if(!r.isEmpty())send("asset-relink",{{"id",r.value("id")}});});
            auto* select=command("Inspect resource","arrow-right",[=]{auto r=row();if(!r.isEmpty())send("asset-select",{{"id",r.value("id")}});});
            command("Import assets","plus",[=]{send("asset-import");});
            auto changed=[=]{const auto r=row();relink->setEnabled(!r.isEmpty()&&r.value("relink").toBool());select->setEnabled(!r.isEmpty());};
            connect(table,&QTableWidget::itemSelectionChanged,this,changed);changed();
            hint("Resources are resolved by their saved identity, not by display name. Relinking uses the native file picker.");
        }
        void world(){
            section("Generate editable Minecraft terrain");
            hint("Original seed-based terrain, imported through MotionForge's real schematic pipeline. Existing resource packs supply the block textures.");
            formArea();
            auto* style=combo("Landscape",{"Flat grass stage","Rolling hills","Snowy spruce forest"},2);
            auto* width=integer("Width (blocks)",16,128,48);
            auto* depth=integer("Length (blocks)",16,128,48);
            auto* amplitude=integer("Relief (blocks)",0,20,7);
            auto* seed=integer("Seed",0,2147483647,1);
            actionArea();
            command("Generate and import","plus",[=]{send("world-generate",{{"style",style->currentIndex()},{"width",width->value()},{"depth",depth->value()},{"amplitude",amplitude->value()},{"seed",seed->value()}});});
            section("Existing worlds and structures");
            actionArea();
            command("Minecraft world","folder-open",[=]{send("world-import");});
            command("Import schematic","folder-open",[=]{send("world-schematic");});
            command("Block builder","layers",[=]{send("world-build");});
            page->addStretch(1);
        }
        void atmosphere(){
            section("Atmosphere and lighting");
            const auto env=data.value("environment").toObject();
            formArea();
            auto* time=number("Sky angle (degrees)",-360,360,env.value("time").toDouble(),1);
            auto* sun=number("Sunlight (%)",0,1000,env.value("sun").toDouble(),1);
            auto* bright=number("Environment brightness (%)",0,400,env.value("brightness").toDouble(),1);
            auto* fog=check("Fog enabled",env.value("fog").toBool());
            auto* physical=check("Atmospheric extinction",env.value("physical").toBool());
            auto* distance=number("Fog distance (scene units)",1,100000,env.value("distance").toDouble(),1);
            auto* size=number("Fog falloff size",0,100000,env.value("size").toDouble(),1);
            actionArea();
            command("Apply atmosphere","save",[=]{send("atmosphere",{{"time",time->value()},{"sun",sun->value()},{"brightness",bright->value()},{"fog",fog->isChecked()},{"physical",physical->isChecked()},{"distance",distance->value()},{"size",size->value()}});});
            command("Weather controls","settings",[=]{send("weather");});
            section("Snow wind");
            formArea();
            auto* snowMode=combo("Wind source",{"Scene wind","Custom wind","Calm"},qBound(0,env.value("snowMode").toInt(),2));
            auto* snowDirection=number("Direction (degrees toward)",0,360,env.value("snowDirection").toDouble(),1);
            auto* snowSpeed=number("Horizontal speed (units/s)",0,64,env.value("snowSpeed").toDouble(12),1);
            const auto windControls=[=]{const bool custom=snowMode->currentIndex()==1;snowDirection->setEnabled(custom);snowSpeed->setEnabled(custom);};
            connect(snowMode,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[=](int){windControls();});windControls();
            hint(env.value("nativeWeather").toBool()&&env.value("snowActive").toBool()?
                "Snow is active. 0° +X · 90° −Y · 180° −X · 270° +Y.":
                "Enable Dynamic Weather and Snow or Blizzard in Weather controls to see the wind. 0° +X · 90° −Y · 180° −X · 270° +Y.");
            actionArea();
            command("Apply snow wind","save",[=]{send("snow-wind",{{"mode",snowMode->currentIndex()},{"direction",snowDirection->value()},{"speed",snowSpeed->value()}});});
            command("Frozen Glass effect","plus",[=]{send("frozen-glass");});
            section("Scene lights");
            listing({"Name","Kind","Enabled","Locked"},{"name","kind","visible","locked"},data.value("lights").toArray());
            actionArea();
            auto* inspect=command("Inspect light","arrow-right",[=]{auto r=row();if(!r.isEmpty())send("inspect-track",{{"id",r.value("id")}});});
            inspect->setEnabled(false);connect(table,&QTableWidget::itemSelectionChanged,this,[=]{inspect->setEnabled(!row().isEmpty());});
        }
        void renderer(){
            section("Output");
            const auto r=data.value("render").toObject();formArea();
            auto* kind=combo("Format",{"MP4","MOV","WMV","PNG sequence","Still image"});
            auto* render=combo("Renderer",{"Quick","Standard","Realistic"},1);
            auto* width=integer("Width (pixels)",16,8192,r.value("width").toInt(1920));
            auto* height=integer("Height (pixels)",16,8192,r.value("height").toInt(1080));
            auto* fps=integer("Frames per second",1,120,r.value("fps").toInt(30));
            auto* whole=check("Use entire timeline",!r.value("region").toBool());
            auto* start=integer("Range start",0,1000000,r.value("start").toInt());
            auto* end=integer("Range end",1,1000000,qMax(1,r.value("end").toInt()));
            auto* audio=check("Include audio",r.value("audio").toBool());
            auto* hidden=check("Include hidden objects",false);
            const auto toggle=[=]{const bool still=kind->currentIndex()==4;const bool range=!still&&!whole->isChecked();whole->setEnabled(!still);start->setEnabled(range);end->setEnabled(range);fps->setEnabled(!still);audio->setEnabled(kind->currentIndex()<3);};
            connect(kind,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[=](int){toggle();});connect(whole,&QCheckBox::toggled,this,[=](bool){toggle();});toggle();
            actionArea();
            command("Review and export","arrow-right",[=]{if(kind->currentIndex()!=4&&!whole->isChecked()&&end->value()<=start->value()){QMessageBox::warning(this,"Invalid range","End must be later than start.");return;}send("render-configure",{{"format",kind->currentIndex()},{"renderer",render->currentIndex()},{"width",width->value()},{"height",height->value()},{"fps",fps->value()},{"whole",whole->isChecked()},{"start",start->value()},{"end",end->value()},{"audio",audio->isChecked()},{"hidden",hidden->isChecked()}});});
            command("Render settings","settings",[=]{send("render-settings");});
            hint("The standard native export confirmation and file picker follow. The active Director camera is used for every frame.");
            page->addStretch(1);
        }
        void layout(){
            section("Workspace proportions");
            const auto r=data.value("layout").toObject();formArea();
            auto* left=integer("Left panel (px)",160,600,r.value("left").toInt(250));
            auto* right=integer("Right panel (px)",160,650,r.value("right").toInt(300));
            auto* bottom=integer("Timeline (px)",90,600,r.value("bottom").toInt(240));
            auto* preset=combo("Focus",{"Animation","Lighting","Assets","Audio","Balanced","Custom"},5);
            connect(preset,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[=](int i){
                const int v[][3]={{240,280,360},{230,430,200},{370,280,230},{230,280,430},{280,300,260}};
                if(i>=0&&i<5){left->setValue(v[i][0]);right->setValue(v[i][1]);bottom->setValue(v[i][2]);}
            });
            auto* save=check("Store as custom workspace",true);
            actionArea();
            command("Apply workspace","save",[=]{send("layout-apply",{{"left",left->value()},{"right",right->value()},{"bottom",bottom->value()},{"focus",preset->currentIndex()},{"save",save->isChecked()}});});
            command("Restore saved custom","rotate-ccw",[=]{send("layout-restore");});
            hint("The editor clamps panel dimensions to the available window area and stores the actual docking sizes.");
            page->addStretch(1);
        }
        void inspector(){
            section("Scene inspector");
            listing({"Track","Type","Visible","Locked","Keys"},{"name","kind","visible","locked","keys"},data.value("tracks").toArray());
            actionArea();
            auto* open=command("Open inspector","arrow-right",[=]{const auto r=row();if(!r.isEmpty())send("inspect-track",{{"id",r.value("id")}});});
            auto* focus=command("Focus in timeline","search",[=]{const auto r=row();if(!r.isEmpty())send("track-focus",{{"id",r.value("id")}});});
            actionArea();
            auto* visibility=command("Show / hide","eye",[=]{const auto r=row();if(!r.isEmpty())send("track-visibility",{{"id",r.value("id")}});});
            auto* lock=command("Lock / unlock","lock",[=]{const auto r=row();if(!r.isEmpty())send("track-lock",{{"id",r.value("id")}});});
            auto changed=[=]{const bool active=!row().isEmpty();open->setEnabled(active);focus->setEnabled(active);visibility->setEnabled(active);lock->setEnabled(active);};
            connect(table,&QTableWidget::itemSelectionChanged,this,changed);changed();
            hint("Only actual scene tracks appear here. The selected track opens its native type-specific controls.");
        }
        void locomotion(){
            section("Auto Walk / Run");
            const auto m=data.value("locomotion").toObject();
            hint(m.value("name").toString().isEmpty()?"Select an editable Minecraft character to author locomotion.":"Selected rig: "+m.value("name").toString());
            formArea();
            auto* gait=new QComboBox(this);
            if(m.value("walk").toBool())gait->addItem("Walk","walk");
            if(m.value("run").toBool())gait->addItem("Run","run");
            form->addRow("Animation",gait);
            auto* start=integer("Start frame",0,1000000,data.value("frame").toInt());
            auto* duration=number("Duration (seconds)",.1,30,3,1);
            auto* travel=number("Travel (scene units)",0,100000,48);
            auto* heading=number("Heading (degrees)",-360,360,0,1);
            actionArea();
            auto* b=command("Create locomotion","plus",[=]{send("locomotion",{{"kind",gait->currentData().toString()},{"start",start->value()},{"duration",duration->value()},{"travel",travel->value()},{"heading",heading->value()}});});
            b->setEnabled(gait->count()>0);
            hint("Uses matching real limb cycles. Root motion is placed along the chosen heading. Locked or occupied intervals are rejected.");
            page->addStretch(1);
        }
    public:
        CinematicStudio(QString kind,QJsonObject snapshot,QWidget* parent=nullptr):QDialog(parent),data(std::move(snapshot)),mode(std::move(kind)){
            setWindowTitle("MotionForge · Cinematic Workspace");resize(1000,750);setMinimumSize(620,470);
            auto* main=new QHBoxLayout(this);main->setContentsMargins(10,10,10,10);main->setSpacing(10);
            navigation=new QListWidget(this);navigation->setFixedWidth(166);navigation->setSpacing(3);navigation->setAccessibleName("Studio navigation");
            const QList<QPair<QString,QString>> sections={{"director","Cinematic Director"},{"audio","Audio Studio"},{"assets","Asset Manager"},{"world","World Studio"},{"atmosphere","Atmosphere"},{"render","Render Studio"},{"layout","Workspace Layout"},{"inspect","Smart Inspector"},{"locomotion","Auto Walk / Run"}};
            int active=0;
            for(int i=0;i<sections.size();++i){auto* item=new QListWidgetItem(sections.at(i).second,navigation);item->setData(Qt::UserRole,sections.at(i).first);if(sections.at(i).first==mode)active=i;}
            navigation->setCurrentRow(active);main->addWidget(navigation);
            connect(navigation,&QListWidget::currentItemChanged,this,[=](QListWidgetItem* item,QListWidgetItem*){if(item&&item->data(Qt::UserRole).toString()!=mode)send("switch",{{"next",item->data(Qt::UserRole).toString()}});});
            auto* outer=new QVBoxLayout;main->addLayout(outer,1);
            auto* title=new QLabel(sections.at(active).second,this);auto f=title->font();f.setPointSize(f.pointSize()+4);f.setBold(true);title->setFont(f);outer->addWidget(title);
            auto* scroll=new QScrollArea(this);scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);outer->addWidget(scroll,1);
            auto* content=new QWidget(scroll);page=new QVBoxLayout(content);page->setContentsMargins(2,2,8,2);page->setSpacing(10);scroll->setWidget(content);
            if(mode=="director")director();else if(mode=="audio")audio();else if(mode=="assets")assets();else if(mode=="world")world();else if(mode=="atmosphere")atmosphere();else if(mode=="render")renderer();else if(mode=="layout")layout();else if(mode=="inspect")inspector();else if(mode=="locomotion")locomotion();
            auto* foot=new QHBoxLayout;outer->addLayout(foot);foot->addStretch();
            auto* close=new QPushButton("Return to editor",this);close->setMinimumHeight(34);foot->addWidget(close);connect(close,&QPushButton::clicked,this,&QDialog::reject);
        }
        QString result()const{return QString::fromUtf8(QJsonDocument(reply).toJson(QJsonDocument::Compact));}
    };
}
