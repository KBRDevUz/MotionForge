#pragma once
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QStringList>
#include <QSizePolicy>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>
#include <array>
#include <algorithm>
#include <cmath>
#include <functional>

namespace MotionForge::EditingUI
{
    using Curve = std::array<double,4>;
    inline Curve sanitize(Curve curve)
    {
        const Curve defaults{.42,0.,.58,1.};
        for (size_t i=0;i<curve.size();++i)
            curve[i]=std::isfinite(curve[i])?std::clamp(curve[i],i%2?-4.:0.,i%2?5.:1.):defaults[i];
        return curve;
    }

    inline void styleDialog(QDialog& dialog)
    {
        dialog.setObjectName("mfEditingDialog");
        dialog.setStyleSheet(
            "QDialog#mfEditingDialog{background:#17191e;color:#e8eaf0;}"
            "QDialog#mfEditingDialog QLabel{color:#e8eaf0;}"
            "QDialog#mfEditingDialog QLabel#title{font-size:19px;font-weight:600;}"
            "QDialog#mfEditingDialog QLabel#secondary{color:#aeb6c4;}"
            "QDialog#mfEditingDialog QFrame#surface{background:#20232a;border:1px solid #343943;border-radius:9px;}"
            "QDialog#mfEditingDialog QPushButton{background:#282c35;color:#e8eaf0;border:1px solid #414752;border-radius:6px;padding:8px 15px;min-height:18px;}"
            "QDialog#mfEditingDialog QPushButton:hover{background:#353b47;}"
            "QDialog#mfEditingDialog QPushButton#primary{background:#7361d9;color:white;border-color:#8b7ae8;}"
            "QDialog#mfEditingDialog QPushButton#primary:hover{background:#8574e4;}"
            "QDialog#mfEditingDialog QPushButton#danger{color:#ffacaa;border-color:#684648;}"
            "QDialog#mfEditingDialog QComboBox,QDialog#mfEditingDialog QDoubleSpinBox{background:#20232a;color:#e8eaf0;border:1px solid #414752;border-radius:5px;padding:5px;min-height:22px;}"
            "QDialog#mfEditingDialog QPushButton:focus,QDialog#mfEditingDialog QComboBox:focus,QDialog#mfEditingDialog QDoubleSpinBox:focus{border-color:#a69af1;}");
    }
    inline QLabel* label(const QString& text,QWidget* parent,const char* name=nullptr)
    {
        auto* item=new QLabel(text,parent);item->setWordWrap(true);item->setTextFormat(Qt::PlainText);
        if(name)item->setObjectName(name);return item;
    }
    // Draw and edit the control points in normalized interpolation coordinates.
    class CurveGraph final:public QWidget
    {
        Curve curve{.42,0.,.58,1.};
        int dragging=-1;
        double frozenMin=-.25,frozenMax=1.25;
        QRectF graph() const {return rect().adjusted(46,16,-18,-32);}
        double minY() const {return dragging<0?std::min({-.25,curve[1]-.12,curve[3]-.12}):frozenMin;}
        double maxY() const {return dragging<0?std::max({1.25,curve[1]+.12,curve[3]+.12}):frozenMax;}
        QPointF point(double x,double y) const
        {
            const auto box=graph();return {box.left()+x*box.width(),box.bottom()-(y-minY())/(maxY()-minY())*box.height()};
        }
    public:
        std::function<void(Curve)> edited;
        explicit CurveGraph(QWidget* parent=nullptr):QWidget(parent)
        {setMinimumSize(300,208);setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);setMouseTracking(true);}
        void setCurve(Curve values){curve=sanitize(values);update();}
        void paintEvent(QPaintEvent*) override
        {
            QPainter p(this);p.setRenderHint(QPainter::Antialiasing);p.setPen(Qt::NoPen);p.setBrush(QColor("#1b1e24"));p.drawRoundedRect(rect().adjusted(1,1,-1,-1),8,8);
            const auto box=graph();p.setPen(QPen(QColor("#343943"),1));p.drawRect(box);
            for(int i=0;i<=4;++i){const double t=i/4.;p.drawLine(point(t,minY()),point(t,maxY()));p.drawLine(point(0,t),point(1,t));}
            p.setPen(QPen(QColor("#677084"),1,Qt::DashLine));p.drawLine(point(0,0),point(1,1));
            p.setPen(QColor("#b6becc"));p.drawText(QRectF(5,box.top(),40,box.height()),Qt::AlignVCenter|Qt::AlignLeft,"Value");
            p.drawText(QRectF(box.left(),box.bottom()+6,box.width(),20),Qt::AlignCenter,"Time");
            const auto start=point(0,0),end=point(1,1),first=point(curve[0],curve[1]),second=point(curve[2],curve[3]);
            p.setPen(QPen(QColor("#9a8bea"),1.5));p.drawLine(start,first);p.setPen(QPen(QColor("#53c9b3"),1.5));p.drawLine(end,second);
            QPainterPath path(start);path.cubicTo(first,second,end);p.setPen(QPen(QColor("#f1eefc"),2.5,Qt::SolidLine,Qt::RoundCap));p.drawPath(path);
            const auto handle=[&](QPointF at,const QColor& color){p.setPen(QPen(QColor("#14161b"),2));p.setBrush(color);p.drawEllipse(at,7,7);};
            handle(start,QColor("#e8eaf0"));handle(end,QColor("#e8eaf0"));handle(first,QColor("#9a8bea"));handle(second,QColor("#53c9b3"));
        }
        void mousePressEvent(QMouseEvent* event) override
        {
            if(event->button()!=Qt::LeftButton)return;
            const auto pos=event->localPos(),a=point(curve[0],curve[1]),b=point(curve[2],curve[3]);
            const auto dist=[](QPointF x,QPointF y){const auto d=x-y;return std::hypot(d.x(),d.y());};
            const auto da=dist(pos,a),db=dist(pos,b);
            if(std::min(da,db)>18.)return;
            frozenMin=minY();frozenMax=maxY();dragging=da<=db?0:2;setCursor(Qt::ClosedHandCursor);
        }
        void mouseMoveEvent(QMouseEvent* event) override
        {
            if(dragging<0||!(event->buttons()&Qt::LeftButton))return;
            const auto box=graph();if(box.width()<=0||box.height()<=0)return;
            curve[dragging]=std::clamp((event->localPos().x()-box.left())/box.width(),0.,1.);
            curve[dragging+1]=std::clamp(frozenMin+(box.bottom()-event->localPos().y())/box.height()*(frozenMax-frozenMin),-4.,5.);
            if(edited)edited(curve);update();
        }
        void mouseReleaseEvent(QMouseEvent*) override {dragging=-1;setCursor(Qt::ArrowCursor);update();}
    };

    class CurveDialog final:public QDialog
    {
        Curve values;
        CurveGraph* graph=nullptr;
        std::array<QDoubleSpinBox*,4> fields{};
        void refresh(Curve current)
        {
            values=sanitize(current);graph->setCurve(values);
            for(size_t i=0;i<fields.size();++i){const bool blocked=fields[i]->blockSignals(true);fields[i]->setValue(values[i]);fields[i]->blockSignals(blocked);}
        }
    public:
        explicit CurveDialog(Curve initial,QWidget* parent=nullptr):QDialog(parent),values(sanitize(initial))
        {
            setWindowTitle("MotionForge — Curve editor");styleDialog(*this);setMinimumWidth(460);resize(520,480);
            auto* layout=new QVBoxLayout(this);layout->setContentsMargins(18,18,18,16);layout->setSpacing(12);
            layout->addWidget(label("Keyframe curve",this,"title"));
            layout->addWidget(label("Drag either handle or enter exact values. Apply changes to the selected keyframes.",this,"secondary"));
            auto* preset=new QComboBox(this);preset->addItems({"Custom","Linear","Ease in","Ease out","Ease in-out","Overshoot"});layout->addWidget(preset);
            graph=new CurveGraph(this);layout->addWidget(graph,1);
            auto* grid=new QGridLayout;grid->setSpacing(8);
            const char* names[]={"Handle 1 · X","Handle 1 · Y","Handle 2 · X","Handle 2 · Y"};
            for(size_t i=0;i<fields.size();++i)
            {
                fields[i]=new QDoubleSpinBox(this);fields[i]->setRange(i%2?-4.:0.,i%2?5.:1.);fields[i]->setDecimals(3);fields[i]->setSingleStep(.025);fields[i]->setLocale(QLocale::c());
                const auto row=int(i/2),col=int(i%2)*2;
                grid->addWidget(label(QString::fromUtf8(names[i]),this),row,col);grid->addWidget(fields[i],row,col+1);
                connect(fields[i],qOverload<double>(&QDoubleSpinBox::valueChanged),this,[this,i,preset](double v){values[i]=v;graph->setCurve(values);preset->setCurrentIndex(0);});
            }
            layout->addLayout(grid);
            graph->edited=[this,preset](Curve v){refresh(v);preset->setCurrentIndex(0);};
            const std::array<Curve,6> presets={Curve{.42,0,.58,1},Curve{0,0,1,1},Curve{.42,0,1,1},Curve{0,0,.58,1},Curve{.42,0,.58,1},Curve{.35,-.25,.65,1.25}};
            connect(preset,qOverload<int>(&QComboBox::currentIndexChanged),this,[this,presets](int index){if(index>0)refresh(presets[size_t(index)]);});
            refresh(values);
            auto* buttons=new QDialogButtonBox(QDialogButtonBox::Cancel|QDialogButtonBox::Apply,this);
            buttons->button(QDialogButtonBox::Apply)->setObjectName("primary");
            connect(buttons->button(QDialogButtonBox::Apply),&QPushButton::clicked,this,&QDialog::accept);
            connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);
            layout->addWidget(buttons);
        }
        QString resultText() const
        {QStringList components;for(double v:values)components.append(QString::number(v,'f',3));return components.join('|');}
    };

    class ConfirmDialog final:public QDialog
    {
        int choice=2;
    public:
        ConfirmDialog(const QString& title,const QString& message,const QString& save,const QString& discard,const QString& cancel,QWidget* parent=nullptr):QDialog(parent)
        {
            setWindowTitle(title);styleDialog(*this);setMinimumWidth(410);setMaximumWidth(600);
            auto* layout=new QVBoxLayout(this);layout->setContentsMargins(18,18,18,16);layout->setSpacing(14);
            auto* header=new QHBoxLayout;auto* icon=new QLabel(this);icon->setPixmap(style()->standardIcon(QStyle::SP_MessageBoxWarning).pixmap(30,30));header->addWidget(icon);
            header->addWidget(label("Unsaved changes",this,"title"),1);layout->addLayout(header);
            layout->setSizeConstraint(QLayout::SetFixedSize);
            layout->addWidget(label(message,this));
            auto* buttons=new QHBoxLayout;buttons->addStretch();
            auto* cancelButton=new QPushButton(cancel,this);auto* discardButton=new QPushButton(discard,this);auto* saveButton=new QPushButton(save,this);
            discardButton->setObjectName("danger");saveButton->setObjectName("primary");
            buttons->addWidget(cancelButton);buttons->addWidget(discardButton);buttons->addWidget(saveButton);layout->addLayout(buttons);
            cancelButton->setAutoDefault(false);discardButton->setAutoDefault(false);saveButton->setDefault(true);
            connect(cancelButton,&QPushButton::clicked,this,&QDialog::reject);
            connect(discardButton,&QPushButton::clicked,this,[this]{choice=1;accept();});
            connect(saveButton,&QPushButton::clicked,this,[this]{choice=0;accept();});
        }
        int selected() const{return choice;}
    };
}
