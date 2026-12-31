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
#include <stdlib.h>
#include <string.h>
#include "PythonMath.h"
#include "PropSheets.h"
#include "TurfBlades.h"
#include "TurfPaints.h"


#define TURF_NEAR		14		//Pixels each way whose colours are evened out, so that no part of a sheet is lighter than another.
#define GREENER			1.15		//Than its red and its blue, a colour that's grass.
#define TURF_LEAST		.4		//How much darker and lighter than what's round it a blade can be painted.
#define TURF_MOST		1.9


//What's used of each sheet: the rest has a border or something growing on it.
struct STurfSheet
{
	const char*	szFile;
	int32		iLeft;
	int32		iTop;
	int32		iWidth;
	int32		iHeight;
	float64		fShown;			//How much of it: with all of its blades, a park is stripes from far off.
	int32		iLong;			//The rows of its longest blades.
};


static const STurfSheet	gasTurfSheets[] =
{
	{PLANTS_FOLDER "turf short.png",	0,	0,	256,	256,	.6,	13},
	{PLANTS_FOLDER "turf tufted.png",	0,	0,	256,	256,	.6,	22},
	{PLANTS_FOLDER "turf dry.png",		0,	0,	256,	216,	.6,	18},
	{PLANTS_FOLDER "turf earth.png",	72,	0,	104,	256,	.6,	0},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTurf::Init(ETurf eTurf)
{
	const STurfSheet*	psSheet;
	CSheet				cSheet;
	int32				x;
	int32				y;

	psSheet = &gasTurfSheets[eTurf];
	miWidth = psSheet->iWidth;
	miHeight = psSheet->iHeight;
	mfShown = psSheet->fShown;
	masBlades = NULL;
	if (!cSheet.LoadWhole(psSheet->szFile))
	{
		return false;
	}
	masBlades = (SFloat64Vec3*)malloc((size)miWidth * miHeight * sizeof(SFloat64Vec3));
	for (y = 0; y < miHeight; y++)
	{
		for (x = 0; x < miWidth; x++)
		{
			masBlades[y * miWidth + x] = GetBlade(&cSheet, psSheet->iLeft, psSheet->iTop, x, y);
		}
	}
	cSheet.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTurf::Kill(void)
{
	free(masBlades);
}


//////////////////////////////////////////////////////////////////////////
//
// How much lighter a pixel is than what's round it, in each of red, green and blue.
//
//////////////////////////////////////////////////////////////////////////
SFloat64Vec3 CTurf::GetBlade(CSheet* pcSheet, int32 iLeft, int32 iTop, int32 x, int32 y)
{
	SPaint	sPaint;
	float64	afSum[3];
	int32	xNear;
	int32	yNear;
	int32	iNum;

	memset(afSum, 0, sizeof(afSum));
	iNum = 0;
	for (yNear = Greater(0, y - TURF_NEAR); yNear <= Lesser(miHeight - 1, y + TURF_NEAR); yNear++)
	{
		for (xNear = Greater(0, x - TURF_NEAR); xNear <= Lesser(miWidth - 1, x + TURF_NEAR); xNear++)
		{
			sPaint = pcSheet->GetPaint(iLeft + xNear, iTop + yNear);
			afSum[0] += sPaint.r;
			afSum[1] += sPaint.g;
			afSum[2] += sPaint.b;
			iNum++;
		}
	}
	sPaint = pcSheet->GetPaint(iLeft + x, iTop + y);
	return SFloat64Vec3(Limit(sPaint.r * iNum / PyGreater(1, afSum[0])), Limit(sPaint.g * iNum / PyGreater(1, afSum[1])), Limit(sPaint.b * iNum / PyGreater(1, afSum[2])));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CTurf::Limit(float64 f) const { return 1 + (PyLesser(TURF_MOST, PyGreater(TURF_LEAST, f)) - 1) * mfShown; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint CTurf::Lay(const SPaint& sColour, int32 x, int32 y) const
{
	const SFloat64Vec3*	psBlade;

	psBlade = &masBlades[PyRemainder(y, miHeight) * miWidth + PyRemainder(x, miWidth)];
	return Rgb(ClampByte((int32)(sColour.r * psBlade->x)), ClampByte((int32)(sColour.g * psBlade->y)), ClampByte((int32)(sColour.b * psBlade->z)));
}


//////////////////////////////////////////////////////////////////////////
//
// A bank of grass with something that isn't grass on it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsWayUp(const char* szName) { return (strncmp(szName, "bank path ", 10) == 0) || ((strncmp(szName, "bank steps ", 11) == 0) && (strstr(szName, " concrete") == NULL)); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsGreen(const SPaint& sPaint) { return (sPaint.g > sPaint.r * GREENER) && (sPaint.g > sPaint.b * GREENER); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool FindTurf(ETurf* peTurf, const char* szName)
{
	if (strncmp(szName, "bank ", 5) != 0)
	{
		return false;
	}
	*peTurf = (strstr(szName, " dry") != NULL) ? TF_Dry : TF_Short;
	return (*peTurf == TF_Dry) || (strstr(szName, " grass") != NULL) || IsWayUp(szName);
}


//////////////////////////////////////////////////////////////////////////
//
// Grass isn't laid on a rail, on steps or on a path.
//
//////////////////////////////////////////////////////////////////////////
static bool IsTurf(const SViewPixel* psPixel, bool bWayUp) { return psPixel->bSeen && !psPixel->bWire && (!bWayUp || IsGreen(psPixel->sColour)); }


//////////////////////////////////////////////////////////////////////////
//
// What's at a place, or under it where a blade can go up over what's behind the bank.  NULL if there's nothing.
//
//////////////////////////////////////////////////////////////////////////
static SViewPixel* FindUnder(CModelView* pcView, int32 x, int32 y)
{
	int32	i;

	for (i = 0; i <= BLADES_ABOVE; i++)
	{
		if (pcView->IsSeen(x, y + i))
		{
			return pcView->Get(x, y + i);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The view keeps the ground, and the blades are in pcBlades.  Only what's lighter goes past the bank's edge: the rest is the shade between blades.
//
//////////////////////////////////////////////////////////////////////////
static void TakeBlades(CTurfBlades* pcBlades, CModelView* pcView, const CTurf* pcTurf, int32 iLong, bool bWayUp)
{
	SBladePlace*	psPlace;
	SViewPixel*		psPixel;
	int32			iWidth;
	int32			iHeight;
	int32			x;
	int32			y;

	iWidth = pcView->GetRight() - pcView->GetLeft();
	iHeight = pcView->GetBottom() - pcView->GetTop();
	pcBlades->Init(iLong, iWidth, iHeight);
	for (y = -BLADES_ABOVE; y < iHeight; y++)
	{
		for (x = -BLADES_BESIDE; x < iWidth + BLADES_BESIDE; x++)
		{
			psPlace = pcBlades->Get(x, y);
			psPixel = FindUnder(pcView, pcView->GetLeft() + x, pcView->GetTop() + y);
			psPlace->bOn = pcView->IsSeen(pcView->GetLeft() + x, pcView->GetTop() + y);
			psPlace->bGreen = (psPixel != NULL) && IsTurf(psPixel, bWayUp);
			psPlace->sPlain = (psPixel != NULL) ? psPixel->sColour : Rgb(0, 0, 0);
			psPlace->sPainted = psPlace->bGreen ? pcTurf->Lay(psPlace->sPlain, pcView->GetLeft() + x, pcView->GetTop() + y) : psPlace->sPlain;
			if (!psPlace->bOn && (GetLuminance(psPlace->sPainted) < GetLuminance(psPlace->sPlain)))
			{
				psPlace->sPainted = psPlace->sPlain;
			}
		}
	}
	pcBlades->Find();
	for (y = 0; y < iHeight; y++)
	{
		for (x = 0; x < iWidth; x++)
		{
			if (pcBlades->Get(x, y)->bOn && pcBlades->Get(x, y)->bGreen)
			{
				pcView->Get(pcView->GetLeft() + x, pcView->GetTop() + y)->sColour = pcBlades->GetGround(x, y);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void LayBlades(SDrawnModel* psDrawn, CSheet* pcSheet, const CTurf* pcTurf, int32 iLong, bool bWayUp)
{
	CTurfBlades	cBlades;
	SSheetPlan	sPlan;
	SSheetTurn*	psTurn;
	CModelView*	pcView;
	int32		i;

	PlanPropSheet(&sPlan, psDrawn, 0);
	psTurn = &sPlan.asTurns[0];
	pcSheet->Init(sPlan.iTurns * (psTurn->iWidth + 2 * BLADES_BESIDE), 2 * (psTurn->iHeight + BLADES_ABOVE));
	for (i = 0; i < sPlan.iTurns; i++)
	{
		psTurn = &sPlan.asTurns[i];
		pcView = &psDrawn->acViews[psTurn->iTurn];
		TakeBlades(&cBlades, pcView, pcTurf, iLong, bWayUp);
		cBlades.Draw(pcSheet, i * (psTurn->iWidth + 2 * BLADES_BESIDE), SInt32Vec2(psTurn->iViewLeft - pcView->GetLeft(), psTurn->iViewTop - pcView->GetTop()), SInt32Vec2(psTurn->iWidth, psTurn->iHeight));
		cBlades.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool LayPropTurf(SDrawnModel* psDrawn, CSheet* pcBlades)
{
	CTurf		cTurf;
	CModelView*	pcView;
	SViewPixel*	psPixel;
	ETurf		eTurf;
	bool		bResult;
	bool		bWayUp;
	int32		iTurn;
	int32		x;
	int32		y;

	if (!FindTurf(&eTurf, psDrawn->pcModel->mszName.Text()))
	{
		return true;
	}
	bWayUp = IsWayUp(psDrawn->pcModel->mszName.Text());
	bResult = cTurf.Init(eTurf);
	if (bResult && (pcBlades != NULL))
	{
		LayBlades(psDrawn, pcBlades, &cTurf, gasTurfSheets[eTurf].iLong, bWayUp);
	}
	for (iTurn = 0; bResult && (pcBlades == NULL) && (iTurn < MODEL_TURNS); iTurn++)
	{
		pcView = &psDrawn->acViews[iTurn];
		for (y = pcView->GetTop(); y < pcView->GetBottom(); y++)
		{
			for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
			{
				psPixel = pcView->Get(x, y);
				if (IsTurf(psPixel, bWayUp))
				{
					psPixel->sColour = cTurf.Lay(psPixel->sColour, x, y);
				}
			}
		}
	}
	cTurf.Kill();
	return bResult;
}

