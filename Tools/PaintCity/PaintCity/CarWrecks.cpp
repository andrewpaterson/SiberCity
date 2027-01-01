/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include <string.h>
#include "SiberCityLib/CityNumbers.h"
#include "SiberCityLib/TableRows.h"
#include "CarWrecks.h"
#include "ModelPaints.h"
#include "ParkedPictures.h"
#include "PropSheets.h"


#define WRECK_WHEELS		2
#define WRECK_WHEEL_WIDE	7.6			//Pixels from its middle that's its tyre,
#define WRECK_WHEEL_HIGH	9.8
#define WRECK_TYRE_DARK		26			//which is darker than this.
#define WRECK_UNDER_WIDE	11			//And all there is of it under the car's side.
#define WRECK_UNDER_HIGH	14
#define WRECK_LAMP_LIGHT	190
#define WRECK_RUST_LIGHT	88.0		//The lightest that rust is, as on what was chrome.
#define WRECK_RED			90			//As much redder than green as this is a tail light.
#define WRECK_PART_FAR		6			//Pixels from its body that some of its picture may be.
#define WRECK_GLASS			"Pictures/Vehicles/car inside.png"		//It has something wherever there's glass.

//What its body's drawn with to say what has become of it there.
#define WRECK_WHOLE			Rgb(0, 0, 200)
#define WRECK_RUST			Rgb(200, 0, 0)
#define WRECK_BAY			Rgb(0, 200, 0)
#define WRECK_ENGINE		Rgb(200, 200, 0)


struct SWreckPoint
{
	float64		x;
	float64		y;
};


//A car that's parked as it's seen from behind and from in front, with its side to the right, in a box of VEHICLE_BOX_WIDTH by VEHICLE_BOX_HEIGHT.
//The other two ways are the same in a mirror.
struct SWreckView
{
	SWreckPoint	asWheels[WRECK_WHEELS];
	SWreckPoint	sSill;					//Where its side ends below, at its near corner.
	float64		fSlope;
};


struct SCarWreck
{
	const char*	szName;
	uint8		uiColour;
	float64		fUp;
	bool		bBurnt;
	float64		fHubWide;				//What's left on its axles, in pixels from its middle.
	float64		fHubHigh;
	SPaint		sHub;
};


static const SWreckView	gasWreckViews[] =
{
	{{{67.5, 105.8}, {113, 83}}, {48, 116}, -.48},
	{{{61.5, 108}, {105, 85.5}}, {48, 115.6}, -.5},
};


static const SCarWreck	gasCarWrecks[] =
{
	{"car on blocks",	2,	WRECK_ON_BLOCKS,	false,	3,		3.8,	{74, 62, 54, false}},
	{"burnt car",		0,	WRECK_BURNT,		true,	4.6,	5.8,	{78, 66, 58, false}},
};


//A car's picture from one of its sides, as it's made a wreck.
class CWreckView
{
protected:
	const SCarWreck*	mpsWreck;
	const SWreckView*	mpsView;
	bool				mbMirror;
	CSheet				mcCar;
	CSheet*				mpcGlass;
	SInt32Vec2			msGlass;		//Of its box in that.
	CModelView			mcBody;			//Its model, drawn with what has become of it.

public:
	void	Init(const SCarWreck* psWreck, CParkedPictures* pcParked, CSheet* pcGlass, CModel* pcBody, int32 iTurn);
	void	Kill(void);

	void	Lay(CModelView* pcView, int32 iTurn);		//Over what there is of it.

protected:
	int32		FindWheel(float64 x, float64 y, float64 fWide, float64 fHigh) const;	//WRECK_WHEELS if it's in neither.
	bool		IsUnderSill(float64 x, float64 y) const;
	bool		GetWreck(SPaint* psDest, int32 x, int32 y, const SPaint& sState);		//False if there's nothing.
	SPaint		GetBurnt(const SPaint& sPaint, bool bGlass, const SPaint& sState) const;
	SPaint		GetRusted(const SPaint& sPaint, bool bGlass, const SPaint& sState) const;
	SViewPixel*	FindBody(int32 x, int32 y);			//What's nearest there, or NULL.
};


