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
#include <string.h>
#include "BuildingPatterns.h"
#include "CityRooms.h"


const SRoomKind	gasRoomKinds[RK_Max] =
{
	//							Walls.			Floor.
	{"undivided",		'.',	IF_Plaster,		IL_Style,		9,	true},
	{"corridor",		' ',	IF_Concrete,	IL_Concrete,	0,	true},
	{"lobby",			' ',	IF_Concrete,	IL_Tile,		0,	true},
	{"stair",			'#',	IF_Concrete,	IL_Concrete,	9,	true},
	{"hall",			'h',	IF_Sheet,		IL_Concrete,		0,	true},
	{"living room",		'L',	IF_Plaster,		IL_Patterned,	1,	true},
	{"kitchen",			'K',	IF_Tiles,		IL_Lino,		3,	true},
	{"bedroom",			'B',	IF_Plaster,		IL_Carpet,		5,	true},
	{"bathroom",		'w',	IF_Tiles,		IL_Tile,		6,	false},
	{"studio",			'S',	IF_Plaster,		IL_Concrete,		2,	true},
	{"open-plan room",	'O',	IF_Plaster,		IL_Carpet,		2,	true},
	{"shack",			'X',	IF_Sheet,		IL_Tread,		2,	true},
	{"shared kitchen",	'K',	IF_Tiles,		IL_Lino,		1,	true},
	{"pods",			'P',	IF_Sheet,		IL_Tile,		4,	false},
	{"bunk room",		'U',	IF_Sheet,		IL_Concrete,	4,	true},
	{"common room",		'C',	IF_Concrete,	IL_Tile,		2,	true},
	{"washroom",		'W',	IF_Tiles,		IL_Tile,		6,	false},
	{"store",			's',	IF_Concrete,	IL_Concrete,	7,	false},
	{"bin room",		'b',	IF_Concrete,	IL_Concrete,	7,	false},
	{"boiler room",		'o',	IF_Concrete,	IL_Concrete,	7,	false},
	{"reception",		' ',	IF_Concrete,	IL_Tile,		0,	true},
	{"toilets",			'W',	IF_Tiles,		IL_Tile,		6,	false},
	{"canteen",			'C',	IF_Tiles,		IL_Lino,		2,	true},
	{"employment office",	'E',	IF_Plaster,		IL_Lino,		2,	true},
	{"post room",		'p',	IF_Sheet,		IL_Concrete,	5,	false},
	{"archive",			'a',	IF_Sheet,		IL_Concrete,	6,	false},
	{"office",			'F',	IF_Partition,	IL_Carpet,		4,	true},
	{"open-plan office",	'O',	IF_Plaster,		IL_Carpet,		1,	true},
	{"meeting room",	'm',	IF_Partition,	IL_Carpet,		5,	true},
	{"terminal pool",	'T',	IF_Plaster,		IL_Carpet,		1,	true},
	{"supervisor's box",	'v',	IF_Partition,	IL_Carpet,		5,	true},
	{"secretary's room",	'y',	IF_Panels,		IL_Carpet,		1,	true},
	{"manager's office",	'M',	IF_Panels,		IL_Patterned,	5,	true},
	{"boardroom",		'D',	IF_Panels,		IL_Patterned,	4,	true},
	{"machine room",	'X',	IF_Sheet,		IL_Raised,		1,	false},
	{"tape library",	't',	IF_Sheet,		IL_Raised,		4,	false},
	{"printer room",	'r',	IF_Partition,	IL_Raised,		4,	false},
	{"operators' room",	'c',	IF_Partition,	IL_Raised,		2,	false},
	{"telephone exchange",	'x',	IF_Sheet,		IL_Raised,		1,	false},
	{"agency",			'A',	IF_Partition,	IL_Raised,		1,	true},
	{"squat",			'q',	IF_Plaster,		IL_Concrete,	1,	true},
	{"passage",			' ',	IF_Neon,		IL_Tread,		0,	true},
	{"noodle bar",		'N',	IF_Tiles,		IL_Tile,		1,	true},
	{"galley",			'k',	IF_Tiles,		IL_Tread,		4,	false},
	{"bar",				'R',	IF_Neon,		IL_Tread,		1,	true},
	{"card room",		'd',	IF_Sheet,		IL_Patterned,	4,	false},
	{"corner shop",		'G',	IF_Sheet,		IL_Tile,		1,	true},
	{"stockroom",		's',	IF_Concrete,	IL_Concrete,	5,	false},
	{"pawn shop",		'$',	IF_Sheet,		IL_Tread,		1,	true},
	{"repair shop",		'e',	IF_Sheet,		IL_Tread,		1,	true},
	{"laundrette",		'l',	IF_Tiles,		IL_Tile,		1,	true},
	{"changing room",	'H',	IF_Tiles,		IL_Tile,		1,	true},
	{"baths",			'~',	IF_Tiles,		IL_Tile,		4,	false},
	{"barber's",		'j',	IF_Tiles,		IL_Tile,		1,	true},
	{"games arcade",	'g',	IF_Neon,		IL_Tread,		1,	true},
	{"club",			'%',	IF_Neon,		IL_Lit,			1,	true},
	{"karaoke",			'z',	IF_Neon,		IL_Tread,		1,	true},
	{"karaoke booth",	'i',	IF_Neon,		IL_Carpet,		4,	false},
	{"clinic",			'+',	IF_Tiles,		IL_Tile,		1,	true},
	{"surgery",			'u',	IF_Tiles,		IL_Tile,		4,	false},
	{"pharmacy",		'f',	IF_Sheet,		IL_Tile,		1,	true},
	{"bank",			'M',	IF_Sheet,		IL_Tile,		1,	true},
	{"vault",			'W',	IF_Concrete,	IL_Tread,		6,	false},
	{"showroom",		'$',	IF_Tiles,		IL_Tile,		1,	true},
	{"scooter shop",	'$',	IF_Sheet,		IL_Concrete,	1,	true},
	{"market",			'*',	IF_Sheet,		IL_Concrete,	1,	true},
	{"supermarket",		'G',	IF_Sheet,		IL_Tile,		1,	true},
	{"toy shop",		'$',	IF_Neon,		IL_Lino,		1,	true},
	{"factory floor",	'Y',	IF_Sheet,		IL_Tread,		1,	true},
	{"assembly floor",	'Z',	IF_Sheet,		IL_Tread,		1,	true},
	{"foreman's office",	'v',	IF_Partition,	IL_Tread,		5,	true},
	{"workshop",		'J',	IF_Sheet,		IL_Concrete,	1,	true},
	{"locker room",		'H',	IF_Tiles,		IL_Tile,		6,	false},
	{"parts store",		's',	IF_Sheet,		IL_Concrete,	6,	false},
	{"warehouse",		'Q',	IF_Sheet,		IL_Concrete,	1,	false},
	{"dispatch office",	'd',	IF_Partition,	IL_Tread,		5,	true},
	{"garage",			'V',	IF_Sheet,		IL_Concrete,	1,	false},
	{"charge room",		'I',	IF_Sheet,		IL_Tile,		1,	true},
	{"cell",			'=',	IF_Concrete,	IL_Concrete,	6,	false},
	{"interview room",	'i',	IF_Sheet,		IL_Tile,		5,	false},
	{"radio room",		'r',	IF_Sheet,		IL_Raised,		4,	false},
	{"evidence store",	'a',	IF_Concrete,	IL_Tread,		6,	false},
	{"ward",			'+',	IF_Tiles,		IL_Tile,		4,	true},
	{"operating theatre",	'u',	IF_Tiles,		IL_Tile,		4,	false},
	{"scanner room",	'n',	IF_Tiles,		IL_Raised,		4,	false},
	{"classroom",		'c',	IF_Plaster,		IL_Tile,		4,	true},
	{"nursery",			'y',	IF_Plaster,		IL_Lino,		4,	true},
	{"turbine hall",	'X',	IF_Sheet,		IL_Tread,		1,	false},
	{"switch room",		'x',	IF_Sheet,		IL_Raised,		5,	false},
	{"control room",	'o',	IF_Partition,	IL_Raised,		4,	false},
	{"pump hall",		'~',	IF_Sheet,		IL_Tread,		1,	false},
	{"shrine",			'$',	IF_Neon,		IL_Tread,		1,	true},
	{"plant room",		'o',	IF_Concrete,	IL_Concrete,	9,	false},
	{"prison cell",		'=',	IF_Concrete,	IL_Concrete,	6,	true},
	{"visiting room",	'i',	IF_Sheet,		IL_Tile,		1,	true},
};


