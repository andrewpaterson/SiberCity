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
#include "SiberCityLib/CityNumbers.h"
#include "Figure.h"
#include "PythonMath.h"


#define LIMB_STEP	.11		//How far apart balls are along a limb, and across a trunk, at most.
#define SLAB_STEP	.16


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigure::Init(void)
{
	masBalls.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigure::Kill(void)
{
	masBalls.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CFigure::NumBalls(void)
{
	return masBalls.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SBall* CFigure::GetBall(size ui)
{
	return masBalls.Get(ui);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigure::Ball(const SFloat64Vec3& sAt, float64 fRadius, uint8 uiTag, uint16 uiBone, float64 fAlong)
{
	SBall*	psBall;

	psBall = masBalls.Add();
	psBall->sAt = sAt;
	psBall->fRadius = fRadius;
	psBall->fAlong = fAlong;
	psBall->uiBone = uiBone;
	psBall->uiTag = uiTag;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigure::Limb(const SFloat64Vec3& a, const SFloat64Vec3& b, float64 fRadiusA, float64 fRadiusB, uint8 uiTag, uint16 uiBone)
{
	int32	iBalls;
	int32	i;
	float64	t;

	iBalls = Greater(2, (int32)(Length(Less(b, a)) / LIMB_STEP) + 1);
	for (i = 0; i < iBalls; i++)
	{
		t = (float64)i / (iBalls - 1);
		Ball(Mix(a, b, t), fRadiusA + (fRadiusB - fRadiusA) * t, uiTag, uiBone, t);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigure::Slabs(const SSlab* asSlabs, int32 iSlabs, uint8 uiTag, uint16 uiBone)
{
	const SSlab*	psFrom;
	const SSlab*	psTo;
	SFloat64Vec3	sMiddle;
	float64			fHalf;
	float64			fRadius;
	float64			t;
	float64			y;
	int32			iSlab;
	int32			iUp;
	int32			iAcross;
	int32			i;
	int32			j;

	for (iSlab = 0; iSlab + 1 < iSlabs; iSlab++)
	{
		psFrom = &asSlabs[iSlab];
		psTo = &asSlabs[iSlab + 1];
		iUp = Greater(2, (int32)(Length(Less(psTo->sMiddle, psFrom->sMiddle)) / SLAB_STEP) + 1);
		for (i = 0; i <= iUp; i++)
		{
			t = (float64)i / iUp;
			sMiddle = Mix(psFrom->sMiddle, psTo->sMiddle, t);
			fHalf = psFrom->fHalf + (psTo->fHalf - psFrom->fHalf) * t;
			fRadius = psFrom->fRadius + (psTo->fRadius - psFrom->fRadius) * t;
			iAcross = Greater(1, (int32)(PyGreater(0, fHalf - fRadius) * 2 / SLAB_STEP) + 1);
			for (j = 0; j <= iAcross; j++)
			{
				y = (fHalf > fRadius) ? (fHalf - fRadius) * (2.0 * j / iAcross - 1) : 0;
				Ball(Sum(sMiddle, Vec(0, y, 0)), fRadius, uiTag, uiBone, sMiddle.z);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CFigure::LayDown(void)
{
	SBall*	psBall;
	size	ui;

	for (ui = 0; ui < masBalls.NumElements(); ui++)
	{
		psBall = masBalls.Get(ui);
		psBall->sAt = Vec(-psBall->sAt.z, psBall->sAt.y, psBall->sAt.x);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint8 GetBonePart(uint16 uiBone)
{
	return (uint8)(uiBone & 0xff);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3 TurnRound(const SFloat64Vec3& v, float64 fTurn)
{
	float64	f;

	if (fTurn == 0)
	{
		return v;
	}
	f = fTurn * FIGURE_PI / 180;
	return Vec(v.x * cos(f) - v.y * sin(f), v.x * sin(f) + v.y * cos(f), v.z);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3 GetOnScreen(const SFloat64Vec3& sAt, bool bBack)
{
	float64	x;
	float64	y;

	x = bBack ? -sAt.x : sAt.x;
	y = bBack ? -sAt.y : sAt.y;
	return Vec(5 * (x - y), 2.5 * (x + y) - 6 * sAt.z, Dot(Vec(x, y, sAt.z), FIGURE_VIEW));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3 HangBone(float64 fLength, float64 fForward, float64 fOut)
{
	float64	f;
	float64	o;

	f = PyRadians(fForward);
	o = PyRadians(fOut);
	return Vec(fLength * sin(f) * cos(o), fLength * sin(o), -fLength * cos(f) * cos(o));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3 BendBones(const SFloat64Vec3& a, const SFloat64Vec3& b, float64 fFirst, float64 fSecond, const SFloat64Vec3& sWay)
{
	SFloat64Vec3	sTo;
	SFloat64Vec3	sOut;
	float64			fLength;
	float64			fAlong;
	float64			fOff;

	sTo = Less(b, a);
	fLength = PyLesser(Length(sTo), fFirst + fSecond - .001);
	sTo = Scale(sTo, 1 / Length(sTo));
	fAlong = (fFirst * fFirst - fSecond * fSecond + fLength * fLength) / (2 * fLength);
	fOff = sqrt(PyGreater(0, fFirst * fFirst - fAlong * fAlong));
	sOut = Less(sWay, Scale(sTo, Dot(sWay, sTo)));
	sOut = Scale(sOut, 1 / PyGreater(Length(sOut), .001));
	return Sum(Sum(a, Scale(sTo, fAlong)), Scale(sOut, fOff));
}

