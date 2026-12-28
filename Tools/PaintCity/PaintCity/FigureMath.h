/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __FIGURE_MATH_H__
#define __FIGURE_MATH_H__
#include <math.h>
#include "BaseLib/Float64Vec3.h"


#define FIGURE_PI	3.141592653589793


//Sums with places in a figure, each done in the order that the pictures were first made with.
inline SFloat64Vec3	Vec(float64 x, float64 y, float64 z) { return SFloat64Vec3(x, y, z); }
inline SFloat64Vec3	Sum(const SFloat64Vec3& a, const SFloat64Vec3& b) { return SFloat64Vec3(a.x + b.x, a.y + b.y, a.z + b.z); }
inline SFloat64Vec3	Less(const SFloat64Vec3& a, const SFloat64Vec3& b) { return SFloat64Vec3(a.x - b.x, a.y - b.y, a.z - b.z); }
inline SFloat64Vec3	Scale(const SFloat64Vec3& a, float64 f) { return SFloat64Vec3(a.x * f, a.y * f, a.z * f); }
inline SFloat64Vec3	Mix(const SFloat64Vec3& a, const SFloat64Vec3& b, float64 t) { return SFloat64Vec3(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t); }
inline float64		Dot(const SFloat64Vec3& a, const SFloat64Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float64		Length(const SFloat64Vec3& a) { return sqrt(Dot(a, a)); }


#endif // __FIGURE_MATH_H__