//////////////////////////////////////////////////////////////////////////
//
// Three waves that cross each other make patches.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetPatch(const SPoint& p, float64 f) { return sin(f * (p.x * 1.9 + p.y * 1.1) + 1) + sin(f * (p.y * 2.3 - p.z * 1.7)) + sin(f * (p.z * 2.9 + p.x * .8 - p.y * .6)); }


//////////////////////////////////////////////////////////////////////////
//
// Its body and its cabin, as the car's pictures have them: its front is to the south.
//
//////////////////////////////////////////////////////////////////////////
static void AddWreckBody(CModel* pcModel, const SCarWreck* psWreck)
{
	float64	fSmall;
	float64	fUp;
	bool	bBurnt;

	fSmall = psWreck->bBurnt ? 1.9 : 1;
	fUp = psWreck->fUp;
	bBurnt = psWreck->bBurnt;
	pcModel->Box(.3, .2, .8 + fUp, 7.7, 15.8, 3.6 + fUp, [=](const SPoint& p, const SPoint& n)
	{
		if (bBurnt && (n.z > .5) && (p.y > 11.9) && (p.y < 15) && (p.x > 1.3) && (p.x < 6.7))
		{
			return ((p.x > 2.8) && (p.x < 5) && (p.y > 12.6) && (p.y < 14.3)) ? WRECK_ENGINE : WRECK_BAY;
		}
		return ((GetPatch(p, fSmall) > (bBurnt ? .9 : 1.75)) || (!bBurnt && (p.z - fUp < 1.25 + .3 * sin(p.y * 2.7 + p.x)))) ? WRECK_RUST : WRECK_WHOLE;
	});
	pcModel->Box(.9, 2.6, 3.6 + fUp, 7.1, 11.3, 5.7 + fUp, [=](const SPoint& p, const SPoint& n) { return (GetPatch(p, fSmall) > (bBurnt ? .9 : 1.9)) ? WRECK_RUST : WRECK_WHOLE; });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddWreckRoom(CModel* pcModel, float64 fUp)
{
	pcModel->Room(.4, .2, .8 + fUp, 7.6, 15.8, 3.6 + fUp, FK_CarBody);
	pcModel->Room(1, 2.6, 3.6 + fUp, 7, 11.3, 5.7 + fUp, FK_CarBody);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWreckView::Init(const SCarWreck* psWreck, CParkedPictures* pcParked, CSheet* pcGlass, CModel* pcBody, int32 iTurn)
{
	int32	iSide;
	int32	iHeading;

	iSide = (iTurn + 2) % CS_Max;		//Its front's to the south when its back's to the north.
	iHeading = iSide * VEHICLE_HEADINGS_A_SIDE;
	mpsWreck = psWreck;
	mpsView = &gasWreckViews[((iSide == CS_North) || (iSide == CS_West)) ? 0 : 1];
	mbMirror = (iSide == CS_West) || (iSide == CS_East);
	mcCar.Init(VEHICLE_BOX_WIDTH, VEHICLE_BOX_HEIGHT);
	pcParked->Draw(&mcCar, 0, 0, VK_Car, psWreck->uiColour, iHeading);
	mpcGlass = pcGlass;
	msGlass.Init((iHeading % VEHICLE_SHEET_ACROSS) * VEHICLE_WHOLE_BOX + VEHICLE_WHOLE_BOX_X - VEHICLE_BOX_X, (iHeading / VEHICLE_SHEET_ACROSS) * VEHICLE_WHOLE_BOX + VEHICLE_WHOLE_BOX_Y - VEHICLE_BOX_Y);
	pcBody->Draw(&mcBody, iTurn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWreckView::Kill(void)
{
	mcBody.Kill();
	mcCar.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CWreckView::FindWheel(float64 x, float64 y, float64 fWide, float64 fHigh) const
{
	float64	fX;
	float64	fY;
	int32	i;

	x = mbMirror ? VEHICLE_BOX_WIDTH - x : x;
	for (i = 0; i < WRECK_WHEELS; i++)
	{
		fX = (x - mpsView->asWheels[i].x) / fWide;
		fY = (y - mpsView->asWheels[i].y) / fHigh;
		if (fX * fX + fY * fY < 1)
		{
			return i;
		}
	}
	return WRECK_WHEELS;
}
bool CWreckView::IsUnderSill(float64 x, float64 y) const
{
	x = mbMirror ? VEHICLE_BOX_WIDTH - x : x;
	return y > mpsView->sSill.y + (x - mpsView->sSill.x) * mpsView->fSlope;
}


//////////////////////////////////////////////////////////////////////////
//
// Soot and bare rust, no glass, and a hole where its engine is.
//
//////////////////////////////////////////////////////////////////////////
SPaint CWreckView::GetBurnt(const SPaint& sPaint, bool bGlass, const SPaint& sState) const
{
	float64	fLight;

	fLight = PyLesser(GetLuminance(sPaint), 110.0);
	if (bGlass)
	{
		return Truncate(11 + fLight * .08, 12 + fLight * .08, 14 + fLight * .08);
	}
	if (sState.g > 0)
	{
		return (sState.r > 0) ? Truncate(34 + fLight * .2, 30 + fLight * .18, 28 + fLight * .16) : Truncate(13 + fLight * .05, 13 + fLight * .05, 15 + fLight * .05);
	}
	return (sState.r > 0) ? Truncate(20 + fLight * .75, 15 + fLight * .47, 13 + fLight * .34) : Truncate(12 + fLight * .42, 12 + fLight * .41, 14 + fLight * .41);
}


//////////////////////////////////////////////////////////////////////////
//
// Faded and rusted, with dull glass and lamps that are out.
//
//////////////////////////////////////////////////////////////////////////
SPaint CWreckView::GetRusted(const SPaint& sPaint, bool bGlass, const SPaint& sState) const
{
	float64	fLight;
	float64	fRust;

	fLight = GetLuminance(sPaint);
	if (bGlass)
	{
		return Truncate(10 + fLight * .5, 12 + fLight * .52, 13 + fLight * .52);
	}
	if ((fLight > WRECK_LAMP_LIGHT) || (sPaint.r - sPaint.g > WRECK_RED))
	{
		return Times(Blend(sPaint, Rgb(70, 72, 74), .5), .5);
	}
	fRust = PyLesser(fLight, WRECK_RUST_LIGHT);
	return ((sState.r > 0) && (fLight > WRECK_TYRE_DARK / 2)) ? Truncate(22 + fRust * .92, 15 + fRust * .52, 12 + fRust * .36) : Blend(sPaint, Truncate(fLight, fLight * 1.02, fLight), .35);
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of the car's box.  What was left under its body of a wheel is gone, and above that it's the dark of the arch, with what's on the axle.
//
//////////////////////////////////////////////////////////////////////////
bool CWreckView::GetWreck(SPaint* psDest, int32 x, int32 y, const SPaint& sState)
{
	SPaint	sPaint;
	bool	bGlass;
	bool	bUnder;

	if (mcCar.IsClear(x, y))
	{
		return false;
	}
	bUnder = IsUnderSill(x + .5, y + .5);
	if (bUnder && (FindWheel(x + .5, y + .5, mpsWreck->fHubWide, mpsWreck->fHubHigh) == WRECK_WHEELS) && (FindWheel(x + .5, y + .5, WRECK_UNDER_WIDE, WRECK_UNDER_HIGH) < WRECK_WHEELS))
	{
		return false;
	}
	sPaint = mcCar.GetPaint(x, y);
	if ((FindWheel(x + .5, y + .5, WRECK_WHEEL_WIDE, WRECK_WHEEL_HIGH) < WRECK_WHEELS) && (GetLuminance(sPaint) < WRECK_TYRE_DARK))
	{
		if (FindWheel(x + .5, y + .5, mpsWreck->fHubWide, mpsWreck->fHubHigh) < WRECK_WHEELS)
		{
			*psDest = (FindWheel(x + .5, y + .5, mpsWreck->fHubWide - 1.3, mpsWreck->fHubHigh - 1.5) < WRECK_WHEELS) ? Times(mpsWreck->sHub, .62) : mpsWreck->sHub;
			return true;
		}
		*psDest = Rgb(8, 9, 11);
		return !bUnder;
	}
	bGlass = !mpcGlass->IsClear(msGlass.x + x, msGlass.y + y);
	*psDest = mpsWreck->bBurnt ? GetBurnt(sPaint, bGlass, sState) : GetRusted(sPaint, bGlass, sState);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SViewPixel* CWreckView::FindBody(int32 x, int32 y)
{
	int32	iFar;
	int32	i;

	for (iFar = 0; iFar <= WRECK_PART_FAR; iFar++)
	{
		for (i = -iFar; i <= iFar; i++)
		{
			if (mcBody.IsSeen(x + i, y + iFar))
			{
				return mcBody.Get(x + i, y + iFar);
			}
			if (mcBody.IsSeen(x + i, y - iFar))
			{
				return mcBody.Get(x + i, y - iFar);
			}
			if (mcBody.IsSeen(x + iFar, y + i))
			{
				return mcBody.Get(x + iFar, y + i);
			}
			if (mcBody.IsSeen(x - iFar, y + i))
			{
				return mcBody.Get(x - iFar, y + i);
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWreckView::Lay(CModelView* pcView, int32 iTurn)
{
	CModelView		cNew;
	SViewPixel*		psPixel;
	SViewPixel*		psBody;
	SFloat64Vec3	sMiddle;
	SInt32Vec2		sCorner;
	SPaint			sPaint;
	int32			x;
	int32			y;

	sMiddle = TurnPoint(iTurn, SFloat64Vec3(MODEL_CELLS / 2, MODEL_CELLS, mpsWreck->fUp), MODEL_CELLS, 2 * MODEL_CELLS);
	sCorner.Init((int32)floor(GetViewX(sMiddle) + .5) - VEHICLE_BOX_X, (int32)floor(GetViewY(sMiddle) + .5) - VEHICLE_BOX_Y);
	cNew.Init(Lesser(sCorner.x, pcView->GetLeft()), Lesser(sCorner.y, pcView->GetTop()), Greater(sCorner.x + VEHICLE_BOX_WIDTH, pcView->GetRight()), Greater(sCorner.y + VEHICLE_BOX_HEIGHT, pcView->GetBottom()));
	for (y = pcView->GetTop(); y < pcView->GetBottom(); y++)
	{
		for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
		{
			*cNew.Get(x, y) = *pcView->Get(x, y);
		}
	}
	for (y = 0; y < VEHICLE_BOX_HEIGHT; y++)
	{
		for (x = 0; x < VEHICLE_BOX_WIDTH; x++)
		{
			psBody = mcCar.IsClear(x, y) ? NULL : FindBody(sCorner.x + x, sCorner.y + y);
			if ((psBody != NULL) && GetWreck(&sPaint, x, y, psBody->sColour))
			{
				psPixel = cNew.Get(sCorner.x + x, sCorner.y + y);
				*psPixel = *psBody;
				psPixel->sColour = sPaint;
			}
		}
	}
	cNew.Crop();
	pcView->Kill();
	*pcView = cNew;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const SCarWreck* FindWreck(const char* szName)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasCarWrecks); ui++)
	{
		if (StringCompare(gasCarWrecks[ui].szName, szName) == 0)
		{
			return &gasCarWrecks[ui];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool LayWreck(SDrawnModel* psDrawn)
{
	const SCarWreck*	psWreck;
	CParkedPictures		cParked;
	CWreckView			cWreck;
	CSheet				cGlass;
	CModel				cBody;
	int32				i;

	psWreck = FindWreck(psDrawn->pcModel->mszName.Text());
	if ((psWreck == NULL) || !cGlass.LoadWhole(WRECK_GLASS))
	{
		return false;
	}
	cParked.Init();
	cBody.Init("wreck's body", 1, 2, 4);
	AddWreckBody(&cBody, psWreck);
	for (i = 0; i < MODEL_TURNS; i++)
	{
		OutlineView(&psDrawn->acViews[i]);
		cWreck.Init(psWreck, &cParked, &cGlass, &cBody, i);
		cWreck.Lay(&psDrawn->acViews[i], i);
		cWreck.Kill();
	}
	cBody.Kill();
	cParked.Kill();
	cGlass.Kill();
	return true;
}
