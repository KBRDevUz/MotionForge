#pragma once

#include <QColor>
#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QString>
#include <initializer_list>

namespace MotionForge::Ui
{
	// Original Qt vector glyphs following the Lucide 24px / rounded 2px
	// stroke design language. No system icon font or network access required.
	inline QIcon LineIcon(const QString& name, const QColor& color, int size = 20)
	{
		QPixmap image(size * 2, size * 2);
		image.setDevicePixelRatio(2);
		image.fill(Qt::transparent);
		QPainter p(&image);
		p.setRenderHint(QPainter::Antialiasing);
		p.scale(size / 24.0, size / 24.0);
		p.setPen(QPen(color, 1.9, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		p.setBrush(Qt::NoBrush);
		auto path = [&](std::initializer_list<QPointF> vertices) {
			QPainterPath line;
			bool first = true;
			for (const auto& v : vertices)
			{
				if (first) line.moveTo(v); else line.lineTo(v);
				first = false;
			}
			p.drawPath(line);
		};
		if (name == "check") path({{4,12},{9,17},{20,6}});
		else if (name == "x") { path({{6,6},{18,18}}); path({{18,6},{6,18}}); }
		else if (name == "folder-open")
		{
			path({{3,19},{3,5},{9,5},{11,8},{20,8},{20,11}});
			path({{3,19},{6,11},{22,11},{19,19},{3,19}});
		}
        else if (name == "file-archive")
        {
            path({{13,2},{20,9},{20,21},{4,21},{4,2},{13,2},{13,9},{20,9}});
            path({{10,3},{10,5},{12,5},{12,7},{10,7},{10,9},{12,9},{12,11},{10,11},{10,13}});
            p.drawRoundedRect(QRectF(8,14,4,4),1,1);
        }
		else if (name == "save")
		{
			path({{4,3},{17,3},{21,7},{21,21},{3,21},{3,3},{4,3}});
			path({{7,3},{7,9},{16,9},{16,3}}); p.drawRect(QRectF(7,14,10,7));
		}
		else if (name == "rotate-ccw")
		{
			p.drawArc(QRectF(4,4,16,16), 25*16, -310*16);
			path({{3,4},{3,11},{10,11}});
		}
        else if (name == "undo-2" || name == "redo-2")
        {
            if(name == "redo-2"){p.translate(24,0);p.scale(-1,1);}
            path({{9,4},{3,10},{9,16}});
            QPainterPath stroke;stroke.moveTo(3,10);stroke.lineTo(14,10);stroke.cubicTo(23,10,23,21,14,21);p.drawPath(stroke);
        }
        else if (name == "focus")
        {
            path({{3,9},{3,3},{9,3}});path({{15,3},{21,3},{21,9}});
            path({{21,15},{21,21},{15,21}});path({{9,21},{3,21},{3,15}});
            p.drawEllipse(QRectF(8,8,8,8));
        }
		else if (name == "alert-triangle")
		{
			path({{12,3},{22,20},{2,20},{12,3}});
			path({{12,9},{12,14}}); p.drawPoint(QPointF(12,17));
		}
		else if (name == "circle-alert" || name == "info")
		{
			p.drawEllipse(QRectF(3,3,18,18));
			if (name == "info") { p.drawPoint(QPointF(12,7)); path({{12,11},{12,17}}); }
			else { path({{12,7},{12,12}}); p.drawPoint(QPointF(12,16)); }
		}
		else if (name == "help")
		{
			p.drawEllipse(QRectF(3,3,18,18));
			QPainterPath q; q.moveTo(9,9); q.cubicTo(9,5,17,6,16,10); q.cubicTo(15,12,12,11,12,14);
			p.drawPath(q); p.drawPoint(QPointF(12,17));
		}
		else if (name == "download")
		{
			path({{12,3},{12,15},{7,10}});path({{12,15},{17,10}});
			path({{3,16},{3,21},{21,21},{21,16}});
		}
		else if (name == "plus") { path({{12,5},{12,19}});path({{5,12},{19,12}}); }
		else if (name == "chevron-down") path({{6,9},{12,15},{18,9}});
		else if (name == "arrow-up") path({{12,20},{12,4},{6,10},{12,4},{18,10}});
		else if (name == "arrow-right") { path({{4,12},{20,12},{14,6}});path({{20,12},{14,18}}); }
		else if (name == "copy") { p.drawRoundedRect(QRectF(8,8,13,13),2,2); path({{16,4},{4,4},{4,16}}); }
        else if (name == "pencil") { path({{4,20},{5,14},{16,3},{21,8},{10,19},{4,20}});path({{13,6},{18,11}}); }
        else if (name == "history") { p.drawArc(QRectF(4,4,16,16),160*16,-300*16);path({{3,4},{3,11},{9,11}});path({{12,7},{12,12},{16,14}}); }
        else if (name == "panel-left") { p.drawRoundedRect(QRectF(3,4,18,16),2,2);path({{9,4},{9,20}}); }
        else if (name == "search") { p.drawEllipse(QRectF(3,3,13,13));path({{15,15},{21,21}}); }
        else if (name == "paperclip") { QPainterPath q;q.moveTo(8,13);q.lineTo(15,6);q.cubicTo(19,2,24,8,20,12);q.lineTo(11,21);q.cubicTo(5,26,0,17,4,13);q.lineTo(13,4);p.drawPath(q); }
        else if (name == "layers") { path({{12,3},{22,8},{12,13},{2,8},{12,3}});path({{2,12},{12,17},{22,12}});path({{2,16},{12,21},{22,16}}); }
        else if (name == "sparkles") { path({{12,3},{14,9},{20,12},{14,15},{12,21},{10,15},{4,12},{10,9},{12,3}});path({{20,2},{20,6}});path({{18,4},{22,4}}); }
        else if (name == "square") p.drawRoundedRect(QRectF(5,5,14,14),2,2);
        else if (name == "activity") path({{2,12},{6,12},{9,5},{14,19},{17,12},{22,12}});
        else if (name == "settings") { p.drawEllipse(QRectF(8,8,8,8));for(int i=0;i<8;++i){p.save();p.translate(12,12);p.rotate(i*45);p.drawLine(QPointF(0,-7),QPointF(0,-10));p.restore();}p.drawEllipse(QRectF(5,5,14,14)); }
        else if (name == "shield") {path({{12,3},{21,6},{21,12},{18,18},{12,22},{6,18},{3,12},{3,6},{12,3}});path({{8,12},{11,15},{16,9}});}
        else if (name == "plug") {path({{8,3},{8,8},{16,8},{16,3}});path({{5,8},{19,8},{19,12},{16,16},{8,16},{5,12},{5,8}});path({{12,16},{12,22}});}
        else if (name == "star") path({{12,3},{15,9},{22,10},{17,15},{18,22},{12,19},{6,22},{7,15},{2,10},{9,9},{12,3}});
        else if (name == "trash")
		{
			path({{3,6},{21,6}}); path({{8,6},{8,3},{16,3},{16,6}});
			path({{6,6},{7,21},{17,21},{18,6}});path({{10,10},{10,17}});path({{14,10},{14,17}});
		}
		else return {};
		p.end();
		return QIcon(image);
	}
}


