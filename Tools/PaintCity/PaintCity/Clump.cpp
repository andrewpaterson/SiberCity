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
#include "Clump.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint32 AddDice(uint32 uiSoFar, float64 f)
{
	return uiSoFar * 73856093 ^ ((uint32)(int64)floor(f) * 19349663 + 83492791);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 EndDice(uint32 ui)
{
	ui = (ui ^ (ui >> 13)) * 1274126177;
	return ((ui ^ (ui >> 16)) & 0xffff) / 65536.0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 Dice(float64 a, float64 b)
{
	return EndDice(AddDice(AddDice(0, a), b));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 Dice(float64 a, float64 b, float64 c)
{
	return EndDice(AddDice(AddDice(AddDice(0, a), b), c));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 Dice(float64 a, float64 b, float64 c, float64 d)
{
	return EndDice(AddDice(AddDice(AddDice(AddDice(0, a), b), c), d));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CClump::CClump(const SFloat64Vec3& sMiddle, float64 fRadius, const SPaint& sLeaf, float64 fHole, int32 iSeed, const SFloat64Vec3& sCrown) : CBall(sMiddle, fRadius, CPaint(), FK_Leaves)
{
	msLeaf = sLeaf;
	mfHole = fHole;
	miSeed = iSeed;
	msCrown = sCrown;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CClump::Shrink(float64 fAcross, float64 fUp, float64 fHigh)
{
	msCrown = ShrinkPoint(msCrown, fAcross, fUp, fHigh);
	msMiddle = ShrinkPoint(msMiddle, fAcross, fUp, fHigh);
	mfRadius = mfRadius * (fAcross + fHigh) / 2 * 1.1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static float64 LengthOrOne(const SFloat64Vec3& v)
{
	float64	f;

	f = sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
	return (f != 0) ? f : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// They face mostly away from the middle of the crown.
//
//////////////////////////////////////////////////////////////////////////
int32 CClump::Hits(SSolidHit* asHits, const SFloat64Vec3& o, const SFloat64Vec3& d) const
{
	SFloat64Vec3	w;
	SFloat64Vec3	m;
	float64			fLength;
	int32			iHits;
	int32			i;

	iHits = CBall::Hits(asHits, o, d);
	for (i = 0; i < iHits; i++)
	{
		w.x = o.x + asHits[i].t * d.x - msCrown.x;
		w.y = o.y + asHits[i].t * d.y - msCrown.y;
		w.z = (o.z + asHits[i].t * d.z - msCrown.z) * 1.4;
		fLength = LengthOrOne(w);
		m.x = .4 * asHits[i].n.x + .6 * w.x / fLength;
		m.y = .4 * asHits[i].n.y + .6 * w.y / fLength;
		m.z = .4 * asHits[i].n.z + .6 * w.z / fLength;
		fLength = LengthOrOne(m);
		asHits[i].n = SFloat64Vec3(m.x / fLength, m.y / fLength, m.z / fLength);
	}
	return iHits;
}


//////////////////////////////////////////////////////////////////////////
//
// Light on top and dark beneath in a few steps, whose edges are as ragged as leaves: PixelLab paints the leaves themselves, and it
// copies any speckles there are.
//
//////////////////////////////////////////////////////////////////////////
SPaint CClump::GetPaint(const SFloat64Vec3& p, const SFloat64Vec3& n) const
{
	const float64	afLight[] = {.5, .68, .88, 1.1, 1.36};
	float64			fEdge;
	float64			fUp;
	float64			b;
	int32			iLight;

	fEdge = (p.x - msMiddle.x) / mfRadius * .56 + (p.y - msMiddle.y) / mfRadius * .56 + (p.z - msMiddle.z) / mfRadius * .61;
	if (Dice(p.x * 2.2, p.y * 2.2, p.z * 2.5, miSeed) < mfHole + PyGreater(0, .45 - fEdge) * .95)
	{
		return Open();
	}
	b = Dice(p.x * 2.1 + 40, p.y * 2.1, p.z * 2.4, miSeed);
	fUp = (p.z - msMiddle.z) / mfRadius * .75 - (p.x - msMiddle.x) / mfRadius * .3 + (b - .5) * 1.5;
	iLight = (fUp > .72) ? 4 : ((fUp > .38) ? 3 : ((fUp > .02) ? 2 : ((fUp > -.35) ? 1 : 0)));
	return Times((iLight == 4) ? Blend(msLeaf, Rgb(212, 220, 150), .12) : msLeaf, afLight[iLight] * (.86 + .26 * PyGreater(-.8, n.z)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddClump(CSolids* pcParts, const SFloat64Vec3& sMiddle, float64 fRadius, const SPaint& sLeaf, float64 fHole, int32 iSeed, const SFloat64Vec3& sCrown)
{
	pcParts->Add(new(malloc(sizeof(CClump))) CClump(sMiddle, fRadius, sLeaf, fHole, iSeed, sCrown));
}

