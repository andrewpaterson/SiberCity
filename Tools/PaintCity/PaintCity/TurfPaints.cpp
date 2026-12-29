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
};


static const STurfSheet	gasTurfSheets[] =
{
	{PLANTS_FOLDER "turf short.png",	0,	0,	256,	256,	.6},
	{PLANTS_FOLDER "turf tufted.png",	0,	0,	256,	256,	.6},
	{PLANTS_FOLDER "turf dry.png",		0,	0,	256,	216,	.6},
	{PLANTS_FOLDER "turf earth.png",	72,	0,	104,	256,	.6},
	{PLANTS_FOLDER "turf leaves.png",	0,	0,	128,	128,	.5},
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
	if (strncmp(szName, "hedge ", 6) == 0)
	{
		*peTurf = TF_Leaves;
		return true;
	}
	if (strncmp(szName, "bank ", 5) != 0)
	{
		return false;
	}
	*peTurf = (strstr(szName, " dry") != NULL) ? TF_Dry : TF_Short;
	return (*peTurf == TF_Dry) || (strstr(szName, " grass") != NULL) || IsWayUp(szName);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool LayPropTurf(SDrawnModel* psDrawn)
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
	for (iTurn = 0; bResult && (iTurn < MODEL_TURNS); iTurn++)
	{
		pcView = &psDrawn->acViews[iTurn];
		for (y = pcView->GetTop(); y < pcView->GetBottom(); y++)
		{
			for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
			{
				psPixel = pcView->Get(x, y);
				if (psPixel->bSeen && !psPixel->bWire && (!bWayUp || IsGreen(psPixel->sColour)))
				{
					psPixel->sColour = cTurf.Lay(psPixel->sColour, x, y);
				}
			}
		}
	}
	cTurf.Kill();
	return bResult;
}

