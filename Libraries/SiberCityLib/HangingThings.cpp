/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "CityNumbers.h"
#include "HangingThings.h"


#define HANGING_CLEAR		-2
#define HANGING_STILL		-1
#define HANGING_BESIDE		0.3f	//How far past a part's side a pixel can be and still be its, for its dark edge, in fine cells,
#define HANGING_BELOW		0.3f	//past its foot,
#define HANGING_LINE		0.2f	//and past the middle of a line.
#define HANGING_DARK		110		//How bright a part's dark edge is at the most, all told.  It's all that's taken from outside the part.
#define HANGING_POLE		1.5f	//Pixels to a side of a pole's middle.
#define HANGING_POLE_LIKE	45		//How far from a pole's colour one of its pixels may be, all told.
#define HANGING_THICK		0.5f	//From a plate's middle to the side of it that's seen, in fine cells.
#define HANGING_ROUND		1.45f	//How big a ball looks on the screen, of a fine cell's half width for each that it's across.
#define HANGING_RIM			1.4f	//Pixels past a canopy's rim that its dark edge is.
#define HANGING_UNDER		4		//Pixels up behind a canopy that what's right under it goes on, for when it tips.
#define HANGING_LOOKS		12		//At how high a place on a canopy is, each nearer to it than the one before.
#define HANGING_BRIGHT		180		//How red a ball is at the least.
#define HANGING_BEFORE		4.4f	//How much nearer than a part something is that's in front of it, along x and y, in fine cells.
#define HANGING_WHIP		1.0f	//Pixels to a side of a whip's middle.
#define HANGING_FILL		16		//Pixels to a side that what's behind is looked for.


