#include "../../CppProject/UI/NativeDialogTheme.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

int main()
{
	using namespace MotionForge::Ui;
	assert(Blend(QColor(20, 30, 40), QColor(220, 230, 240), 0) == QColor(20, 30, 40));
	assert(Blend(QColor(20, 30, 40), QColor(220, 230, 240), 1) == QColor(220, 230, 240));
	assert(Blend(QColor(20, 30, 40), QColor(220, 230, 240), 0.5) == QColor(120, 130, 140));
	assert(Blend(QColor(20, 30, 40), QColor(220, 230, 240), -5) == QColor(20, 30, 40));
	assert(Blend(QColor(20, 30, 40), QColor(220, 230, 240), 5) == QColor(220, 230, 240));
	int scenarios = 0;
	for (bool light : {false, true})
	{
		for (double scale : {0.75, 1.0, 1.25, 1.5, 2.0, 3.0})
		{
			DialogTheme theme;
			theme.scale = scale;
			if (light)
			{
				theme.background = QColor(241, 244, 247);
				theme.panel = QColor(252, 252, 252);
				theme.input = QColor(255, 255, 255);
				theme.text = QColor(20, 26, 31);
				theme.accent = QColor(55, 110, 210);
				theme.accentText = QColor(255, 255, 255);
			}
			QString style = DialogStyleSheet(theme);
			assert(style.contains("background: " + theme.background.name()));
			assert(style.contains("background: " + theme.accent.name()));
			assert(style.contains("color: " + theme.text.name()));
			assert(style.contains("selection-color: " + theme.accentText.name()));
			assert(style.contains("font-size: " + QString::number(int(std::round(24 * scale))) + "px"));
			assert(style.contains("QProgressBar::chunk"));
			assert(style.contains("QPushButton:disabled"));
			assert(style.contains("QPushButton:focus"));
			assert(style.count('{') == style.count('}'));
			++scenarios;
		}
	}
	std::cout << "PASS: " << scenarios << " light/dark/fractional-scale native styles and opacity/color adaptation\n";
}

