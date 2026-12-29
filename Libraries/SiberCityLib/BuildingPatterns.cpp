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
#include "TableRows.h"
#include "BuildingPatterns.h"


#define WINDOW_SILL_Z		6		//Of a storey's lower level, and
#define WINDOW_HEAD_Z		3		//of its upper one: 1.1 m of window.
#define DOOR_HEAD_Z			3


static const uint16	gauiFinishKinds[IF_Max] = {FK_InsidePlaster, FK_InsidePanel, FK_InsideTile, FK_InsideConcrete, FK_InsideSheet, FK_InsidePartition, FK_InsideNeon};
static const uint16	gauiFloorKinds[IL_Max] = {FK_Air, FK_Carpet, FK_FloorTile, FK_BareFloor, FK_PatternedCarpet, FK_Lino, FK_RaisedFloorTile, FK_TreadPlate, FK_LitFloor};


const SBuildingStyle	gasBuildingStyles[BS_Max] =
{
	{"concrete slab",	FK_Concrete,				FK_WindowFrame,		FK_GlassPane,		WS_Ribbon,	FK_Carpet,			FK_RoofGravel,		FK_CopingStone,	FK_InsidePlaster},
	{"glass tower",		FK_MirroredGlass,			FK_SteelGirder,		FK_MirroredGlass,	WS_Curtain,	FK_Carpet,			FK_RoofGravel,		FK_SteelGirder,	FK_InsidePlaster},
	{"rusted sheet",	FK_RustedCorrugatedSteel,	FK_WindowFrame,		FK_GlassPane,		WS_Single,	FK_FloorTile,		FK_RoofingFelt,		FK_CopingStone,	FK_InsideSheet},
	{"riveted panels",	FK_RivetedPlate,			FK_WindowFrame,		FK_GlassPane,		WS_Single,	FK_BareFloor,		FK_RoofingFelt,		FK_CopingStone,	FK_InsidePlaster},
	{"panel block",		FK_CinderBlock,				FK_WindowFrame,		FK_GlassPane,		WS_Single,	FK_FloorTile,		FK_RoofingFelt,		FK_Concrete,	FK_InsidePlaster},
	{"glazed tile",		FK_GlazedTile,				FK_WindowFrame,		FK_GlassPane,		WS_Ribbon,	FK_FloorTile,		FK_RoofingFelt,		FK_GlazedTile,	FK_InsidePlaster},
	{"sheet steel",		FK_CorrugatedSteel,			FK_SteelGirder,		FK_WiredGlass,		WS_Slot,	FK_Concrete,		FK_CorrugatedSteel,	FK_SteelGirder,	FK_InsideSheet},
	{"armoured hall",	FK_RivetedPlate,			FK_VentGrille,		FK_GlassBlock,		WS_Slot,	FK_RaisedFloorTile,	FK_RoofGravel,		FK_RivetedPlate,	FK_InsideSheet},
	{"capsule shell",	FK_CapsuleShell,			FK_WindowFrame,		FK_GlassPane,		WS_Single,	FK_FloorTile,		FK_CapsuleShell,	FK_CapsuleShell,	FK_InsidePlaster},
	{"ribbed concrete",	FK_RibbedConcrete,			FK_WindowFrame,		FK_GlassPane,		WS_Ribbon,	FK_FloorTile,		FK_RoofGravel,		FK_RibbedConcrete,	FK_InsideConcrete},
	{"patched sheet",	FK_PatchedSheet,			FK_WindowFrame,		FK_GlassPane,		WS_Single,	FK_TreadPlate,		FK_CorrugatedSteel,	FK_SteelGirder,	FK_InsideSheet},
	{"works panels",	FK_WorksPanel,				FK_SteelGirder,		FK_WiredGlass,		WS_Curtain,	FK_Concrete,		FK_CorrugatedSteel,	FK_SteelGirder,	FK_InsideSheet},
	{"container wall",	FK_ContainerWall,			FK_WindowFrame,		FK_GlassPane,		WS_Single,	FK_TreadPlate,		FK_TinRoof,			FK_SteelGirder,	FK_InsideSheet},
	{"welded plate",	FK_WeldedPlate,				FK_WindowFrame,		FK_GlassPane,		WS_Single,	FK_TreadPlate,		FK_TinRoof,			FK_SteelGirder,	FK_InsideSheet},
	{"old capsule",		FK_OldCapsule,				FK_WindowFrame,		FK_GlassPane,		WS_Single,	FK_Lino,			FK_TinRoof,			FK_OldCapsule,	FK_InsidePanel},
};