static const SHangingPart gasHangingParts[] =
{
	{PR_WashingLine,			SWH_Trunk,	0.4f,	7.6f,	4.0f,	8.8f,	8.8f,	0.0f,	0.0f,	false},
	{PR_WashingLine,			SWH_Still,	0.5f,	0.5f,	4.5f,	9.0f,	0.0f,	0.0f,	0.0f,	false},
	{PR_WashingLine,			SWH_Still,	7.5f,	7.5f,	4.5f,	9.0f,	0.0f,	0.0f,	0.0f,	false},
	{PR_WashingLine,			SWH_Cloth,	1.0f,	2.8f,	4.0f,	8.7f,	5.1f,	0.0f,	0.0f,	false},
	{PR_WashingLine,			SWH_Cloth,	3.0f,	4.2f,	4.0f,	8.7f,	6.1f,	0.0f,	0.0f,	false},
	{PR_WashingLine,			SWH_Cloth,	4.4f,	6.4f,	4.0f,	8.7f,	4.3f,	0.0f,	0.0f,	false},
	{PR_WashingLine,			SWH_Cloth,	6.6f,	7.4f,	4.0f,	8.7f,	6.5f,	0.0f,	0.0f,	false},
	{PR_WashingAcross,			SWH_Trunk,	0.0f,	8.0f,	4.0f,	5.4f,	5.4f,	0.0f,	0.0f,	false},
	{PR_WashingAcross,			SWH_Cloth,	0.4f,	2.0f,	4.0f,	5.3f,	1.7f,	0.0f,	0.0f,	false},
	{PR_WashingAcross,			SWH_Cloth,	2.4f,	3.5f,	4.0f,	5.3f,	2.7f,	0.0f,	0.0f,	false},
	{PR_WashingAcross,			SWH_Cloth,	3.9f,	5.9f,	4.0f,	5.3f,	0.7f,	0.0f,	0.0f,	false},
	{PR_WashingAcross,			SWH_Cloth,	6.3f,	7.6f,	4.0f,	5.3f,	2.3f,	0.0f,	0.0f,	false},
	{PR_ScrapBalconyWashing,	SWH_Trunk,	0.4f,	7.6f,	3.8f,	10.8f,	10.8f,	0.0f,	0.0f,	false},
	{PR_ScrapBalconyWashing,	SWH_Still,	0.4f,	0.4f,	3.8f,	11.0f,	4.0f,	0.0f,	0.0f,	false},
	{PR_ScrapBalconyWashing,	SWH_Still,	7.6f,	7.6f,	3.8f,	11.0f,	4.0f,	0.0f,	0.0f,	false},
	{PR_ScrapBalconyWashing,	SWH_Cloth,	0.9f,	2.8f,	4.0f,	10.7f,	6.7f,	0.0f,	0.0f,	false},
	{PR_ScrapBalconyWashing,	SWH_Cloth,	3.2f,	4.7f,	4.0f,	10.7f,	7.7f,	0.0f,	0.0f,	false},
	{PR_ScrapBalconyWashing,	SWH_Cloth,	5.2f,	7.2f,	4.0f,	10.7f,	5.9f,	0.0f,	0.0f,	false},
	{PR_BalconyWashing,			SWH_Trunk,	0.6f,	7.8f,	4.5f,	10.6f,	10.6f,	0.7f,	0.0f,	false},
	{PR_BalconyWashing,			SWH_Still,	0.7f,	0.7f,	4.5f,	11.0f,	4.0f,	0.0f,	0.0f,	false},
	{PR_BalconyWashing,			SWH_Still,	7.7f,	7.7f,	4.5f,	11.0f,	4.0f,	0.0f,	0.0f,	false},
	{PR_BalconyWashing,			SWH_Cloth,	0.9f,	2.65f,	4.5f,	10.5f,	6.8f,	0.0f,	0.0f,	true},
	{PR_BalconyWashing,			SWH_Cloth,	2.65f,	4.6f,	4.5f,	10.5f,	5.6f,	0.0f,	0.0f,	true},
	{PR_BalconyWashing,			SWH_Cloth,	4.45f,	5.7f,	4.5f,	10.5f,	7.55f,	0.0f,	0.0f,	true},
	{PR_BalconyWashing,			SWH_Cloth,	5.7f,	7.4f,	4.5f,	10.5f,	6.35f,	0.0f,	0.0f,	true},
	{PR_AwningCanvas,			SWH_Sheet,	0.0f,	8.0f,	0.0f,	2.0f,	1.0f,	0.0f,	4.0f,	false},
	{PR_AwningCanvas,			SWH_Cloth,	0.0f,	8.0f,	4.0f,	1.0f,	0.0f,	0.0f,	0.0f,	false},
	{PR_AwningStriped,			SWH_Sheet,	0.0f,	8.0f,	0.0f,	2.0f,	1.0f,	0.0f,	4.0f,	false},
	{PR_AwningStriped,			SWH_Cloth,	0.0f,	8.0f,	4.0f,	1.0f,	0.0f,	0.0f,	0.0f,	false},
	{PR_AwningRound,			SWH_Sheet,	0.0f,	8.0f,	0.05f,	1.9f,	0.6f,	0.0f,	3.85f,	false},
	{PR_AwningRags,				SWH_Sheet,	0.0f,	8.0f,	0.0f,	2.0f,	0.5f,	0.0f,	3.9f,	false},
	{PR_AwningRags,				SWH_Cloth,	0.0f,	8.0f,	3.9f,	0.5f,	-0.3f,	0.0f,	0.0f,	false},
	{PR_FoodStall,				SWH_Sheet,	0.2f,	8.0f,	0.6f,	10.6f,	8.4f,	0.0f,	6.8f,	false},
	{PR_FoodStall,				SWH_Cloth,	0.2f,	8.0f,	7.4f,	8.4f,	7.5f,	0.0f,	0.0f,	false},
	{PR_FoodStall + 1,			SWH_Sheet,	0.0f,	7.8f,	0.6f,	10.6f,	8.4f,	0.0f,	6.8f,	false},
	{PR_FoodStall + 1,			SWH_Cloth,	0.0f,	7.8f,	7.4f,	8.4f,	7.5f,	0.0f,	0.0f,	false},
	{PR_FoodStall2,				SWH_Sheet,	1.8f,	8.0f,	4.8f,	8.8f,	8.2f,	0.0f,	3.0f,	false},
	{PR_FoodStall2 + 1,			SWH_Sheet,	0.0f,	2.8f,	4.8f,	8.8f,	8.2f,	0.0f,	3.0f,	false},
	{PR_FishStall,				SWH_Sheet,	0.2f,	8.0f,	0.6f,	11.0f,	9.0f,	0.0f,	6.6f,	false},
	{PR_FishStall,				SWH_Cloth,	0.2f,	8.0f,	7.25f,	9.0f,	7.6f,	0.0f,	0.0f,	false},
	{PR_FishStall + 1,			SWH_Sheet,	0.0f,	7.8f,	0.6f,	11.0f,	9.0f,	0.0f,	6.6f,	false},
	{PR_FishStall + 1,			SWH_Cloth,	0.0f,	7.8f,	7.25f,	9.0f,	7.6f,	0.0f,	0.0f,	false},
	{PR_MarketTable,			SWH_Sheet,	0.1f,	7.9f,	0.8f,	10.6f,	8.6f,	0.0f,	6.4f,	false},
	{PR_MarketTable,			SWH_Cloth,	0.1f,	7.9f,	7.25f,	8.6f,	7.7f,	0.0f,	0.0f,	false},
	{PR_MarketElectronicsStall,	SWH_Sheet,	0.1f,	7.9f,	0.8f,	10.6f,	8.6f,	0.0f,	6.4f,	false},
	{PR_MarketElectronicsStall,	SWH_Cloth,	0.1f,	7.9f,	7.25f,	8.6f,	7.7f,	0.0f,	0.0f,	false},
	{PR_TeaCart,				SWH_Canopy,	0.1f,	7.9f,	4.0f,	9.6f,	8.0f,	0.0f,	0.0f,	false},	//Its wheels are a fine cell up in its model.
	{PR_CafeUmbrella,			SWH_Canopy,	0.2f,	7.8f,	4.0f,	10.9f,	9.2f,	0.0f,	0.0f,	false},
	{PR_MarketUmbrella,			SWH_Canopy,	0.1f,	7.9f,	4.0f,	10.9f,	9.2f,	0.0f,	0.0f,	false},
	{PR_WhipAerials,			SWH_Whip,	2.0f,	2.0f,	2.0f,	15.0f,	2.4f,	0.0f,	0.0f,	true},
	{PR_WhipAerials,			SWH_Whip,	6.0f,	6.0f,	2.0f,	11.0f,	2.4f,	0.0f,	0.0f,	true},
	{PR_WhipAerials,			SWH_Whip,	2.0f,	2.0f,	6.0f,	13.0f,	2.4f,	0.0f,	0.0f,	true},
	{PR_WhipAerials,			SWH_Whip,	6.0f,	6.0f,	6.0f,	18.0f,	2.4f,	0.0f,	0.0f,	true},
	{PR_WhipAerials,			SWH_Whip,	4.0f,	4.0f,	4.0f,	20.0f,	3.0f,	0.0f,	0.0f,	true},
	{PR_CombAerial,				SWH_Mast,	4.0f,	4.0f,	4.0f,	15.0f,	9.0f,	0.0f,	0.0f,	true},	//Its stays hold it there.
	{PR_HomeAerials,			SWH_Mast,	4.3f,	4.3f,	3.3f,	13.0f,	7.5f,	0.0f,	0.0f,	true},
	{PR_BladeSign,				SWH_Plate,	1.0f,	6.0f,	3.5f,	8.5f,	-0.5f,	0.0f,	0.0f,	false},
	{PR_BladeSign + 1,			SWH_Plate,	1.0f,	6.0f,	3.5f,	8.5f,	-0.5f,	0.0f,	0.0f,	false},
	{PR_BladeSign + 2,			SWH_Plate,	1.0f,	6.0f,	3.5f,	8.5f,	-0.5f,	0.0f,	0.0f,	false},
	{PR_BladeSign + 3,			SWH_Plate,	1.0f,	6.0f,	3.5f,	8.5f,	-0.5f,	0.0f,	0.0f,	false},
	{PR_PawnSign,				SWH_Ball,	1.15f,	3.25f,	1.5f,	5.2f,	2.35f,	0.0f,	0.0f,	false},
	{PR_PawnSign,				SWH_Ball,	4.75f,	6.85f,	1.5f,	5.2f,	2.35f,	0.0f,	0.0f,	false},
	{PR_PawnSign,				SWH_Ball,	2.95f,	5.05f,	1.5f,	5.2f,	0.25f,	0.0f,	0.0f,	false},
};


