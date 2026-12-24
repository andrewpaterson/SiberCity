/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BuildingPatterns.h"


#define WINDOW_SILL_Z		6		//Of a storey's lower level, and
#define WINDOW_HEAD_Z		3		//of its upper one: 1.1 m of window.
#define DOOR_HEAD_Z			3


const SBuildingStyle	gasBuildingStyles[BUILDING_STYLES] =
{
	{"concrete slab",	FK_Concrete,				FK_WindowFrame,		FK_GlassPane,		WS_Ribbon,	FK_Carpet,			FK_RoofGravel,		FK_CopingStone},
	{"glass tower",		FK_MirroredGlass,			FK_SteelGirder,		FK_MirroredGlass,	WS_Curtain,	FK_Carpet,			FK_RoofGravel,		FK_SteelGirder},
	{"rusted sheet",	FK_RustedCorrugatedSteel,	FK_WindowFrame,		FK_GlassPane,		WS_Single,	FK_FloorTile,		FK_RoofingFelt,		FK_CopingStone},
	{"riveted panels",	FK_RivetedPlate,			FK_WindowFrame,		FK_GlassPane,		WS_Single,	FK_WoodenFloor,		FK_RoofingFelt,		FK_CopingStone},
	{"panel block",		FK_CinderBlock,				FK_WindowFrame,		FK_GlassPane,		WS_Single,	FK_FloorTile,		FK_RoofingFelt,		FK_Concrete},
	{"glazed tile",		FK_GlazedTile,				FK_WindowFrame,		FK_GlassPane,		WS_Ribbon,	FK_FloorTile,		FK_RoofingFelt,		FK_GlazedTile},
	{"sheet steel",		FK_CorrugatedSteel,			FK_SteelGirder,		FK_WiredGlass,		WS_Slot,	FK_Concrete,		FK_CorrugatedSteel,	FK_SteelGirder},
	{"armoured hall",	FK_RivetedPlate,			FK_VentGrille,		FK_GlassBlock,		WS_Slot,	FK_RaisedFloorTile,	FK_RoofGravel,		FK_RivetedPlate},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeWindow(SFinePattern* psPattern, const SBuildingStyle* psStyle, ECitySide eSide, bool bUpper, EWallFront eFront)
{
	uint16	uiGlass;
	int32	iBottom;
	int32	iTop;

	uiGlass = (eFront == WF_Lit) ? FK_LitGlassPane : ((eFront == WF_Blind) ? FK_BlindLitGlassPane : psStyle->uiGlass);
	iBottom = bUpper ? 0 : WINDOW_SILL_Z;
	iTop = bUpper ? WINDOW_HEAD_Z : PATTERN_SIZE;
	if ((eFront == WF_Fan) && (psStyle->eWindow != WS_Curtain) && (psStyle->eWindow != WS_None))
	{
		FillSide(psPattern, eSide, 1, 7, 0, 1, bUpper ? 0 : 5, iTop, FK_MachineRoomAirConditioner);
		FillSide(psPattern, eSide, 2, 6, 0, 1, bUpper ? 0 : 6, bUpper ? 2 : PATTERN_SIZE, FK_VentGrille);
		return;
	}
	if ((eFront == WF_Pipe) && (psStyle->eWindow != WS_Curtain))
	{
		FillSide(psPattern, eSide, 2, 5, 0, 1, 0, PATTERN_SIZE, FK_SteamPipe);
		return;
	}
	switch (psStyle->eWindow)
	{
	case WS_Single:
		FillSide(psPattern, eSide, 1, 7, 0, 1, iBottom, iTop, psStyle->uiFrame);
		FillSide(psPattern, eSide, 2, 6, 0, 1, iBottom + (bUpper ? 0 : 1), iTop - (bUpper ? 1 : 0), uiGlass);
		break;
	case WS_Ribbon:
		FillSide(psPattern, eSide, 0, 8, 0, 1, iBottom, iTop, psStyle->uiFrame);
		FillSide(psPattern, eSide, 1, 8, 0, 1, iBottom + (bUpper ? 0 : 1), iTop - (bUpper ? 1 : 0), uiGlass);
		break;
	case WS_Curtain:
		FillSide(psPattern, eSide, 0, 8, 0, 1, bUpper ? 0 : 2, PATTERN_SIZE, uiGlass);
		FillSide(psPattern, eSide, 0, 1, 0, 1, 0, PATTERN_SIZE, psStyle->uiFrame);
		FillSide(psPattern, eSide, 0, 8, 0, 1, 0, bUpper ? 0 : 2, psStyle->uiFrame);
		break;
	case WS_Slot:
		if (bUpper)
		{
			FillSide(psPattern, eSide, 1, 7, 0, 1, 2, 5, uiGlass);
			FillSide(psPattern, eSide, 1, 7, 0, 1, 1, 2, psStyle->uiFrame);
		}
		break;
	default:
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The ground storey's way in, or its front, over the wall that's there.
//
//////////////////////////////////////////////////////////////////////////
void MakeOpening(SFinePattern* psPattern, EWallOpening eOpening, ECitySide eSide, bool bUpper, EWallFront eFront)
{
	int32	iBottom;

	iBottom = bUpper ? 0 : FLOOR_SURFACE_Z + 1;
	switch (eOpening)
	{
	case WO_Door:
		FillSide(psPattern, eSide, 1, 7, 0, 1, iBottom, bUpper ? DOOR_HEAD_Z + 1 : PATTERN_SIZE, FK_SteelGirder);
		FillSide(psPattern, eSide, 2, 6, 0, 1, iBottom, bUpper ? DOOR_HEAD_Z : PATTERN_SIZE, FK_Door);
		if (bUpper)
		{
			FillSide(psPattern, eSide, 2, 6, 0, 1, 5, 6, FK_FluorescentTube);
		}
		else
		{
			FillSide(psPattern, eSide, 7, 8, 0, 1, 5, 6, FK_KeypadLock);
		}
		break;
	case WO_Shop:
		FillSide(psPattern, eSide, 0, 8, 0, 1, iBottom, bUpper ? 3 : PATTERN_SIZE, FK_SteelGirder);
		if (eFront != WF_Lit)
		{
			FillSide(psPattern, eSide, 1, 7, 0, 1, iBottom, bUpper ? 2 : PATTERN_SIZE, FK_RollerShutter);
			break;
		}
		FillSide(psPattern, eSide, 1, 7, 0, 1, bUpper ? 0 : 4, bUpper ? 2 : PATTERN_SIZE, FK_CyanLitGlassPane);
		if (bUpper)
		{
			FillSide(psPattern, eSide, 1, 7, 0, 1, 4, 7, FK_BacklitSignBox);
			FillSide(psPattern, eSide, 2, 6, 0, 1, 5, 6, FK_NeonSign);
		}
		break;
	case WO_Shutter:
		FillSide(psPattern, eSide, 0, 8, 0, 1, iBottom, bUpper ? 5 : PATTERN_SIZE, FK_RollerShutter);
		if (bUpper)
		{
			FillSide(psPattern, eSide, 0, 8, 0, 1, 5, 6, FK_SteelGirder);
		}
		break;
	default:
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Something on the floor of a storey, clear of the walls.
//
//////////////////////////////////////////////////////////////////////////
void MakeIndoorThing(SFinePattern* psPattern, uint8 uiThing, bool bUpper)
{
	if (uiThing == IT_Column)
	{
		FillPattern(psPattern, 3, 3, bUpper ? 0 : 2, 5, 5, PATTERN_SIZE, FK_ConcreteColumn);
		return;
	}
	if (bUpper)
	{
		if ((uiThing == IT_Mainframe) || (uiThing == IT_TapeDrive))
		{
			FillPattern(psPattern, 1, 3, 0, 7, 6, 1, FK_MainframeCabinet);
		}
		return;
	}
	switch (uiThing)
	{
	case IT_Desk:
		FillPattern(psPattern, 1, 2, 4, 7, 5, 5, FK_Desk);
		FillPattern(psPattern, 1, 2, 2, 2, 5, 4, FK_FilingCabinet);
		FillPattern(psPattern, 6, 2, 2, 7, 5, 4, FK_Desk);
		FillPattern(psPattern, 3, 2, 5, 5, 3, 7, FK_ComputerTerminalDisplay);
		FillPattern(psPattern, 3, 3, 5, 5, 4, 6, FK_Keyboard);
		FillPattern(psPattern, 3, 6, 2, 5, 7, 4, FK_SwivelChair);
		break;
	case IT_Mainframe:
		FillPattern(psPattern, 1, 3, 2, 7, 6, 8, FK_MainframeCabinet);
		FillPattern(psPattern, 2, 5, 5, 6, 6, 7, FK_FrontPanelWithToggleSwitches);
		FillPattern(psPattern, 2, 5, 7, 6, 6, 8, FK_IndicatorLamp);
		break;
	case IT_TapeDrive:
		FillPattern(psPattern, 1, 3, 2, 7, 6, 8, FK_MainframeCabinet);
		FillPattern(psPattern, 1, 5, 5, 4, 6, 8, FK_ReelToReelTapeDrive);
		FillPattern(psPattern, 4, 5, 5, 7, 6, 8, FK_ReelToReelTapeDrive);
		FillPattern(psPattern, 1, 5, 3, 7, 6, 4, FK_DiskPackDrive);
		break;
	case IT_Shelf:
		FillPattern(psPattern, 0, 3, 2, 8, 5, 7, FK_Shelf);
		break;
	case IT_Bunk:
		FillPattern(psPattern, 1, 1, 2, 7, 4, 4, FK_Bunk);
		FillPattern(psPattern, 1, 1, 6, 7, 4, 7, FK_Bunk);
		FillPattern(psPattern, 1, 5, 2, 3, 7, 6, FK_Locker);
		break;
	case IT_Machine:
		FillPattern(psPattern, 1, 1, 2, 7, 7, 5, FK_Generator);
		FillPattern(psPattern, 2, 2, 5, 4, 4, 8, FK_CoolingPipe);
		FillPattern(psPattern, 5, 6, 5, 7, 7, 6, FK_FrontPanelWithToggleSwitches);
		break;
	case IT_Bench:
		FillPattern(psPattern, 1, 2, 2, 7, 4, 4, FK_Bench);
		break;
	case IT_Crate:
		FillPattern(psPattern, 1, 1, 2, 5, 5, 6, FK_CardboardBox);
		FillPattern(psPattern, 4, 4, 2, 7, 7, 4, FK_CardboardBox);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeStorey(SBuildingFeatures* psFeatures, SFinePattern* psPattern)
{
	const SBuildingStyle*	psStyle;
	ECitySide				eSide;
	bool					bUpper;
	int32					iSide;
	int32					iMask;

	psStyle = &gasBuildingStyles[psFeatures->uiStyle];
	bUpper = psFeatures->uiUpper != 0;
	if (!bUpper)
	{
		FillPattern(psPattern, 0, 0, 0, 8, 8, FLOOR_SURFACE_Z, FK_FloorSlab);
		FillPattern(psPattern, 0, 0, FLOOR_SURFACE_Z, 8, 8, FLOOR_SURFACE_Z + 1, psStyle->uiFloor);
	}
	MakeIndoorThing(psPattern, psFeatures->uiThing, bUpper);

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiWalls & (1 << iSide)) != 0)
		{
			FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, 0, PATTERN_SIZE, psStyle->uiWall);
			if (!bUpper)
			{
				//The edge of the floor, a steel band round the building at every storey.
				FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, 0, FLOOR_SURFACE_Z, FK_SteelGirder);
			}
		}
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		iMask = 1 << iSide;
		eSide = (ECitySide)iSide;
		if (((psFeatures->uiWalls & iMask) == 0) || ((psFeatures->uiBlank & iMask) != 0))
		{
			continue;
		}
		if ((psFeatures->uiOpening != WO_Window) && (iSide == psFeatures->uiSide))
		{
			MakeOpening(psPattern, (EWallOpening)psFeatures->uiOpening, eSide, bUpper, (EWallFront)psFeatures->uiFront);
		}
		else
		{
			MakeWindow(psPattern, psStyle, eSide, bUpper, (EWallFront)psFeatures->uiFront);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeRoof(SBuildingFeatures* psFeatures, SFinePattern* psPattern)
{
	const SBuildingStyle*	psStyle;
	ECitySide				eSide;
	int32					iSide;
	int32					iHigh;

	psStyle = &gasBuildingStyles[psFeatures->uiStyle];
	eSide = (ECitySide)psFeatures->uiSide;
	FillPattern(psPattern, 0, 0, 0, 8, 8, 1, FK_FloorSlab);
	FillPattern(psPattern, 0, 0, 1, 8, 8, 2, psStyle->uiRoof);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiWalls & (1 << iSide)) != 0)
		{
			iHigh = (psFeatures->uiFront != 0) ? 2 : 4;
			FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, 0, iHigh, psStyle->uiWall);
			FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, iHigh, iHigh + 1, psStyle->uiParapet);
			if (psFeatures->uiFront != 0)
			{
				FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, iHigh + 1, 7, FK_ChainLinkFence);
			}
		}
	}

	switch (psFeatures->uiThing)
	{
	case RT_AirConditioner:
		FillPattern(psPattern, 1, 1, 2, 7, 7, 7, FK_MachineRoomAirConditioner);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			FillSide(psPattern, (ECitySide)iSide, 2, 6, 1, 2, 3, 4, FK_VentGrille);
			FillSide(psPattern, (ECitySide)iSide, 2, 6, 1, 2, 5, 6, FK_VentGrille);
		}
		FillPattern(psPattern, 3, 3, 6, 5, 5, 7, FK_VentGrille);
		break;
	case RT_Vent:
		FillPattern(psPattern, 3, 3, 2, 5, 5, 6, FK_CoolingPipe);
		FillPattern(psPattern, 2, 2, 6, 6, 6, 7, FK_SmogVent);
		break;
	case RT_Antenna:
		FillPattern(psPattern, 2, 2, 2, 6, 6, 3, FK_Concrete);
		FillPattern(psPattern, 3, 3, 3, 5, 5, 7, FK_RadioAntenna);
		FillPattern(psPattern, 3, 3, 7, 4, 4, 8, FK_WarningBeacon);
		break;
	case RT_Dish:
		FillPattern(psPattern, 3, 3, 2, 5, 5, 4, FK_SteelGirder);
		FillSide(psPattern, CS_South, 1, 7, 2, 3, 4, 8, FK_MicrowaveDish);
		FillSide(psPattern, CS_South, 3, 5, 1, 2, 5, 7, FK_MicrowaveDish);
		break;
	case RT_Billboard:
		FillSide(psPattern, eSide, 1, 2, 2, 3, 2, 8, FK_SteelGirder);
		FillSide(psPattern, eSide, 6, 7, 2, 3, 2, 8, FK_SteelGirder);
		FillSide(psPattern, eSide, 0, 8, 1, 2, 4, 8, FK_RooftopBillboard);
		break;
	case RT_Skylight:
		FillPattern(psPattern, 1, 1, 2, 7, 7, 3, FK_SteelGirder);
		FillPattern(psPattern, 2, 2, 3, 6, 6, 4, FK_WiredGlass);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A flight goes up a fine cell for each it goes along, 16 in two game
