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
#include "BaseLib/Float64Vec2.h"
#include "Grounds.h"
#include "NoiseField.h"
#include "PythonMath.h"
#include "Sheet.h"


#define BED_TONES		7		//How light the concrete is goes in so many steps.
#define BED_EDGE		.35		//Game cells from a slab's edge that what's different from slab to slab has gone by.
#define FOOT_WIDE		40		//A game cell of the wall's foot, one level high.
#define FOOT_HIGH		48


static const SPaint	gsBed = {50, 66, 63, false};
static const SPaint	gsJoint = {27, 38, 39, false};
static const SPaint	gsFoot = {42, 57, 56, false};
static const SPaint	gsWeed = {34, 50, 38, false};
static const SPaint	gasSilt[] = {{45, 53, 46, false}, {51, 57, 47, false}, {40, 49, 45, false}};
static const SPaint	gasRust[] = {{57, 52, 45, false}, {82, 60, 47, false}};
static const SPaint	gsRubber = {16, 21, 24, false};
static const SPaint	gsRubberLit = {34, 43, 46, false};
static const SPaint	gsSteel = {88, 104, 104, false};
static const SPaint	gsBottle = {58, 96, 74, false};
static const SPaint	gsTin = {128, 134, 124, false};


//How one of the bed's slabs is.
struct SBedSlab
{
	const char*	szName;
	uint32		uiSeed;
	float64		fSilt;		//How much of its middle the silt covers,
	int32		iStains;	//and how many rusty places there are on it.
	bool		bLitter;
};


static const SBedSlab	gasBeds[] =
{
	{"canal bed",			41,	.3,		0,	false},
	{"worn canal bed",		142,	.4,		0,	false},
	{"silted canal bed",	53,	.56,	1,	false},
	{"drifted canal bed",	118,	.52,	0,	false},
	{"rusty canal bed",		67,	.34,	4,	false},
	{"littered canal bed",	79,	.44,	2,	true},
};


//////////////////////////////////////////////////////////////////////////
//
// How many game cells along the slab each way a pixel of it is.
//
//////////////////////////////////////////////////////////////////////////
static SFloat64Vec2 GetBedPlace(int32 x, int32 y)
{
	float64	fAcross;
	float64	fDown;

	fAcross = (x + .5 - SLAB_WIDE / 2) / 40;
	fDown = (y + .5) / 20;
	return SFloat64Vec2(PyLesser(2.999, PyGreater(0, (fAcross + fDown) / 2)), PyLesser(2.999, PyGreater(0, (fDown - fAcross) / 2)));
}


//////////////////////////////////////////////////////////////////////////
//
// How far in from the slab's edge: 0 there and 1 by BED_EDGE.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetBedIn(SFloat64Vec2 sPlace) { return PyLesser(1, PyLesser(PyLesser(sPlace.x, sPlace.y), PyLesser(3 - sPlace.x, 3 - sPlace.y)) / BED_EDGE); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPaint InTones(const SPaint& sPaint, float64 fLight) { return Times(sPaint, floor(fLight * BED_TONES * 2 + .5) / (BED_TONES * 2)); }