//////////////////////////////////////////////////////////////////////////
//
// From 0 at both of them to 1 in the middle.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetBetween(float32 fAt, float32 fFrom, float32 fTo)
{
	fAt = fminf(1.0f, fmaxf(0.0f, (fAt - fFrom) / (fTo - fFrom)));
	return 4.0f * fAt * (1.0f - fAt);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size NumHangingParts(void) { return sizeof(gasHangingParts) / sizeof(SHangingPart); }
const SHangingPart* GetHangingPart(size uiPart) { return &gasHangingParts[uiPart]; }


//////////////////////////////////////////////////////////////////////////
//
// pcDepths is the picture's.  sHome is where the prop is in its game cell.
//
//////////////////////////////////////////////////////////////////////////
void CHangingCutter::Cut(CSwayView* pcDest, SPropPicture* psPicture, CDepthPicture* pcDepths, SInt32Vec2 sHome)
{
	SInt32Vec2	sMiddle;
	int32		iPart;
	int32		x;
	int32		y;
	size		ui;

	muiProp = psPicture->uiProp;
	muiTurn = psPicture->uiTurn;
	mpcPicture = &psPicture->cColours;
	mpcDepths = pcDepths;
	mpcView = pcDest;
	msHome = sHome;
	msCorner = GetFineScreenPlace(SInt32Vec3(sHome.x, sHome.y, 0));
	msCorner += psPicture->sCorner;
	mpsParts = NULL;
	muiParts = 0;
	for (ui = 0; ui < NumHangingParts(); ui++)
	{
		if (gasHangingParts[ui].uiProp == muiProp)
		{
			mpsParts = (mpsParts == NULL) ? &gasHangingParts[ui] : mpsParts;
			muiParts++;
		}
	}

	sMiddle = GetFineScreenPlace(SInt32Vec3(PATTERN_SIZE / 2, PATTERN_SIZE / 2, 0));
	mpcView->Init(SInt32Vec2(mpcPicture->GetWidth(), mpcPicture->GetHeight()), SFloat32Vec2((float32)(sMiddle.x - msCorner.x), (float32)(sMiddle.y - msCorner.y)), mpsParts[0].fTop);
	if (mpcPicture->GetWidth() == 0)
	{
		return;
	}
	maiParts.Init();
	for (y = 0; y < mpcPicture->GetHeight(); y++)
	{
		for (x = 0; x < mpcPicture->GetWidth(); x++)
		{
			iPart = (mpcPicture->Get(x, y) != COLOUR_CLEAR) ? FindPart(x, y) : HANGING_CLEAR;
			maiParts.Add(&iPart);
		}
	}
	if (mpsParts[0].eHold != SWH_Ball)
	{
		AddStill();
	}
	for (ui = 0; ui < muiParts; ui++)
	{
		if ((mpsParts[ui].eHold != SWH_Still) && (mpsParts[ui].eHold != SWH_Trunk))
		{
			AddPart(ui);
		}
	}
	for (ui = 0; ui < muiParts; ui++)
	{
		if (mpsParts[ui].eHold == SWH_Trunk)
		{
			AddPart(ui);
		}
	}
	if (mpsParts[0].eHold == SWH_Ball)
	{
		AddStill();		//Their bracket's in front of them.
	}
	maiParts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where a place on the picture is in the upright plane at fY, along it and up.  bAcross is for one at an x, along y.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CHangingCutter::GetUpright(float32 fY, bool bAcross, float32 x, float32 y)
{
	SFloat32Vec2	sPlace;
	float32			fAcross;	//The turned x less y.  Each turn's x and y are the first's, one or both of them from the other side.
	float32			fNear;		//Both together.
	float32			fX;

	fAcross = (x + (float32)msCorner.x) * PATTERN_SIZE / CELL_HALF_WIDTH;
	if (bAcross)
	{
		sPlace.x = (muiTurn == 0) ? fY - fAcross : ((muiTurn == 1) ? PATTERN_SIZE - fY - fAcross : ((muiTurn == 2) ? fY + fAcross : PATTERN_SIZE - fY + fAcross));
		fX = fY;
		fY = sPlace.x;
	}
	else
	{
		sPlace.x = (muiTurn == 0) ? fY + fAcross : ((muiTurn == 1) ? PATTERN_SIZE - fY - fAcross : ((muiTurn == 2) ? fY - fAcross : PATTERN_SIZE - fY + fAcross));
		fX = sPlace.x;
	}
	fNear = (muiTurn == 0) ? fX + fY : ((muiTurn == 1) ? PATTERN_SIZE - fY + fX : ((muiTurn == 2) ? PATTERN_SIZE * 2 - fX - fY : fY + PATTERN_SIZE - fX));
	sPlace.y = (fNear * CELL_HALF_HEIGHT / PATTERN_SIZE - y - (float32)msCorner.y) / FINE_HEIGHT;
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, in a part's.  A sheet's slopes: how far under the slope a place is goes evenly with y, so where it's on it comes from two of them.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CHangingCutter::GetInPlane(const SHangingPart* psPart, float32 x, float32 y)
{
	SFloat32Vec2	sPlace;
	SFloat32Vec2	sFoot;
	float32			fUnder;
	float32			fFootUnder;

	if (psPart->eHold == SWH_Plate)
	{
		return GetUpright(psPart->fY + ((muiTurn < 2) ? HANGING_THICK : -HANGING_THICK), true, x, y);
	}
	sPlace = GetUpright(psPart->fY, false, x, y);
	if (psPart->eHold == SWH_Sheet)
	{
		sFoot = GetUpright(psPart->fY + psPart->fOut, false, x, y);
		fUnder = sPlace.y - psPart->fTop;
		fFootUnder = sFoot.y - psPart->fBottom;
		sFoot -= sPlace;
		sFoot *= fUnder / (fUnder - fFootUnder);
		sPlace += sFoot;
	}
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// A place in the first turn as it is in this one.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CHangingCutter::GetTurned(float32 fAlong, float32 fY)
{
	return SFloat32Vec2((muiTurn == 0) ? fAlong : ((muiTurn == 1) ? PATTERN_SIZE - fY : ((muiTurn == 2) ? PATTERN_SIZE - fAlong : fY)),
						(muiTurn == 0) ? fY : ((muiTurn == 1) ? fAlong : ((muiTurn == 2) ? PATTERN_SIZE - fY : PATTERN_SIZE - fAlong)));
}


//////////////////////////////////////////////////////////////////////////
//
// The other way round.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec2 CHangingCutter::GetOnPicture(float32 fAlong, float32 fY, float32 fHigh)
{
	SFloat32Vec2	sAt;

	sAt = GetTurned(fAlong, fY);
	return SFloat32Vec2((sAt.x - sAt.y) * CELL_HALF_WIDTH / PATTERN_SIZE - (float32)msCorner.x, (sAt.x + sAt.y) * CELL_HALF_HEIGHT / PATTERN_SIZE - fHigh * FINE_HEIGHT - (float32)msCorner.y);
}


//////////////////////////////////////////////////////////////////////////
//
// How high what a part hangs from is there.
//
//////////////////////////////////////////////////////////////////////////
float32 CHangingCutter::GetTop(size uiPart, float32 fAlong)
{
	size	ui;

	for (ui = 0; ui < muiParts; ui++)
	{
		if (mpsParts[ui].eHold == SWH_Trunk)
		{
			return mpsParts[ui].fTop - mpsParts[ui].fSag * GetLineMiddle(fAlong);
		}
	}
	return mpsParts[uiPart].fTop;
}


//////////////////////////////////////////////////////////////////////////
//
// How near the middle of the prop's line that is, from 0 at its ends to 1: how much of its movement's seen there.  0 with no line.
//
//////////////////////////////////////////////////////////////////////////
float32 CHangingCutter::GetLineMiddle(float32 fAlong)
{
	size	ui;

	for (ui = 0; ui < muiParts; ui++)
	{
		if (mpsParts[ui].eHold == SWH_Trunk)
		{
			return GetBetween(fAlong, mpsParts[ui].fFrom, mpsParts[ui].fTo);
		}
	}
	return 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsDark(ARGB32 sPixel) { return GetLightness(sPixel) <= HANGING_DARK; }


//////////////////////////////////////////////////////////////////////////
//
// Which part a pixel's of: the one that it's the least outside of.
//
//////////////////////////////////////////////////////////////////////////
int32 CHangingCutter::FindPart(int32 x, int32 y)
{
	const SHangingPart*	psPart;
	SFloat32Vec2		sPlace;
	float32				fOutside;
	float32				fLeast;
	float32				fTop;
	int32				iLeast;
	size				ui;

	if (IsPole(x, y))
	{
		return HANGING_STILL;
	}
	iLeast = HANGING_STILL;
	fLeast = HANGING_BESIDE;
	for (ui = 0; ui < muiParts; ui++)
	{
		psPart = &mpsParts[ui];
		sPlace = GetInPlane(psPart, (float32)x + 0.5f, (float32)y + 0.5f);
		fTop = GetTop(ui, sPlace.x);
		fOutside = fmaxf(psPart->fFrom - sPlace.x, sPlace.x - psPart->fTo);
		if (psPart->eHold == SWH_Trunk)
		{
			if ((fOutside <= HANGING_BESIDE) && (fabsf(sPlace.y - fTop) <= HANGING_LINE))
			{
				return (int32)ui;
			}
		}
		else if (psPart->eHold == SWH_Ball)
		{
			iLeast = IsBall(psPart, x, y) ? (int32)ui : iLeast;
		}
		else if (IsUpright(psPart))
		{
			iLeast = IsAbove(ui, x, y) ? (int32)ui : iLeast;
		}
		else if (psPart->eHold == SWH_Canopy)
		{
			iLeast = IsCanopy(psPart, x, y) ? (int32)ui : iLeast;
		}
		else if (psPart->eHold == SWH_Plate)
		{
			iLeast = ((fOutside <= 0.0f) || ((fOutside <= HANGING_BESIDE) && IsDark(mpcPicture->Get(x, y)))) ? (int32)ui : iLeast;
		}
		else if ((psPart->eHold != SWH_Still) && !IsBefore(psPart, sPlace, x, y) && (sPlace.y <= fTop + HANGING_LINE) && (sPlace.y >= psPart->fBottom - HANGING_BELOW) && (fOutside <= fLeast) &&
			(((fOutside <= 0.0f) && (sPlace.y >= psPart->fBottom)) || (!psPart->bPlain && IsDark(mpcPicture->Get(x, y)))))
		{
			iLeast = (int32)ui;
			fLeast = fmaxf(0.0f, fOutside);
		}
	}
	return iLeast;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what's seen there is well in front of the part, as a sign on the back of a stall is of its awning.
//
//////////////////////////////////////////////////////////////////////////
bool CHangingCutter::IsBefore(const SHangingPart* psPart, SFloat32Vec2 sPlace, int32 x, int32 y)
{
	float32	fY;
	float32	fNear;
	float32	fSeen;

	if (mpcDepths->Get(x, y) == 0)
	{
		return false;
	}
	fY = psPart->fY + ((psPart->eHold == SWH_Sheet) ? psPart->fOut * (psPart->fTop - sPlace.y) / (psPart->fTop - psPart->fBottom) : 0.0f);
	fNear = (muiTurn == 0) ? sPlace.x + fY : ((muiTurn == 1) ? PATTERN_SIZE - fY + sPlace.x : ((muiTurn == 2) ? PATTERN_SIZE * 2 - sPlace.x - fY : fY + PATTERN_SIZE - sPlace.x));
	fSeen = (float32)(mpcDepths->Get(x, y) - 1) / DEPTH_UNITS + (float32)(msHome.x + msHome.y);
	return fSeen > fNear + HANGING_BEFORE;
}


//////////////////////////////////////////////////////////////////////////
//
// A pole's the colour that it is lower down, where nothing's in front of it.
//
//////////////////////////////////////////////////////////////////////////
bool CHangingCutter::IsPole(int32 x, int32 y)
{
	const SHangingPart*	psPart;
	SFloat32Vec2		sFoot;
	ARGB32				sPixel;
	ARGB32				sPole;
	size				ui;

	for (ui = 0; ui < muiParts; ui++)
	{
		psPart = &mpsParts[ui];
		if (psPart->eHold == SWH_Still)
		{
			sFoot = GetOnPicture(psPart->fFrom, psPart->fY, psPart->fBottom + 1.0f);
			if ((fabsf((float32)x + 0.5f - sFoot.x) <= HANGING_POLE) && ((float32)y < sFoot.y))
			{
				sPixel = mpcPicture->Get(x, y);
				sPole = mpcPicture->Get(x, (int32)sFoot.y);
				if ((sPole != COLOUR_CLEAR) && (GetUnlikeness(sPixel, sPole) <= HANGING_POLE_LIKE))
				{
					return true;
				}
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// One of the ball's own pixels, or of its wire's.
//
//////////////////////////////////////////////////////////////////////////
bool CHangingCutter::IsBall(const SHangingPart* psPart, int32 x, int32 y)
{
	SFloat32Vec2	sFrom;
	SFloat32Vec2	sTop;
	float32			fRadius;

	fRadius = (psPart->fTo - psPart->fFrom) / 2.0f;
	sFrom = GetOnPicture(psPart->fFrom + fRadius, psPart->fY, psPart->fBottom + fRadius);
	sTop = GetOnPicture(psPart->fFrom + fRadius, psPart->fY, psPart->fTop);
	sFrom -= SFloat32Vec2((float32)x + 0.5f, (float32)y + 0.5f);
	fRadius *= HANGING_ROUND * CELL_HALF_WIDTH / PATTERN_SIZE;
	if (sFrom.SquareMagnitude() <= (fRadius + 1.0f) * (fRadius + 1.0f))
	{
		return ((mpcPicture->Get(x, y) >> 16) & 0xff) >= HANGING_BRIGHT;
	}
	return (fabsf(sFrom.x) <= 1.0f) && (sFrom.y > 0.0f) && ((float32)y + 1.0f >= sTop.y) && !IsDark(mpcPicture->Get(x, y));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHangingCutter::IsUpright(const SHangingPart* psPart) { return (psPart->eHold == SWH_Whip) || (psPart->eHold == SWH_Mast); }


//////////////////////////////////////////////////////////////////////////
//
// Over the part's foot.  Of whips in the same column, all are the one that goes the highest.
//
//////////////////////////////////////////////////////////////////////////
bool CHangingCutter::IsAbove(size uiPart, int32 x, int32 y)
{
	SFloat32Vec2	sFoot;
	SFloat32Vec2	sTop;
	SFloat32Vec2	sOther;
	size			ui;

	sFoot = GetOnPicture(mpsParts[uiPart].fFrom, mpsParts[uiPart].fY, mpsParts[uiPart].fBottom);
	if (mpsParts[uiPart].eHold == SWH_Mast)
	{
		return (float32)y + 0.5f < sFoot.y;
	}
	if ((fabsf((float32)x + 0.5f - sFoot.x) > HANGING_WHIP) || ((float32)y + 0.5f > sFoot.y))
	{
		return false;
	}
	sTop = GetOnPicture(mpsParts[uiPart].fFrom, mpsParts[uiPart].fY, mpsParts[uiPart].fTop);
	for (ui = 0; ui < muiParts; ui++)
	{
		sOther = GetOnPicture(mpsParts[ui].fFrom, mpsParts[ui].fY, mpsParts[ui].fTop);
		if ((fabsf(sOther.x - sTop.x) < HANGING_WHIP) && (sOther.y < sTop.y))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// It's a low cone, so from above there's no more of it to see than its rim goes round.
//
//////////////////////////////////////////////////////////////////////////
bool CHangingCutter::IsCanopy(const SHangingPart* psPart, int32 x, int32 y)
{
	SFloat32Vec2	sFrom;
	float32			fRadius;
	float32			fOutside;

	fRadius = (psPart->fTo - psPart->fFrom) / 2.0f;
	sFrom = GetOnPicture(psPart->fFrom + fRadius, psPart->fY, psPart->fBottom);
	sFrom -= SFloat32Vec2((float32)x + 0.5f, (float32)y + 0.5f);
	sFrom.y *= (float32)CELL_HALF_WIDTH / CELL_HALF_HEIGHT;
	fRadius *= sqrtf(2.0f) * CELL_HALF_WIDTH / PATTERN_SIZE;
	fOutside = sFrom.Magnitude() - fRadius;
	return (fOutside <= 0.0f) || ((fOutside <= HANGING_RIM) && IsDark(mpcPicture->Get(x, y)));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CHangingCutter::IsSheet(int32 iPart) { return (iPart >= 0) && (mpsParts[iPart].eHold == SWH_Sheet); }


//////////////////////////////////////////////////////////////////////////
//
// A sheet's under itself too, as its sides are held, so that nothing opens there.
//
//////////////////////////////////////////////////////////////////////////
void CHangingCutter::AddStill(void)
{
	SSwayLayer*	psLayer;
	SInt32Vec2	sSize;
	int32		iNone;
	int32		iDepth;
	size		ui;
	int32		x;

	sSize.Init(mpcPicture->GetWidth(), mpcPicture->GetHeight());
	psLayer = mpcView->Add(SWH_Still, SInt32Vec2(0, 0), sSize, msCorner);
	iNone = 0;
	for (ui = 0; ui < maiParts.NumElements(); ui++)
	{
		iDepth = iNone;
		if ((*maiParts.Get(ui) == HANGING_STILL) || IsSheet(*maiParts.Get(ui)))
		{
			*psLayer->masPixels.Get(ui) = mpcPicture->Get((int32)(ui % sSize.x), (int32)(ui / sSize.x));
			iDepth = mpcDepths->Get((int32)(ui % sSize.x), (int32)(ui / sSize.x)) - 1 + (msHome.x + msHome.y) * DEPTH_UNITS;
		}
		psLayer->maiDepths.Add(&iDepth);
	}
	for (x = 0; (x < sSize.x) && (mpsParts[0].eHold != SWH_Ball); x++)
	{
		if (mpsParts[0].eHold == SWH_Canopy)
		{
			FillUnder(psLayer, x);
		}
		else if (IsUpright(&mpsParts[0]))
		{
			FillBeside(psLayer, x);
		}
		else
		{
			FillBehind(psLayer, x);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One column of what's right under a canopy, which goes on up behind it a little way as it is there.
//
//////////////////////////////////////////////////////////////////////////
void CHangingCutter::FillUnder(SSwayLayer* psStill, int32 x)
{
	int32	iWide;
	int32	iDepth;
	int32	y;
	int32	i;
	size	uiAt;

	iWide = psStill->sSize.x;
	for (y = psStill->sSize.y - 1; y > 0; y--)
	{
		uiAt = (size)y * iWide + x;
		if ((*maiParts.Get(uiAt) == HANGING_STILL) && (*maiParts.Get(uiAt - iWide) >= 0))
		{
			for (i = 1; (i <= HANGING_UNDER) && (i <= y) && (*maiParts.Get(uiAt - (size)i * iWide) >= 0); i++)
			{
				iDepth = Lesser((int32)mpcDepths->Get(x, y), (int32)mpcDepths->Get(x, y - i));
				*psStill->masPixels.Get(uiAt - (size)i * iWide) = mpcPicture->Get(x, y);
				*psStill->maiDepths.Get(uiAt - (size)i * iWide) = iDepth - 1 + (msHome.x + msHome.y) * DEPTH_UNITS;
			}
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One column of what's behind a whip near its foot, which is as it is right beside it.
//
//////////////////////////////////////////////////////////////////////////
void CHangingCutter::FillBeside(SSwayLayer* psStill, int32 x)
{
	int32	iWide;
	int32	iFrom;
	int32	y;
	size	uiAt;

	iWide = psStill->sSize.x;
	for (y = 0; y < psStill->sSize.y; y++)
	{
		uiAt = (size)y * iWide + x;
		if (*maiParts.Get(uiAt) >= 0)
		{
			iFrom = ((x > 0) && (*maiParts.Get(uiAt - 1) == HANGING_STILL)) ? x - 1 : x + 1;
			if ((iFrom < iWide) && (*maiParts.Get((size)y * iWide + iFrom) == HANGING_STILL))
			{
				*psStill->masPixels.Get(uiAt) = mpcPicture->Get(iFrom, y);
				*psStill->maiDepths.Get(uiAt) = Lesser((int32)mpcDepths->Get(iFrom, y), (int32)mpcDepths->Get(x, y)) - 1 + (msHome.x + msHome.y) * DEPTH_UNITS;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The first of what's still in a column that's not a pole's, or below the picture with none.  piOver's what hangs right over it, or less than 0.
//
//////////////////////////////////////////////////////////////////////////
int32 CHangingCutter::FindStillTop(int32 x, int32* piOver)
{
	SFloat32Vec2	sFoot;
	int32			iWide;
	int32			iPart;
	int32			y;
	size			ui;

	*piOver = HANGING_CLEAR;
	iWide = mpcPicture->GetWidth();
	for (ui = 0; ui < muiParts; ui++)
	{
		sFoot = GetOnPicture(mpsParts[ui].fFrom, mpsParts[ui].fY, mpsParts[ui].fBottom);
		if ((mpsParts[ui].eHold == SWH_Still) && (fabsf((float32)x + 0.5f - sFoot.x) <= HANGING_POLE))
		{
			return mpcPicture->GetHeight();
		}
	}
	for (y = 0; y < mpcPicture->GetHeight(); y++)
	{
		iPart = *maiParts.Get((size)y * iWide + x);
		if (iPart == HANGING_STILL)
		{
			return y;
		}
		*piOver = iPart;
	}
	return y;
}


//////////////////////////////////////////////////////////////////////////
//
// How far to a side what's still isn't under the same thing that hangs, or 0, and how high up it is there.
//
//////////////////////////////////////////////////////////////////////////
int32 CHangingCutter::FindBeside(int32 x, int32 iStep, int32 iOver, int32* piTop)
{
	int32	iOverThere;
	int32	i;

	for (i = 1; (i <= HANGING_FILL) && (x + i * iStep >= 0) && (x + i * iStep < mpcPicture->GetWidth()); i++)
	{
		*piTop = FindStillTop(x + i * iStep, &iOverThere);
		if ((*piTop < mpcPicture->GetHeight()) && (iOverThere != iOver))
		{
			return i;
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// One column, where what's still goes on up behind what hangs.  It's what's in the nearer of the columns to both sides, as high as a line between their
// tops, and never nearer than what hangs there.
//
//////////////////////////////////////////////////////////////////////////
void CHangingCutter::FillBehind(SSwayLayer* psStill, int32 x)
{
	int32	iWide;
	int32	iOver;
	int32	iLeft;
	int32	iRight;
	int32	iLeftTop;
	int32	iRightTop;
	int32	iTop;
	int32	iFrom;
	int32	iDown;		//From a place in the column that it's taken from to the one in this.
	int32	y;
	size	uiAt;
	size	uiFrom;

	iWide = psStill->sSize.x;
	if ((FindStillTop(x, &iOver) >= psStill->sSize.y) || (iOver < 0))
	{
		return;
	}
	iLeft = FindBeside(x, -1, iOver, &iLeftTop);
	iRight = FindBeside(x, 1, iOver, &iRightTop);
	if ((iLeft == 0) || (iRight == 0))
	{
		return;
	}
	iTop = (iLeftTop * iRight + iRightTop * iLeft) / (iLeft + iRight);
	iFrom = (iLeft <= iRight) ? x - iLeft : x + iRight;
	iDown = iTop - ((iLeft <= iRight) ? iLeftTop : iRightTop);
	for (y = iTop; y < psStill->sSize.y; y++)
	{
		uiAt = (size)y * iWide + x;
		uiFrom = (size)(y - iDown) * iWide + iFrom;
		if ((*maiParts.Get(uiAt) >= 0) && (y - iDown < psStill->sSize.y) && (*maiParts.Get(uiFrom) == HANGING_STILL))
		{
			*psStill->masPixels.Get(uiAt) = mpcPicture->Get(iFrom, y - iDown);
			*psStill->maiDepths.Get(uiAt) = Lesser((int32)mpcDepths->Get(iFrom, y - iDown), (int32)mpcDepths->Get(x, y)) - 1 + (msHome.x + msHome.y) * DEPTH_UNITS;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only as large as its pixels need.
//
//////////////////////////////////////////////////////////////////////////
void CHangingCutter::AddPart(size uiPart)
{
	SSwayLayer*	psLayer;
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	int32		iWide;
	int32		iDepth;
	int32		x;
	int32		y;

	iWide = mpcPicture->GetWidth();
	sFrom.Init(iWide, mpcPicture->GetHeight());
	sTo.Init(0, 0);
	for (y = 0; y < mpcPicture->GetHeight(); y++)
	{
		for (x = 0; x < iWide; x++)
		{
			if (*maiParts.Get((size)y * iWide + x) == (int32)uiPart)
			{
				sFrom.Init(Lesser(sFrom.x, x), Lesser(sFrom.y, y));
				sTo.Init(Greater(sTo.x, x + 1), Greater(sTo.y, y + 1));
			}
		}
	}
	if (sTo.x == 0)
	{
		return;
	}
	psLayer = mpcView->Add(mpsParts[uiPart].eHold, sFrom, SInt32Vec2(sTo.x - sFrom.x, sTo.y - sFrom.y), msCorner);
	for (y = sFrom.y; y < sTo.y; y++)
	{
		for (x = sFrom.x; x < sTo.x; x++)
		{
			iDepth = 0;
			if (*maiParts.Get((size)y * iWide + x) == (int32)uiPart)
			{
				*psLayer->masPixels.Get((size)(y - sFrom.y) * psLayer->sSize.x + x - sFrom.x) = mpcPicture->Get(x, y);
				iDepth = mpcDepths->Get(x, y) - 1 + (msHome.x + msHome.y) * DEPTH_UNITS;
			}
			psLayer->maiDepths.Add(&iDepth);
		}
	}
	if (mpsParts[uiPart].eHold == SWH_Ball)
	{
		CloseBall(psLayer, uiPart);
	}
	if (mpsParts[uiPart].eHold == SWH_Canopy)
	{
		SetCanopyCorners(psLayer, uiPart);
	}
	else if (IsUpright(&mpsParts[uiPart]))
	{
		SetUprightCorners(psLayer, uiPart);
	}
	else
	{
		SetCorners(psLayer, uiPart);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What another's in front of on the picture is as it is on the ball's other side.
//
//////////////////////////////////////////////////////////////////////////
void CHangingCutter::CloseBall(SSwayLayer* psLayer, size uiPart)
{
	const SHangingPart*	psPart;
	SFloat32Vec2		sMiddle;
	SFloat32Vec2		sFrom;
	float32				fRadius;
	int32				x;
	int32				y;
	int32				xOther;
	size				uiAt;
	size				uiOther;

	psPart = &mpsParts[uiPart];
	fRadius = (psPart->fTo - psPart->fFrom) / 2.0f;
	sMiddle = GetOnPicture(psPart->fFrom + fRadius, psPart->fY, psPart->fBottom + fRadius);
	sMiddle -= SFloat32Vec2((float32)psLayer->sCard.x, (float32)psLayer->sCard.y);
	fRadius *= HANGING_ROUND * CELL_HALF_WIDTH / PATTERN_SIZE;
	for (y = 0; y < psLayer->sSize.y; y++)
	{
		for (x = 0; x < psLayer->sSize.x; x++)
		{
			sFrom.Init((float32)x + 0.5f - sMiddle.x, (float32)y + 0.5f - sMiddle.y);
			xOther = (int32)floorf(sMiddle.x * 2.0f + 0.5f) - 1 - x;
			uiAt = (size)y * psLayer->sSize.x + x;
			if ((*maiParts.Get((size)(psLayer->sCard.y + y) * mpcPicture->GetWidth() + psLayer->sCard.x + x) < 0) || (*psLayer->masPixels.Get(uiAt) != COLOUR_CLEAR) || (sFrom.SquareMagnitude() > fRadius * fRadius) || (xOther < 0) || (xOther >= psLayer->sSize.x))
			{
				continue;
			}
			uiOther = (size)y * psLayer->sSize.x + xOther;
			*psLayer->masPixels.Get(uiAt) = *psLayer->masPixels.Get(uiOther);
			*psLayer->maiDepths.Get(uiAt) = *psLayer->maiDepths.Get(uiOther);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHangingCutter::SetCorners(SSwayLayer* psLayer, size uiPart)
{
	const SHangingPart*	psPart;
	SSwayCorner*		psCorner;
	SFloat32Vec2		sPlace;
	float32				fMiddle;
	float32				fLong;
	bool				bAcross;	//Along the turned y.
	int32				x;
	int32				y;

	psPart = &mpsParts[uiPart];
	fMiddle = (psPart->fFrom + psPart->fTo) / 2.0f;
	fLong = SFloat32Vec2(psPart->fOut, fmaxf(0.5f, GetTop(uiPart, fMiddle) - psPart->fBottom)).Magnitude();
	bAcross = ((muiTurn & 1) == 1) != (psPart->eHold == SWH_Plate);
	psLayer->sStiff.Init(bAcross ? 0.0f : 1.0f, bAcross ? 1.0f : 0.0f, 0.0f);
	psLayer->sJoint.Init(0.0f, 0.0f, GetTop(uiPart, fMiddle));
	psLayer->sMiddle.Init(0.0f, 0.0f, GetTop(uiPart, fMiddle) - fLong / 2.0f);
	for (y = 0; y <= psLayer->sQuads.y; y++)
	{
		for (x = 0; x <= psLayer->sQuads.x; x++)
		{
			psCorner = psLayer->masCorners.Get((size)y * (psLayer->sQuads.x + 1) + x);
			sPlace = GetInPlane(psPart, (float32)(psLayer->sCard.x + x * SWAY_QUAD), (float32)(psLayer->sCard.y + y * SWAY_QUAD));
			psCorner->fHigh = sPlace.y;
			psCorner->fAcross = sPlace.x;
			psCorner->fLean = GetLineMiddle((psPart->eHold == SWH_Trunk) ? sPlace.x : fMiddle);
			if (psPart->eHold == SWH_Sheet)
			{
				psCorner->fWeight = GetBetween(sPlace.x, psPart->fFrom, psPart->fTo) * GetBetween(sPlace.y, psPart->fTop, psPart->fBottom);
			}
			else if (psPart->eHold != SWH_Trunk)
			{
				psCorner->sFromJoint.Init(0.0f, 0.0f, fminf(0.0f, sPlace.y - GetTop(uiPart, sPlace.x)));
				psCorner->fWeight = -psCorner->sFromJoint.z / fLong;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where on the canopy a corner is comes from how high it is there, and that from how far it is from the pole.
//
//////////////////////////////////////////////////////////////////////////
void CHangingCutter::SetCanopyCorners(SSwayLayer* psLayer, size uiPart)
{
	const SHangingPart*	psPart;
	SSwayCorner*		psCorner;
	SFloat32Vec2		sPole;
	SFloat32Vec2		sFrom;		//The pole, in fine cells.
	float32				fRadius;
	float32				fAcross;	//The place's x less its y, and
	float32				fNear;		//both together, from the pole's.
	float32				fUp;
	int32				x;
	int32				y;
	int32				i;

	psPart = &mpsParts[uiPart];
	fRadius = (psPart->fTo - psPart->fFrom) / 2.0f;
	psLayer->sStiff.Init(0.0f, 0.0f, 1.0f);
	psLayer->sJoint.Init(0.0f, 0.0f, psPart->fTop);
	psLayer->sMiddle.Init(0.0f, 0.0f, psPart->fTop - fRadius / 2.0f);
	sPole = GetOnPicture(psPart->fFrom + fRadius, psPart->fY, psPart->fTop);
	for (y = 0; y <= psLayer->sQuads.y; y++)
	{
		for (x = 0; x <= psLayer->sQuads.x; x++)
		{
			psCorner = psLayer->masCorners.Get((size)y * (psLayer->sQuads.x + 1) + x);
			fAcross = ((float32)(psLayer->sCard.x + x * SWAY_QUAD) - sPole.x) * PATTERN_SIZE / CELL_HALF_WIDTH;
			fUp = 0.0f;
			for (i = 0; i < HANGING_LOOKS; i++)
			{
				fNear = ((float32)(psLayer->sCard.y + y * SWAY_QUAD) - sPole.y + fUp * FINE_HEIGHT) * PATTERN_SIZE / CELL_HALF_HEIGHT;
				sFrom.Init((fNear + fAcross) / 2.0f, (fNear - fAcross) / 2.0f);
				fUp = (psPart->fBottom - psPart->fTop) * fminf(1.0f, sFrom.Magnitude() / fRadius);
			}
			psCorner->sFromJoint.Init(sFrom.x, sFrom.y, fUp);
			psCorner->fHigh = psPart->fTop + fUp;
			psCorner->fAcross = atan2f(sFrom.y, sFrom.x);
			psCorner->fLean = 0.0f;
			psCorner->fWeight = fminf(1.0f, (float32)(sFrom.SquareMagnitude() / (fRadius * fRadius)));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It bends more the higher it is, and not at all at its foot.
//
//////////////////////////////////////////////////////////////////////////
void CHangingCutter::SetUprightCorners(SSwayLayer* psLayer, size uiPart)
{
	const SHangingPart*	psPart;
	SSwayCorner*		psCorner;
	SFloat32Vec2		sFoot;
	float32				fLong;
	float32				fUp;
	int32				x;
	int32				y;

	psPart = &mpsParts[uiPart];
	fLong = psPart->fTop - psPart->fBottom;
	psLayer->sStiff.Init(0.0f, 0.0f, 1.0f);
	psLayer->sJoint.Init(0.0f, 0.0f, psPart->fBottom);
	psLayer->sMiddle.Init(0.0f, 0.0f, psPart->fBottom + fLong / 2.0f);
	sFoot = GetOnPicture(psPart->fFrom, psPart->fY, psPart->fBottom);
	for (y = 0; y <= psLayer->sQuads.y; y++)
	{
		for (x = 0; x <= psLayer->sQuads.x; x++)
		{
			psCorner = psLayer->masCorners.Get((size)y * (psLayer->sQuads.x + 1) + x);
			fUp = fmaxf(0.0f, (sFoot.y - (float32)(psLayer->sCard.y + y * SWAY_QUAD)) / FINE_HEIGHT);
			psCorner->sFromJoint.Init(0.0f, 0.0f, fUp);
			psCorner->fHigh = psPart->fBottom + fUp;
			psCorner->fAcross = 0.0f;
			psCorner->fLean = 0.0f;
			psCorner->fWeight = fUp * fUp / (fLong * fLong);
		}
	}
}