const char* const	gaszHomeNames[HK_Max] =
{
	"none",
	"squats",
	"shacks",
	"pod rooms",
	"bunk rooms",
	"studios",
	"hotel rooms",
	"caretakers' flats",
	"shared flats",
	"homes over shops",
	"family flats",
	"houses",
	"open-plan homes",
	"penthouses",
	"firms",
	"computer bureaux",
	"telephone exchanges",
	"agencies",
	"shops",
	"factories",
	"workshops",
	"warehouses",
	"depots",
	"police stations",
	"hospitals",
	"schools",
	"power and water stations",
	"shrines",
	"prisons",
};


//////////////////////////////////////////////////////////////////////////
//
// Whether it's lived in, or a firm's, that those who work there have to themselves, or somewhere that anybody can go into.
//
//////////////////////////////////////////////////////////////////////////
bool IsHomeKind(uint8 uiKind) { return (uiKind > HK_None) && (uiKind < HK_Firm); }


//////////////////////////////////////////////////////////////////////////
//
// How many can live in it: nobody does in a firm or a shop.
//
//////////////////////////////////////////////////////////////////////////
int32 GetLivingIn(const SCityHome* psHome) { return IsHomeKind(psHome->uiKind) ? psHome->uiBeds : 0; }
bool IsFirmKind(uint8 uiKind) { return (uiKind >= HK_Firm) && (uiKind < HK_Max) && !IsOpenKind(uiKind); }
bool IsOpenKind(uint8 uiKind) { return (uiKind == HK_Shop) || (uiKind == HK_Hospital) || (uiKind == HK_Shrine) || (uiKind == HK_Police); }


