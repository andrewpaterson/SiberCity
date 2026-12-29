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
#include <stdio.h>
#include "BaseLib/FileUtil.h"
#include "SiberCityLib/Carriers.h"
#include "SiberCityLib/CityTraffic.h"
#include "SiberCityLib/VehiclePictures.h"
#include "CarrierSheets.h"
#include "Model.h"
#include "ModelParts.h"
#include "Sheet.h"
#include "Scooter.h"


#define SCOOTER_WHEEL		1.0
#define SCOOTER_WHEEL_WIDE	.4		//Half of it.
#define SCOOTER_FRONT_AXLE	3.4
#define SCOOTER_BACK_AXLE	-3.2
#define SCOOTER_SEAT_THICK	.35


static const SPaint	gsScooterBody = Rgb(58, 104, 112);		//Which gasVehicleBodies in VehicleColours.cpp knows it by.
static const SPaint	gsScooterTyre = Rgb(28, 30, 34);
static const SPaint	gsScooterMetal = Rgb(126, 134, 132);
static const SPaint	gsScooterBoard = Rgb(52, 50, 48);
static const SPaint	gsScooterSeat = Rgb(74, 54, 44);


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void AddScooterWheel(CSolids* pcParts, float64 fAxle)
{
	pcParts->Cylinder(1, fAxle, SCOOTER_WHEEL, SCOOTER_WHEEL, -SCOOTER_WHEEL_WIDE, SCOOTER_WHEEL_WIDE, gsScooterTyre);
	pcParts->Cylinder(1, fAxle, SCOOTER_WHEEL, SCOOTER_WHEEL * .5, -SCOOTER_WHEEL_WIDE - .05, SCOOTER_WHEEL_WIDE + .05, gsScooterMetal);
}


//////////////////////////////////////////////////////////////////////////
//
// Along it, across it and up, from its middle on the road.  Its seat is where whoever's on it sits (gasScooterPlaces), and they're over its
// board and its seat however near those are.
//
//////////////////////////////////////////////////////////////////////////
static void AddScooter(CSolids* pcParts)
{
	const SCarrierPlace*	psDriver;
	float64					fSeat;

	psDriver = &GetCarrier(VK_Scooter)->asPlaces[0];
	fSeat = (float64)(psDriver->iHigh + SEATED_HIPS) / WALK_UNITS;
	AddScooterWheel(pcParts, SCOOTER_FRONT_AXLE);
	AddScooterWheel(pcParts, SCOOTER_BACK_AXLE);
	pcParts->Box(-1.4, -1, .7, 2.1, 1, 1, gsScooterBoard)->Soften();
	pcParts->Box(-4.1, -.95, 1.3, -1, .95, fSeat - SCOOTER_SEAT_THICK, gsScooterBody)->Soften();
	pcParts->Box(-3.9, -.8, fSeat - SCOOTER_SEAT_THICK, .1, .8, fSeat, gsScooterSeat)->Soften();
	pcParts->Box(-4.4, -.5, 2, -4.1, .5, 2.4, Rgb(176, 52, 44))->Keep();
	pcParts->Box(2.1, -1.1, 1, 2.5, 1.1, 4.1, gsScooterBody);
	pcParts->Box(2.5, -.5, 2, 4.3, .5, 2.35, gsScooterBody);
	pcParts->Box(2, -.45, 4.1, 2.6, .45, 5, gsScooterBody);
	pcParts->Box(2.6, -.35, 4.3, 2.75, .35, 4.85, Rgb(240, 226, 170))->Keep();
	pcParts->Box(1.75, -1.6, 4.85, 2.05, 1.6, 5.1, gsScooterMetal);
	pcParts->Box(1.65, -1.75, 4.8, 2.1, -1.1, 5.15, gsScooterTyre);
	pcParts->Box(1.65, 1.1, 4.8, 2.1, 1.75, 5.15, gsScooterTyre);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawScooterWay(CSheet* pcGuide, CSheet* pcNear, CSolids* pcParts, uint8 uiHeading)
{
	SCarrierLine	sLine;
	SPaint			sPaint;
	SPaint			sNear;
	int32			iLeft;
	int32			iTop;
	int32			x;
	int32			y;

	iLeft = uiHeading % VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX;
	iTop = uiHeading / VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX;
	for (y = 0; y < VEHICLE_WHOLE_BOX; y++)
	{
		for (x = 0; x < VEHICLE_WHOLE_BOX; x++)
		{
			FindCarrierLine(x, y, uiHeading, &sLine);
			sPaint = PaintInside(pcParts, &sLine, uiHeading, gsScooterTyre, &sNear);
			if (sNear.r != 0)
			{
				pcGuide->SetPaint(iLeft + x, iTop + y, sPaint);
				pcNear->SetPaint(iLeft + x, iTop + y, sNear);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// painted/scooter guide.png is to be painted over, and is what's shown until there's a painted/scooter.png of the same size.
//
//////////////////////////////////////////////////////////////////////////
bool DrawScooter(int iArguments, char** aszArguments)
{
	CSolids		cParts;
	CSheet		cGuide;
	CSheet		cNear;
	CSheet		cPainted;
	const char*	szName;
	uint8		uiHeading;
	bool		bPainted;
	bool		bResult;
	CFileUtil	cFileUtil;

	szName = gasVehicleKinds[VK_Scooter].szName;
	cParts.Init();
	AddScooter(&cParts);
	cGuide.Init(VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX);
	cNear.Init(VEHICLE_SHEET_ACROSS * VEHICLE_WHOLE_BOX, VEHICLE_WHOLE_DOWN * VEHICLE_WHOLE_BOX);
	for (uiHeading = 0; uiHeading < VEHICLE_HEADINGS; uiHeading++)
	{
		DrawScooterWay(&cGuide, &cNear, &cParts, uiHeading);
	}
	bResult = cGuide.SaveChanged(PAINTED_FOLDER "scooter guide.png") && SaveCarrierSheet(&cNear, szName, " near");
	cPainted.Init();
	bPainted = cFileUtil.Exists(PAINTED_FOLDER "scooter.png");
	if (bPainted)
	{
		bPainted = cPainted.LoadWhole(PAINTED_FOLDER "scooter.png") && (cPainted.GetWidth() == cGuide.GetWidth()) && (cPainted.GetHeight() == cGuide.GetHeight());
		if (!bPainted)
		{
			printf("The painted scooter isn't the size of its guide\n");
			bResult = false;
		}
	}
	bResult = SaveCarrierSheet(bPainted ? &cPainted : &cGuide, szName, "") && bResult;
	cPainted.Kill();
	cNear.Kill();
	cGuide.Kill();
	cParts.Kill();
	return bResult;
}

