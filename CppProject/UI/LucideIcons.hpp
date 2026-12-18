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