//////////////////////////////////////////////////////////////////////////
//
// The layout outlives it.
//
//////////////////////////////////////////////////////////////////////////
void CCityRooms::Init(CCityLayout* pcLayout)
{
	size	ui;

	mpcLayout = pcLayout;
	masLots.Init();
	masCells.Init();
	masRooms.Init();
	masHomes.Init();
	masCores.Init();
	masCrossings.Init();
	if (pcLayout->GetLots()->NumElements() > 0)
	{
		masLots.AddNum(pcLayout->GetLots()->NumElements());
		masLots.Zero();
		for (ui = 0; ui < masLots.NumElements(); ui++)
		{
			masLots.Get(ui)->uiFirstCell = UINT32_MAX;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityRooms::Kill(void)
{
	masCrossings.Kill();
	masCores.Kill();
	masHomes.Kill();
	masRooms.Kill();
	masCells.Kill();
	masLots.Kill();
	mpcLayout = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A lot whose storeys are to be divided, once it's known how many it has.
// Its rooms and homes are those added before the next is.
//
//////////////////////////////////////////////////////////////////////////
void CCityRooms::AddLot(size uiLot)
{
	SLayoutLot*	psLot;
	SLotRooms*	psRooms;
	size		uiCells;

	psLot = mpcLayout->GetLots()->Get(uiLot);
	psRooms = masLots.Get(uiLot);
	psRooms->uiFirstCell = (uint32)masCells.NumElements();
	psRooms->uiFirstRoom = (uint16)masRooms.NumElements();
	psRooms->uiFirstHome = (uint16)masHomes.NumElements();
	psRooms->uiRooms = 0;
	psRooms->uiHomes = 0;
	psRooms->uiFirstCore = (uint16)masCores.NumElements();
	psRooms->uiCores = 0;
	uiCells = (size)psLot->cRect.GetWidth() * psLot->cRect.GetHeight() * psLot->iStoreys;
	masCells.AddNum(uiCells);
	memset(masCells.Get(psRooms->uiFirstCell), 0, uiCells * sizeof(SRoomCell));
	for (; uiCells > 0; uiCells--)
	{
		masCells.Get(psRooms->uiFirstCell + uiCells - 1)->uiRoom = CITY_NONE;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Of the last lot added.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRooms::AddHome(SCityHome* psHome)
{
	masHomes.Add(psHome);
	masLots.Get(psHome->uiLot)->uiHomes++;
	return (uint16)(masHomes.NumElements() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// One of the last lot's that was added, which has no rooms.  Those after it are numbered one less.
//
//////////////////////////////////////////////////////////////////////////
void CCityRooms::RemoveHome(uint16 uiHome)
{
	SLotRooms*	psLot;
	SCityRoom*	psRoom;
	size		ui;

	psLot = masLots.Get(masHomes.Get(uiHome)->uiLot);
	for (ui = psLot->uiFirstRoom; ui < masRooms.NumElements(); ui++)
	{
		psRoom = masRooms.Get(ui);
		psRoom->uiHome = (uint16)(((psRoom->uiHome != CITY_NONE) && (psRoom->uiHome > uiHome)) ? psRoom->uiHome - 1 : psRoom->uiHome);
	}
	masHomes.RemoveAt(uiHome, true);
	psLot->uiHomes--;
}


//////////////////////////////////////////////////////////////////////////
//
// Of the last lot added.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRooms::AddRoom(SCityRoom* psRoom)
{
	masRooms.Add(psRoom);
	masLots.Get(psRoom->uiLot)->uiRooms++;
	return (uint16)(masRooms.NumElements() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The last lot's that was added.
//
//////////////////////////////////////////////////////////////////////////
void CCityRooms::AddCore(size uiLot, SRoomCore* psCore)
{
	masCores.Add(psCore);
	masLots.Get(uiLot)->uiCores++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SLotRooms* CCityRooms::GetLot(size uiLot) { return masLots.Get(uiLot); }
CInt32Rect* CCityRooms::GetRect(size uiLot) { return &mpcLayout->GetLots()->Get(uiLot)->cRect; }
size CCityRooms::NumLots(void) const { return masLots.NumElements(); }
size CCityRooms::NumRooms(void) const { return masRooms.NumElements(); }
size CCityRooms::NumHomes(void) const { return masHomes.NumElements(); }
size CCityRooms::NumCores(void) const { return masCores.NumElements(); }
SCityRoom* CCityRooms::GetRoom(size uiRoom) { return masRooms.Get(uiRoom); }
CArrayCityRoom* CCityRooms::GetRooms(void) { return &masRooms; }
SCityHome* CCityRooms::GetHome(size uiHome) { return masHomes.Get(uiHome); }
ELotUse CCityRooms::GetUse(const SCityRoom* psRoom) { return mpcLayout->GetLots()->Get(psRoom->uiLot)->eUse; }
SRoomCore* CCityRooms::GetCore(size uiCore) { return masCores.Get(uiCore); }
size CCityRooms::NumCrossings(void) const { return masCrossings.NumElements(); }
SRoomCrossing* CCityRooms::GetCrossing(size uiCrossing) { return masCrossings.Get(uiCrossing); }
void CCityRooms::AddCrossing(SRoomCrossing* psCrossing) { masCrossings.Add(psCrossing); }


//////////////////////////////////////////////////////////////////////////
//
// The core that's the glass lift of the building that one's in, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRooms::FindGlass(uint16 uiCore)
{
	uint16	uiNext;

	uiNext = uiCore;
	do
	{
		if (GetCore(uiNext)->bGlass)
		{
			return uiNext;
		}
		uiNext = GetCore(uiNext)->uiNext;
	}
	while (uiNext != uiCore);
	return CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// CITY_NONE where there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRooms::GetLotAt(int32 x, int32 y)
{
	SLayoutCell*	psCell;

	psCell = mpcLayout->GetCell(x, y);
	return (psCell != NULL) ? psCell->uiLot : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of its buildings has rooms.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRooms::IsDivided(size uiLot) { return masLots.Get(uiLot)->uiFirstCell != UINT32_MAX; }


//////////////////////////////////////////////////////////////////////////
//
// NULL if the place isn't in a lot that's divided, or is over all of it.
//
//////////////////////////////////////////////////////////////////////////
SRoomCell* CCityRooms::GetCell(int32 x, int32 y, int32 iStorey)
{
	SLayoutCell*	psCell;
	SLayoutLot*		psLot;
	uint32			uiFirst;

	psCell = mpcLayout->GetCell(x, y);
	if ((psCell == NULL) || (psCell->uiLot == CITY_NONE) || !IsDivided(psCell->uiLot))
	{
		return NULL;
	}
	psLot = mpcLayout->GetLots()->Get(psCell->uiLot);
	if ((iStorey < 0) || (iStorey >= psLot->iStoreys))
	{
		return NULL;
	}
	uiFirst = masLots.Get(psCell->uiLot)->uiFirstCell;
	return masCells.Get((size)uiFirst + ((size)iStorey * psLot->cRect.GetHeight() + y - psLot->cRect.GetTop()) * psLot->cRect.GetWidth() + x - psLot->cRect.GetLeft());
}


//////////////////////////////////////////////////////////////////////////
//
// Which room a game cell of a storey is of, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRooms::GetRoomAt(int32 x, int32 y, int32 iStorey)
{
	SRoomCell*	psCell;

	psCell = GetCell(x, y, iStorey);
	return (psCell != NULL) ? psCell->uiRoom : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// ERoomKind.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityRooms::GetKind(int32 x, int32 y, int32 iStorey)
{
	SRoomCell*	psCell;

	psCell = GetCell(x, y, iStorey);
	return ((psCell != NULL) && (psCell->uiRoom != CITY_NONE)) ? masRooms.Get(psCell->uiRoom)->uiKind : (uint8)RK_None;
}


//////////////////////////////////////////////////////////////////////////
//
// The game cell that the wall on a side of one is kept with, and the side of
// that it's on: a wall to the south or the east is the next cell's to the north
// or the west.
//
//////////////////////////////////////////////////////////////////////////
SRoomCell* CCityRooms::GetWallCell(int32 x, int32 y, int32 iStorey, ECitySide* peSide)
{
	SInt32Vec2	sBeside;

	if (!IsSeenSide(*peSide))
	{
		return GetCell(x, y, iStorey);
	}
	sBeside = GetBeside(x, y, *peSide);
	*peSide = GetOppositeSide(*peSide);
	return GetCell(sBeside.x, sBeside.y, iStorey);
}


//////////////////////////////////////////////////////////////////////////
//
// Which room's light comes out through glass there: its own storey's, or the one's under it if it's a roof's.  CITY_NONE if neither's a room.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityRooms::GetRoomBehind(int32 x, int32 y, int32 iStorey)
{
	uint16	uiRoom;

	uiRoom = GetRoomAt(x, y, iStorey);
	return ((uiRoom == CITY_NONE) && (iStorey > 0)) ? GetRoomAt(x, y, iStorey - 1) : uiRoom;
}


//////////////////////////////////////////////////////////////////////////
//
// A way through the wall, with a door in it or not.
//
//////////////////////////////////////////////////////////////////////////
void CCityRooms::PutDoor(int32 x, int32 y, int32 iStorey, ECitySide eSide, bool bDoor)
{
	SRoomCell*	psCell;

	psCell = GetWallCell(x, y, iStorey, &eSide);
	psCell->uiDoors |= (1 << eSide) | (bDoor ? (1 << (eSide + ROOM_DOOR_SHIFT)) : 0);
}


//////////////////////////////////////////////////////////////////////////
//
// What's between a game cell of a storey and the next one to a side of it:
// ROOM_WALL_...
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityRooms::GetWall(int32 x, int32 y, int32 iStorey, ECitySide eSide)
{
	SRoomCell*	psCell;

	psCell = GetWallCell(x, y, iStorey, &eSide);
	if ((psCell == NULL) || ((psCell->uiWalls & (1 << eSide)) == 0))
	{
		return ROOM_WALL_NONE;
	}
	return (uint8)(ROOM_WALL_WHOLE + ((psCell->uiDoors >> eSide) & 1) + ((psCell->uiDoors >> (eSide + ROOM_DOOR_SHIFT)) & 1));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone can go from one game cell of a divided storey to the
// next.  Outside walls aren't its to know about.
//
//////////////////////////////////////////////////////////////////////////
bool CCityRooms::CanPass(int32 x, int32 y, int32 iStorey, ECitySide eSide)
{
	return GetWall(x, y, iStorey, eSide) != ROOM_WALL_WHOLE;
}


//////////////////////////////////////////////////////////////////////////
//
// How many can live on a lot.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityRooms::CountPeople(size uiLot)
{
	SLotRooms*	psLot;
	size		ui;
	int32		iPeople;

	psLot = masLots.Get(uiLot);
	iPeople = 0;
	for (ui = 0; ui < psLot->uiHomes; ui++)
	{
		iPeople += GetLivingIn(masHomes.Get((size)psLot->uiFirstHome + ui));
	}
	return iPeople;
}


//////////////////////////////////////////////////////////////////////////
//
// A storey's rooms by their letters, with the walls and doors between
// them: a line for what's on the north of each row of game cells and one
// for the row.  * is a door onto a roof.
//
//////////////////////////////////////////////////////////////////////////
void CCityRooms::DrawPlan(CChars* pszDest, size uiLot, int32 iStorey)
{
	static const char* const	aszNorth[] = {"+  ", "+--", "+  ", "+=="};
	static const char* const	aszWest[] = {" ", "|", " ", ":"};
	CInt32Rect*					pcRect;
	SRoomCell*					psCell;
	int32						x;
	int32						y;

	pcRect = &mpcLayout->GetLots()->Get(uiLot)->cRect;
	for (y = pcRect->GetTop(); y < pcRect->GetBottom(); y++)
	{
		for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
		{
			pszDest->Append(aszNorth[GetWall(x, y, iStorey, CS_North)]);
		}
		pszDest->Append("\n");
		for (x = pcRect->GetLeft(); x < pcRect->GetRight(); x++)
		{
			psCell = GetCell(x, y, iStorey);
			pszDest->Append(aszWest[GetWall(x, y, iStorey, CS_West)]);
			pszDest->Append(((psCell == NULL) || (psCell->uiRoom == CITY_NONE)) ? '.' : gasRoomKinds[masRooms.Get(psCell->uiRoom)->uiKind].cLetter);
			pszDest->Append(((psCell != NULL) && (psCell->uiRoofDoors != 0)) ? '*' : ' ');
		}
		pszDest->Append("\n");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many homes there are of each kind, and rooms.
//
//////////////////////////////////////////////////////////////////////////
void CCityRooms::Report(CChars* pszDest)
{
	int32	aiHomes[HK_Max];
	int32	iPeople;
	size	ui;

	memset(aiHomes, 0, sizeof(aiHomes));
	iPeople = 0;
	for (ui = 0; ui < masHomes.NumElements(); ui++)
	{
		aiHomes[masHomes.Get(ui)->uiKind]++;
		iPeople += GetLivingIn(masHomes.Get(ui));
	}
	pszDest->Append((uint64)masRooms.NumElements())->Append(" rooms, and ")->Append((uint64)masHomes.NumElements())->Append(" homes for ")->Append(iPeople)->Append(" people:");
	for (ui = 1; ui < HK_Max; ui++)
	{
		pszDest->Append((ui == 1) ? " " : ", ")->Append(aiHomes[ui])->Append(" ")->Append(gaszHomeNames[ui]);
	}
	pszDest->Append("\n");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's locked in there, by an ERoomKind.
//
//////////////////////////////////////////////////////////////////////////
bool IsCellKind(uint8 uiRoomKind) { return (uiRoomKind == RK_Cell) || (uiRoomKind == RK_PrisonCell); }

