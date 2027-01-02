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
#include <string.h>
#include "SiberCityLib/BuildingPatterns.h"
#include "SiberCityLib/ColourPicture.h"
#include "SiberCityLib/FineKind.h"
#include "SiberCityLib/Guide.h"
#include "SiberCityLib/RoomParts.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// The lower level of a storey with outside walls on some sides and inside
// ones on others.
//
//////////////////////////////////////////////////////////////////////////
static void MakeTestRoom(SFinePattern* psDest, uint8 uiWalls, uint8 uiInside)
{
	SBuildingFeatures	sFeatures;

	memset(&sFeatures, 0, sizeof(SBuildingFeatures));
	sFeatures.uiPart = BP_Storey;
	sFeatures.uiWalls = uiWalls;
	sFeatures.uiInside = uiInside;
	sFeatures.uiFinish = IF_Tiles;
	sFeatures.uiFloor = IL_Tile;
	MakeBuildingPattern(&sFeatures, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The highest fine cell there is anything in over a place, or -1.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetTop(SFinePattern* psPattern, int32 x, int32 y)
{
	int32	z;

	for (z = PATTERN_SIZE - 1; (z >= 0) && (psPattern->auiKinds[GetFineIndex(x, y, z)] == FK_Air); z--)
	{
	}
	return z;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomPartsWalls(void)
{
	SFinePattern	sRoom;
	SFinePattern	sPart;
	int32			i;

	//Outside to the north and the east, and another room to the west.
	MakeTestRoom(&sRoom, (1 << CS_North) | (1 << CS_East), 1 << CS_West);
	AssertInt(FK_FloorTile, sRoom.auiKinds[GetFineIndex(4, 4, FLOOR_SURFACE_Z)]);
	AssertInt(FK_InsideTile, sRoom.auiKinds[GetFineIndex(0, 4, 5)]);
	AssertInt(FK_InsideTile, sRoom.auiKinds[GetFineIndex(0, 7, 5)]);
	AssertBool(false, sRoom.auiKinds[GetFineIndex(0, 0, 5)] == FK_InsideTile);	//The outside wall goes past its end.
	AssertBool(true, HasRoomPart(&sRoom, RP_Front));
	AssertBool(true, HasRoomPart(&sRoom, RP_Cut));

	MakeRoomPart(&sPart, &sRoom, RP_Cut);
	for (i = 0; i < PATTERN_SIZE; i++)
	{
		AssertInt(PATTERN_SIZE - 1, GetTop(&sPart, i, 0));
		if (i > 0)
		{
			AssertInt(FLOOR_SURFACE_Z + 2, GetTop(&sPart, 0, i));
			AssertInt(FLOOR_SURFACE_Z + 2, GetTop(&sPart, 7, i));
		}
	}
	AssertInt(FLOOR_SURFACE_Z, GetTop(&sPart, 4, 4));

	MakeRoomPart(&sPart, &sRoom, RP_Front);
	AssertInt(-1, GetTop(&sPart, 4, 4));
	AssertInt(-1, GetTop(&sPart, 4, 0));
	AssertInt(-1, GetTop(&sPart, 0, 4));
	AssertInt(PATTERN_SIZE - 1, GetTop(&sPart, 7, 4));
	AssertInt(FK_Air, sPart.auiKinds[GetFineIndex(7, 4, FLOOR_SURFACE_Z)]);

	MakeRoomPart(&sPart, &sRoom, RP_CutFront);
	AssertInt(-1, GetTop(&sPart, 4, 0));
	AssertInt(FLOOR_SURFACE_Z + 2, GetTop(&sPart, 7, 4));

	//The far one alone, all the way up.
	AssertBool(true, HasRoomPart(&sRoom, RP_Far));
	MakeRoomPart(&sPart, &sRoom, RP_Far);
	AssertInt(PATTERN_SIZE - 1, GetTop(&sPart, 4, 0));
	AssertInt(-1, GetTop(&sPart, 0, 4));
	AssertInt(-1, GetTop(&sPart, 7, 4));
	AssertInt(-1, GetTop(&sPart, 4, 4));
}


//////////////////////////////////////////////////////////////////////////
//
// A bed without the water on it.  What's only water, or has none, isn't any part.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomPartDry(void)
{
	SFinePattern	sBed;
	SFinePattern	sPart;

	FillPattern(&sBed, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, PATTERN_SIZE, FK_Water);
	AssertBool(false, HasRoomPart(&sBed, RP_Dry));
	FillPattern(&sBed, 0, 0, 0, PATTERN_SIZE, PATTERN_SIZE, 6, FK_Concrete);
	AssertBool(true, HasRoomPart(&sBed, RP_Dry));
	MakeRoomPart(&sPart, &sBed, RP_Dry);
	AssertInt(5, GetTop(&sPart, 4, 4));
	AssertInt(5, GetTop(&sPart, 7, 0));
	AssertInt(FK_Concrete, sPart.auiKinds[GetFineIndex(7, 0, 5)]);
	AssertBool(false, HasRoomPart(&sPart, RP_Dry));
}


/** The pixels that are the top of a wall that's been cut off: its dark middle or its pale edge. **/
static int32 CountCutPixels(const SFinePattern* psRoom, ERoomPart ePart)
{
	CColourPicture	cPicture;
	SFinePattern	sPart;
	ARGB32			sColour;
	int32			iPixels;
	int32			x;
	int32			y;

	sPart = *psRoom;
	if (ePart != RP_Max)
	{
		MakeRoomPart(&sPart, psRoom, ePart);
	}
	cPicture.Init();
	DrawGuide(&cPicture, &sPart, 0, SLOPE_FLAT, NULL, NULL, NULL, psRoom, ePart);
	iPixels = 0;
	for (y = 0; y < cPicture.GetHeight(); y++)
	{
		for (x = 0; x < cPicture.GetWidth(); x++)
		{
			sColour = cPicture.Get(x, y);
			iPixels += ((sColour == GetColour(0x0e1519)) || (sColour == GetColour(0x7f9894))) ? 1 : 0;
		}
	}
	cPicture.Kill();
	return iPixels;
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever a wall's made of, its top's the same where it's cut off, and only there.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomPartsCutTops(void)
{
	SFinePattern	sRoom;
	SFinePattern	sOther;
	size			ui;

	MakeTestRoom(&sRoom, (1 << CS_North) | (1 << CS_East), 1 << CS_West);
	sOther = sRoom;
	for (ui = 0; ui < PATTERN_CELLS; ui++)
	{
		sOther.auiKinds[ui] = (sOther.auiKinds[ui] == FK_InsideTile) ? (uint16)FK_InsidePlaster : sOther.auiKinds[ui];
	}
	AssertInt(0, CountCutPixels(&sRoom, RP_Max));
	AssertInt(0, CountCutPixels(&sRoom, RP_Front));
	AssertTrue(CountCutPixels(&sRoom, RP_Cut) > 100);
	AssertTrue(CountCutPixels(&sRoom, RP_Far) > 100);
	AssertInt(CountCutPixels(&sRoom, RP_Cut), CountCutPixels(&sOther, RP_Cut));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomPartsHas(void)
{
	SFinePattern	sRoom;

	MakeTestRoom(&sRoom, 0, 0);
	AssertBool(false, HasRoomPart(&sRoom, RP_Front));
	AssertBool(false, HasRoomPart(&sRoom, RP_Cut));
	MakeTestRoom(&sRoom, (1 << CS_North) | (1 << CS_West), 0);
	AssertBool(false, HasRoomPart(&sRoom, RP_Front));
	AssertBool(false, HasRoomPart(&sRoom, RP_Cut));
	AssertBool(true, HasRoomPart(&sRoom, RP_Far));
	MakeTestRoom(&sRoom, 0, 1 << CS_North);
	AssertBool(false, HasRoomPart(&sRoom, RP_Far));
	AssertBool(false, HasRoomPart(&sRoom, RP_Front));
	AssertBool(false, HasRoomPart(&sRoom, RP_CutFront));
	AssertBool(true, HasRoomPart(&sRoom, RP_Cut));
	MakeTestRoom(&sRoom, 1 << CS_South, 0);
	AssertBool(true, HasRoomPart(&sRoom, RP_Front));

	FillSide(&sRoom, CS_North, 0, PATTERN_SIZE, 0, PATTERN_SIZE, 0, PATTERN_SIZE, FK_Concrete);
	AssertBool(false, HasRoomPart(&sRoom, RP_Cut));		//It's solid.
}


//////////////////////////////////////////////////////////////////////////
//
// How many of a pattern's fine cells are some of a stair.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountStair(const SFinePattern* psPattern)
{
	int32	iStair;
	int32	i;

	iStair = 0;
	for (i = 0; i < PATTERN_CELLS; i++)
	{
		iStair += IsIndoorStair(psPattern->auiKinds[i]) ? 1 : 0;
	}
	return iStair;
}


//////////////////////////////////////////////////////////////////////////
//
// The lower half of a flight that goes up to the north or the west, so that its steps are along a near side.  It's cut only for the
// wall beside it, and none of the flight is.  Over that all of it's drawn, and its last step is in the storey after.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomPartsSteps(ECitySide eFoot)
{
	SBuildingFeatures	sFeatures;
	SFinePattern		sStair;
	SFinePattern		sPart;
	ECitySide			eWall;

	eWall = (eFoot == CS_East) ? CS_North : CS_West;
	memset(&sFeatures, 0, sizeof(SBuildingFeatures));
	sFeatures.uiPart = BP_StairFoot;
	sFeatures.uiSide = (uint8)eFoot;
	sFeatures.uiBottom = 1;
	MakeBuildingPattern(&sFeatures, &sStair);
	AssertBool(false, HasRoomPart(&sStair, RP_Cut));
	AssertBool(true, HasRoomPart(&sStair, RP_Front));	//They still go over what stands behind them.
	AssertBool(false, HasRoomPart(&sStair, RP_Landing));

	sFeatures.uiInside = (uint8)(1 << eWall);
	sFeatures.uiFinish = IF_Tiles;
	MakeBuildingPattern(&sFeatures, &sStair);
	AssertBool(true, HasRoomPart(&sStair, RP_Cut));
	MakeRoomPart(&sPart, &sStair, RP_Cut);
	AssertTrue(CountStair(&sStair) > 0);
	AssertInt(CountStair(&sStair), CountStair(&sPart));
	AssertInt(FLOOR_SURFACE_Z + 2, (eWall == CS_North) ? GetTop(&sPart, 4, 0) : GetTop(&sPart, 0, 4));	//The wall is.

	sFeatures.uiPart = BP_StairHead;
	sFeatures.uiUpper = 1;
	MakeBuildingPattern(&sFeatures, &sStair);
	AssertBool(true, HasRoomPart(&sStair, RP_Flight));
	MakeRoomPart(&sPart, &sStair, RP_Flight);
	AssertInt(CountStair(&sStair), CountStair(&sPart));

	sFeatures.uiPart = BP_StairTop;
	sFeatures.uiUpper = 0;
	sFeatures.uiBottom = 0;
	sFeatures.uiInside = 0;
	MakeBuildingPattern(&sFeatures, &sStair);
	AssertBool(true, HasRoomPart(&sStair, RP_Landing));
	MakeRoomPart(&sPart, &sStair, RP_Landing);
	AssertTrue(CountStair(&sPart) > PATTERN_SIZE);
	AssertTrue(CountStair(&sPart) < CountStair(&sStair));	//The railing's the storey's own.
}


//////////////////////////////////////////////////////////////////////////
//
// Only the fine cell where the next ones' walls meet, and it's cut off as low as they are.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomPartsCorner(void)
{
	SFinePattern	sRoom;
	SFinePattern	sPart;

	MakeTestRoom(&sRoom, 0, BUILDING_CORNER);
	AssertInt(FK_InsideTile, sRoom.auiKinds[GetFineIndex(0, 0, FLOOR_SURFACE_Z + 1)]);
	AssertInt(PATTERN_SIZE - 1, GetTop(&sRoom, 0, 0));
	AssertInt(FLOOR_SURFACE_Z, GetTop(&sRoom, 1, 0));
	AssertInt(FLOOR_SURFACE_Z, GetTop(&sRoom, 0, 1));
	AssertBool(true, HasRoomPart(&sRoom, RP_Cut));
	MakeRoomPart(&sPart, &sRoom, RP_Cut);
	AssertInt(FLOOR_SURFACE_Z + 2, GetTop(&sPart, 0, 0));

	//An outside wall that's there already stays.
	MakeTestRoom(&sRoom, 1 << CS_North, BUILDING_CORNER);
	AssertBool(false, sRoom.auiKinds[GetFineIndex(0, 0, 5)] == FK_InsideTile);
}


/** A half of a storey with a door from the room to the west of it, and its way in, if it has one, on eSide. **/
static void MakeTestDoors(SFinePattern* psDest, EWallOpening eOpening, ECitySide eSide, bool bDoor, bool bUpper, bool bVault = false)
{
	SBuildingFeatures	sFeatures;

	memset(&sFeatures, 0, sizeof(SBuildingFeatures));
	sFeatures.uiPart = BP_Storey;
	sFeatures.uiUpper = bUpper ? 1 : 0;
	sFeatures.uiWalls = 1 << eSide;
	sFeatures.uiOpening = (uint8)eOpening;
	sFeatures.uiSide = (uint8)eSide;
	sFeatures.uiInside = (1 << CS_West) | (1 << (CS_West + BUILDING_WAY_SHIFT));
	sFeatures.uiInsideDoor = (uint8)((bDoor ? 1 << CS_West : 0) | (bVault ? 1 << (CS_West + BUILDING_VAULT_SHIFT) : 0));
	sFeatures.uiFinish = IF_Tiles;
	sFeatures.uiFloor = IL_Tile;
	MakeBuildingPattern(&sFeatures, psDest);
}


//////////////////////////////////////////////////////////////////////////
//
// A door and its frame are whole where the wall they're in is cut off low: the lower half in the cut, and the upper over it, which is with
// the far walls or, on a near side, by itself.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomPartsDoors(void)
{
	SFinePattern	sRoom;
	SFinePattern	sPart;
	int32			iDoor;
	int32			i;

	for (iDoor = 0; iDoor < 2; iDoor++)
	{
		MakeTestDoors(&sRoom, WO_Door, CS_South, iDoor != 0, false);
		MakeRoomPart(&sPart, &sRoom, RP_Cut);
		AssertInt(PATTERN_SIZE - 1, GetTop(&sPart, 0, 1));
		AssertInt(PATTERN_SIZE - 1, GetTop(&sPart, 0, 6));
		AssertInt((iDoor != 0) ? PATTERN_SIZE - 1 : FLOOR_SURFACE_Z, GetTop(&sPart, 0, 4));
		AssertInt(ROOM_CUT_Z - 1, GetTop(&sPart, 0, 0));
		for (i = 1; i < PATTERN_SIZE - 1; i++)
		{
			AssertInt(PATTERN_SIZE - 1, GetTop(&sPart, i, 7));
		}
		AssertInt(ROOM_CUT_Z - 1, GetTop(&sPart, 7, 7));
		AssertInt(ROOM_CUT_Z - 1, GetTop(&sPart, 0, 7));
		MakeRoomPart(&sPart, &sRoom, RP_CutFront);
		AssertInt(PATTERN_SIZE - 1, GetTop(&sPart, 4, 7));
		AssertInt(-1, GetTop(&sPart, 0, 4));

		MakeTestDoors(&sRoom, WO_Door, CS_South, iDoor != 0, true);
		AssertInt(PATTERN_SIZE - 1, GetTop(&sRoom, 4, 7));
		AssertBool(true, HasRoomPart(&sRoom, RP_Far));
		MakeRoomPart(&sPart, &sRoom, RP_Far);
		AssertInt(-1, GetTop(&sPart, 0, 0));
		AssertInt(3, GetTop(&sPart, 0, 1));
		AssertInt(3, GetTop(&sPart, 0, 4));		//The frame goes over it.
		AssertInt((iDoor != 0) ? FK_InsideDoor : FK_Air, sPart.auiKinds[GetFineIndex(0, 4, 0)]);
		AssertInt(-1, GetTop(&sPart, 4, 7));
		AssertBool(true, HasRoomPart(&sRoom, RP_NearDoors));
		MakeRoomPart(&sPart, &sRoom, RP_NearDoors);
		AssertInt(-1, GetTop(&sPart, 0, 4));
		AssertInt(-1, GetTop(&sPart, 0, 7));
		AssertInt(3, GetTop(&sPart, 1, 7));
		AssertInt(3, GetTop(&sPart, 4, 7));
		AssertInt(FK_Door, sPart.auiKinds[GetFineIndex(4, 7, 0)]);
	}

	//A vault has a door of its own.
	MakeTestDoors(&sRoom, WO_Door, CS_South, true, true, true);
	AssertInt(FK_VaultDoor, sRoom.auiKinds[GetFineIndex(0, 4, 0)]);
	AssertTrue(IsDoorKind(FK_VaultDoor) && IsSlidingDoorKind(FK_VaultDoor) && !IsStreetDoorKind(FK_VaultDoor));

	//A lorry's door is one as well, but not a shop's window, nor a wall with neither.
	MakeTestDoors(&sRoom, WO_Shutter, CS_East, false, true);
	AssertBool(true, HasRoomPart(&sRoom, RP_NearDoors));
	MakeTestDoors(&sRoom, WO_Shop, CS_East, false, true);
	AssertBool(false, HasRoomPart(&sRoom, RP_NearDoors));
	MakeTestDoors(&sRoom, WO_Window, CS_East, false, true);
	AssertBool(false, HasRoomPart(&sRoom, RP_NearDoors));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestRoomParts(void)
{
	BeginTests();

	TestRoomPartsWalls();
	TestRoomPartDry();
	TestRoomPartsCutTops();
	TestRoomPartsHas();
	TestRoomPartsCorner();
	TestRoomPartsDoors();
	TestRoomPartsSteps(CS_South);
	TestRoomPartsSteps(CS_East);

	TestStatistics();
}

