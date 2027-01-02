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
#include <stdio.h>
#include <string.h>
#include "SiberCityLib/City.h"
#include "SiberCityLib/CityNumbers.h"
#include "SiberCityLib/FanDrawer.h"
#include "SiberCityLib/LiftPictures.h"
#include "SiberCityLib/PictureStore.h"
#include "Commands.h"
#include "InsideFittings.h"
#include "PixelWork.h"
#include "Sheet.h"


#define FITTINGS_FOLDER		"scripts/plainblocks/painted/"
#define GUIDE_SIZE			256
#define LIFTS_ACROSS		3		//On a guide, each in the middle of its share.
#define LIFT_KEPT			.25		//How much of a car's own colours stays in its painting.
#define LIFT_LAMP			190		//What's as bright as this of a car is its lamp, and stays.
#define FAN_LARGER			3		//Than it's kept.
#define FAN_BOLTS			8
#define FAN_TOP				((GUIDE_SIZE - FAN_INSIDE_SIZE * FAN_LARGER) / 2)
#define FAN_LEFT			((GUIDE_SIZE / FIP_Max - FAN_INSIDE_SIZE * FAN_LARGER) / 2)


struct SPaintedLift
{
	ELiftLook	eLook;
	int32		iCell;		//Which car of its painting is used for all of them: one that was painted without a doorway.
};


