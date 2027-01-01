/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "CityTraffic.h"
#include "TableRows.h"
#include "PropBoxes.h"


static const char*	gaszPropNames[] =
{
	"lamp post",
	"traffic light",
	"bin",
	"hydrant",
	"parking meter",
	"public terminal",
	"street bench",
	"alley rubbish",
	"steam vent",
	"tree",
	"park bench",
	"car nose",
	"car tail",
	"saloon nose",
	"saloon tail",
	"van nose",
	"van tail",
	"truck nose",
	"truck tail",
	"rubbish",
	"oil drum",
	"air conditioner",
	"roof vent",
	"antenna",
	"dish",
	"billboard",
	"terminal desk",
	"desk",
	"swivel chair",
	"mug",
	"mainframe",
	"tape drive",
	"shelf",
	"bunk",
	"machine",
	"indoor bench",
	"crates",
	"balcony",
	"balcony plants",
	"balcony washing",
	"balcony cooler",
	"gallery",
	"gallery corner",
	"wall cooler",
	"awning striped",
	"awning canvas",
	"awning steel",
	"wall duct",
	"wall cables",
	"loading dock",
	"blade sign one",
	"blade sign two",
	"blade sign three",
	"blade sign four",
	"tall sign one",
	"tall sign two",
	"tall sign three",
	"screen one left",
	"screen one right",
	"screen two left",
	"screen two right",
	"screen three left",
	"screen three right",
	"screen four left",
	"screen four right",
	"screen five left",
	"screen five right",
	"screen six left",
	"screen six right",
	"cables across",
	"chimney",
	"tank",
};


static_assert(NUM_ROWS(gaszPropNames) == PR_Boxed, "Every prop before PR_Boxed has a name here, in EProp's order.");
static_assert((PROP_BLADE_SIGNS == 4) && (PROP_TALL_SIGNS == 3) && (SCREEN_SHOWS == 6), "The blade signs', tall signs' and screens' names are written out in gaszPropNames: as many as there are.");


//The city's own vehicles, from PR_PoliceCarNose in EProp's order: a nose and a tail each, in one colour.
struct SOwnVehicle
{
	uint8		uiKind;		//EVehicleKind.
	uint16		uiShape;	//The nose that its own has the shape of.
	const char*	szName;
};


static const SOwnVehicle	gasOwnVehicles[] =
{
	{VK_Police,			PR_CarNose,		"police car"},
	{VK_Ambulance,		PR_TruckNose,	"ambulance"},
	{VK_RubbishTruck,	PR_TruckNose,	"rubbish truck"},
};


static_assert(NUM_ROWS(gasOwnVehicles) == (PR_Sign - PR_PoliceCarNose) / 2, "Each of the city's own vehicles has a row in gasOwnVehicles.");