//////////////////////////////////////////////////////////////////////////
//
// What a building's layout has on a wall in place of its style's window.
//
//////////////////////////////////////////////////////////////////////////
static void MakeWallPiece(SFinePattern* psPattern, const SBuildingStyle* psStyle, ECitySide eSide, bool bUpper, EWallFront eFront, uint16 uiGlass)
{
	int32	iBottom;
	int32	iTop;

	iBottom = bUpper ? 0 : WINDOW_SILL_Z;
	iTop = bUpper ? WINDOW_HEAD_Z : PATTERN_SIZE;
	switch (eFront)
	{
	case WF_Vents:
		FillSide(psPattern, eSide, 1, 7, 0, 1, bUpper ? 3 : 4, bUpper ? 5 : 6, FK_VentGrille);
		FillSide(psPattern, eSide, 1, 7, 0, 1, bUpper ? 0 : 7, bUpper ? 2 : PATTERN_SIZE, FK_VentGrille);
		break;
	case WF_Cables:
		FillSide(psPattern, eSide, 3, 6, 0, 1, bUpper ? 0 : 1, PATTERN_SIZE, FK_CableBundle);
		if (!bUpper)
		{
			FillSide(psPattern, eSide, 2, 7, 0, 1, 3, 6, FK_JunctionBox);
		}
		break;
	case WF_Hatch:
		if (!bUpper)
		{
			FillSide(psPattern, eSide, 1, 7, 0, 1, 2, PATTERN_SIZE, FK_SteelGirder);
			FillSide(psPattern, eSide, 2, 6, 0, 1, 3, PATTERN_SIZE, FK_ServiceHatch);
		}
		else
		{
			FillSide(psPattern, eSide, 1, 7, 0, 1, 0, 2, FK_SteelGirder);
			FillSide(psPattern, eSide, 2, 6, 0, 1, 0, 1, FK_ServiceHatch);
		}
		break;
	case WF_Boarded:
		FillSide(psPattern, eSide, 1, 7, 0, 1, iBottom, iTop, psStyle->uiFrame);
		FillSide(psPattern, eSide, 2, 6, 0, 1, iBottom + (bUpper ? 0 : 1), iTop - (bUpper ? 1 : 0), FK_BoardedWindow);
		break;
	case WF_Small:
	case WF_SmallLit:
		if (bUpper)
		{
			FillSide(psPattern, eSide, 2, 6, 0, 1, 0, 4, psStyle->uiFrame);
			FillSide(psPattern, eSide, 3, 5, 0, 1, 1, 3, uiGlass);
		}
		break;
	case WF_Pair:
	case WF_PairLit:
		FillSide(psPattern, eSide, 0, 8, 0, 1, iBottom, iTop, psStyle->uiFrame);
		FillSide(psPattern, eSide, 1, 3, 0, 1, iBottom + (bUpper ? 0 : 1), iTop - (bUpper ? 1 : 0), uiGlass);
		FillSide(psPattern, eSide, 5, 7, 0, 1, iBottom + (bUpper ? 0 : 1), iTop - (bUpper ? 1 : 0), uiGlass);
		break;
	case WF_Tall:
	case WF_TallLit:
		FillSide(psPattern, eSide, 2, 6, 0, 1, bUpper ? 0 : 2, bUpper ? 6 : PATTERN_SIZE, psStyle->uiFrame);
		FillSide(psPattern, eSide, 3, 5, 0, 1, bUpper ? 0 : 3, bUpper ? 5 : PATTERN_SIZE, uiGlass);
		break;
	default:
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a light behind its window.
//
//////////////////////////////////////////////////////////////////////////
bool IsLitFront(uint8 uiFront)
{
	return (uiFront == WF_Lit) || (uiFront == WF_Blind) || (uiFront == WF_SmallLit) || (uiFront == WF_PairLit) || (uiFront == WF_TallLit);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWindow(SFinePattern* psPattern, const SBuildingStyle* psStyle, ECitySide eSide, bool bUpper, EWallFront eFront)
{
	uint16	uiGlass;
	int32	iBottom;
	int32	iTop;

	uiGlass = (eFront == WF_Blind) ? (uint16)FK_BlindLitGlassPane : (IsLitFront((uint8)eFront) ? (uint16)FK_LitGlassPane : psStyle->uiGlass);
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
	if (IsWallPiece(eFront) && (psStyle->eWindow != WS_Curtain))
	{
		MakeWallPiece(psPattern, psStyle, eSide, bUpper, eFront, uiGlass);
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
//
//
//////////////////////////////////////////////////////////////////////////
bool IsDoorOpening(uint8 uiOpening) { return (uiOpening == WO_Door) || (uiOpening == WO_DoubleDoor); }


//////////////////////////////////////////////////////////////////////////
//
// The ground storey's way in, or its front, over the wall that's there.
//
//////////////////////////////////////////////////////////////////////////
static void MakeOpening(SFinePattern* psPattern, EWallOpening eOpening, ECitySide eSide, bool bUpper, EWallFront eFront)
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
	case WO_DoubleDoor:
		FillSide(psPattern, eSide, 0, 8, 0, 1, iBottom, bUpper ? DOOR_HEAD_Z + 1 : PATTERN_SIZE, FK_SteelGirder);
		FillSide(psPattern, eSide, 1, 7, 0, 1, iBottom, bUpper ? DOOR_HEAD_Z : PATTERN_SIZE, (eFront == WF_Lit) ? FK_GlassDoor : FK_Door);
		if (bUpper)
		{
			FillSide(psPattern, eSide, 1, 7, 0, 1, 5, 6, FK_FluorescentTube);
		}
		else
		{
			FillSide(psPattern, eSide, 7, 8, 0, 1, 5, 6, FK_KeypadLock);
		}
		break;
	case WO_Shop:
		FillSide(psPattern, eSide, 0, 8, 0, 1, iBottom, bUpper ? 3 : PATTERN_SIZE, FK_SteelGirder);
		if (!IsLitFront((uint8)eFront))
		{
			FillSide(psPattern, eSide, 1, 7, 0, 1, iBottom, bUpper ? 2 : PATTERN_SIZE, FK_RollerShutter);
			break;
		}
		FillSide(psPattern, eSide, 1, 7, 0, 1, bUpper ? 0 : 4, bUpper ? 2 : PATTERN_SIZE, (eFront == WF_Lit) ? FK_CyanLitGlassPane : FK_LitGlassPane);
		break;
	case WO_Shutter:
		FillSide(psPattern, eSide, 0, 8, 0, 1, iBottom, bUpper ? 5 : PATTERN_SIZE, (eFront == WF_Garage) ? FK_GarageDoor : FK_RollerShutter);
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
//
//////////////////////////////////////////////////////////////////////////
static void MakeStorey(SBuildingFeatures* psFeatures, SFinePattern* psPattern)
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
		FillPattern(psPattern, 0, 0, FLOOR_SURFACE_Z, 8, 8, FLOOR_SURFACE_Z + 1, (psFeatures->uiFloor == IL_Style) ? psStyle->uiFloor : gauiFloorKinds[psFeatures->uiFloor]);
	}
	if (psFeatures->uiThing == IT_Column)
	{
		FillPattern(psPattern, 3, 3, bUpper ? 0 : 2, 5, 5, PATTERN_SIZE, FK_ConcreteColumn);
	}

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
// All of a wall that's as wide as its game cell but the door in it.  A guide draws them as thin as they are.
//
//////////////////////////////////////////////////////////////////////////
static void MakeBars(SFinePattern* psPattern, ECitySide eSide, int32 iBottom)
{
	uint16*	puiKind;
	int32	i;
	int32	x;
	int32	y;
	int32	z;

	for (z = iBottom; z < PATTERN_SIZE; z++)
	{
		for (i = 0; i < PATTERN_SIZE; i++)
		{
			GetSidePlace(eSide, i, 0, &x, &y);
			puiKind = &psPattern->auiKinds[GetFineIndex(x, y, z)];
			if (((GetFineKind(*puiKind)->uiFlags & KIND_INSIDE) != 0) && (*puiKind != FK_InsideDoor))
			{
				*puiKind = FK_CellBars;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The walls between rooms, a fine cell thick, up to an outside wall and not
// through it.  A door is as wide as an outside one, and shut unless it's
// only a way.
//
//////////////////////////////////////////////////////////////////////////
static void MakeInsideWalls(SBuildingFeatures* psFeatures, SFinePattern* psPattern)
{
	ECitySide	eSide;
	bool		bUpper;
	int32		iSide;
	int32		iBottom;
	int32		iFrom;
	int32		iTo;

	bUpper = psFeatures->uiUpper != 0;
	iBottom = bUpper ? 0 : FLOOR_SURFACE_Z + 1;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		eSide = (ECitySide)iSide;
		if ((psFeatures->uiInside & (1 << iSide)) == 0)
		{
			continue;
		}
		iFrom = ((psFeatures->uiWalls & (1 << ((eSide == CS_North) ? CS_West : CS_South))) != 0) ? 1 : 0;
		iTo = ((psFeatures->uiWalls & (1 << ((eSide == CS_North) ? CS_East : CS_North))) != 0) ? 7 : 8;
		FillSide(psPattern, eSide, iFrom, iTo, 0, 1, iBottom, PATTERN_SIZE, gauiFinishKinds[psFeatures->uiFinish]);
		if ((psFeatures->uiInside & (1 << (iSide + BUILDING_WAY_SHIFT))) != 0)
		{
			FillSide(psPattern, eSide, 1, 7, 0, 1, iBottom, bUpper ? DOOR_HEAD_Z + 1 : PATTERN_SIZE, FK_DoorFrame);
			FillSide(psPattern, eSide, 2, 6, 0, 1, iBottom, bUpper ? DOOR_HEAD_Z : PATTERN_SIZE, ((psFeatures->uiInsideDoor & (1 << iSide)) != 0) ? FK_InsideDoor : FK_Air);
		}
		if ((psFeatures->uiBars & (1 << iSide)) != 0)
		{
			MakeBars(psPattern, eSide, iBottom);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tooth is two game cells, going up a fine cell in every three to the
// east, and then straight down in glass.  Its ends are the wall's.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSawTooth(SBuildingFeatures* psFeatures, SFinePattern* psPattern, const SBuildingStyle* psStyle)
{
	int32	i;
	int32	iTop;

	for (i = 0; i < PATTERN_SIZE; i++)
	{
		iTop = 2 + (i + ((psFeatures->uiThing == RT_SawHigh) ? PATTERN_SIZE : 0)) / 3;
		FillPattern(psPattern, i, 0, 1, i + 1, 8, iTop, psStyle->uiWall);
		FillPattern(psPattern, i, 0, iTop - 1, i + 1, 8, iTop, psStyle->uiRoof);
	}
	if (psFeatures->uiThing == RT_SawHigh)
	{
		FillPattern(psPattern, 7, 0, 2, 8, 8, 6, FK_WiredGlass);
		FillPattern(psPattern, 7, 0, 2, 8, 1, 6, psStyle->uiFrame);
		FillPattern(psPattern, 7, 0, 6, 8, 8, 7, psStyle->uiParapet);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far a fine cell is from a side of its game cell.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetFromSide(int32 x, int32 y, ECitySide eSide)
{
	switch (eSide)
	{
	case CS_North:	return y;
	case CS_East:	return PATTERN_SIZE - 1 - x;
	case CS_South:	return PATTERN_SIZE - 1 - y;
	default:		return x;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// From each edge it goes up three fine cells in every four, to the top of its level.
//
//////////////////////////////////////////////////////////////////////////
static void MakePitchedRoof(SBuildingFeatures* psFeatures, SFinePattern* psPattern, const SBuildingStyle* psStyle)
{
	uint16	uiCover;
	int32	iFrom;
	int32	iSide;
	int32	iTop;
	int32	x;
	int32	y;

	for (y = 0; y < PATTERN_SIZE; y++)
	{
		for (x = 0; x < PATTERN_SIZE; x++)
		{
			iTop = PATTERN_SIZE;
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				iFrom = GetFromSide(x, y, (ECitySide)iSide);
				if ((psFeatures->uiWalls & (1 << iSide)) != 0)
				{
					iTop = Lesser(iTop, 2 + iFrom * 3 / 4);
				}
				if ((psFeatures->uiInside & (1 << iSide)) != 0)
				{
					iTop = Lesser(iTop, 2 + Greater(iFrom, GetFromSide(x, y, GetSideAfter(iSide))) * 3 / 4);
				}
			}
			if (psFeatures->uiThing != RT_Sheet)
			{
				uiCover = (uint16)((((x & 3) == 0) || ((y & 3) == 0)) ? FK_SteelGirder : ((psFeatures->uiThing == RT_LitGlass) ? FK_LitGlassPane : FK_WiredGlass));
			}
			else
			{
				uiCover = ((x & 3) == 0) ? (uint16)FK_PatchedSheet : (uint16)FK_CorrugatedSteel;
			}
			FillPattern(psPattern, x, y, 1, x + 1, y + 1, iTop, psStyle->uiWall);
			FillPattern(psPattern, x, y, iTop - 1, x + 1, y + 1, iTop, uiCover);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeRoof(SBuildingFeatures* psFeatures, SFinePattern* psPattern)
{
	const SBuildingStyle*	psStyle;
	int32					iSide;
	int32					iHigh;

	psStyle = &gasBuildingStyles[psFeatures->uiStyle];
	FillPattern(psPattern, 0, 0, 0, 8, 8, 1, FK_FloorSlab);
	if ((psFeatures->uiThing == RT_SawLow) || (psFeatures->uiThing == RT_SawHigh))
	{
		MakeSawTooth(psFeatures, psPattern, psStyle);
		return;
	}
	if (IsPitchedRoof(psFeatures->uiThing))
	{
		MakePitchedRoof(psFeatures, psPattern, psStyle);
		return;
	}
	FillPattern(psPattern, 0, 0, 1, 8, 8, 2, psStyle->uiRoof);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiWalls & (1 << iSide)) != 0)
		{
			iHigh = (psFeatures->uiFront == ROOF_TERRACE) ? 2 : 4;
			FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, 0, iHigh, psStyle->uiWall);
			FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, iHigh, iHigh + 1, psStyle->uiParapet);
			if (psFeatures->uiFront == ROOF_TERRACE)
			{
				FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, iHigh + 1, 7, FK_ChainLinkFence);
			}
		}
	}

	if (psFeatures->uiThing == RT_Skylight)
	{
		FillPattern(psPattern, 1, 1, 2, 7, 7, 3, FK_SteelGirder);
		FillPattern(psPattern, 2, 2, 3, 6, 6, 4, FK_WiredGlass);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A flight goes up a fine cell for each it goes along, 16 in two game
// cells, so its last step is level with the floor above.  There's no slab
// where the flight below comes up.
//
//////////////////////////////////////////////////////////////////////////
static void MakeStair(SBuildingFeatures* psFeatures, SFinePattern* psPattern)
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
static void MakeLift(SBuildingFeatures* psFeatures, SFinePattern* psPattern)
{
	ECitySide	eSide;
	bool		bUpper;
	bool		bGoods;
	int32		iSide;
	int32		i;
	int32		z;

	eSide = (ECitySide)psFeatures->uiSide;
	bUpper = psFeatures->uiUpper != 0;
	if (!bUpper && (psFeatures->uiBottom != 0))
	{
		FillPattern(psPattern, 0, 0, 0, 8, 8, 1, FK_FloorSlab);
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiWalls & (1 << iSide)) == 0)
		{
			FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, 0, PATTERN_SIZE, FK_Concrete);
		}
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiWalls & (1 << iSide)) != 0)
		{
			FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, 0, PATTERN_SIZE, FK_LiftGlass);
		}
	}
	bGoods = psFeatures->uiFront == LIFT_GOODS;
	for (z = bUpper ? 0 : 2; bGoods && (z < (bUpper ? 4 : PATTERN_SIZE)); z++)
	{
		for (i = 0; i < 7; i++)
		{
			FillSide(psPattern, eSide, i, i + 1, 0, 1, z, z + 1, ((i + z) % 2 == 0) ? FK_GoodsLiftFrame : FK_SteelGirder);
		}
	}
	FillSide(psPattern, eSide, bGoods ? 1 : 2, 6, 0, 1, bUpper ? 0 : 2, bUpper ? 3 : PATTERN_SIZE, FK_LiftDoor);
	if (!bUpper)
	{
		FillSide(psPattern, eSide, 7, 8, 0, 1, 5, 7, FK_LiftCallPanel);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeYard(SBuildingFeatures* psFeatures, SFinePattern* psPattern)
{
	static const uint16	auiGrounds[] = {FK_Earth, FK_Grass, FK_PavingSlab, FK_Concrete, FK_Asphalt, FK_Gravel, FK_Water, FK_PatchyGrass, FK_DryGrass};
	static_assert(NUM_ROWS(auiGrounds) == YK_Max, "A ground for each kind of yard.");
	int32				iSide;

	FillPattern(psPattern, 0, 0, 0, 8, 8, 1, FK_Earth);
	FillPattern(psPattern, 0, 0, 1, 8, 8, 2, auiGrounds[psFeatures->uiYard]);
	if (psFeatures->uiThing == YT_Post)
	{
		FillPattern(psPattern, 3, 3, 2, 5, 5, PATTERN_SIZE, FK_ConcreteColumn);
	}
	else if ((psFeatures->uiThing == YT_Weeds) && !IsHardGround(auiGrounds[psFeatures->uiYard]))
	{
		FillPattern(psPattern, 4, 1, 1, 7, 3, 2, FK_Moss);
	}

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiBlank & (1 << iSide)) != 0)
		{
			FillSide(psPattern, (ECitySide)iSide, 0, 8, 1, 2, 1, 2, FK_PaintedRoadLine);
		}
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
		MakeInsideWalls(psFeatures, psPattern);
		break;
	case BP_Roof:
		MakeRoof(psFeatures, psPattern);
		break;
	case BP_StairFoot:
	case BP_StairHead:
	case BP_StairWell:
		MakeStair(psFeatures, psPattern);
		MakeInsideWalls(psFeatures, psPattern);
		break;
	case BP_Lift:
		MakeLift(psFeatures, psPattern);
		break;
	case BP_Yard:
		MakeYard(psFeatures, psPattern);
		break;
	case BP_Post:
		FillPattern(psPattern, 3, 3, 0, 5, 5, PATTERN_SIZE, FK_ConcreteColumn);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The prop a thing is, on the floor, the roof or the ground, and the side
// it's turned to.  False if it's in the pattern, or there is none.
//
//////////////////////////////////////////////////////////////////////////
bool GetBuildingProp(SBuildingFeatures* psFeatures, uint16* puiProp, uint8* puiTurn)
{
	static const uint16	auiIndoors[] = {PR_Max, PR_Max, PR_TerminalDesk, PR_Mainframe, PR_TapeDrive, PR_Shelf, PR_Bunk, PR_Machine, PR_IndoorBench, PR_Crates};
	static_assert(NUM_ROWS(auiIndoors) == IT_Max, "A prop, or none, for each thing indoors.");
	static const uint16	auiRoofs[] = {PR_Max, PR_AirConditioner, PR_RoofVent, PR_Antenna, PR_Dish, PR_Billboard, PR_Max, PR_Max, PR_Max, PR_Max, PR_Max, PR_Max};
	static_assert(NUM_ROWS(auiRoofs) == RT_Max, "A prop, or none, for each thing on a roof.");
	static const uint16	auiYards[] = {PR_Max, PR_ParkBench, PR_CarNose, PR_CarTail, PR_SaloonNose, PR_SaloonTail, PR_VanNose, PR_VanTail, PR_TruckNose, PR_TruckTail, PR_Max, PR_Weeds, PR_Rubbish, PR_OilDrum, PR_Max};
	static_assert(NUM_ROWS(auiYards) == YT_Max, "A prop, or none, for each thing in a yard.");

	*puiProp = PR_Max;
	*puiTurn = 0;
	if (psFeatures->uiUpper != 0)
	{
		return false;
	}
	switch (psFeatures->uiPart)
	{
	case BP_Storey:
		*puiProp = auiIndoors[psFeatures->uiThing];
		break;
	case BP_Roof:
		*puiProp = auiRoofs[psFeatures->uiThing];
		*puiTurn = (psFeatures->uiThing == RT_Dish) ? (uint8)CS_South : psFeatures->uiSide;
		break;
	case BP_Yard:
		*puiProp = auiYards[psFeatures->uiThing];
		*puiTurn = psFeatures->uiSide;
		break;
	}
	return *puiProp != PR_Max;
}