static const SPaintedLift	gasPaintedLifts[] =
{
	{LL_Car,	0},
	{LL_Goods,	4},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPoint GetLiftPlace(int32 iCell)
{
	return {iCell % LIFTS_ACROSS * (GUIDE_SIZE / LIFTS_ACROSS) + (GUIDE_SIZE / LIFTS_ACROSS - PICTURE_WIDTH) / 2, iCell / LIFTS_ACROSS * (GUIDE_SIZE / 2) + (GUIDE_SIZE / 2 - LIFT_PICTURE_HEIGHT) / 2};
}


//////////////////////////////////////////////////////////////////////////
//
// A guide if pcPainted is NULL, or else what it's been painted as on one, in the cells that the game has them in.  Each has the walls and floor of the
// same painted car, and its own doors as they're drawn: they're where it isn't as the one is whose doors aren't seen.
//
//////////////////////////////////////////////////////////////////////////
static void DrawLifts(CSheet* pcDest, CSheet* pcPainted, CLiftPictures* pcLifts, const SPaintedLift* psLift)
{
	static const ECitySide	aeDoors[] = {CS_North, CS_North, CS_West, CS_West, CS_South};
	CColourPicture*			pcCar;
	CColourPicture*			pcNoDoors;
	SPoint					sPlace;
	SPaint					sPaint;
	SPaint					sPainted;
	ARGB32					sColour;
	int32					iCell;
	int32					x;
	int32					y;

	pcNoDoors = &pcLifts->Get(psLift->eLook, aeDoors[LIFT_CELLS - 1], LP_Shut)->cColours;
	for (iCell = 0; iCell < LIFT_CELLS; iCell++)
	{
		pcCar = &pcLifts->Get(psLift->eLook, aeDoors[iCell], ((iCell & 1) != 0) ? LP_Open : LP_Shut)->cColours;
		sPlace = GetLiftPlace((pcPainted == NULL) ? iCell : psLift->iCell);
		for (y = 0; y < pcCar->GetHeight(); y++)
		{
			for (x = 0; x < pcCar->GetWidth(); x++)
			{
				sColour = pcCar->Get(x, y);
				if (sColour == COLOUR_CLEAR)
				{
					continue;
				}
				if (pcPainted == NULL)
				{
					pcDest->Set(sPlace.x + x, sPlace.y + y, sColour);
					continue;
				}
				sPaint = Rgb(Get8BitRedColour(sColour), Get8BitGreenColour(sColour), Get8BitBlueColour(sColour));
				if ((MostOf(sPaint) < LIFT_LAMP) && (sColour == pcNoDoors->Get(x, y)))
				{
					sPainted = pcPainted->GetPaint(sPlace.x + x, sPlace.y + y);
					sPaint = Blend(sPainted, sPaint, LIFT_KEPT);
				}
				pcDest->SetPaint(iCell * PICTURE_WIDTH + x, y, Truncate(sPaint.r, sPaint.g, sPaint.b));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The cars of an ordinary lift and a goods lift, as the game puts them together, and then as they've been painted over that.
//
//////////////////////////////////////////////////////////////////////////
static bool MakeLifts(bool bGuides)
{
	CCity			cCity;
	CPictureStore	cStore;
	CLiftPictures	cLifts;
	CSheet			cSheet;
	CSheet			cPainted;
	char			szName[256];
	bool			bResult;

	cCity.Init();
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), "Pictures");
	cLifts.Init(&cStore, false);
	bResult = true;
	for (const SPaintedLift& sLift : gasPaintedLifts)
	{
		if (bGuides)
		{
			cSheet.Init(GUIDE_SIZE, GUIDE_SIZE);
			cSheet.Fill(Set32BitColour((uint8)24, (uint8)30, (uint8)34));
			DrawLifts(&cSheet, NULL, &cLifts, &sLift);
			snprintf(szName, sizeof(szName), FITTINGS_FOLDER "%s guide.png", GetLiftSheet(sLift.eLook));
			bResult = cSheet.Save(szName) && bResult;
			cSheet.Kill();
			continue;
		}
		snprintf(szName, sizeof(szName), FITTINGS_FOLDER "%s painted.png", GetLiftSheet(sLift.eLook));
		if (!cPainted.LoadWhole(szName))
		{
			bResult = false;
			continue;
		}
		cSheet.Init(LIFT_CELLS * PICTURE_WIDTH, LIFT_PICTURE_HEIGHT);
		cSheet.Fill(COLOUR_CLEAR);
		DrawLifts(&cSheet, &cPainted, &cLifts, &sLift);
		snprintf(szName, sizeof(szName), PICTURES_FOLDER "Insides/%s.png", GetLiftSheet(sLift.eLook));
		bResult = cSheet.SaveChanged(szName) && bResult;
		cSheet.Kill();
		cPainted.Kill();
	}
	cLifts.Kill();
	cStore.Kill();
	cCity.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A ring with bolts round it, and four struts to the motor in its middle.  Open everywhere else.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetFanFrame(float64 fAlong, float64 fUp)
{
	float64	fFar;
	float64	fRound;
	float64	fAcross;

	fFar = sqrt(fAlong * fAlong + fUp * fUp);
	if (fFar >= FAN_INSIDE_RADIUS)
	{
		return Open();
	}
	if (fFar >= FAN_INSIDE_RING)
	{
		fRound = atan2(fUp, fAlong) * FAN_BOLTS / ONCE_ROUND + FAN_BOLTS + .5;
		fRound = (fRound - floor(fRound) - .5) * ONCE_ROUND / FAN_BOLTS * fFar;
		fAcross = fFar - (FAN_INSIDE_RADIUS + FAN_INSIDE_RING) / 2;
		if (sqrt(fRound * fRound + fAcross * fAcross) < .09)
		{
			return Rgb(28, 38, 40);
		}
		return (fUp > fAlong * .5) ? Rgb(102, 128, 122) : Rgb(69, 92, 88);
	}
	if (fFar < .5)
	{
		return (fFar < .18) ? Rgb(40, 52, 54) : ((fUp > fAlong * .5) ? Rgb(127, 148, 140) : Rgb(84, 104, 100));
	}
	fAcross = fmin(fabs(fAlong), fabs(fUp));
	return (fAcross < .1) ? Rgb(76, 98, 94) : Open();
}


//////////////////////////////////////////////////////////////////////////
//
// The dark hole in the wall, with five blades that lean round it.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetFanBlades(float64 fAlong, float64 fUp)
{
	float64	fFar;
	float64	fRound;

	fFar = sqrt(fAlong * fAlong + fUp * fUp);
	if (fFar >= FAN_INSIDE_RING + .1)
	{
		return Open();
	}
	fRound = (atan2(fUp, fAlong) + fFar * FAN_INSIDE_LEAN) / ONCE_ROUND + 1;
	fRound = fRound * FAN_INSIDE_BLADES - floor(fRound * FAN_INSIDE_BLADES);
	if (fRound < .58)
	{
		return (fRound < .2) ? Rgb(84, 112, 108) : ((fRound < .48) ? Rgb(54, 80, 79) : Rgb(34, 52, 54));
	}
	return Rgb(11, 17, 20);
}


//////////////////////////////////////////////////////////////////////////
//
// Straight on, its frame and then its blades, larger than they're kept.
//
//////////////////////////////////////////////////////////////////////////
static void DrawFanGuide(CSheet* pcDest)
{
	SPaint	sPaint;
	float64	fAlong;
	float64	fUp;
	int32	iPart;
	int32	x;
	int32	y;

	for (iPart = 0; iPart < FIP_Max; iPart++)
	{
		for (y = 0; y < FAN_INSIDE_SIZE * FAN_LARGER; y++)
		{
			for (x = 0; x < FAN_INSIDE_SIZE * FAN_LARGER; x++)
			{
				fAlong = ((x + .5) / (FAN_INSIDE_SIZE * FAN_LARGER) * 2 - 1) * FAN_INSIDE_SIZE / 2 / FAN_INSIDE_FINE;
				fUp = -((y + .5) / (FAN_INSIDE_SIZE * FAN_LARGER) * 2 - 1) * FAN_INSIDE_SIZE / 2 / FAN_INSIDE_FINE;
				sPaint = (iPart == FIP_Frame) ? GetFanFrame(fAlong, fUp) : GetFanBlades(fAlong, fUp);
				if (!sPaint.bOpen)
				{
					pcDest->SetPaint(iPart * (GUIDE_SIZE / FIP_Max) + FAN_LEFT + x, FAN_TOP + y, sPaint);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What it's been painted as where the guide has something, each pixel the middle of those that it was.
//
//////////////////////////////////////////////////////////////////////////
static void ShrinkFan(CSheet* pcDest, CSheet* pcGuide, CSheet* pcPainted)
{
	SPaint	sPaint;
	SPoint	sFrom;
	int32	iRed;
	int32	iGreen;
	int32	iBlue;
	int32	iNum;
	int32	iPart;
	int32	x;
	int32	y;
	int32	i;

	for (iPart = 0; iPart < FIP_Max; iPart++)
	{
		for (y = 0; y < FAN_INSIDE_SIZE; y++)
		{
			for (x = 0; x < FAN_INSIDE_SIZE; x++)
			{
				iRed = 0;
				iGreen = 0;
				iBlue = 0;
				iNum = 0;
				for (i = 0; i < FAN_LARGER * FAN_LARGER; i++)
				{
					sFrom = {iPart * (GUIDE_SIZE / FIP_Max) + FAN_LEFT + x * FAN_LARGER + i % FAN_LARGER, FAN_TOP + y * FAN_LARGER + i / FAN_LARGER};
					if (!pcGuide->IsClear(sFrom.x, sFrom.y))
					{
						sPaint = pcPainted->GetPaint(sFrom.x, sFrom.y);
						iRed += sPaint.r;
						iGreen += sPaint.g;
						iBlue += sPaint.b;
						iNum++;
					}
				}
				if (iNum > FAN_LARGER * FAN_LARGER / 2)
				{
					pcDest->SetPaint(iPart * FAN_INSIDE_SIZE + x, y, Rgb(iRed / iNum, iGreen / iNum, iBlue / iNum));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A fan in a wall, from its room.
//
//////////////////////////////////////////////////////////////////////////
static bool MakeFan(bool bGuides)
{
	CSheet	cGuide;
	CSheet	cPage;
	CSheet	cPainted;
	CSheet	cSheet;
	bool	bResult;
	int32	x;
	int32	y;

	cGuide.Init(GUIDE_SIZE, GUIDE_SIZE);
	cGuide.Fill(COLOUR_CLEAR);
	DrawFanGuide(&cGuide);
	if (bGuides)
	{
		cPage.Init(GUIDE_SIZE, GUIDE_SIZE);
		cPage.Fill(Set32BitColour((uint8)24, (uint8)30, (uint8)34));
		for (y = 0; y < GUIDE_SIZE; y++)
		{
			for (x = 0; x < GUIDE_SIZE; x++)
			{
				if (!cGuide.IsClear(x, y))
				{
					cPage.Set(x, y, cGuide.Get(x, y));
				}
			}
		}
		bResult = cPage.Save(FITTINGS_FOLDER FAN_INSIDE_SHEET " guide.png");
		cPage.Kill();
	}
	else
	{
		bResult = cPainted.LoadWhole(FITTINGS_FOLDER FAN_INSIDE_SHEET " painted.png");
		if (bResult)
		{
			cSheet.Init(FAN_INSIDE_SIZE * FIP_Max, FAN_INSIDE_SIZE);
			cSheet.Fill(COLOUR_CLEAR);
			ShrinkFan(&cSheet, &cGuide, &cPainted);
			bResult = cSheet.SaveChanged(PICTURES_FOLDER "Insides/" FAN_INSIDE_SHEET ".png");
			cSheet.Kill();
			cPainted.Kill();
		}
	}
	cGuide.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool MakeInsideFittings(int iArguments, char** aszArguments)
{
	bool	bGuides;
	bool	bResult;

	bGuides = strcmp(aszArguments[0], "guides") == 0;
	if (!bGuides && (strcmp(aszArguments[0], "finish") != 0))
	{
		printf("PaintCity insides fittings guides or finish\n");
		return false;
	}
	bResult = MakeLifts(bGuides);
	return MakeFan(bGuides) && bResult;
}

