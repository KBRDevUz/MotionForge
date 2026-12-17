#pragma once
#include "NativeDialogTheme.hpp"
#include <functional>
class QMainWindow;
namespace MotionForge::AI {
QString bridge(QMainWindow* window,const QString& input,std::function<Ui::DialogTheme()> theme,
               std::function<void(QDialog*)> settings);
}
