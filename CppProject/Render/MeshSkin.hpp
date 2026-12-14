#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace MotionForge::MeshSkin
{

using Matrix = std::array<double, 16>;
using Point = std::array<double, 3>;

struct Influence
{
	std::size_t joint = 0;
	double weight = 0;
};

// Matrices use the engine's column-major layout, with translation at 12, 13, 14
inline bool validMatrix(const Matrix& matrix)
{
	for (double value : matrix)
		if (!std::isfinite(value))
			return false;
	return std::abs(matrix[3]) <= 1e-5 && std::abs(matrix[7]) <= 1e-5 &&
		std::abs(matrix[11]) <= 1e-5 && std::abs(matrix[15] - 1) <= 1e-5;
}

inline bool deformPosition(const Point& source, const Influence* influences, std::size_t count,
	const std::vector<Matrix>& matrices, Point& result)
{
	if (count > 4)
		return false;
	result = { 0, 0, 0 };
	double total = 0;
	for (std::size_t i = 0; i < count; ++i)
	{
		const Influence& influence = influences[i];
		if (!std::isfinite(influence.weight) || influence.weight < 0)
			return false;
		if (influence.weight == 0)
			continue;
		if (influence.joint >= matrices.size())
			return false;
		const Matrix& matrix = matrices[influence.joint];
		for (std::size_t axis = 0; axis < 3; ++axis)
			result[axis] += influence.weight * (matrix[axis] * source[0] +
				matrix[4 + axis] * source[1] + matrix[8 + axis] * source[2] + matrix[12 + axis]);
		total += influence.weight;
	}
	if (!std::isfinite(total))
		return false;
	if (total > 0)
		for (double& value : result)
			value /= total;
	else
		result = source;
	for (double value : result)
		if (!std::isfinite(value) || std::abs(value) > 16000000)
			return false;
	return true;
}

inline Point normalized(Point vector)
{
	double length = std::hypot(vector[0], vector[1], vector[2]);
	if (std::isfinite(length) && length > 1e-15)
		for (double& value : vector)
			value /= length;
	else
		vector = { 0, 0, 0 };
	return vector;
}

inline bool normalMatrix(const Matrix& matrix, Matrix& result)
{
	const double a = matrix[0], b = matrix[4], c = matrix[8];
	const double d = matrix[1], e = matrix[5], f = matrix[9];
	const double g = matrix[2], h = matrix[6], i = matrix[10];
	const double determinant = a * (e * i - f * h) - b * (d * i - f * g) + c * (d * h - e * g);
	if (!std::isfinite(determinant) || determinant == 0)
		return false;
	// The cofactor matrix is the inverse transpose, stored by columns
	result = { (e*i-f*h)/determinant, (c*h-b*i)/determinant, (b*f-c*e)/determinant, 0,
		(f*g-d*i)/determinant, (a*i-c*g)/determinant, (c*d-a*f)/determinant, 0,
		(d*h-e*g)/determinant, (b*g-a*h)/determinant, (a*e-b*d)/determinant, 0,
		0, 0, 0, 1 };
	return validMatrix(result);
}

inline bool deformNormal(const Point& source, const Influence* influences, std::size_t count,
	const std::vector<Matrix>& matrices, const std::vector<bool>& valid, Point& result)
{
	if (count > 4 || matrices.size() != valid.size())
		return false;
	result = { 0, 0, 0 };
	double total = 0;
	for (std::size_t i = 0; i < count; ++i)
	{
		const Influence& influence = influences[i];
		if (!std::isfinite(influence.weight) || influence.weight < 0)
			return false;
		if (influence.weight == 0)
			continue;
		if (influence.joint >= matrices.size() || !valid[influence.joint])
			return false;
		const Matrix& matrix = matrices[influence.joint];
		for (std::size_t axis = 0; axis < 3; ++axis)
			result[axis] += influence.weight * (matrix[axis] * source[0] +
				matrix[4 + axis] * source[1] + matrix[8 + axis] * source[2]);
		total += influence.weight;
	}
	if (total == 0)
		result = source;
	result = normalized(result);
	return result != Point{ 0, 0, 0 };
}

inline Point normal(const Point& a, const Point& b, const Point& c)
{
	const Point ab = { b[0] - a[0], b[1] - a[1], b[2] - a[2] };
	const Point ac = { c[0] - a[0], c[1] - a[1], c[2] - a[2] };
	return normalized({ ab[1] * ac[2] - ab[2] * ac[1], ab[2] * ac[0] - ab[0] * ac[2],
		ab[0] * ac[1] - ab[1] * ac[0] });
}

inline Point tangent(const Point& a, const Point& b, const Point& c,
	double u1, double v1, double u2, double v2, double u3, double v3)
{
	const double du1 = u2 - u1, dv1 = v2 - v1, du2 = u3 - u1, dv2 = v3 - v1;
	const double determinant = du1 * dv2 - dv1 * du2;
	if (!std::isfinite(determinant) || std::abs(determinant) < 1e-15)
		return { 0, 0, 0 };
	return normalized({ ((b[0] - a[0]) * dv2 - (c[0] - a[0]) * dv1) / determinant,
		((b[1] - a[1]) * dv2 - (c[1] - a[1]) * dv1) / determinant,
		((b[2] - a[2]) * dv2 - (c[2] - a[2]) * dv1) / determinant });
}

}