// cells, so its last step is level with the floor above.  There's no slab
// where the flight below comes up.
//
//////////////////////////////////////////////////////////////////////////
void MakeStair(SBuildingFeatures* psFeatures, SFinePattern* psPattern)
{
	ECitySide	eSide;
	int32		iStep;
	int32		iFirst;
	int32		iHigh;

	eSide = (ECitySide)psFeatures->uiSide;
	if ((psFeatures->uiUpper == 0) && (psFeatures->uiBottom != 0))
	{
		FillPattern(psPattern, 0, 0, 0, 8, 8, FLOOR_SURFACE_Z, FK_FloorSlab);
		FillPattern(psPattern, 0, 0, FLOOR_SURFACE_Z, 8, 8, FLOOR_SURFACE_Z + 1, FK_Concrete);
	}

	if (psFeatures->uiPart == BP_StairWell)
	{
		if (psFeatures->uiUpper == 0)
		{
			FillSide(psPattern, eSide, 0, 8, 0, 1, 1, 6, FK_Railing);
		}
		return;
	}

	iFirst = (psFeatures->uiPart == BP_StairHead) ? PATTERN_SIZE : 0;
	for (iStep = 0; iStep < PATTERN_SIZE; iStep++)
	{
		iHigh = FLOOR_SURFACE_Z + 1 + iFirst + iStep - ((psFeatures->uiUpper != 0) ? PATTERN_SIZE : 0);
		if ((iHigh >= 0) && (iHigh < PATTERN_SIZE))
		{
			FillSide(psPattern, eSide, 0, 8, iStep, iStep + 1, iHigh, iHigh + 1, FK_StairStep);
		}
		if ((iHigh >= 1) && (iHigh <= PATTERN_SIZE))
		{
			FillSide(psPattern, eSide, 0, 8, iStep, iStep + 1, iHigh - 1, iHigh, FK_Concrete);
		}
	}

	//The last steps of the flight below, which come up through this floor.
	if ((psFeatures->uiPart == BP_StairHead) && (psFeatures->uiUpper == 0) && (psFeatures->uiBottom == 0))
	{
		FillSide(psPattern, eSide, 0, 8, 6, 7, 0, 1, FK_StairStep);
		FillSide(psPattern, eSide, 0, 8, 7, 8, 0, 1, FK_Concrete);
		FillSide(psPattern, eSide, 0, 8, 7, 8, 1, 2, FK_StairStep);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeLift(SBuildingFeatures* psFeatures, SFinePattern* psPattern)
{
	ECitySide	eSide;
	bool		bUpper;
	int32		iSide;

	eSide = (ECitySide)psFeatures->uiSide;
	bUpper = psFeatures->uiUpper != 0;
	if (!bUpper && (psFeatures->uiBottom != 0))
	{
		FillPattern(psPattern, 0, 0, 0, 8, 8, 1, FK_FloorSlab);
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, 0, PATTERN_SIZE, FK_Concrete);
	}
	FillSide(psPattern, eSide, 2, 6, 0, 1, bUpper ? 0 : 2, bUpper ? 3 : PATTERN_SIZE, FK_LiftDoor);
	if (!bUpper)
	{
		FillSide(psPattern, eSide, 7, 8, 0, 1, 5, 7, FK_LiftCallPanel);
	}
}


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
//
//////////////////////////////////////////////////////////////////////////
void MakeYard(SBuildingFeatures* psFeatures, SFinePattern* psPattern)
{
	static const uint16	auiGrounds[] = {FK_Earth, FK_Grass, FK_PavingSlab, FK_Concrete, FK_Asphalt, FK_Gravel};
	ECitySide			eSide;
	int32				iSide;

	eSide = (ECitySide)psFeatures->uiSide;
	if (psFeatures->uiUpper != 0)
	{
		//Only a tree is more than a level high.
		FillRound(psPattern, 0, 3, 58, FK_Leaves);
		FillRound(psPattern, 3, 4, 50, FK_Leaves);
		FillRound(psPattern, 4, 5, 34, FK_Leaves);
		FillRound(psPattern, 5, 6, 18, FK_Leaves);
		return;
	}

	FillPattern(psPattern, 0, 0, 0, 8, 8, 1, FK_Earth);
	FillPattern(psPattern, 0, 0, 1, 8, 8, 2, auiGrounds[psFeatures->uiYard]);
	switch (psFeatures->uiThing)
	{
	case YT_Tree:
		FillPattern(psPattern, 3, 3, 2, 5, 5, 8, FK_TreeTrunk);
		FillRound(psPattern, 6, 7, 18, FK_Leaves);
		FillRound(psPattern, 7, 8, 34, FK_Leaves);
		FillPattern(psPattern, 3, 3, 6, 5, 5, 7, FK_TreeTrunk);
		break;
	case YT_Bench:
		FillSide(psPattern, eSide, 1, 7, 2, 4, 3, 4, FK_Bench);
		FillSide(psPattern, eSide, 1, 7, 4, 5, 3, 6, FK_Bench);
		FillSide(psPattern, eSide, 1, 2, 2, 5, 2, 3, FK_SteelGirder);
		FillSide(psPattern, eSide, 6, 7, 2, 5, 2, 3, FK_SteelGirder);
		break;
	case YT_CarNose:
		FillSide(psPattern, eSide, 0, 8, 0, 8, 3, 5, FK_CarBody);
		FillSide(psPattern, eSide, 1, 7, 4, 8, 5, 7, FK_Windscreen);
		FillSide(psPattern, eSide, 1, 7, 5, 8, 7, 8, FK_CarBody);
		FillSide(psPattern, eSide, 0, 1, 2, 4, 2, 4, FK_Wheel);
		FillSide(psPattern, eSide, 7, 8, 2, 4, 2, 4, FK_Wheel);
		FillSide(psPattern, eSide, 1, 2, 0, 1, 4, 5, FK_Headlight);
		FillSide(psPattern, eSide, 6, 7, 0, 1, 4, 5, FK_Headlight);
		break;
	case YT_CarTail:
		FillSide(psPattern, eSide, 0, 8, 0, 8, 3, 5, FK_CarBody);
		FillSide(psPattern, eSide, 1, 7, 2, 8, 5, 7, FK_Windscreen);
		FillSide(psPattern, eSide, 1, 7, 3, 8, 7, 8, FK_CarBody);
		FillSide(psPattern, eSide, 0, 1, 3, 5, 2, 4, FK_Wheel);
		FillSide(psPattern, eSide, 7, 8, 3, 5, 2, 4, FK_Wheel);
		FillSide(psPattern, eSide, 1, 2, 0, 1, 4, 5, FK_TailLight);
		FillSide(psPattern, eSide, 6, 7, 0, 1, 4, 5, FK_TailLight);
		break;
	case YT_BayLine:
		FillSide(psPattern, eSide, 0, 8, 0, 1, 1, 2, FK_PaintedRoadLine);
		break;
	case YT_Weeds:
		FillPattern(psPattern, 1, 2, 2, 3, 4, 4, FK_Weed);
		FillPattern(psPattern, 5, 5, 2, 7, 6, 3, FK_Weed);
		FillPattern(psPattern, 4, 1, 1, 7, 3, 2, FK_Moss);
		break;
	case YT_Rubbish:
		FillPattern(psPattern, 1, 1, 2, 5, 4, 3, FK_Rubbish);
		FillPattern(psPattern, 2, 1, 3, 4, 3, 4, FK_CardboardBox);
		FillPattern(psPattern, 5, 5, 2, 7, 7, 3, FK_NewspaperPile);
		break;
	case YT_Drum:
		FillPattern(psPattern, 3, 3, 2, 5, 5, 6, FK_FireInAnOilDrum);
		break;
	}

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiWalls & (1 << iSide)) != 0)
		{
			FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, 2, 8, FK_ChainLinkFence);
			FillSide(psPattern, (ECitySide)iSide, 0, 1, 0, 1, 2, 8, FK_Pole);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeBuildingPattern(SBuildingFeatures* psFeatures, SFinePattern* psPattern)
{
	ClearPattern(psPattern);
	switch (psFeatures->uiPart)
	{
	case BP_Storey:
		MakeStorey(psFeatures, psPattern);
		break;
	case BP_Roof:
		MakeRoof(psFeatures, psPattern);
		break;
	case BP_StairFoot:
	case BP_StairHead:
	case BP_StairWell:
		MakeStair(psFeatures, psPattern);
		break;
	case BP_Lift:
		MakeLift(psFeatures, psPattern);
		break;
	case BP_Yard:
		MakeYard(psFeatures, psPattern);
		break;
	}
}