//////////////////////////////////////////////////////////////////////////
//
// Concrete with silt lying on it, thickest where it's lightest.  A slab is one piece of the concrete, with a joint round it that's the same for
// them all, so any can be laid beside any other, mirrored or not.
//
//////////////////////////////////////////////////////////////////////////
static void DrawBed(CSheet* pcSheet, const SBedSlab* psSlab)
{
	CNoiseField		cBroad;
	CNoiseField		cSmall;
	CNoiseField		cFine;
	SFloat64Vec2	sPlace;
	SPaint			sPaint;
	float64			fIn;
	float64			fSilt;
	float64			fEdge;
	int32			x;
	int32			y;

	cBroad.Init(psSlab->uiSeed, .8);
	cSmall.Init(psSlab->uiSeed + 1, .28);
	cFine.Init(psSlab->uiSeed + 2, .1);
	for (y = 0; y < SLAB_HIGH; y++)
	{
		for (x = 0; x < SLAB_WIDE; x++)
		{
			sPlace = GetBedPlace(x, y);
			fIn = GetBedIn(sPlace);
			sPaint = InTones(gsBed, 1 + ((cBroad.Get(sPlace.x, sPlace.y) - .5) * .34 + (cSmall.Get(sPlace.x, sPlace.y) - .5) * .26) * fIn);
			fSilt = (cBroad.Get(sPlace.y, sPlace.x) * .6 + cSmall.Get(sPlace.y, sPlace.x) * .28 + cFine.Get(sPlace.x, sPlace.y) * .12) - (1 - psSlab->fSilt * fIn);
			if (fSilt > 0)
			{
				sPaint = gasSilt[(fSilt > .14) ? 1 : 0];
			}
			else if ((fSilt > -.05) && ((x + y * 2) % 4 == 0))
			{
				sPaint = gasSilt[2];
			}
			fEdge = PyLesser(PyLesser(sPlace.x, sPlace.y), PyLesser(3 - sPlace.x, 3 - sPlace.y));
			sPaint = (fEdge < .035) ? gsJoint : ((fEdge < .08) ? Times(sPaint, .88) : sPaint);
			pcSheet->SetPaint(x, y, sPaint);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's round on the ground, iWide pixels either way from its middle across and half of that down.  Only so far in from that as fFrom of it.
//
//////////////////////////////////////////////////////////////////////////
static void DrawRound(CSheet* pcSheet, int32 iMiddleX, int32 iMiddleY, int32 iWide, float64 fFrom, const SPaint& sPaint, int32 iEvery = 1)
{
	float64	fFar;
	int32	x;
	int32	y;

	for (y = -iWide / 2 - 1; y <= iWide / 2 + 1; y++)
	{
		for (x = -iWide; x <= iWide; x++)
		{
			fFar = sqrt((float64)(x * x + y * y * 4)) / iWide;
			if ((fFar <= 1) && (fFar >= fFrom) && ((x + y * 2 + 1000) % iEvery == 0))
			{
				pcSheet->SetPaint(iMiddleX + x, iMiddleY + y, sPaint);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A straight one, so many pixels across and down from its start.
//
//////////////////////////////////////////////////////////////////////////
static void DrawBar(CSheet* pcSheet, int32 x, int32 y, int32 iAcross, int32 iDown, const SPaint& sPaint)
{
	int32	iSteps;
	int32	i;

	iSteps = (abs(iAcross) > abs(iDown)) ? abs(iAcross) : abs(iDown);
	for (i = 0; i <= iSteps; i++)
	{
		pcSheet->SetPaint(x + iAcross * i / iSteps, y + iDown * i / iSteps, sPaint);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where something rusted away to nothing, or the steel in the concrete has come through.
//
//////////////////////////////////////////////////////////////////////////
static void DrawStains(CSheet* pcSheet, int32 iStains, CPythonRandom* pcRandom)
{
	int32	iWide;
	int32	x;
	int32	y;
	int32	i;

	for (i = 0; i < iStains; i++)
	{
		x = SLAB_WIDE / 2 + pcRandom->Range(-60, 60);
		y = SLAB_HIGH / 2 + pcRandom->Range(-22, 22);
		iWide = pcRandom->Range(6, 13);
		DrawRound(pcSheet, x, y, iWide, 0, gasRust[0], 2);
		DrawRound(pcSheet, x, y, iWide * 2 / 3, 0, gasRust[0]);
		DrawBar(pcSheet, x - iWide / 2, y - iWide / 4, iWide, iWide / 2, gasRust[1]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tyre, a length of pipe, a wheel with its spokes, and bottles and tins.
//
//////////////////////////////////////////////////////////////////////////
static void DrawLitter(CSheet* pcSheet, CPythonRandom* pcRandom)
{
	int32	x;
	int32	y;
	int32	i;

	DrawRound(pcSheet, 92, 54, 14, .48, gsRubber);
	DrawRound(pcSheet, 92, 52, 14, .52, gsRubberLit);
	DrawRound(pcSheet, 92, 52, 12, .6, gsRubber);

	DrawBar(pcSheet, 122, 84, 34, -17, gsJoint);
	DrawBar(pcSheet, 122, 83, 34, -17, gasRust[1]);
	DrawBar(pcSheet, 122, 82, 34, -17, gasRust[0]);

	DrawRound(pcSheet, 148, 46, 11, .84, gsSteel);
	DrawBar(pcSheet, 139, 46, 18, 0, gsSteel);
	DrawBar(pcSheet, 142, 43, 12, 6, gsSteel);
	DrawBar(pcSheet, 154, 43, -12, 6, gsSteel);

	for (i = 0; i < 9; i++)
	{
		x = SLAB_WIDE / 2 + pcRandom->Range(-58, 58);
		y = SLAB_HIGH / 2 + pcRandom->Range(-24, 24);
		DrawBar(pcSheet, x, y + 1, 3, (i % 3) - 1, gsJoint);
		DrawBar(pcSheet, x, y, 3, (i % 3) - 1, ((i & 1) == 0) ? gsBottle : gsTin);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A level of the wall that was under the water: where its boards were, weed that hangs from the seams, and rust from its bolts.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawFoot(void)
{
	CNoiseField	cBroad;
	CNoiseField	cFine;
	CSheet		cSheet;
	SPaint		sPaint;
	bool		bResult;
	int32		iRow;
	int32		x;
	int32		y;

	cBroad.Init(91, .75);	//Four of them across is a game cell, whose sides are the same.
	cFine.Init(97, .1);
	cSheet.Init(FOOT_WIDE, FOOT_HIGH);
	for (y = 0; y < FOOT_HIGH; y++)
	{
		iRow = y % (FOOT_HIGH / 3);
		for (x = 0; x < FOOT_WIDE; x++)
		{
			sPaint = InTones(gsFoot, 1 + (cBroad.Get(fabs(x - FOOT_WIDE / 2 + .5) / 10, y / 20.0) - .5) * .5);
			if (iRow < cFine.Get(x / 14.0, .2) * 9 - 3)
			{
				sPaint = ((x + y) % 3 == 0) ? Times(gsWeed, .8) : gsWeed;
			}
			sPaint = (iRow == 0) ? gsJoint : ((iRow == 1) ? Times(sPaint, 1.15) : sPaint);
			sPaint = (x == 0) ? Times(sPaint, .86) : sPaint;
			cSheet.SetPaint(x, y, sPaint);
		}
	}
	for (y = 20; y < 31; y++)
	{
		cSheet.SetPaint(28, y, gasRust[(y < 23) ? 1 : 0]);
		if (y < 26)
		{
			cSheet.SetPaint(29, y, gasRust[0]);
		}
	}
	bResult = cSheet.SaveChanged(PICTURES_FOLDER "Facades/concrete under the water.png");
	cSheet.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawCanalBed(int iArguments, char** aszArguments)
{
	CPythonRandom	cRandom;
	CSheet			cSheet;
	CChars			szFile;
	bool			bResult;
	size			ui;

	bResult = DrawFoot();
	for (ui = 0; ui < sizeof(gasBeds) / sizeof(SBedSlab); ui++)
	{
		cRandom.Init(gasBeds[ui].uiSeed);
		cSheet.Init(SLAB_WIDE, SLAB_HIGH);
		DrawBed(&cSheet, &gasBeds[ui]);
		DrawStains(&cSheet, gasBeds[ui].iStains, &cRandom);
		if (gasBeds[ui].bLitter)
		{
			DrawLitter(&cSheet, &cRandom);
		}
		szFile.Init(PICTURES_FOLDER "Grounds/");
		szFile.Append(gasBeds[ui].szName)->Append(" slab.png");
		bResult = cSheet.SaveChanged(szFile.Text()) && bResult;
		szFile.Kill();
		cSheet.Kill();
		cRandom.Kill();
	}
	return bResult;
}

