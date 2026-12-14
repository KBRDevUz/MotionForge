#include "../../CppProject/Render/MeshSkin.hpp"

#include <cstdlib>
#include <iostream>
#include <limits>

using namespace MotionForge::MeshSkin;

namespace
{
int failures = 0;
void check(bool pass, const char* message)
{
	if (!pass)
	{
		++failures;
		std::cerr << "FAIL: " << message << '\n';
	}
}

Matrix identity()
{
	return { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 };
}

bool near(const Point& actual, const Point& expected)
{
	for (std::size_t axis = 0; axis < 3; ++axis)
		if (std::abs(actual[axis] - expected[axis]) > 1e-10)
			return false;
	return true;
}
}

int main()
{
	std::vector<Matrix> matrices(2, identity());
	Point output;
	Influence single[] = { { 0, 1 } };
	check(validMatrix(matrices[0]), "identity is affine");
	check(deformPosition({ 2, 3, 4 }, single, 1, matrices, output) && near(output, { 2, 3, 4 }),
		"bind pose retains original vertex");

	// A column-major joint translates X by 10 and Z by -3
	matrices[0][12] = 10;
	matrices[0][14] = -3;
	check(deformPosition({ 2, 3, 4 }, single, 1, matrices, output) && near(output, { 12, 3, 1 }),
		"column-major translation is applied once");

	matrices[1][13] = 20;
	Influence blended[] = { { 0, .25 }, { 1, .75 } };
	check(deformPosition({ 2, 3, 4 }, blended, 2, matrices, output) && near(output, { 4.5, 18, 3.25 }),
		"two weighted joints blend independently");
	Influence unnormalized[] = { { 0, .5 }, { 1, 1.5 } };
	check(deformPosition({ 2, 3, 4 }, unnormalized, 2, matrices, output) && near(output, { 4.5, 18, 3.25 }),
		"non-unit weight sums are normalized");
	Influence zero[] = { { 999, 0 } };
	check(deformPosition({ 2, 3, 4 }, zero, 1, matrices, output) && near(output, { 2, 3, 4 }),
		"zero total influence preserves an unbound corner");
	check(deformPosition({ 2, 3, 4 }, nullptr, 0, matrices, output) && near(output, { 2, 3, 4 }),
		"empty influence rows preserve an unbound corner");

	// A 90-degree Z joint rotation with a translation is sensitive to transposition
	matrices[0] = { 0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, 6, 7, 8, 1 };
	check(deformPosition({ 2, 3, 4 }, single, 1, matrices, output) && near(output, { 3, 9, 12 }),
		"rotation and translation use the same column-major convention");

	Influence invalid[] = { { 2, 1 } };
	check(!deformPosition({ 0, 0, 0 }, invalid, 1, matrices, output), "invalid joint index is rejected");
	invalid[0] = { 0, -1 };
	check(!deformPosition({ 0, 0, 0 }, invalid, 1, matrices, output), "negative weights are rejected");
	invalid[0] = { 0, std::numeric_limits<double>::quiet_NaN() };
	check(!deformPosition({ 0, 0, 0 }, invalid, 1, matrices, output), "NaN weights are rejected");
	check(!deformPosition({ 0, 0, 0 }, single, 5, matrices, output), "more than four influences are rejected");
	matrices[0] = identity();
	matrices[0][12] = 17000000;
	check(!deformPosition({ 0, 0, 0 }, single, 1, matrices, output), "out-of-bounds positions are rejected");
	matrices[0] = identity();
	matrices[0][0] = std::numeric_limits<double>::infinity();
	check(!validMatrix(matrices[0]), "non-finite pose matrices are rejected");
	matrices[0] = identity();
	matrices[0][3] = 1;
	check(!validMatrix(matrices[0]), "non-affine poses are rejected");

	// Normal transforms must remain perpendicular after nonuniform scale and shear
	matrices[0] = { 2, 0, 0, 0, 1, 3, 0, 0, 0, 0, .5, 0, 0, 0, 0, 1 };
	std::vector<Matrix> normalMatrices(2);
	std::vector<bool> normalValid(2, true);
	check(normalMatrix(matrices[0], normalMatrices[0]), "nonuniform joint has an inverse-transpose normal matrix");
	check(normalMatrix(identity(), normalMatrices[1]), "identity normal transform is valid");
	const Point initialNormal = normalized({ 1, 1, 0 });
	check(deformNormal(initialNormal, single, 1, normalMatrices, normalValid, output), "normal is deformed");
	const Point deformedEdge = { 1, -3, 0 };
	check(std::abs(output[0] * deformedEdge[0] + output[1] * deformedEdge[1]) < 1e-10,
		"inverse-transpose normal stays perpendicular to a scaled and sheared surface");
	Influence normalBlend[] = { { 0, .5 }, { 1, .5 } };
	const Point expectedNormal = normalized({ initialNormal[0] * .75, initialNormal[1] * (1.0 / 12 + .5), 0 });
	check(deformNormal(initialNormal, normalBlend, 2, normalMatrices, normalValid, output) && near(output, expectedNormal),
		"weighted normals blend transformed source corner normals");
	matrices[0][0] = 0;
	check(!normalMatrix(matrices[0], normalMatrices[0]), "singular joint reports geometric-normal fallback");
	normalValid[0] = false;
	check(!deformNormal(initialNormal, single, 1, normalMatrices, normalValid, output),
		"singular influences request the deformed face normal");

	check(near(normal({ 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }), { 0, 0, 1 }),
		"deformed triangle normals preserve winding");
	check(near(normal({ 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }), { 0, 0, 0 }),
		"collapsed triangles produce a finite normal");
	check(near(tangent({ 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }, 0, 0, 1, 0, 0, 1), { 1, 0, 0 }),
		"tangents follow deformed geometry and original UVs");
	check(near(tangent({ 0, 0, 0 }, { 1, 0, 0 }, { 0, 1, 0 }, 0, 0, 0, 0, 0, 0), { 0, 0, 0 }),
		"degenerate UVs do not produce NaN tangents");
	if (failures)
		return EXIT_FAILURE;
	std::cout << "Mesh skin tests passed\n";
	return EXIT_SUCCESS;
}
