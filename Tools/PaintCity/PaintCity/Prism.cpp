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
#include <math.h>
#include "PythonMath.h"
#include "Prism.h"


#define PRISM_FAR		1e9
#define PRISM_LEVEL		1e-9	//A line that's along a face to within this doesn't meet it.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPrism::CPrism(int32 iSides, const float64* afX, const float64* afY, float64 fFrom, float64 fTo, const CPaint& cPaint, uint16 uiKind) : CSolid(cPaint, uiKind)
{
	float64	x;
	float64	y;
	float64	fLength;
	int32	iNext;
	int32	i;

	miSides = iSides;
	mfFrom = fFrom;
	mfTo = fTo;
	for (i = 0; i < miSides; i++)
	{
		mafX[i] = afX[i];
		mafY[i] = afY[i];
		iNext = (i + 1) % miSides;
		x = afY[iNext] - afY[i];
		y = afX[i] - afX[iNext];
		fLength = PyHypot(x, y);
		mafWayX[i] = x / fLength;
		mafWayY[i] = y / fLength;
		mafAlong[i] = (x * afX[i] + y * afY[i]) / fLength;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's anything left of the line on the inside of a face.
//
//////////////////////////////////////////////////////////////////////////
bool CPrism::Clip(SSolidHit* psLow, SSolidHit* psHigh, const SFloat64Vec3& sWay, float64 fAlong, const SFloat64Vec3& o, const SFloat64Vec3& d) const
{
	float64	k;
	float64	q;

	k = sWay.x * d.x + sWay.y * d.y + sWay.z * d.z;
	q = fAlong - (sWay.x * o.x + sWay.y * o.y + sWay.z * o.z);
	if (fabs(k) < PRISM_LEVEL)
	{
		return !(q < 0);
	}
	if (k > 0)
	{
		if (q / k < psHigh->t)
		{
			psHigh->t = q / k;
			psHigh->n = sWay;
		}
	}
	else if (q / k > psLow->t)
	{
		psLow->t = q / k;
		psLow->n = sWay;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CPrism::Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const
{
	int32	i;

	asHits[0].t = PRISM_FAR;
	asHits[0].n = SFloat64Vec3(0, 0, 0);
	asHits[1].t = -PRISM_FAR;
	asHits[1].n = SFloat64Vec3(0, 0, 0);
	for (i = 0; i < miSides; i++)
	{
		if (!Clip(&asHits[1], &asHits[0], SFloat64Vec3(mafWayX[i], mafWayY[i], 0), mafAlong[i], o, d))
		{
			return 0;
		}
	}
	if (!Clip(&asHits[1], &asHits[0], SFloat64Vec3(0, 0, 1), mfTo, o, d) || !Clip(&asHits[1], &asHits[0], SFloat64Vec3(0, 0, -1), -mfFrom, o, d))
	{
		return 0;
	}
	return (asHits[1].t <= asHits[0].t) ? 2 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPrism::IsInside(const SFloat64Vec3& p) const
{
	int32	i;

	if (!((mfFrom <= p.z) && (p.z <= mfTo)))
	{
		return false;
	}
	for (i = 0; i < miSides; i++)
	{
		if (!(mafWayX[i] * p.x + mafWayY[i] * p.y <= mafAlong[i]))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPrism::GetBounds(SFloat64Vec3* psLow, SFloat64Vec3* psHigh) const
{
	int32	i;

	psLow->Init(0, 0, 0);
	psHigh->Init(mafX[0], mafY[0], mfTo);
	for (i = 1; i < miSides; i++)
	{
		psHigh->x = PyGreater(psHigh->x, mafX[i]);
		psHigh->y = PyGreater(psHigh->y, mafY[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* AddPrism(CSolids* pcParts, int32 iSides, const float64* afX, const float64* afY, float64 fFrom, float64 fTo, const CPaint& cPaint, uint16 uiKind)
{
	return pcParts->Add(new(malloc(sizeof(CPrism))) CPrism(iSides, afX, afY, fFrom, fTo, cPaint, uiKind));
}

