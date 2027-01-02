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
#include "CitySides.h"


#define WINDOW_SILL_Z		6		//Of a storey's lower level, and
#define WINDOW_HEAD_Z		3		//of its upper one: 1.1 m of window.
#define DOOR_HEAD_Z			3


static const uint16	gauiFinishKinds[IF_Max] = {FK_InsidePlaster, FK_InsidePanel, FK_InsideTile, FK_InsideConcrete, FK_InsideSheet, FK_InsidePartition, FK_InsideNeon};
static const uint16	gauiFloorKinds[IL_Max] = {FK_Air, FK_Carpet, FK_FloorTile, FK_BareFloor, FK_PatternedCarpet, FK_Lino, FK_RaisedFloorTile, FK_TreadPlate, FK_LitFloor};


#define STAIR_THICK		2		//Fine cells of what holds a step up.
#define BANISTER_HIGH	5
#define NEWEL_HIGH		(BANISTER_HIGH + 1)


struct SStairStyle
{
	uint16	uiTread;
	uint16	uiSide;
	uint16	uiBanister;
	uint16	uiRailing;		//Round the hole.
};


static const SStairStyle	gasStairStyles[SK_Max] =
{
	{FK_ConcreteTread,	FK_ConcreteStair,	FK_Banister,		FK_LandingRailing},
	{FK_SteelTread,		FK_SteelStair,		FK_Banister,		FK_LandingRailing},
};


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
	{"shack sheet",		FK_ShackSheet,				FK_WindowFrame,		FK_GlassPane,		WS_Single,	FK_TreadPlate,		FK_ShackRoof,		FK_ShackSheet,	FK_InsideSheet},
	{"rusted shack sheet",	FK_RustedShackSheet,	FK_WindowFrame,		FK_GlassPane,		WS_Single,	FK_TreadPlate,		FK_ShackRoof,		FK_RustedShackSheet,	FK_InsideSheet},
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
// Whether a fan can be in a style's wall, in place of its window.  In a works' wall of glass it's in a steel panel, and a tower that's all glass has none.
//
//////////////////////////////////////////////////////////////////////////
bool CanHaveFan(const SBuildingStyle* psStyle) { return (psStyle->eWindow != WS_None) && (psStyle->uiWall != psStyle->uiGlass); }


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
// A band's frame is on the right of each game cell, seen from outside, so the next one's is what's on the left of it.  Where there's none
// next to it, it has one there as well.
//
//////////////////////////////////////////////////////////////////////////
static void MakeWindow(SFinePattern* psPattern, const SBuildingStyle* psStyle, ECitySide eSide, bool bUpper, EWallFront eFront, bool bBandEnd)
{
	uint16	uiGlass;
	int32	iBottom;
	int32	iTop;

	uiGlass = (eFront == WF_Blind) ? (uint16)FK_BlindLitGlassPane : (IsLitFront((uint8)eFront) ? (uint16)FK_LitGlassPane : psStyle->uiGlass);
	uiGlass = ((psStyle->eWindow == WS_Curtain) && (psStyle->uiGlass == FK_WiredGlass)) ? (uint16)FK_WiredGlass : uiGlass;		//Or a works' wall would be the same as an office's: its panes are lit by its room.
	iBottom = bUpper ? 0 : WINDOW_SILL_Z;
	iTop = bUpper ? WINDOW_HEAD_Z : PATTERN_SIZE;
	if ((eFront == WF_Fan) && CanHaveFan(psStyle))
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
		FillSide(psPattern, eSide, 1, bBandEnd ? 7 : 8, 0, 1, iBottom + (bUpper ? 0 : 1), iTop - (bUpper ? 1 : 0), uiGlass);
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
bool IsDoorOpening(uint8 uiOpening) { return (uiOpening == WO_Door) || (uiOpening == WO_GlassDoor) || (uiOpening == WO_DoubleDoor); }


//////////////////////////////////////////////////////////////////////////
//
// The ground storey's way in, or its front, over the wall that's there.
//
//////////////////////////////////////////////////////////////////////////
static void MakeOpening(SFinePattern* psPattern, EWallOpening eOpening, ECitySide eSide, bool bUpper, EWallFront eFront, bool bShack)
{
	int32	iBottom;

	iBottom = bUpper ? 0 : FLOOR_SURFACE_Z + 1;
	switch (eOpening)
	{
	case WO_Door:
	case WO_GlassDoor:
		FillSide(psPattern, eSide, 1, 7, 0, 1, iBottom, bUpper ? DOOR_HEAD_Z + 1 : PATTERN_SIZE, FK_SteelGirder);
		FillSide(psPattern, eSide, 2, 6, 0, 1, iBottom, bUpper ? DOOR_HEAD_Z : PATTERN_SIZE, (eOpening == WO_GlassDoor) ? FK_GlassDoor : FK_Door);
		if (bShack)
		{
			break;		//It has no lamp over it, nor any lock but a bolt.
		}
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
			FillSide(psPattern, eSide, 1, 7, 0, 1, bUpper ? 0 : iBottom + 1, bUpper ? 2 : PATTERN_SIZE, FK_RollerShutter);		//On a sill, that a lorry's hasn't.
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
// What's walked on in a room, or by a stair.
//
//////////////////////////////////////////////////////////////////////////
static uint16 GetFloorKind(const SBuildingFeatures* psFeatures)
{
	return (psFeatures->uiFloor == IL_Style) ? gasBuildingStyles[psFeatures->uiStyle].uiFloor : gauiFloorKinds[psFeatures->uiFloor];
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
		FillPattern(psPattern, 0, 0, FLOOR_SURFACE_Z, 8, 8, FLOOR_SURFACE_Z + 1, GetFloorKind(psFeatures));
	}
	if (psFeatures->uiThing == IT_Column)
	{
		FillPattern(psPattern, 3, 3, bUpper ? 0 : 2, 5, 5, PATTERN_SIZE, FK_ConcreteColumn);
	}

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiWalls & (1 << iSide)) != 0)
		{
			//One that's all glass isn't where another building's against it.
			FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, 0, PATTERN_SIZE, ((psStyle->uiWall == psStyle->uiGlass) && ((psFeatures->uiBlank & (1 << iSide)) != 0)) ? (uint16)FK_Concrete : psStyle->uiWall);
			if (!bUpper && !IsShackStyle(psFeatures->uiStyle))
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
			MakeOpening(psPattern, (EWallOpening)psFeatures->uiOpening, eSide, bUpper, (EWallFront)psFeatures->uiFront, IsShackStyle(psFeatures->uiStyle));
		}
		else
		{
			MakeWindow(psPattern, psStyle, eSide, bUpper, (EWallFront)psFeatures->uiFront, (psFeatures->uiBandEnds & iMask) != 0);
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
			if (((GetFineKind(*puiKind)->uiFlags & KIND_INSIDE) != 0) && !IsDoorKind(*puiKind))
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
// only a way.  Where two meet at the corner of a game cell that has neither
// there's a post of the same, clear of an outside wall and a stair.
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
	int32		z;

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
			FillSide(psPattern, eSide, 2, 6, 0, 1, iBottom, bUpper ? DOOR_HEAD_Z : PATTERN_SIZE, ((psFeatures->uiInsideDoor & (1 << iSide)) == 0) ? FK_Air : (((psFeatures->uiInsideDoor & (1 << (iSide + BUILDING_VAULT_SHIFT))) != 0) ? FK_VaultDoor : FK_InsideDoor));
		}
		if ((psFeatures->uiBars & (1 << iSide)) != 0)
		{
			MakeBars(psPattern, eSide, iBottom);
		}
	}
	for (z = iBottom; (z < PATTERN_SIZE) && ((psFeatures->uiInside & BUILDING_CORNER) != 0); z++)
	{
		if (psPattern->auiKinds[GetFineIndex(0, 0, z)] == FK_Air)
		{
			psPattern->auiKinds[GetFineIndex(0, 0, z)] = ((psFeatures->uiBars & BUILDING_CORNER) != 0) ? (uint16)FK_CellBars : gauiFinishKinds[psFeatures->uiFinish];
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tooth is two game cells, going up a fine cell in every three to the
// east, and then straight down in glass.  Its ends are the wall's.  Under
// the half with the glass there's no slab, and nothing in it but the room's
// air, so that the works can be seen through it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSawTooth(SBuildingFeatures* psFeatures, SFinePattern* psPattern, const SBuildingStyle* psStyle)
{
	bool	bHigh;
	int32	i;
	int32	iTop;

	bHigh = psFeatures->uiThing == RT_SawHigh;
	for (i = 0; i < PATTERN_SIZE; i++)
	{
		iTop = 2 + (i + (bHigh ? PATTERN_SIZE : 0)) / 3;
		FillPattern(psPattern, i, 0, 1, i + 1, 8, iTop, psStyle->uiWall);
		FillPattern(psPattern, i, 0, iTop - 1, i + 1, 8, iTop, psStyle->uiRoof);
		if (bHigh && (i < PATTERN_SIZE - 1) && ((i > 0) || ((psFeatures->uiBlank & (1 << CS_West)) == 0)))
		{
			FillPattern(psPattern, i, ((psFeatures->uiBlank & (1 << CS_North)) != 0) ? 1 : 0, 0, i + 1, ((psFeatures->uiBlank & (1 << CS_South)) != 0) ? 7 : 8, iTop - 1, FK_Air);
		}
	}
	if (bHigh)
	{
		FillPattern(psPattern, 7, 0, ROOF_GLASS_Z, 8, 8, ROOF_GLASS_END, FK_WiredGlass);
		FillPattern(psPattern, 7, 0, ROOF_GLASS_Z, 8, 1, ROOF_GLASS_END, psStyle->uiFrame);
		if ((psFeatures->uiBlank & (1 << CS_South)) != 0)
		{
			FillPattern(psPattern, 7, 7, ROOF_GLASS_Z, 8, 8, ROOF_GLASS_END, psStyle->uiFrame);
		}
		FillPattern(psPattern, 7, 0, ROOF_GLASS_END, 8, 8, ROOF_GLASS_END + 1, psStyle->uiParapet);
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
			uiCover = (uint16)((psFeatures->uiThing == RT_Sheet) ? FK_PatchedSheet : FK_LitGlassPane);		//The bars are in its painting.
			FillPattern(psPattern, x, y, 1, x + 1, y + 1, iTop, psStyle->uiWall);
			FillPattern(psPattern, x, y, iTop - 1, x + 1, y + 1, iTop, uiCover);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How high a shack's roof is there, which goes up by the same all the way from its low side.
//
//////////////////////////////////////////////////////////////////////////
int32 GetShackRoofTop(const SBuildingFeatures* psFeatures, int32 iFineIn)
{
	return Lesser(SHACK_ROOF_LOW + (psFeatures->uiYard * PATTERN_SIZE + iFineIn) / ((psFeatures->uiThing == RT_WideShack) ? SHACK_ROOF_WIDE : SHACK_ROOF_RUN), PATTERN_SIZE);
}
bool IsShackRoofThing(int32 iThing) { return (iThing == RT_Shack) || (iThing == RT_WideShack); }
bool IsSheetRoof(const SBuildingFeatures* psFeatures) { return (gasBuildingStyles[psFeatures->uiStyle].uiRoof == FK_TinRoof) && (psFeatures->uiFront != ROOF_TERRACE) && (psFeatures->uiThing != RT_SawLow) && (psFeatures->uiThing != RT_SawHigh) && !IsShackRoofThing(psFeatures->uiThing) && !IsPitchedRoof(psFeatures->uiThing); }


//////////////////////////////////////////////////////////////////////////
//
// Its ribs go down the slope.  The walls go up to it, and what sticks out past them is PR_ShackEaves and those after it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeShackRoof(SBuildingFeatures* psFeatures, SFinePattern* psPattern, const SBuildingStyle* psStyle)
{
	uint16	uiCover;
	int32	iSide;
	int32	iTop;
	int32	x;
	int32	y;

	uiCover = (uint16)(IsAlongX((ECitySide)psFeatures->uiSide) ? FK_ShackRoofAcross : FK_ShackRoof);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiWalls & (1 << iSide)) != 0)
		{
			FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, 0, 1, psStyle->uiWall);
		}
	}
	for (y = 0; y < PATTERN_SIZE; y++)
	{
		for (x = 0; x < PATTERN_SIZE; x++)
		{
			iTop = GetShackRoofTop(psFeatures, GetFromSide(x, y, (ECitySide)psFeatures->uiSide));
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
	if (IsShackRoofThing(psFeatures->uiThing))
	{
		MakeShackRoof(psFeatures, psPattern, psStyle);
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
		if (((psFeatures->uiWalls & (1 << iSide)) != 0) && IsSheetRoof(psFeatures))
		{
			FillSide(psPattern, (ECitySide)iSide, 0, 8, 0, 1, 0, 1, psStyle->uiWall);
		}
		else if ((psFeatures->uiWalls & (1 << iSide)) != 0)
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
}


//////////////////////////////////////////////////////////////////////////
//
// Some of a stair's game cell, at a height over its storey's lowest, if it's on this level.  iIn is from the side that it goes up from.
//
//////////////////////////////////////////////////////////////////////////
static void FillStair(SBuildingFeatures* psFeatures, SFinePattern* psPattern, int32 iFrom, int32 iTo, int32 iIn, int32 iLow, int32 iHigh, uint16 uiKind)
{
	int32	iUp;
	int32	iAlong;
	int32	z;
	int32	x;
	int32	y;

	iUp = (psFeatures->uiUpper != 0) ? PATTERN_SIZE : 0;
	for (z = Greater(iLow - iUp, 0); z < Lesser(iHigh - iUp, PATTERN_SIZE); z++)
	{
		for (iAlong = iFrom; iAlong < iTo; iAlong++)
		{
			GetSidePlace((ECitySide)psFeatures->uiSide, iAlong, iIn, &x, &y);
			if (psPattern->auiKinds[GetFineIndex(x, y, z)] == FK_Air)
			{
				psPattern->auiKinds[GetFineIndex(x, y, z)] = uiKind;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where the banisters of a flight are, across it, and the railings of its hole in line with them: a fine cell in from an inside wall, which is
// as thick as that.
//
//////////////////////////////////////////////////////////////////////////
static void FindRails(SBuildingFeatures* psFeatures, int32* piLeft, int32* piRight)
{
	*piLeft = ((psFeatures->uiInside & (1 << GetSideBefore(psFeatures->uiSide))) != 0) ? 1 : 0;
	*piRight = PATTERN_SIZE - 1 - (((psFeatures->uiInside & (1 << GetSideAfter(psFeatures->uiSide))) != 0) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A post on each side of a flight, at its foot or its head.
//
//////////////////////////////////////////////////////////////////////////
static void MakeNewels(SBuildingFeatures* psFeatures, SFinePattern* psPattern, int32 iIn)
{
	int32	iLeft;
	int32	iRight;

	FindRails(psFeatures, &iLeft, &iRight);
	FillStair(psFeatures, psPattern, iLeft, iLeft + 1, iIn, PROP_FOOT, PROP_FOOT + NEWEL_HIGH, FK_NewelPost);
	FillStair(psFeatures, psPattern, iRight, iRight + 1, iIn, PROP_FOOT, PROP_FOOT + NEWEL_HIGH, FK_NewelPost);
}


//////////////////////////////////////////////////////////////////////////
//
// Some of the flight that starts on a storey iUp fine cells over this one, or under it: a step, what holds it up and the banisters on
// both sides of it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeSteps(SBuildingFeatures* psFeatures, SFinePattern* psPattern, int32 iFirst, int32 iUp, bool bSolid)
{
	const SStairStyle*	psStyle;
	int32				iLeft;
	int32				iRight;
	int32				iTop;
	int32				i;

	psStyle = &gasStairStyles[psFeatures->uiThing];
	FindRails(psFeatures, &iLeft, &iRight);
	for (i = 0; i < PATTERN_SIZE; i++)
	{
		iTop = iUp + PROP_FOOT + iFirst + i;
		FillStair(psFeatures, psPattern, 0, PATTERN_SIZE, i, iTop - 1, iTop, psStyle->uiTread);
		FillStair(psFeatures, psPattern, 0, PATTERN_SIZE, i, bSolid ? FLOOR_SURFACE_Z : (iTop - 1 - STAIR_THICK), iTop - 1, psStyle->uiSide);
		FillStair(psFeatures, psPattern, iLeft, iLeft + 1, i, iTop, iTop + BANISTER_HIGH, psStyle->uiBanister);
		FillStair(psFeatures, psPattern, iRight, iRight + 1, i, iTop, iTop + BANISTER_HIGH, psStyle->uiBanister);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A flight goes up a fine cell for each it goes along, 16 in two game
// cells, and its last step is one under the floor above.  On the ground its
// lower half is solid, and there's a floor under the rest of it.  Over that
// it's open to the flight below, which comes up through the floor, with a
// railing along both sides and at the foot if no flight starts there.
//
// Where one does, its own banisters are what's held on to, up to where there's
// room for a railing under it.  Each banister ends at a post, which the railing
// at its head starts from.
//
//////////////////////////////////////////////////////////////////////////
static void MakeStair(SBuildingFeatures* psFeatures, SFinePattern* psPattern)
{
	uint16	uiRailing;
	int32	iFirst;
	int32	iLeft;
	int32	iRight;
	int32	i;
	bool	bHead;
	bool	bFlight;

	bHead = (psFeatures->uiPart == BP_StairHead) || (psFeatures->uiPart == BP_StairTop);
	bFlight = (psFeatures->uiPart == BP_StairHead) || (psFeatures->uiPart == BP_StairFoot);
	iFirst = bHead ? PATTERN_SIZE : 0;
	uiRailing = gasStairStyles[psFeatures->uiThing].uiRailing;
	if ((psFeatures->uiBottom != 0) && (psFeatures->uiUpper == 0))
	{
		FillPattern(psPattern, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, FLOOR_SURFACE_Z, FK_FloorSlab);
		if (bHead)
		{
			FillPattern(psPattern, 0, 0, FLOOR_SURFACE_Z, PATTERN_SIZE, PATTERN_SIZE, FLOOR_SURFACE_Z + 1, GetFloorKind(psFeatures));
		}
	}
	if (!bHead)
	{
		MakeNewels(psFeatures, psPattern, 0);
	}
	else if (psFeatures->uiBottom == 0)
	{
		MakeNewels(psFeatures, psPattern, PATTERN_SIZE - 1);
	}
	if (bFlight)
	{
		MakeSteps(psFeatures, psPattern, iFirst, 0, !bHead && (psFeatures->uiBottom != 0));
	}
	if (psFeatures->uiBottom != 0)
	{
		return;
	}
	MakeSteps(psFeatures, psPattern, iFirst, -LEVELS_IN_STOREY * PATTERN_SIZE, false);
	FindRails(psFeatures, &iLeft, &iRight);
	for (i = 0; (i < PATTERN_SIZE) && (bHead || !bFlight); i++)
	{
		FillStair(psFeatures, psPattern, iLeft, iLeft + 1, i, PROP_FOOT, PROP_FOOT + BANISTER_HIGH, uiRailing);
		FillStair(psFeatures, psPattern, iRight, iRight + 1, i, PROP_FOOT, PROP_FOOT + BANISTER_HIGH, uiRailing);
	}
	if (psFeatures->uiPart == BP_StairWell)
	{
		FillStair(psFeatures, psPattern, 0, PATTERN_SIZE, 0, PROP_FOOT, PROP_FOOT + BANISTER_HIGH, uiRailing);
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
// A gate in a yard's fence, which stands open: its leaf is swung back into the yard from the post that the fence's own pole is, and people go through
// between that and the other post.
//
//////////////////////////////////////////////////////////////////////////
static void MakeFenceGate(SFinePattern* psPattern, ECitySide eSide)
{
	FillSide(psPattern, eSide, 0, 1, 0, 1, 2, 8, FK_Pole);
	FillSide(psPattern, eSide, 0, 1, 1, GATE_LEAF + 1, 2, 7, FK_ChainLinkFence);
	FillSide(psPattern, eSide, 0, 1, GATE_LEAF, GATE_LEAF + 1, 2, 7, FK_Pole);
	FillSide(psPattern, eSide, PATTERN_SIZE - 1, PATTERN_SIZE, 0, 1, 2, 8, FK_Pole);
}


//////////////////////////////////////////////////////////////////////////
//
// What's under it is seen where the ground drops beside it: concrete if it's hard, down to the wall that holds it up, or else
// earth.  Under the top of the canal's water there's more of it.
//
//////////////////////////////////////////////////////////////////////////
static void MakeYard(SBuildingFeatures* psFeatures, SFinePattern* psPattern)
{
	static const uint16	auiGrounds[] = {FK_Earth, FK_Grass, FK_PavingSlab, FK_Concrete, FK_Asphalt, FK_Gravel, FK_Water, FK_PatchyGrass, FK_DryGrass, FK_Water};
	static_assert(NUM_ROWS(auiGrounds) == YK_Max, "A ground for each kind of yard.");
	uint16				uiGround;
	int32				iSide;

	uiGround = auiGrounds[psFeatures->uiYard];
	FillPattern(psPattern, 0, 0, 0, 8, 8, 1, (psFeatures->uiYard == YK_Canal) ? FK_Water : (IsHardGround(uiGround) ? FK_Concrete : FK_Earth));
	FillPattern(psPattern, 0, 0, 1, 8, 8, 2, uiGround);
	if (psFeatures->uiThing == YT_Post)
	{
		FillPattern(psPattern, 3, 3, 2, 5, 5, PATTERN_SIZE, FK_ConcreteColumn);
	}
	else if ((psFeatures->uiThing == YT_Weeds) && !IsHardGround(uiGround))
	{
		FillPattern(psPattern, 4, 1, 1, 7, 3, 2, FK_Moss);
	}

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if ((psFeatures->uiBlank & (1 << iSide)) != 0)
		{
			FillSide(psPattern, (ECitySide)iSide, 0, 8, 1, 2, 1, 2, FK_PaintedRoadLine);
		}
		if (((psFeatures->uiWalls & (1 << iSide)) != 0) && (psFeatures->uiOpening == WO_Door) && (psFeatures->uiSide == iSide))
		{
			MakeFenceGate(psPattern, (ECitySide)iSide);
		}
		else if ((psFeatures->uiWalls & (1 << iSide)) != 0)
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
	case BP_StairTop:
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
	static const uint16	auiRoofs[] = {PR_Max, PR_AirConditioner, PR_RoofVent, PR_Antenna, PR_Dish, PR_Billboard, PR_Skylight, PR_Max, PR_Max, PR_Max, PR_Max, PR_Max, PR_Max};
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