//////////////////////////////////////////////////////////////////////////
//
// A round of one kind about the middle of the pattern, iBottom up to
// iHigh: the fine cells whose centres are within it.  iSquare is its
// radius in half fine cells, squared.
//
//////////////////////////////////////////////////////////////////////////
static void FillRound(SFinePattern* psPattern, int32 iBottom, int32 iHigh, int32 iSquare, uint16 uiKind)
{
	int32	x;
	int32	y;
	int32	iX;
	int32	iY;

	for (y = 0; y < PATTERN_SIZE; y++)
	{
		for (x = 0; x < PATTERN_SIZE; x++)
		{
			iX = x * 2 + 1 - PATTERN_SIZE;
			iY = y * 2 + 1 - PATTERN_SIZE;
			if (iX * iX + iY * iY <= iSquare)
			{
				FillPattern(psPattern, x, y, iBottom, x + 1, y + 1, iHigh, uiKind);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A box, and the same on the other side of the middle from west to east.
//
//////////////////////////////////////////////////////////////////////////
static void FillBoth(SFinePattern* psPattern, int32 iLeft, int32 iTop, int32 iBottom, int32 iRight, int32 iFar, int32 iHigh, uint16 uiKind)
{
	FillPattern(psPattern, iLeft, iTop, iBottom, iRight, iFar, iHigh, uiKind);
	FillPattern(psPattern, PATTERN_SIZE - iRight, iTop, iBottom, PATTERN_SIZE - iLeft, iFar, iHigh, uiKind);
}


//////////////////////////////////////////////////////////////////////////
//
// What stands by a kerb to the north, or against an alley's wall.
//
//////////////////////////////////////////////////////////////////////////
static void MakeStreetProp(uint16 uiProp, SFinePattern* pasLevels)
{
	switch (uiProp)
	{
	case PR_LampPost:
		FillPattern(&pasLevels[0], 3, 2, 2, 5, 5, 4, FK_LampPost);
		FillPattern(&pasLevels[0], 3, 3, 4, 5, 4, 8, FK_LampPost);
		FillPattern(&pasLevels[1], 3, 3, 0, 5, 4, 8, FK_LampPost);
		FillPattern(&pasLevels[2], 3, 3, 0, 5, 4, 6, FK_LampPost);
		FillPattern(&pasLevels[2], 2, 0, 5, 6, 3, 6, FK_LampPost);
		FillPattern(&pasLevels[2], 3, 0, 4, 5, 3, 5, FK_StreetLamp);
		break;
	case PR_TrafficLight:
		//By the corner its side starts at.
		FillPattern(&pasLevels[0], 1, 1, 2, 2, 2, 8, FK_Pole);
		FillPattern(&pasLevels[1], 1, 1, 0, 2, 2, 3, FK_Pole);
		FillPattern(&pasLevels[1], 1, 1, 3, 2, 2, 6, FK_TrafficLight);
		FillPattern(&pasLevels[1], 1, 1, 5, 2, 2, 6, FK_LitTrafficLight);
		break;
	case PR_Bin:
		FillPattern(&pasLevels[0], 3, 2, 2, 5, 4, 6, FK_Bin);
		break;
	case PR_Hydrant:
		FillPattern(&pasLevels[0], 3, 2, 2, 5, 4, 3, FK_FireHydrant);
		FillPattern(&pasLevels[0], 3, 2, 3, 4, 3, 6, FK_FireHydrant);
		break;
	case PR_ParkingMeter:
		FillPattern(&pasLevels[0], 4, 1, 2, 5, 2, 6, FK_Pole);
		FillPattern(&pasLevels[0], 4, 1, 6, 5, 2, 8, FK_ParkingMeter);
		break;
	case PR_PublicTerminal:
		//A booth with its back to the road, used from the pavement: a hood over a screen and keyboard.
		FillPattern(&pasLevels[0], 2, 1, 2, 6, 3, 8, FK_PublicTerminalBooth);
		FillPattern(&pasLevels[0], 2, 3, 2, 6, 4, 5, FK_PublicTerminalBooth);
		FillPattern(&pasLevels[0], 2, 3, 5, 6, 4, 6, FK_Keyboard);
		FillPattern(&pasLevels[0], 5, 3, 5, 6, 4, 6, FK_CoinSlot);
		FillPattern(&pasLevels[0], 3, 2, 6, 5, 3, 8, FK_ComputerTerminalDisplay);
		FillPattern(&pasLevels[1], 2, 1, 0, 6, 4, 1, FK_PublicTerminalBooth);
		FillPattern(&pasLevels[1], 2, 3, 1, 6, 4, 2, FK_BacklitSignBox);
		break;
	case PR_StreetBench:
		FillBoth(&pasLevels[0], 1, 2, 2, 2, 4, 3, FK_SteelGirder);
		FillPattern(&pasLevels[0], 1, 2, 3, 7, 4, 4, FK_Bench);
		FillPattern(&pasLevels[0], 1, 2, 4, 7, 3, 6, FK_Bench);
		break;
	case PR_AlleyRubbish:
		FillPattern(&pasLevels[0], 1, 0, 2, 4, 3, 4, FK_CardboardBox);
		FillPattern(&pasLevels[0], 2, 0, 4, 4, 2, 5, FK_NewspaperPile);
		FillPattern(&pasLevels[0], 4, 0, 2, 7, 3, 3, FK_Rubbish);
		FillPattern(&pasLevels[0], 5, 0, 3, 7, 2, 4, FK_Rubbish);
		break;
	case PR_SteamVent:
		FillPattern(&pasLevels[0], 2, 0, 2, 6, 2, 3, FK_Concrete);
		FillPattern(&pasLevels[0], 3, 0, 3, 5, 2, 6, FK_SteamPipe);
		FillPattern(&pasLevels[0], 3, 0, 6, 5, 2, 7, FK_SteamVent);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's on open ground.  A bench and a car face north.
//
//////////////////////////////////////////////////////////////////////////
static void MakeYardProp(uint16 uiProp, SFinePattern* pasLevels)
{
	SFinePattern*	psCells;

	psCells = &pasLevels[0];
	switch (uiProp)
	{
	case PR_Tree:
		FillPattern(psCells, 3, 3, 2, 5, 5, 8, FK_TreeTrunk);
		FillRound(psCells, 6, 7, 18, FK_Leaves);
		FillRound(psCells, 7, 8, 34, FK_Leaves);
		FillPattern(psCells, 3, 3, 6, 5, 5, 7, FK_TreeTrunk);
		FillRound(&pasLevels[1], 0, 3, 58, FK_Leaves);
		FillRound(&pasLevels[1], 3, 4, 50, FK_Leaves);
		FillRound(&pasLevels[1], 4, 5, 34, FK_Leaves);
		FillRound(&pasLevels[1], 5, 6, 18, FK_Leaves);
		break;
	case PR_ParkBench:
		FillPattern(psCells, 1, 2, 3, 7, 4, 4, FK_Bench);
		FillPattern(psCells, 1, 4, 3, 7, 5, 6, FK_Bench);
		FillBoth(psCells, 1, 2, 2, 2, 5, 3, FK_SteelGirder);
		break;
	case PR_Rubbish:
		FillPattern(psCells, 1, 1, 2, 5, 4, 3, FK_Rubbish);
		FillPattern(psCells, 2, 1, 3, 4, 3, 4, FK_CardboardBox);
		FillPattern(psCells, 5, 5, 2, 7, 7, 3, FK_NewspaperPile);
		break;
	case PR_OilDrum:
		FillPattern(psCells, 3, 3, 2, 5, 5, 6, FK_FireInAnOilDrum);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void FillRearWheels(SFinePattern* psCells)
{
	int32	y;

	for (y = 1; y <= 4; y += 3)
	{
		FillBoth(psCells, 0, y, 2, 1, y + 2, 4, FK_Wheel);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Half a vehicle, its end to the north.  All but the car have two pairs of
// wheels at the back.
//
//////////////////////////////////////////////////////////////////////////
static void MakeVehicleProp(uint16 uiProp, SFinePattern* pasLevels)
{
	SFinePattern*	psCells;

	psCells = &pasLevels[0];
	switch (uiProp)
	{
	case PR_CarNose:
		FillPattern(psCells, 0, 0, 3, 8, 8, 5, FK_CarBody);
		FillPattern(psCells, 1, 4, 5, 7, 8, 7, FK_Windscreen);
		FillPattern(psCells, 1, 5, 7, 7, 8, 8, FK_CarBody);
		FillBoth(psCells, 0, 2, 2, 1, 4, 4, FK_Wheel);
		FillBoth(psCells, 1, 0, 4, 2, 1, 5, FK_Headlight);
		break;
	case PR_CarTail:
		FillPattern(psCells, 0, 0, 3, 8, 8, 5, FK_CarBody);
		FillPattern(psCells, 1, 2, 5, 7, 8, 7, FK_Windscreen);
		FillPattern(psCells, 1, 3, 7, 7, 8, 8, FK_CarBody);
		FillBoth(psCells, 0, 3, 2, 1, 5, 4, FK_Wheel);
		FillBoth(psCells, 1, 0, 4, 2, 1, 5, FK_TailLight);
		break;
	case PR_SaloonNose:
		//A wedge.
		FillPattern(psCells, 0, 0, 3, 8, 8, 4, FK_CarBody);
		FillPattern(psCells, 0, 3, 4, 8, 8, 5, FK_CarBody);
		FillPattern(psCells, 1, 5, 5, 7, 8, 6, FK_Windscreen);
		FillPattern(psCells, 1, 7, 6, 7, 8, 7, FK_CarBody);
		FillBoth(psCells, 0, 2, 2, 1, 4, 4, FK_Wheel);
		FillBoth(psCells, 1, 0, 3, 2, 1, 4, FK_Headlight);
		break;
	case PR_SaloonTail:
		FillPattern(psCells, 0, 0, 3, 8, 8, 5, FK_CarBody);
		FillPattern(psCells, 1, 2, 5, 7, 8, 6, FK_Windscreen);
		FillPattern(psCells, 1, 4, 6, 7, 8, 7, FK_CarBody);
		FillRearWheels(psCells);
		FillPattern(psCells, 1, 0, 4, 7, 1, 5, FK_TailLight);
		break;
	case PR_VanNose:
		FillPattern(psCells, 0, 0, 3, 8, 8, 5, FK_CarBody);
		FillPattern(psCells, 0, 1, 5, 8, 5, 8, FK_Windscreen);
		FillPattern(psCells, 0, 5, 5, 8, 8, 8, FK_CarBody);
		FillPattern(&pasLevels[1], 0, 2, 0, 8, 8, 1, FK_CarBody);
		FillPattern(&pasLevels[1], 2, 4, 1, 6, 7, 2, FK_VentGrille);
		FillBoth(psCells, 0, 2, 2, 1, 4, 4, FK_Wheel);
		FillBoth(psCells, 0, 0, 4, 2, 1, 5, FK_Headlight);
		break;
	case PR_VanTail:
		FillPattern(psCells, 0, 0, 3, 8, 8, 8, FK_CarBody);
		FillPattern(&pasLevels[1], 0, 1, 0, 8, 8, 1, FK_CarBody);
		FillRearWheels(psCells);
		FillBoth(psCells, 0, 0, 4, 1, 1, 6, FK_TailLight);
		break;
	case PR_TruckNose:
		//The cab, and the front of what it carries.
		FillPattern(psCells, 0, 0, 3, 8, 6, 6, FK_CarBody);
		FillPattern(psCells, 0, 0, 6, 8, 3, 8, FK_Windscreen);
		FillPattern(psCells, 0, 3, 6, 8, 6, 8, FK_CarBody);
		FillPattern(&pasLevels[1], 0, 0, 0, 8, 6, 2, FK_CarBody);
		FillPattern(&pasLevels[1], 1, 2, 2, 7, 6, 3, FK_CarBody);
		FillPattern(psCells, 0, 7, 4, 8, 8, 8, FK_CorrugatedSteel);
		FillPattern(&pasLevels[1], 0, 7, 0, 8, 8, 3, FK_CorrugatedSteel);
		FillPattern(psCells, 1, 6, 3, 7, 8, 4, FK_SteelGirder);
		FillBoth(psCells, 0, 2, 2, 1, 4, 5, FK_Wheel);
		FillBoth(psCells, 0, 0, 4, 2, 1, 5, FK_Headlight);
		break;
	case PR_TruckTail:
		FillPattern(psCells, 0, 0, 4, 8, 8, 8, FK_CorrugatedSteel);
		FillPattern(&pasLevels[1], 0, 0, 0, 8, 8, 3, FK_CorrugatedSteel);
		FillPattern(psCells, 1, 0, 3, 7, 8, 4, FK_SteelGirder);
		FillRearWheels(psCells);
		FillBoth(psCells, 1, 0, 3, 2, 1, 4, FK_TailLight);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's on a roof.  A billboard faces north, from behind a parapet.
//
//////////////////////////////////////////////////////////////////////////
static void MakeRoofProp(uint16 uiProp, SFinePattern* psCells)
{
	int32	iSide;

	switch (uiProp)
	{
	case PR_AirConditioner:
		FillPattern(psCells, 1, 1, 2, 7, 7, 7, FK_MachineRoomAirConditioner);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			FillSide(psCells, (ECitySide)iSide, 2, 6, 1, 2, 3, 4, FK_VentGrille);
			FillSide(psCells, (ECitySide)iSide, 2, 6, 1, 2, 5, 6, FK_VentGrille);
		}
		FillPattern(psCells, 3, 3, 6, 5, 5, 7, FK_VentGrille);
		break;
	case PR_RoofVent:
		FillPattern(psCells, 3, 3, 2, 5, 5, 6, FK_CoolingPipe);
		FillPattern(psCells, 2, 2, 6, 6, 6, 7, FK_SmogVent);
		break;
	case PR_Antenna:
		FillPattern(psCells, 2, 2, 2, 6, 6, 3, FK_Concrete);
		FillPattern(psCells, 3, 3, 3, 5, 5, 7, FK_RadioAntenna);
		FillPattern(psCells, 3, 3, 7, 4, 4, 8, FK_WarningBeacon);
		break;
	case PR_Dish:
		FillPattern(psCells, 3, 3, 2, 5, 5, 4, FK_SteelGirder);
		FillPattern(psCells, 1, 2, 4, 7, 3, 8, FK_MicrowaveDish);
		FillPattern(psCells, 3, 1, 5, 5, 2, 7, FK_MicrowaveDish);
		break;
	case PR_Billboard:
		FillBoth(psCells, 1, 2, 2, 2, 3, 8, FK_SteelGirder);
		FillPattern(psCells, 0, 1, 4, 8, 2, 8, FK_RooftopBillboard);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's on the floor of a storey.  A desk's chair is to its south, and
// faces it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeIndoorProp(uint16 uiProp, SFinePattern* pasLevels)
{
	SFinePattern*	psCells;

	psCells = &pasLevels[0];
	switch (uiProp)
	{
	case PR_TerminalDesk:
	case PR_Desk:
		FillPattern(psCells, 1, 2, 4, 7, 5, 5, FK_Desk);
		FillPattern(psCells, 1, 2, 2, 2, 5, 4, FK_FilingCabinet);
		FillPattern(psCells, 6, 2, 2, 7, 5, 4, FK_Desk);
		if (uiProp == PR_TerminalDesk)
		{
			FillPattern(psCells, 3, 2, 5, 5, 3, 7, FK_ComputerTerminalDisplay);
			FillPattern(psCells, 3, 3, 5, 5, 4, 6, FK_Keyboard);
		}
		break;
	case PR_SwivelChair:
		FillPattern(psCells, 3, 6, 2, 5, 8, 4, FK_SwivelChair);
		FillPattern(psCells, 3, 6, 4, 5, 7, 6, FK_SwivelChair);
		break;
	case PR_Mainframe:
		FillPattern(psCells, 1, 3, 2, 7, 6, 8, FK_MainframeCabinet);
		FillPattern(psCells, 2, 5, 5, 6, 6, 7, FK_FrontPanelWithToggleSwitches);
		FillPattern(psCells, 2, 5, 7, 6, 6, 8, FK_IndicatorLamp);
		FillPattern(&pasLevels[1], 1, 3, 0, 7, 6, 1, FK_MainframeCabinet);
		break;
	case PR_TapeDrive:
		FillPattern(psCells, 1, 3, 2, 7, 6, 8, FK_MainframeCabinet);
		FillPattern(psCells, 1, 5, 5, 7, 6, 8, FK_ReelToReelTapeDrive);
		FillPattern(psCells, 1, 5, 3, 7, 6, 4, FK_DiskPackDrive);
		FillPattern(&pasLevels[1], 1, 3, 0, 7, 6, 1, FK_MainframeCabinet);
		break;
	case PR_Shelf:
		FillPattern(psCells, 0, 3, 2, 8, 5, 7, FK_Shelf);
		break;
	case PR_Bunk:
		FillPattern(psCells, 1, 1, 2, 7, 4, 4, FK_Bunk);
		FillPattern(psCells, 1, 1, 6, 7, 4, 7, FK_Bunk);
		FillPattern(psCells, 1, 5, 2, 3, 7, 6, FK_Locker);
		break;
	case PR_Machine:
		FillPattern(psCells, 1, 1, 2, 7, 7, 5, FK_Generator);
		FillPattern(psCells, 2, 2, 5, 4, 4, 8, FK_CoolingPipe);
		FillPattern(psCells, 5, 6, 5, 7, 7, 6, FK_FrontPanelWithToggleSwitches);
		break;
	case PR_IndoorBench:
		FillPattern(psCells, 1, 2, 2, 7, 4, 4, FK_Bench);
		break;
	case PR_Crates:
		FillPattern(psCells, 1, 1, 2, 5, 5, 6, FK_CardboardBox);
		FillPattern(psCells, 4, 4, 2, 7, 7, 4, FK_CardboardBox);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// FillPattern for what's higher than a level.
//
//////////////////////////////////////////////////////////////////////////
void FillLevels(SFinePattern* pasLevels, int32 iLeft, int32 iTop, int32 iBottom, int32 iRight, int32 iFar, int32 iHigh, uint16 uiKind)
{
	int32	i;

	for (i = 0; i < PROP_LEVELS; i++)
	{
		if ((iBottom < (i + 1) * PATTERN_SIZE) && (iHigh > i * PATTERN_SIZE))
		{
			FillPattern(&pasLevels[i], iLeft, iTop, Greater(iBottom - i * PATTERN_SIZE, 0), iRight, iFar, Lesser(iHigh - i * PATTERN_SIZE, PATTERN_SIZE), uiKind);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The kind of a fine cell of them, z from the bottom of the first.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetLevelsKind(const SFinePattern* pasLevels, int32 x, int32 y, int32 z)
{
	return pasLevels[z >> PATTERN_SHIFT].auiKinds[GetFineIndex(x, y, z & (PATTERN_SIZE - 1))];
}


//////////////////////////////////////////////////////////////////////////
//
// A steel floor out from a storey's, with ribbed sheet round it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBalcony(SFinePattern* psCells)
{
	FillPattern(psCells, 0, 0, 0, 8, 5, 1, FK_SteelGirder);
	FillBoth(psCells, 0, 0, 1, 1, 5, 5, FK_CorrugatedSteel);
	FillPattern(psCells, 0, 4, 1, 8, 5, 5, FK_CorrugatedSteel);
}


//////////////////////////////////////////////////////////////////////////
//
// What hangs on the wall that's to the north of its game cell, from the
// bottom of a storey or wherever it's put.
//
//////////////////////////////////////////////////////////////////////////
static void MakeHungProp(uint16 uiProp, SFinePattern* pasLevels)
{
	SFinePattern*	psCells;

	psCells = &pasLevels[0];
	if (uiProp >= PR_BigScreen)
	{
		FillLevels(pasLevels, 0, 0, 0, 8, 1, 24, FK_SteelGirder);
		if (((uiProp - PR_BigScreen) & 1) == 0)
		{
			FillLevels(pasLevels, 1, 0, 1, 8, 1, 23, FK_WallOfCRTs);
		}
		else
		{
			FillLevels(pasLevels, 0, 0, 1, 7, 1, 23, FK_WallOfCRTs);
		}
		return;
	}
	if (uiProp >= PR_TallSign)
	{
		FillLevels(pasLevels, 3, 0, 3, 5, 1, 5, FK_SteelGirder);
		FillLevels(pasLevels, 3, 0, 19, 5, 1, 21, FK_SteelGirder);
		FillLevels(pasLevels, 3, 1, 0, 5, 5, 24, FK_BacklitSignBox);
		FillLevels(pasLevels, 3, 2, 1, 5, 4, 23, FK_NeonSign);
		return;
	}
	if (uiProp >= PR_BladeSign)
	{
		FillLevels(pasLevels, 3, 0, 8, 4, 1, 9, FK_SteelGirder);
		FillLevels(pasLevels, 3, 1, 0, 4, 5, 10, FK_BacklitSignBox);
		FillLevels(pasLevels, 3, 2, 1, 4, 4, 9, FK_NeonSign);
		return;
	}

	switch (uiProp)
	{
	case PR_Balcony:
		MakeBalcony(psCells);
		break;
	case PR_BalconyPlants:
		MakeBalcony(psCells);
		FillPattern(psCells, 1, 2, 1, 4, 4, 5, FK_PlanterBox);
		FillPattern(psCells, 1, 2, 5, 4, 4, 7, FK_Leaves);
		FillPattern(psCells, 5, 3, 1, 7, 4, 6, FK_Leaves);
		break;
	case PR_BalconyWashing:
		MakeBalcony(psCells);
		FillLevels(pasLevels, 0, 4, 5, 1, 5, 11, FK_Pole);
		FillLevels(pasLevels, 7, 4, 5, 8, 5, 11, FK_Pole);
		FillLevels(pasLevels, 1, 4, 10, 7, 5, 11, FK_Pole);
		FillLevels(pasLevels, 1, 4, 6, 3, 5, 10, FK_Plaster);
		FillLevels(pasLevels, 4, 4, 7, 6, 5, 10, FK_PeelingPaint);
		break;
	case PR_BalconyCooler:
		MakeBalcony(psCells);
		FillPattern(psCells, 1, 1, 1, 5, 4, 6, FK_MachineRoomAirConditioner);
		FillPattern(psCells, 6, 4, 5, 7, 5, 6, FK_SteelGirder);
		FillLevels(pasLevels, 5, 4, 6, 8, 5, 9, FK_MicrowaveDish);
		break;
	case PR_Gallery:
		FillPattern(psCells, 0, 0, 0, 8, 4, 1, FK_CatwalkGrating);
		FillPattern(psCells, 0, 3, 1, 1, 4, 5, FK_Railing);
		FillPattern(psCells, 4, 3, 1, 5, 4, 5, FK_Railing);
		FillPattern(psCells, 0, 3, 4, 8, 4, 5, FK_Railing);
		break;
	case PR_GalleryCorner:
		//The other wall is to the west.
		FillPattern(psCells, 0, 0, 0, 8, 4, 1, FK_CatwalkGrating);
		FillPattern(psCells, 0, 4, 0, 4, 8, 1, FK_CatwalkGrating);
		FillPattern(psCells, 3, 3, 1, 4, 4, 5, FK_Railing);
		FillPattern(psCells, 3, 3, 4, 8, 4, 5, FK_Railing);
		FillPattern(psCells, 3, 3, 4, 4, 8, 5, FK_Railing);
		break;
	case PR_WallCooler:
		FillPattern(psCells, 2, 0, 0, 6, 2, 4, FK_MachineRoomAirConditioner);
		FillPattern(psCells, 3, 1, 1, 5, 2, 3, FK_VentGrille);
		break;
	case PR_AwningStriped:
	case PR_AwningCanvas:
	case PR_AwningSteel:
		FillPattern(psCells, 0, 0, 1, 8, 2, 2, (uiProp == PR_AwningSteel) ? FK_CorrugatedSteel : FK_Leaves);
		FillPattern(psCells, 0, 2, 0, 8, 4, 1, (uiProp == PR_AwningSteel) ? FK_CorrugatedSteel : FK_Leaves);
		break;
	case PR_WallDuct:
		FillPattern(psCells, 0, 0, 0, 8, 3, 3, FK_CoolingPipe);
		break;
	case PR_WallCables:
		FillPattern(psCells, 0, 0, 0, 8, 1, 1, FK_CableBundle);
		break;
	case PR_LoadingDock:
		//A platform with a lip.
		FillPattern(psCells, 0, 0, 0, 8, 5, 3, FK_Concrete);
		FillPattern(psCells, 0, 5, 1, 8, 6, 3, FK_SteelGirder);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What goes from one building to another, a game cell of it along x, and
// what's higher than others of its place.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCrossingProp(uint16 uiProp, SFinePattern* pasLevels)
{
	int32	i;

	switch (uiProp)
	{
	case PR_CablesAcross:
		FillPattern(&pasLevels[0], 0, 2, 0, 8, 3, 1, FK_OverheadCable);
		FillPattern(&pasLevels[0], 0, 5, 0, 8, 6, 1, FK_OverheadCable);
		break;
	case PR_Chimney:
		for (i = 0; i < PROP_LEVELS; i++)
		{
			FillRound(&pasLevels[i], 0, PATTERN_SIZE, 26, FK_CoolingPipe);
		}
		break;
	case PR_Tank:
		//On legs.
		for (i = 0; i < 4; i++)
		{
			FillPattern(&pasLevels[0], 2 + (i & 1) * 3, 2 + (i >> 1) * 3, 0, 3 + (i & 1) * 3, 3 + (i >> 1) * 3, 3, FK_SteelGirder);
		}
		FillRound(&pasLevels[0], 3, PATTERN_SIZE, 50, FK_CoolingPipe);
		FillRound(&pasLevels[1], 0, 4, 50, FK_CoolingPipe);
		FillRound(&pasLevels[1], 4, 5, 34, FK_CoolingPipe);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which prop is the nose of a kind of vehicle that can stand parked, in one of its colours, and what a prop is of.  The
// city's own have only one colour.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetVehicleProp(uint8 uiKind, uint8 uiColour)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasOwnVehicles); ui++)
	{
		if (gasOwnVehicles[ui].uiKind == uiKind)
		{
			return (uint16)(PR_PoliceCarNose + ui * 2);
		}
	}
	return (uint16)(((uiColour == 0) ? PR_CarNose : PR_OtherColours + (uiColour - 1) * VEHICLE_KINDS * 2) + uiKind * 2);
}


uint8 GetVehicleKind(uint16 uiVehicle)
{
	if (IsOwnVehicle(uiVehicle))
	{
		return gasOwnVehicles[(uiVehicle - PR_PoliceCarNose) / 2].uiKind;
	}
	return (uint8)((uiVehicle < PR_OtherColours) ? (uiVehicle - PR_CarNose) / 2 : (uiVehicle - PR_OtherColours) / 2 % VEHICLE_KINDS);
}


uint8 GetVehicleColour(uint16 uiVehicle)
{
	return (uint8)(((uiVehicle < PR_OtherColours) || IsOwnVehicle(uiVehicle)) ? 0 : 1 + (uiVehicle - PR_OtherColours) / (VEHICLE_KINDS * 2));
}


//////////////////////////////////////////////////////////////////////////
//
// The same half of a vehicle of the same kind in another of its colours.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetVehicleInColour(uint16 uiVehicle, uint8 uiColour)
{
	return (uint16)(GetVehicleProp(GetVehicleKind(uiVehicle), uiColour) + (IsTail(uiVehicle) ? 1 : 0));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsBank(uint16 uiProp) { return (uiProp >= PR_BankGrass2) && (uiProp <= PR_BankPath8); }
bool IsGrassBank(uint16 uiProp) { return ((uiProp >= PR_BankGrass2) && (uiProp < PR_BankRubble2)) || ((uiProp >= PR_BankSteps2) && (uiProp <= PR_BankPath8) && ((uiProp - PR_BankSteps2) % 3 != 1)); }
bool IsStepBank(uint16 uiProp) { return (uiProp >= PR_BankSteps2) && (uiProp <= PR_BankPath8); }
bool IsLargeTree(uint16 uiProp) { return (uiProp >= PR_PlaneLush) && (uiProp < PR_TreeStump); }
bool IsCarSign(uint16 uiProp) { return (uiProp >= PR_NeonCar) && (uiProp < PR_PriceStand); }
bool IsHung(uint16 uiProp) { return ((uiProp >= PR_Balcony) && (uiProp < PR_CablesAcross)) || ((uiProp >= PR_Posters) && (uiProp < PR_PlaneLush)) || (uiProp == PR_LawStar) || IsCarSign(uiProp); }


//////////////////////////////////////////////////////////////////////////
//
// Flat against the outside of a wall, so that it goes with that when it's cut off low.  A balcony and the rest up to the
// coolers stand out from it, and a loading dock stands on the ground.
//
//////////////////////////////////////////////////////////////////////////
bool IsOnWallFace(uint16 uiProp) { return (IsSign(uiProp) || IsHung(uiProp)) && ((uiProp < PR_Balcony) || (uiProp >= PR_WallCooler)) && (uiProp != PR_ScrapBalcony) && (uiProp != PR_ScrapBalconyWashing) && (uiProp != PR_FireEscape) && (uiProp != PR_FireEscapeTop) && (uiProp != PR_LoadingDock); }
bool IsSteps(uint16 uiProp) { return (uiProp >= PR_StepsTwo) && (uiProp <= PR_StepsEight); }
bool IsWire(uint16 uiProp) { return (uiProp >= PR_StreetWires) && (uiProp < PR_WireFence); }
bool IsFlat(uint16 uiProp) { return (uiProp >= PR_RugStripes) && (uiProp <= PR_FoodTray); }
bool IsVehicle(uint16 uiProp) { return ((uiProp >= PR_CarNose) && (uiProp <= PR_TruckTail)) || ((uiProp >= PR_OtherColours) && (uiProp < PR_Sign)); }
bool IsOwnVehicle(uint16 uiProp) { return (uiProp >= PR_PoliceCarNose) && (uiProp < PR_Sign); }
bool IsBigScreen(uint16 uiProp) { return (uiProp >= PR_BigScreen) && (uiProp < PR_CablesAcross); }
bool IsSign(uint16 uiProp) { return uiProp >= PR_Sign; }
bool IsWeed(uint16 uiProp) { return (uiProp == PR_Weeds) || (uiProp == PR_TallWeeds); }
bool IsHedge(uint16 uiProp) { return (uiProp >= PR_BoxHedgeLush) && (uiProp <= PR_HibiscusHedgeDead); }
bool IsDeadHedge(uint16 uiProp) { return IsHedge(uiProp) && ((uiProp - PR_BoxHedgeLush) % (PR_BarberryHedgeLush - PR_BoxHedgeLush) == PR_BoxHedgeDead - PR_BoxHedgeLush); }
bool IsBedFlowers(uint16 uiProp) { return (uiProp >= PR_BedFlowersPink) && (uiProp <= PR_BedFlowersViolet); }
bool IsRooted(uint16 uiProp) { return IsWeed(uiProp) || ((uiProp >= PR_SaplingWell) && (uiProp <= PR_BoxShrubDead)) || IsHedge(uiProp); }
bool IsNobodys(uint16 uiProp) { return ((uiProp >= PR_Puddle) && (uiProp <= PR_BrokenGlass)) || (uiProp == PR_Weeds) || (uiProp == PR_TallWeeds) || ((uiProp >= PR_BloodPatch) && (uiProp <= PR_BloodSpots)) || (uiProp == PR_SealingFoam) || (uiProp == PR_Flowers) || (uiProp == PR_GroundCandles); }
bool IsStall(uint16 uiProp) { return (uiProp == PR_FoodStall) || (uiProp == PR_FoodStall + 1) || (uiProp == PR_NoodleBar) || (uiProp == PR_NoodleBar + 1) || (uiProp == PR_Newsstand) || (uiProp == PR_MarketTable) || (uiProp == PR_MarketElectronics) || (uiProp == PR_MarketElectronicsStall) || ((uiProp >= PR_FishStall) && (uiProp < PR_StepsTwo)); }
bool IsTail(uint16 uiVehicle) { return uiVehicle != GetVehicleProp(GetVehicleKind(uiVehicle), GetVehicleColour(uiVehicle)); }
uint16 GetOtherHalf(uint16 uiVehicle) { return (uint16)(IsTail(uiVehicle) ? uiVehicle - 1 : uiVehicle + 1); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsNeonTube(uint16 uiProp)
{
	return ((uiProp >= PR_NeonTubePink) && (uiProp < PR_NeonDoorwayPink)) || ((uiProp >= PR_NeonUprightPink) && (uiProp < PR_DeadBowl));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsNeon(uint16 uiProp)
{
	return IsSign(uiProp) || ((uiProp >= PR_BladeSign) && (uiProp < PR_CablesAcross)) || ((uiProp >= PR_NeonBowlPink) && (uiProp < PR_DeadBowl)) || (GetPlainProp(uiProp) == PR_NeonTotem) || (uiProp == PR_BasementSteps) || (uiProp == PR_SubwayEntrance) ||
		((uiProp >= PR_RoofNeon) && (uiProp < PR_BigBillboard)) || IsCarSign(uiProp);
}


//////////////////////////////////////////////////////////////////////////
//
// In fine cells: a street's has to come down from two storeys up, and as far again along the ground.
//
//////////////////////////////////////////////////////////////////////////
int32 GetLampReach(uint16 uiProp)
{
	switch (GetPlainProp(uiProp))
	{
	case PR_LampPost:
		return 40;

	case PR_ParkLamp:
	case PR_LampsAcross:
		return 28;

	case PR_LampString:
	case PR_LampString + 1:
	case PR_WallLamp:
		return 18;

	case PR_ShackLamps:
		return 12;

	case PR_LightMast:
		return 44;

	case PR_TrestleLamp:
		return 26;

	default:
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A building site's, on its mast or its trestle.
//
//////////////////////////////////////////////////////////////////////////
bool IsFloodlight(uint16 uiProp) { return (uiProp == PR_LightMast) || (uiProp == PR_TrestleLamp); }


//////////////////////////////////////////////////////////////////////////
//
// Where a place on a prop is once it's turned: both in fine cells from its corner, the first as it stands when it faces south.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 GetTurnedPlace(SFloat32Vec3 sPlace, const SPropShape* psShape, uint8 uiTurn)
{
	float32	fWide;
	float32	fDeep;

	fWide = (float32)psShape->asSizes[0].x;
	fDeep = (float32)psShape->asSizes[0].y;
	switch (uiTurn)
	{
	case CS_East:	return SFloat32Vec3(fDeep - sPlace.y, sPlace.x, sPlace.z);
	case CS_South:	return SFloat32Vec3(fWide - sPlace.x, fDeep - sPlace.y, sPlace.z);
	case CS_West:	return SFloat32Vec3(sPlace.y, fWide - sPlace.x, sPlace.z);
	default:		return sPlace;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From where the first prop of a thing is and how large that is, in fine cells, to all of it.
//
//////////////////////////////////////////////////////////////////////////
void GetWholeThing(CPropTable* pcProps, uint16 uiProp, uint8 uiTurn, SInt32Vec3* psCorner, SInt32Vec2* psSize)
{
	const SPropShape*	psShape;
	SInt32Vec2			sCells;
	SInt32Vec2			sFrom;		//From the corner of its north west game cell.
	SInt32Vec2			sEnd;
	SInt32Vec2			sFirst;
	SInt32Vec2			sAt;
	uint16				uiPart;
	int32				i;

	sCells = GetThingSize(uiProp, uiTurn);
	sFrom.Init(sCells.x * PATTERN_SIZE, sCells.y * PATTERN_SIZE);
	sEnd.Init(0, 0);
	sFirst.Init(0, 0);
	for (i = 0; i < sCells.x * sCells.y; i++)
	{
		uiPart = GetThingPart(uiProp, uiTurn, i % sCells.x, i / sCells.x);
		psShape = pcProps->Get(uiPart);
		sAt.Init(i % sCells.x * PATTERN_SIZE + psShape->asHomes[uiTurn].x, i / sCells.x * PATTERN_SIZE + psShape->asHomes[uiTurn].y);
		sFirst = (uiPart == uiProp) ? sAt : sFirst;
		sFrom.Init(Lesser(sFrom.x, sAt.x), Lesser(sFrom.y, sAt.y));
		sEnd.Init(Greater(sEnd.x, sAt.x + psShape->asSizes[uiTurn].x), Greater(sEnd.y, sAt.y + psShape->asSizes[uiTurn].y));
	}
	psCorner->x += sFrom.x - sFirst.x;
	psCorner->y += sFrom.y - sFirst.y;
	psSize->Init(sEnd.x - sFrom.x, sEnd.y - sFrom.y);
}


//////////////////////////////////////////////////////////////////////////
//
// One that's broken has nothing on it.
//
//////////////////////////////////////////////////////////////////////////
EScreenKind GetScreenKind(uint16 uiProp)
{
	switch (GetPlainProp(uiProp))
	{
	case PR_Television:
	case PR_TelevisionCrate:
	case PR_BigTelevision:
	case PR_WallOfScreens:
	case PR_KaraokeScreen:
		return SN_Programme;

	case PR_PublicTerminal:
	case PR_HomeTerminal:
	case PR_HomeComputer:
	case PR_PoolTerminal:
	case PR_ScreenedDesk:
	case PR_SupervisorConsole:
	case PR_TeachersConsole:
		return SN_Text;

	case PR_LessonScreen:
	case PR_WantedScreen:
	case PR_Jukebox:
	case PR_VendingMachine:
		return SN_Steady;

	default:
		return SN_None;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What comes in several designs that are all put and used the same: any of them by iPick, or itself.  They follow one
// another, after the plain one that goes by its own name.
//
//////////////////////////////////////////////////////////////////////////
struct SPropDesigns
{
	uint16	uiProp;
	uint16	uiFirst;
	int32	iMore;
	int32	iCells;		//Game cells that one is along, each with a prop of its own that follows the last's.
};


static const SPropDesigns	gasDesigns[] =
{
	{PR_Sofa,			PR_Sofa2,			2,	1},
	{PR_Armchair,		PR_Armchair2,		2,	1},
	{PR_SingleBed,		PR_SingleBed2,		3,	2},
	{PR_KitchenTable,	PR_KitchenTable2,	2,	1},
	{PR_KitchenChair,	PR_KitchenChair2,	2,	1},
	{PR_Wardrobe,		PR_Wardrobe2,		2,	1},
	{PR_StudyDesk,		PR_StudyDesk2,		2,	1},
	{PR_Fridge,			PR_Fridge2,			2,	1},
	{PR_Television,		PR_Television2,		2,	1},
	{PR_BrokenTelevision,	PR_BrokenTelevision2,	2,	1},	//In the same order, so that a television looks the same once it breaks.
	{PR_LampPost,		PR_LampPost2,		2,	1},
	{PR_Bin,			PR_Bin2,			2,	1},
	{PR_StreetBench,	PR_StreetBench2,	2,	1},
	{PR_BusShelter,		PR_BusShelter2,		1,	2},
	{PR_FoodStall,		PR_FoodStall2,		1,	2},
	{PR_VendingMachine,	PR_VendingMachine2,	2,	1},
	{PR_Skip,			PR_Skip2,			1,	1},
	{PR_BagPile,		PR_BagPile2,		1,	1},
	{PR_RoadSign,		PR_RoadSign2,		2,	1},
	{PR_NeonTotem,		PR_NeonTotem2,		1,	1},
};


uint16 GetPropDesign(uint16 uiProp, int32 iPick)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasDesigns); ui++)
	{
		if (gasDesigns[ui].uiProp == uiProp)
		{
			iPick %= gasDesigns[ui].iMore + 1;
			return (iPick == 0) ? uiProp : (uint16)(gasDesigns[ui].uiFirst + (iPick - 1) * gasDesigns[ui].iCells);
		}
	}
	return uiProp;
}


//////////////////////////////////////////////////////////////////////////
//
// A ginkgo's or a cherry's roots don't break a planter, and nor do a box's.  The other trees are in the ground, in a square
// of earth.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetPlantHolder(uint16 uiProp)
{
	if (((uiProp >= PR_StreetGinkgoLush) && (uiProp <= PR_StreetCherryDead)) || ((uiProp >= PR_BoxShrubLush) && (uiProp <= PR_BoxShrubDead)))
	{
		return PR_Planter;
	}
	if ((uiProp >= PR_BedFlowersPink) && (uiProp <= PR_BedFlowersDead))
	{
		return PR_FlowerBed;
	}
	return ((uiProp >= PR_StreetPlaneLush) && (uiProp <= PR_StreetKareeDead)) ? PR_TreePit : PR_Max;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that a design is of, or the same game cell of it.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetPlainProp(uint16 uiProp)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gasDesigns); ui++)
	{
		if ((uiProp >= gasDesigns[ui].uiFirst) && (uiProp < gasDesigns[ui].uiFirst + gasDesigns[ui].iMore * gasDesigns[ui].iCells))
		{
			return (uint16)(gasDesigns[ui].uiProp + (uiProp - gasDesigns[ui].uiFirst) % gasDesigns[ui].iCells);
		}
	}
	return uiProp;
}


//////////////////////////////////////////////////////////////////////////
//
// What something looks like while it's broken, each of its designs in its own way.  Itself if there's nothing to be seen.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetBrokenProp(uint16 uiProp)
{
	switch (uiProp)
	{
	case PR_Television:			return PR_BrokenTelevision;
	case PR_Television2:		return PR_BrokenTelevision2;
	case PR_Television3:		return PR_BrokenTelevision3;
	case PR_TelevisionCrate:	return PR_BrokenTelevisionCrate;
	case PR_BigTelevision:		return PR_BrokenBigTelevision;
	case PR_StampingPress:		return PR_BrokenStampingPress;
	case PR_Lathe:				return PR_BrokenLathe;
	default:					return uiProp;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same of what only breaks when somebody breaks it.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetSmashedProp(uint16 uiProp) { return (uiProp == PR_TillCounter) ? (uint16)PR_SmashedTillCounter : uiProp; }


//////////////////////////////////////////////////////////////////////////
//
// How a bin looks when it wants emptying, or the prop itself if it isn't one.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetFullProp(uint16 uiProp)
{
	switch (uiProp)
	{
	case PR_Bin:			return PR_FullBin;
	case PR_Bin2:			return PR_FullBin2;
	case PR_Bin3:			return PR_FullBin3;
	case PR_ParkBin:		return PR_FullParkBin;
	case PR_StreetBins:		return PR_FullStreetBins;
	default:				return uiProp;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A prop's fine cells where they usually are, from the ground's bottom, in
// a game cell that it's by the north side of.  The mug has none.
//
//////////////////////////////////////////////////////////////////////////
void MakePropCells(uint16 uiProp, SFinePattern* pasLevels)
{
	uint16	uiShape;
	int32	i;

	for (i = 0; i < PROP_LEVELS; i++)
	{
		ClearPattern(&pasLevels[i]);
	}
	if (IsSign(uiProp))
	{
		//It hangs on the wall that's to the north of its game cell, and is lit on the other side.
		FillPattern(&pasLevels[0], 1, 0, 4, 7, 1, 7, FK_BacklitSignBox);
		FillPattern(&pasLevels[0], 2, 0, 5, 6, 1, 6, FK_NeonSign);
	}
	else if (IsVehicle(uiProp))
	{
		uiShape = IsOwnVehicle(uiProp) ? gasOwnVehicles[(uiProp - PR_PoliceCarNose) / 2].uiShape : GetVehicleProp(GetVehicleKind(uiProp), 0);
		MakeVehicleProp((uint16)(uiShape + (IsTail(uiProp) ? 1 : 0)), pasLevels);
	}
	else if (IsBoxed(uiProp))
	{
		MakeBoxedProp(uiProp, pasLevels);
	}
	else if (uiProp >= PR_CablesAcross)
	{
		MakeCrossingProp(uiProp, pasLevels);
	}
	else if (uiProp >= PR_Balcony)
	{
		MakeHungProp(uiProp, pasLevels);
	}
	else if (uiProp >= PR_TerminalDesk)
	{
		MakeIndoorProp(uiProp, pasLevels);
	}
	else if (uiProp >= PR_AirConditioner)
	{
		MakeRoofProp(uiProp, &pasLevels[0]);
	}
	else if (uiProp >= PR_Tree)
	{
		MakeYardProp(uiProp, pasLevels);
	}
	else
	{
		MakeStreetProp(uiProp, pasLevels);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropTable::Init(void)
{
	uint16	ui;

	masShapes.Init();
	for (ui = 0; ui < PR_Max; ui++)
	{
		Add(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropTable::Kill(void)
{
	masShapes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a prop's picture's file is called.
//
//////////////////////////////////////////////////////////////////////////
static void GetPropName(char* szDest, size uiSize, uint16 uiProp)
{
	if (IsOwnVehicle(uiProp))
	{
		snprintf(szDest, uiSize, "%s %s", gasOwnVehicles[(uiProp - PR_PoliceCarNose) / 2].szName, IsTail(uiProp) ? "tail" : "nose");
	}
	else if (IsSign(uiProp))
	{
		snprintf(szDest, uiSize, "sign %d", (int)(uiProp - PR_Sign + 1));
	}
	else if (uiProp >= PR_OtherColours)
	{
		snprintf(szDest, uiSize, "%s %d", gaszPropNames[GetVehicleInColour(uiProp, 0)], (int)(GetVehicleColour(uiProp) + 1));
	}
	else if (IsBoxed(uiProp))
	{
		GetBoxedName(szDest, uiSize, uiProp);
	}
	else
	{
		snprintf(szDest, uiSize, "%s", gaszPropNames[uiProp]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its cells as they're made, moved down so that the lowest is at the
// bottom, and where its corner is in each turn.
//
//////////////////////////////////////////////////////////////////////////
void CPropTable::Add(uint16 uiProp)
{
	SPropShape*			psShape;
	SFinePattern		asLevels[PROP_LEVELS];
	SInt32Vec3			sLow;
	SInt32Vec3			sHigh;
	uint8				uiTurn;
	int32				x;
	int32				y;
	int32				z;

	psShape = masShapes.Add();
	memset(psShape, 0, sizeof(SPropShape));
	GetPropName(psShape->szName, sizeof(psShape->szName), uiProp);

	MakePropCells(uiProp, asLevels);
	sLow.Init(PATTERN_SIZE, PATTERN_SIZE, PROP_LEVELS * PATTERN_SIZE);
	sHigh.Init(0, 0, 0);
	for (z = 0; z < PROP_LEVELS * PATTERN_SIZE; z++)
	{
		for (y = 0; y < PATTERN_SIZE; y++)
		{
			for (x = 0; x < PATTERN_SIZE; x++)
			{
				if (GetLevelsKind(asLevels, x, y, z) != FK_Air)
				{
					sLow.Init(Lesser(sLow.x, x), Lesser(sLow.y, y), Lesser(sLow.z, z));
					sHigh.Init(Greater(sHigh.x, x + 1), Greater(sHigh.y, y + 1), Greater(sHigh.z, z + 1));
				}
			}
		}
	}
	if (sHigh.z == 0)
	{
		sLow.Init(0, 0, 0);
		sHigh.Init(1, 1, 1);
	}

	psShape->iHomeHeight = sLow.z;
	psShape->iHeight = sHigh.z - sLow.z;
	psShape->iLevels = (sHigh.z - sLow.z + PATTERN_SIZE - 1) >> PATTERN_SHIFT;
	for (z = sLow.z; z < sHigh.z; z++)
	{
		for (y = 0; y < PATTERN_SIZE; y++)
		{
			for (x = 0; x < PATTERN_SIZE; x++)
			{
				psShape->asCells[(z - sLow.z) >> PATTERN_SHIFT].auiKinds[GetFineIndex(x, y, (z - sLow.z) & (PATTERN_SIZE - 1))] = GetLevelsKind(asLevels, x, y, z);
			}
		}
	}

	//Each turn takes the north side to the next: along it stays along it, and in from it in from it.
	psShape->asHomes[CS_North].Init(sLow.x, sLow.y);
	psShape->asHomes[CS_East].Init(PATTERN_SIZE - sHigh.y, sLow.x);
	psShape->asHomes[CS_South].Init(PATTERN_SIZE - sHigh.x, PATTERN_SIZE - sHigh.y);
	psShape->asHomes[CS_West].Init(sLow.y, PATTERN_SIZE - sHigh.x);
	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		psShape->asSizes[uiTurn].Init(((uiTurn & 1) == 0) ? sHigh.x - sLow.x : sHigh.y - sLow.y, ((uiTurn & 1) == 0) ? sHigh.y - sLow.y : sHigh.x - sLow.x);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SPropShape* CPropTable::Get(uint16 uiProp) { return masShapes.Get(uiProp); }
size CPropTable::NumProps(void) const { return masShapes.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// The kind of a prop's fine cell, from its corner once it's turned.  Air
// anywhere else.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPropTable::GetKind(uint16 uiProp, uint8 uiTurn, int32 x, int32 y, int32 z)
{
	SPropShape*	psShape;

	psShape = masShapes.Get(uiProp);
	if ((x < 0) || (y < 0) || (z < 0) || (x >= psShape->asSizes[uiTurn].x) || (y >= psShape->asSizes[uiTurn].y) || (z >= psShape->iLevels * PATTERN_SIZE))
	{
		return FK_Air;
	}
	return GetTurnedKind(&psShape->asCells[z >> PATTERN_SHIFT], uiTurn, psShape->asHomes[uiTurn].x + x, psShape->asHomes[uiTurn].y + y, z & (PATTERN_SIZE - 1));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPropTable::Find(const char* szName, uint16* puiProp)
{
	uint16	ui;

	for (ui = 0; ui < NumProps(); ui++)
	{
		if (StringCompare(Get(ui)->szName, szName) == 0)
		{
			*puiProp = ui;
			return true;
		}
	}
	return false;
}

