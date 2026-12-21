#pragma once
#include "../Rig/WeightPaintSession.hpp"
#include "../Rig/WeightPaintPreview.hpp"
#include "LucideIcons.hpp"
#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QComboBox>
#include <QCompleter>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QImage>
#include <QKeyEvent>
#include <QKeySequence>
#include <QFocusEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QScrollArea>
#include <QSettings>
#include <QShortcut>
#include <QSlider>
#include <QSplitter>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <cstring>
#include <functional>
#include <memory>

namespace MotionForge::Ui
{
namespace WP=MotionForge::WeightPaint;
class WeightPaintCanvas final:public QWidget
{
    WP::Session& session;
    std::vector<WP::Mat4> pose;
    WP::Camera camera;
    WP::Raster raster;
    std::vector<WP::ScreenVertex> screen;
    QImage image;
    QTimer timer;
    WP::Mesh::Mode mode=WP::Mesh::Mode::Add;
    std::size_t bone=0;
    double brushRadius=48,brushStrength=.3;
    bool through=false,posed=false,painting=false,orbiting=false,panning=false;
    bool dirtyFrame=true;
    QPointF last,hover;
    bool showBrush=false;
    QString problem;
    std::vector<WP::Vec3> currentPoints()const
    {
        return posed?WP::deformCorners(session.mesh,pose):session.mesh.corners;
    }
    QPointF rasterPoint(QPointF widget)const
    {
        return {widget.x()*camera.width/std::max(1,width()),widget.y()*camera.height/std::max(1,height())};
    }
    void dab(QPointF at)
    {
        if(!raster.complete||!problem.isEmpty()||screen.empty())return;
        const QPointF pos=rasterPoint(at);
        const double radius=brushRadius*camera.width/std::max(1,width());
        const double tolerance=std::max(1e-7,2.2/std::max(camera.scale(),1e-7));
        const auto hits=WP::brushHits(session.mesh,screen,raster,pos.x(),pos.y(),radius,brushStrength,tolerance,through);
        if(!hits.empty())
        {
            session.brush(hits,bone,mode);
            if(onStroke)onStroke(hits.size());
        }
    }
    void finishStroke()
    {
        if(!painting)return;
        painting=false;
        if(session.finish()&&onChange)onChange();
        requestFrame();
    }
    void rebuild()
    {
        if(width()<1||height()<1)return;
        dirtyFrame=false;
        try
        {
            const int oldW=camera.width,oldH=camera.height;
            const double factor=std::min(1.,900./std::max(width(),height()));
            camera.width=std::max(1,static_cast<int>(width()*factor));
            camera.height=std::max(1,static_cast<int>(height()*factor));
            camera.panX*=static_cast<double>(camera.width)/std::max(1,oldW);
            camera.panY*=static_cast<double>(camera.height)/std::max(1,oldH);
            const auto points=currentPoints();
            screen.clear();screen.reserve(points.size());
            for(auto point:points)screen.push_back(camera.project(point));
            raster=WP::Raster(camera.width,camera.height);
            for(std::size_t i=0;i<screen.size();i+=3)
            {
                if(!raster.complete)break;
                raster.draw(screen[i],screen[i+1],screen[i+2],
                    WP::weight(session.mesh.rows[i],bone),
                    WP::weight(session.mesh.rows[i+1],bone),
                    WP::weight(session.mesh.rows[i+2],bone),static_cast<std::int32_t>(i/3));
            }
            image=QImage(camera.width,camera.height,QImage::Format_ARGB32);
            if(image.isNull())throw std::runtime_error("Could not allocate preview pixels");
            for(int y=0;y<camera.height;++y)
                std::memcpy(image.scanLine(y),raster.pixels.data()+static_cast<std::size_t>(y)*camera.width,static_cast<std::size_t>(camera.width)*4);
            problem=raster.complete?QString():QString("Preview complexity limit reached. Zoom out or switch to bind view; painting disabled until the complete preview can be drawn.");
        }
        catch(const std::exception& e)
        {
            screen.clear();raster=WP::Raster();image=QImage();
            problem=QString::fromUtf8(e.what());
        }
        if(onPreviewStatus)onPreviewStatus(problem);
        update();
    }
public:
    std::function<void()> onChange;
    std::function<void(std::size_t)> onStroke;
    std::function<void(const QString&)> onPreviewStatus;
    WeightPaintCanvas(WP::Session& value,std::vector<WP::Mat4> matrices,QWidget* parent=nullptr)
        :QWidget(parent),session(value),pose(std::move(matrices)),timer(this)
    {
        setObjectName("weightPaintCanvas");
        setAccessibleName("Interactive skinned mesh weight preview");
        setMinimumSize(285,220);setMouseTracking(true);setFocusPolicy(Qt::StrongFocus);
        camera.fit=WP::bounds(session.mesh.corners);
        timer.setSingleShot(true);timer.setInterval(18);
        connect(&timer,&QTimer::timeout,this,[this]{rebuild();});
    }
    void requestFrame(){dirtyFrame=true;if(!timer.isActive())timer.start();}
    void setBone(std::size_t value){finishStroke();bone=value;requestFrame();}
    void setMode(WP::Mesh::Mode value){finishStroke();mode=value;}
    void setBrush(double radius,double strength){brushRadius=radius;brushStrength=strength;update();}
    void setThrough(bool value){through=value;}
    void setPosed(bool value)
    {
        finishStroke();
        if(value&&pose.size()!=session.mesh.pivots.size())return;
        posed=value;
        fit();
    }
    void fit()
    {
        finishStroke();
        try{camera.fit=WP::bounds(currentPoints());camera.zoom=1;camera.panX=camera.panY=0;requestFrame();}
        catch(const std::exception& e){problem=QString::fromUtf8(e.what());if(onPreviewStatus)onPreviewStatus(problem);update();}
    }
    void setView(int view)
    {
        finishStroke();
        if(view==0){camera.yaw=.55;camera.pitch=.35;}
        if(view==1){camera.yaw=0;camera.pitch=0;}
        if(view==2){camera.yaw=1.57079632679;camera.pitch=0;}
        if(view==3){camera.yaw=0;camera.pitch=1.57079632679;}
        requestFrame();
    }
    void syncFrame(){timer.stop();if(dirtyFrame)rebuild();}
protected:
    void resizeEvent(QResizeEvent*)override{requestFrame();}
    void paintEvent(QPaintEvent*)override
    {
        QPainter p(this);p.fillRect(rect(),QColor(23,26,33));
        if(!image.isNull())p.drawImage(rect(),image);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QColor(220,227,239));
        const int margin=12;
        const QString view=posed?"Timeline pose":"Bind pose";
        p.drawText(QRect(margin,margin,width()-2*margin,22),Qt::AlignLeft|Qt::AlignVCenter,view);
        const int legendWidth=std::min(width()-2*margin,176);
        if(legendWidth>30)
        {
            const QRect bar(margin,height()-40,legendWidth,9);
            for(int i=0;i<bar.width();++i)
            {
                p.setPen(QColor::fromRgb(WP::heat(static_cast<double>(i)/std::max(1,bar.width()-1))));
                p.drawLine(bar.x()+i,bar.top(),bar.x()+i,bar.bottom());
            }
            p.setPen(QColor(220,227,239));
            p.drawText(QRect(bar.x(),bar.bottom()+3,bar.width(),19),Qt::AlignLeft,"0%");
            p.drawText(QRect(bar.x(),bar.bottom()+3,bar.width(),19),Qt::AlignRight,"100%");
        }
        if(showBrush&&!orbiting&&!panning&&problem.isEmpty())
        {
            QColor color=isEnabled()?QColor(236,240,248):QColor(150,150,150);
            p.setPen(QPen(QColor(8,10,14,180),3));p.setBrush(Qt::NoBrush);p.drawEllipse(hover,brushRadius,brushRadius);
            p.setPen(QPen(color,1.0));p.drawEllipse(hover,brushRadius,brushRadius);
            p.drawLine(hover+QPointF(-4,0),hover+QPointF(4,0));p.drawLine(hover+QPointF(0,-4),hover+QPointF(0,4));
        }
        if(!problem.isEmpty())
        {
            p.fillRect(rect().adjusted(8,35,-8,-45),QColor(16,19,25,190));
            p.setPen(QColor(243,198,120));p.drawText(rect().adjusted(20,45,-20,-55),Qt::TextWordWrap|Qt::AlignCenter,problem);
        }
    }
    void mousePressEvent(QMouseEvent* e)override
    {
        setFocus(Qt::MouseFocusReason);hover=last=e->localPos();showBrush=true;
        if(e->button()==Qt::RightButton){finishStroke();orbiting=true;setCursor(Qt::ClosedHandCursor);e->accept();return;}
        if(e->button()==Qt::MiddleButton){finishStroke();panning=true;setCursor(Qt::SizeAllCursor);e->accept();return;}
        if(e->button()!=Qt::LeftButton)return;
        syncFrame();
        if(!problem.isEmpty()||!raster.complete)return;
        session.begin();painting=true;
        try{dab(last);requestFrame();}
        catch(const std::exception& error){session.cancel();painting=false;problem=QString::fromUtf8(error.what());if(onPreviewStatus)onPreviewStatus(problem);update();}
        e->accept();
    }
    void mouseMoveEvent(QMouseEvent* e)override
    {
        const QPointF pos=e->localPos();hover=pos;showBrush=true;
        const QPointF delta=pos-last;
        if(orbiting)
        {
            camera.yaw=std::remainder(camera.yaw+delta.x()*.01,6.28318530718);
            camera.pitch=std::clamp(camera.pitch+delta.y()*.009,-1.553343,1.553343);
            requestFrame();
        }
        else if(panning)
        {
            camera.panX+=delta.x()*camera.width/std::max(1,width());
            camera.panY+=delta.y()*camera.height/std::max(1,height());
            requestFrame();
        }
        else if(painting)
        {
            try
            {
                const double distance=std::hypot(delta.x(),delta.y());
                // Interpolate drag dabs at a predictable brush-relative spacing.
                const int steps=std::clamp(static_cast<int>(std::ceil(distance/std::max(4.,brushRadius*.30))),0,12);
                for(int step=1;step<=steps;++step)dab(last+delta*(static_cast<double>(step)/steps));
                requestFrame();
            }
            catch(const std::exception& error){session.cancel();painting=false;problem=QString::fromUtf8(error.what());if(onPreviewStatus)onPreviewStatus(problem);}
        }
        last=pos;update();e->accept();
    }
    void mouseReleaseEvent(QMouseEvent* e)override
    {
        if(e->button()==Qt::LeftButton)finishStroke();
        if(e->button()==Qt::RightButton)orbiting=false;
        if(e->button()==Qt::MiddleButton)panning=false;
        unsetCursor();update();e->accept();
    }
    void wheelEvent(QWheelEvent* e)override
    {
        finishStroke();
        camera.zoom=std::clamp(camera.zoom*std::exp(e->angleDelta().y()/1000.),.15,25.);
        requestFrame();e->accept();
    }
    void leaveEvent(QEvent* e)override{showBrush=false;update();QWidget::leaveEvent(e);}
    void focusOutEvent(QFocusEvent* e)override
    {
        finishStroke();orbiting=panning=false;unsetCursor();QWidget::focusOutEvent(e);
    }
    void keyPressEvent(QKeyEvent* e)override
    {
        if(e->key()==Qt::Key_F){fit();e->accept();return;}
        if(e->key()==Qt::Key_Escape&&painting){session.cancel();painting=false;requestFrame();e->accept();return;}
        QWidget::keyPressEvent(e);
    }
};

