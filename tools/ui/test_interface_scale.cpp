#include "../../CppProject/InterfaceScale.hpp"

#include <cassert>
#include <iostream>
#include <limits>
#include <utility>
#include <vector>

using namespace CppProject::InterfaceScale;

static void Near(double actual, double expected)
{
	assert(std::abs(actual - expected) < 1e-8);
}

int main()
{
	Near(Request(0), 0);
	Near(Request(0.5), 0.75);
	Near(Request(9), 3);
	Near(Request(-1), 1);
	Near(Request(std::numeric_limits<double>::infinity()), 1);
	Near(Request(std::numeric_limits<double>::quiet_NaN()), 1);
	Near(Default(96, 96), 1);
	Near(Default(120, 96), 1.25);
	Near(Default(144, 96), 1.5);
	Near(Default(168, 96), 1.75);
	Near(Default(192, 96), 2);
	Near(Default(144, 72), 2);
	Near(Default(0, 96), 1);
	Near(Default(std::numeric_limits<double>::quiet_NaN(), 96), 1);

	// Shrinking a window must cap the effective size without changing the user's request
	const double requested = 3;
	Near(Applied(requested, 1, 3840, 2160), 3);
	Near(Applied(requested, 1, 1920, 1080), 2);
	Near(Applied(requested, 1, 1280, 720), 1.25);
	Near(Applied(requested, 1, 960, 540), 1);
	Near(Applied(requested, 1, 720, 405), 0.75);
	Near(Applied(requested, 1, 3840, 2160), 3);
	Near(Applied(0, Default(144, 96), 1920, 1080), 1.5);
	Near(Applied(1, 2, 3840, 2160), 1);
	Near(Applied(0.75, 2, 3840, 2160), 0.75);
	Near(Applied(3, 1, 0, 0), 0.75);

	// The exact inverse of presentation must hit the same button even on odd-size windows
	int scenarios = 0;
	const std::vector<std::pair<int, int>> windows = {
		{720, 405}, {960, 540}, {1280, 720}, {1365, 767}, {1920, 1080},
		{2561, 1441}, {3840, 2160}, {5119, 2159}, {317, 199}
	};
	for (const auto& window : windows)
	{
		for (int step = 3; step <= 12; ++step)
		{
			double scale = step / 4.0;
			int logicalWidth = LogicalExtent(window.first, scale);
			int logicalHeight = LogicalExtent(window.second, scale);
			assert(logicalWidth >= 1 && logicalHeight >= 1);
			assert(logicalWidth * scale >= window.first);
			assert((logicalWidth - 1) * scale < window.first);
			Near(ToPhysical(logicalWidth, window.first, logicalWidth), window.first);
			Near(ToPhysical(logicalHeight, window.second, logicalHeight), window.second);
			assert(ToLogical(-1, window.first, logicalWidth) < 0);

			for (double point : {0.0, 0.5, 47.25, 113.5, double(logicalWidth) - 0.5})
				Near(ToLogical(ToPhysical(point, window.first, logicalWidth), window.first, logicalWidth), point);

			// A 96x34 logical button starts at (40,20); test both edges and its center
			for (double x : {40.0, 88.0, 135.999})
			{
				double physicalX = ToPhysical(x, window.first, logicalWidth);
				double physicalY = ToPhysical(37, window.second, logicalHeight);
				double hitX = ToLogical(physicalX, window.first, logicalWidth);
				double hitY = ToLogical(physicalY, window.second, logicalHeight);
				assert(hitX >= 40 - 1e-8 && hitX < 136 && hitY >= 20 && hitY < 54);
			}

			double applied = Applied(scale, 1, window.first, window.second);
			if (window.first >= 720 && window.second >= 405)
			{
				assert(LogicalExtent(window.first, applied) >= WorkspaceWidth);
				assert(LogicalExtent(window.second, applied) >= WorkspaceHeight);
			}
			++scenarios;
		}
	}
	std::cout << "PASS: " << scenarios << " scale/window combinations, DPI, fit, resize, presentation edges and pointer hit tests\n";
}
