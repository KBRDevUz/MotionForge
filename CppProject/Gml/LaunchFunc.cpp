#include "Generated/Scripts.hpp"
#include "../Launch/OpenRequest.hpp"

#include <QCoreApplication>

namespace CppProject
{
    StringType motionforge_startup_file()
    {
        static bool consumed = false;
        if (consumed) return "";
        consumed = true;
        return MotionForge::Launch::startupFile(QCoreApplication::arguments());
    }
}