class WeightPaintWorkspace final:public QDialog
{
    WP::Session session;
    WP::Rows imported;
    QStringList names;
    WeightPaintCanvas* canvas=nullptr;
    QListWidget* bones=nullptr;
    QLineEdit* search=nullptr;
    QComboBox* mirrorTarget=nullptr;
    QComboBox* mirrorAxis=nullptr;
    QDoubleSpinBox* mirrorPlane=nullptr;
    QLabel *state=nullptr,*selectedBone=nullptr;
    QSlider *radius=nullptr,*strength=nullptr;
    QPushButton *undo=nullptr,*redo=nullptr;
    std::size_t boneIndex=0;
    bool committed=false;
    void updateHistory()
    {
        undo->setEnabled(session.canUndo());
        redo->setEnabled(session.canRedo());
    }
    void message(const QString& text){state->setText(text);}
    void refreshAfterEdit(const QString& status)
    {
        updateHistory();canvas->requestFrame();message(status);
    }
    template<typename Operation>
    void bulk( const QString& description,Operation op)
    {
        try
        {
            const bool changed=session.bulk(op);
            refreshAfterEdit(changed?description:QString("No weights changed."));
        }
        catch(const std::exception& e){message(QString::fromUtf8(e.what()));}
    }
    void selectBone(int index)
    {
        if(index<0||index>=names.size())return;
        boneIndex=static_cast<std::size_t>(index);
        selectedBone->setText(names[index]);
        canvas->setBone(boneIndex);
        for(int i=0;i<bones->count();++i)
            if(bones->item(i)->data(Qt::UserRole).toInt()==index){bones->setCurrentRow(i);break;}
    }
    QPushButton* button(const QString& text,QWidget* parent,QLayout* layout,const QString& icon={})
    {
        auto* result=new QPushButton(text,parent);
        if(!icon.isEmpty())result->setIcon(LineIcon(icon,palette().color(QPalette::ButtonText),16));
        layout->addWidget(result);return result;
    }
public:
    WeightPaintWorkspace(WP::Mesh mesh,WP::Rows source,QStringList boneNames,std::vector<WP::Mat4> pose,
                         const QString& partName,QWidget* parent=nullptr)
        :QDialog(parent),session(std::move(mesh)),imported(std::move(source)),names(std::move(boneNames))
    {
        setObjectName("weightPaintWorkspace");setWindowTitle("Weight Painting · MotionForge");
        setMinimumSize(635,480);resize(1060,740);
        const bool hasPose=pose.size()==session.mesh.pivots.size();
        auto* root=new QVBoxLayout(this);root->setContentsMargins(12,12,12,12);root->setSpacing(9);
        auto* title=new QLabel("Weight Painting",this);title->setObjectName("dialogHeading");root->addWidget(title);
        auto* meta=new QLabel(partName+" · "+QString::number(static_cast<qulonglong>(session.mesh.corners.size()/3))+" triangles · "+
            QString::number(static_cast<qulonglong>(session.mesh.points.size()))+" welded vertices · "+QString::number(names.size())+" joints",this);
        meta->setWordWrap(true);meta->setObjectName("dialogSubtitle");root->addWidget(meta);
        auto* splitter=new QSplitter(Qt::Horizontal,this);splitter->setChildrenCollapsible(false);root->addWidget(splitter,1);
        auto* left=new QWidget(splitter);left->setMinimumWidth(120);
        auto* leftLayout=new QVBoxLayout(left);leftLayout->setContentsMargins(0,0,0,0);
        auto* boneTitle=new QLabel("Bones",left);boneTitle->setObjectName("weightBoneHeading");boneTitle->setProperty("mfSectionTitle",true);leftLayout->addWidget(boneTitle);
        search=new QLineEdit(left);search->setObjectName("weightBoneSearch");search->setPlaceholderText("Find a joint…");leftLayout->addWidget(search);
        bones=new QListWidget(left);bones->setObjectName("weightBoneList");bones->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        for(int i=0;i<names.size();++i)
        {
            auto* row=new QListWidgetItem(names[i],bones);row->setData(Qt::UserRole,i);row->setToolTip(names[i]);
        }
        leftLayout->addWidget(bones,1);
        auto* middle=new QWidget(splitter);auto* midLayout=new QVBoxLayout(middle);midLayout->setContentsMargins(0,0,0,0);
        auto* viewBar=new QHBoxLayout;
        auto* view=new QComboBox(middle);view->setObjectName("weightView");view->addItems({"Orbit","Front","Side","Top"});
        viewBar->addWidget(view,1);
        auto* poseToggle=new QCheckBox("Posed",middle);poseToggle->setObjectName("weightPosed");poseToggle->setEnabled(hasPose);viewBar->addWidget(poseToggle);
        auto* fitView=new QToolButton(middle);fitView->setProperty("mfIcon","focus");fitView->setIcon(LineIcon("focus",palette().color(QPalette::ButtonText),18));
        fitView->setToolTip("Fit preview (F)");fitView->setAccessibleName("Fit weight preview");viewBar->addWidget(fitView);
        midLayout->addLayout(viewBar);
        canvas=new WeightPaintCanvas(session,std::move(pose),middle);midLayout->addWidget(canvas,1);
        auto* help=new QLabel("Paint: left drag   ·   Orbit: right drag   ·   Pan: middle drag   ·   Zoom: wheel",middle);
        help->setWordWrap(true);help->setObjectName("dialogSubtitle");midLayout->addWidget(help);
        auto* scroll=new QScrollArea(splitter);scroll->setWidgetResizable(true);scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        scroll->setMinimumWidth(196);auto* settings=new QWidget(scroll);settings->setObjectName("weightPaintControls");
        auto* panel=new QVBoxLayout(settings);panel->setContentsMargins(7,4,7,4);panel->setSpacing(7);scroll->setWidget(settings);settings->setAttribute(Qt::WA_StyledBackground,true);
        splitter->addWidget(left);splitter->addWidget(middle);splitter->addWidget(scroll);
        splitter->setStretchFactor(0,1);splitter->setStretchFactor(1,4);splitter->setStretchFactor(2,1);splitter->setSizes({200,620,230});
        auto* brushTitle=new QLabel("Brush",settings);brushTitle->setObjectName("sectionTitle");panel->addWidget(brushTitle);
        selectedBone=new QLabel(settings);selectedBone->setObjectName("weightSelectedBone");selectedBone->setWordWrap(true);panel->addWidget(selectedBone);
        auto* brushMode=new QComboBox(settings);brushMode->setObjectName("weightBrushMode");brushMode->addItems({"Add","Subtract","Erase","Smooth"});panel->addWidget(brushMode);
        auto* radiusText=new QLabel("Radius · 48 px",settings);panel->addWidget(radiusText);
        radius=new QSlider(Qt::Horizontal,settings);radius->setObjectName("weightBrushRadius");radius->setRange(8,160);radius->setValue(48);panel->addWidget(radius);
        auto* strengthText=new QLabel("Strength · 30%",settings);panel->addWidget(strengthText);
        strength=new QSlider(Qt::Horizontal,settings);strength->setObjectName("weightBrushStrength");strength->setRange(1,100);strength->setValue(30);panel->addWidget(strength);
        auto* xray=new QCheckBox("Paint through",settings);xray->setObjectName("weightPaintThrough");panel->addWidget(xray);
        auto* resetBrush=button("Reset brush",settings,panel);
        auto* bulkTitle=new QLabel("Edit weights",settings);bulkTitle->setObjectName("sectionTitle");panel->addWidget(bulkTitle);
        auto* autoButton=button("Automatic weights",settings,panel);
        auto* normalizeButton=button("Normalize all",settings,panel);
        auto* importButton=button("Restore import",settings,panel);
        auto* mirrorTitle=new QLabel("Mirror selected influence",settings);mirrorTitle->setObjectName("sectionTitle");mirrorTitle->setWordWrap(true);panel->addWidget(mirrorTitle);
        mirrorTarget=new QComboBox(settings);mirrorTarget->setObjectName("weightMirrorTarget");mirrorTarget->setEditable(true);
        mirrorTarget->setInsertPolicy(QComboBox::NoInsert);mirrorTarget->addItems(names);mirrorTarget->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
        mirrorTarget->completer()->setCaseSensitivity(Qt::CaseInsensitive);panel->addWidget(new QLabel("Target joint",settings));panel->addWidget(mirrorTarget);
        mirrorAxis=new QComboBox(settings);mirrorAxis->addItems({"X","Y","Z"});panel->addWidget(new QLabel("Reflection axis",settings));panel->addWidget(mirrorAxis);
        mirrorPlane=new QDoubleSpinBox(settings);mirrorPlane->setRange(-16000000,16000000);mirrorPlane->setDecimals(4);mirrorPlane->setValue(0);
        mirrorPlane->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);panel->addWidget(new QLabel("Mirror plane",settings));panel->addWidget(mirrorPlane);
        auto* mirrorButton=button("Mirror weights",settings,panel);
        panel->addStretch();
        state=new QLabel("Editable preview. Apply commits one reversible scene change.",this);
        state->setObjectName("weightPaintStatus");state->setWordWrap(true);root->addWidget(state);
        auto* footer=new QHBoxLayout;root->addLayout(footer);
        undo=new QPushButton("Undo",this);undo->setProperty("mfIcon","undo-2");undo->setIcon(LineIcon("undo-2",palette().color(QPalette::ButtonText),16));footer->addWidget(undo);
        redo=new QPushButton("Redo",this);redo->setProperty("mfIcon","redo-2");redo->setIcon(LineIcon("redo-2",palette().color(QPalette::ButtonText),16));footer->addWidget(redo);
        footer->addStretch();
        auto* buttons=new QDialogButtonBox(QDialogButtonBox::Cancel,this);
        auto* apply=buttons->addButton("Apply weights",QDialogButtonBox::AcceptRole);apply->setObjectName("primaryButton");footer->addWidget(buttons);
        connect(search,&QLineEdit::textChanged,this,[this](const QString& query){
            for(int i=0;i<bones->count();++i)bones->item(i)->setHidden(!bones->item(i)->text().contains(query,Qt::CaseInsensitive));
        });
        connect(bones,&QListWidget::currentItemChanged,this,[this](QListWidgetItem* item,QListWidgetItem*){if(item){
            boneIndex=static_cast<std::size_t>(item->data(Qt::UserRole).toInt());selectedBone->setText(item->text());canvas->setBone(boneIndex);
        }});
        connect(brushMode,qOverload<int>(&QComboBox::currentIndexChanged),this,[this](int index){canvas->setMode(static_cast<WP::Mesh::Mode>(index));});
        auto setBrush=[this,radiusText,strengthText]{
            radiusText->setText(QString("Radius · %1 px").arg(radius->value()));
            strengthText->setText(QString("Strength · %1%").arg(strength->value()));
            canvas->setBrush(radius->value(),strength->value()/100.);
        };
        connect(radius,&QSlider::valueChanged,this,[setBrush](int){setBrush();});
        connect(strength,&QSlider::valueChanged,this,[setBrush](int){setBrush();});
        connect(xray,&QCheckBox::toggled,canvas,&WeightPaintCanvas::setThrough);
        connect(view,qOverload<int>(&QComboBox::currentIndexChanged),canvas,&WeightPaintCanvas::setView);
        connect(poseToggle,&QCheckBox::toggled,canvas,&WeightPaintCanvas::setPosed);
        connect(fitView,&QToolButton::clicked,canvas,&WeightPaintCanvas::fit);
        // Brush preferences are UI state, independent from the scene's
        // per-instance weight overrides. Never restore a stale joint index.
        QSettings preferences("MotionForge","Editor");
        preferences.beginGroup("WeightPainting");
        brushMode->setCurrentIndex(std::clamp(preferences.value("BrushMode",0).toInt(),0,3));
        radius->setValue(std::clamp(preferences.value("Radius",48).toInt(),8,160));
        strength->setValue(std::clamp(preferences.value("Strength",30).toInt(),1,100));
        xray->setChecked(preferences.value("PaintThrough",false).toBool());
        view->setCurrentIndex(std::clamp(preferences.value("View",0).toInt(),0,3));
        preferences.endGroup();
        connect(resetBrush,&QPushButton::clicked,this,[this,brushMode,xray]{
            brushMode->setCurrentIndex(0);radius->setValue(48);strength->setValue(30);xray->setChecked(false);
            message("Brush controls reset. Mesh weights unchanged.");
        });
        connect(this,&QDialog::finished,this,[this,brushMode,xray,view](int){
            QSettings preferences("MotionForge","Editor");
            preferences.beginGroup("WeightPainting");
            preferences.setValue("BrushMode",brushMode->currentIndex());
            preferences.setValue("Radius",radius->value());
            preferences.setValue("Strength",strength->value());
            preferences.setValue("PaintThrough",xray->isChecked());
            preferences.setValue("View",view->currentIndex());
            preferences.endGroup();
        });
        connect(autoButton,&QPushButton::clicked,this,[this]{bulk("Automatic weights assigned from bind pivots.",[](WP::Mesh& mesh){mesh.autoAll();});});
        connect(normalizeButton,&QPushButton::clicked,this,[this]{bulk("All nonempty influences normalized.",[](WP::Mesh& mesh){mesh.normalizeAll();});});
        connect(importButton,&QPushButton::clicked,this,[this]{bulk("Imported weights restored in preview.",[this](WP::Mesh& mesh){mesh.rows=imported;});});
        connect(mirrorButton,&QPushButton::clicked,this,[this]{
            const int target=mirrorTarget->currentIndex();
            if(target<0||target>=names.size()||mirrorTarget->currentText()!=names[target]){message("Choose an existing target joint.");return;}
            std::size_t matches=0;
            bulk("Selected influence mirrored; unmatched vertices unchanged.",[&](WP::Mesh& mesh){
                matches=mesh.mirror(boneIndex,static_cast<std::size_t>(target),mirrorAxis->currentIndex(),mirrorPlane->value());
            });
            message(QString("Mirror matched %1 of %2 welded vertices.").arg(static_cast<qulonglong>(matches)).arg(static_cast<qulonglong>(session.mesh.points.size())));
        });
        connect(undo,&QPushButton::clicked,this,[this]{if(session.undo())refreshAfterEdit("Weight edit undone.");});
        connect(redo,&QPushButton::clicked,this,[this]{if(session.redo())refreshAfterEdit("Weight edit restored.");});
        auto* undoKey=new QShortcut(QKeySequence::Undo,this);connect(undoKey,&QShortcut::activated,undo,&QPushButton::click);
        auto* redoKey=new QShortcut(QKeySequence::Redo,this);connect(redoKey,&QShortcut::activated,redo,&QPushButton::click);
        connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
        connect(buttons,&QDialogButtonBox::accepted,this,[this]{if(session.editing())session.finish();committed=true;accept();});
        canvas->onChange=[this]{updateHistory();};
        canvas->onStroke=[this](std::size_t count){message(QString("%1 welded vertices in brush dab.").arg(static_cast<qulonglong>(count)));};
        canvas->onPreviewStatus=[this](const QString& error){if(!error.isEmpty())message(error);};
        bones->setCurrentRow(0);updateHistory();
    }
    bool acceptedWeights()const{return committed;}
    const WP::Rows& weights()const{return session.mesh.rows;}
};
}
