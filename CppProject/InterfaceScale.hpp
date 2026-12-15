#pragma once

#include <algorithm>
#include <cmath>

namespace CppProject
{
	namespace InterfaceScale
	{
		constexpr double Minimum = 0.75;
		constexpr double Maximum = 3.0;
		constexpr int WorkspaceWidth = 960;
		constexpr int WorkspaceHeight = 540;

		// Zero selects Auto; invalid preferences return to the normal size
		inline double Request(double value)
		{
			if (value == 0.0)
				return 0.0;
			if (!std::isfinite(value) || value < 0.0)
				return 1.0;
			return std::clamp(value, Minimum, Maximum);
		}

		inline double Default(double dpi, double baseDpi)
		{
			if (!std::isfinite(dpi) || dpi <= 0.0 || !std::isfinite(baseDpi) || baseDpi <= 0.0)
				return 1.0;
			return std::clamp(std::round(dpi / baseDpi * 4.0) / 4.0, Minimum, Maximum);
		}

		// Preserve the preference while reducing the applied size to keep Settings reachable
		inline double Applied(double requested, double automatic, int width, int height)
		{
			requested = Request(requested);
			double desired = requested == 0.0 ? Request(automatic) : requested;
			if (desired == 0.0)
				desired = 1.0;
			double fit = std::min(double(std::max(1, width)) / WorkspaceWidth,
				double(std::max(1, height)) / WorkspaceHeight);
			fit = std::floor(fit * 4.0) / 4.0;
			return std::clamp(std::min(desired, fit), Minimum, Maximum);
		}

		inline int LogicalExtent(int physical, double scale)
		{
			return std::max(1, int(std::ceil(std::max(1, physical) / std::clamp(scale, Minimum, Maximum))));
		}

		// Use the actual framebuffer extent, including rounding, for input and presentation
		inline double ToLogical(double coordinate, int physical, int logical)
		{
			return coordinate * std::max(1, logical) / std::max(1, physical);
		}

		inline double ToPhysical(double coordinate, int physical, int logical)
		{
			return coordinate * std::max(1, physical) / std::max(1, logical);
		}
	}
}
