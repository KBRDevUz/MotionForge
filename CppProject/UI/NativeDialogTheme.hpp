#pragma once

#include <QColor>
#include <QString>

class QApplication;
class QDialog;
class QWidget;

namespace MotionForge::Ui
{
	struct DialogTheme
	{
		QColor background{21, 21, 21};
		QColor panel{33, 33, 33};
		QColor input{33, 33, 33};
		QColor text{232, 232, 232};
		QColor secondary{164, 164, 164};
		QColor border{58, 58, 58};
		QColor accent{152, 186, 255};
		QColor accentText{0, 0, 0};
		double scale = 1.0;
	};

	QColor Blend(const QColor& background, const QColor& foreground, double opacity);
	QString DialogStyleSheet(const DialogTheme& theme);
	void ApplyNativeCaption(QWidget* window, const QColor& background, const QColor& text);
	void ApplyDialogTheme(QDialog* dialog, const DialogTheme& theme);
	void InstallNativeUi(QApplication* app);
}

