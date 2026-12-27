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
#ifndef __PRISM_H__
#define __PRISM_H__
#include "Model.h"


#define PRISM_SIDES		16


//A convex outline, clockwise as it's seen from above with y down, from mfFrom up to mfTo.
class CPrism : public CSolid
{
protected:
	int32	miSides;
	float64	mafX[PRISM_SIDES];
	float64	mafY[PRISM_SIDES];
	float64	mafWayX[PRISM_SIDES];		//Out of each side, and how far along that it is.
	float64	mafWayY[PRISM_SIDES];
	float64	mafAlong[PRISM_SIDES];
	float64	mfFrom;
	float64	mfTo;

public:
			CPrism(int32 iSides, const float64* afX, const float64* afY, float64 fFrom, float64 fTo, const CPaint& cPaint, uint16 uiKind);

protected:
	bool	Clip(SSolidHit* psLow, SSolidHit* psHigh, const SFloat64Vec3& sWay, float64 fAlong, const SFloat64Vec3& o, const SFloat64Vec3& d) const;
	int32	Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const override;
	bool	IsInside(const SFloat64Vec3& p) const override;
	void	GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const override;
};


CSolid*	AddPrism(CSolids* pcParts, int32 iSides, const float64* afX, const float64* afY, float64 fFrom, float64 fTo, const CPaint& cPaint, uint16 uiKind);


#endif // __PRISM_H__

