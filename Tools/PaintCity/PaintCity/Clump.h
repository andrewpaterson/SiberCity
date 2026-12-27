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
#ifndef __CLUMP_H__
#define __CLUMP_H__
#include "Model.h"


//Leaves, open here and there and most of all at the edge.  They're lit as the whole crown is, more than as they are themselves,
//or they'd look like grapes.
class CClump : public CBall
{
protected:
	SPaint			msLeaf;
	float64			mfHole;
	int32			miSeed;
	SFloat64Vec3	msCrown;

public:
			CClump(const SFloat64Vec3& sMiddle, float64 fRadius, const SPaint& sLeaf, float64 fHole, int32 iSeed, const SFloat64Vec3& sCrown);
	void	Shrink(float64 fAcross, float64 fUp, float64 fHigh) override;

protected:
	int32	Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const override;
	SPaint	GetPaint(const SFloat64Vec3& p, const SFloat64Vec3& n) const override;
};


//The same number from 0 to 1 for the same place, by the whole numbers under these: they're speckles, and don't join up.
float64	Dice(float64 a, float64 b);
float64	Dice(float64 a, float64 b, float64 c);
float64	Dice(float64 a, float64 b, float64 c, float64 d);

void	AddClump(CSolids* pcParts, const SFloat64Vec3& sMiddle, float64 fRadius, const SPaint& sLeaf, float64 fHole, int32 iSeed, const SFloat64Vec3& sCrown);


#endif // __CLUMP_H__

