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
#include "BaseLib/IntegerHelper.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "CityRooms.h"
#include "CitySides.h"
#include "RoomAir.h"
#include "SavedItems.h"


#define AIR_WITHIN			1.5f		//Air that goes from one square of a room to the next in a minute, for each game cell along the line between them,
#define AIR_WAY				0.5f		//by a doorway with no door,
#define AIR_DOOR			0.12f		//by a door, that's mostly shut,
#define AIR_STAIR_UP		0.7f		//up a flight,
#define AIR_STAIR_DOWN		0.25f		//and down it.
#define AIR_STREET_DOOR		0.15f
#define HEAT_WALL			0.012f		//Heat for each game cell of a wall inside,
#define HEAT_FLOOR			0.012f		//of a floor,
#define HEAT_OUTSIDE		0.02f		//and of a wall that has the street or the roof on its other side.
#define AIR_DRAUGHT			0.006f		//Round the edges of what's shut, for each game cell of those.
#define SMOKE_SETTLES		0.01f		//Of 1 in a minute.
#define COOLED_DEGREES		20.0f		//What a cooler would get a room to.
#define AIR_SMALLEST		0.0005f


//A way while they're made, one for each game cell that it's along.
struct SAirWayMade
{
	uint32	uiFrom;
	SAirWay	sWay;
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomAir::Init(void)
{
	mpcRooms = NULL;
	masCells.Init();
	masWays.Init();
	mauiFirst.Init();
	masNow.Init();
	masNext.Init();
	mafHeats.Init();
	mafSmokes.Init();
	mafCools.Init();
	mfOutside = AIR_OUTSIDE_DEGREES;
	miPart = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomAir::Kill(void)
{
	mafCools.Kill();
	mafSmokes.Kill();
	mafHeats.Kill();
	masNext.Kill();
	masNow.Kill();
	mauiFirst.Kill();
	masWays.Kill();
	masCells.Kill();
	mpcRooms = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void Zero(CArrayTemplate<float32>* pafDest, size uiNum)
{
	pafDest->ReInit();
	pafDest->AddNum(uiNum);
	pafDest->Zero();
}


//////////////////////////////////////////////////////////////////////////
//
// As it was read, or all as it is outside.  What's open and what's cooled comes after.
//
//////////////////////////////////////////////////////////////////////////
void CRoomAir::Make(CCityRooms* pcRooms)
{
	mpcRooms = pcRooms;
	MakeCells();
	MakeWays();
	masNow.ReInit();
	masNow.AddNum(masCells.NumElements());
	masNow.Zero();
	masNext.ReInit();
	masNext.AddNum(masCells.NumElements());
	masNext.Zero();
	Zero(&mafHeats, masCells.NumElements());
	Zero(&mafSmokes, masCells.NumElements());
	Zero(&mafCools, masCells.NumElements());
	miPart = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoomAir::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(pcFile->WriteFloat(mfOutside));
	ReturnOnFalse(pcFile->WriteInt32(miPart));
	ReturnOnFalse(WriteItems(pcFile, &masNow));
	ReturnOnFalse(WriteItems(pcFile, &masNext));
	ReturnOnFalse(WriteItems(pcFile, &mafHeats));
	ReturnOnFalse(WriteItems(pcFile, &mafSmokes));
	return WriteItems(pcFile, &mafCools);
}
bool CRoomAir::Read(CFileReader* pcFile)
{
	ReturnOnFalse(pcFile->ReadFloat(&mfOutside));
	ReturnOnFalse(pcFile->ReadInt32(&miPart));
	ReturnOnFalse(ReadAllItems(pcFile, &masNow));
	ReturnOnFalse(ReadAllItems(pcFile, &masNext));
	ReturnOnFalse(ReadAllItems(pcFile, &mafHeats));
	ReturnOnFalse(ReadAllItems(pcFile, &mafSmokes));
	return ReadAllItems(pcFile, &mafCools);
}


//////////////////////////////////////////////////////////////////////////
//
// The squares of each room, in the order that the first game cell of each comes.
//
//////////////////////////////////////////////////////////////////////////
void CRoomAir::MakeCells(void)
{
	SCityRoom*	psRoom;
	SRoomCell*	psCell;
	SAirCell	sCell;
	uint32		uiCell;
	size		ui;
	int32		x;
	int32		y;

	masCells.ReInit();
	mauiFirst.ReInit();
	mauiFirst.AddNum(mpcRooms->NumRooms() + 1);
	memset(&sCell, 0, sizeof(SAirCell));
	for (ui = 0; ui < mpcRooms->NumRooms(); ui++)
	{
		psRoom = mpcRooms->GetRoom(ui);
		*mauiFirst.Get(ui) = (uint32)masCells.NumElements();
		*mauiFirst.Get(ui + 1) = (uint32)masCells.NumElements();
		for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
		{
			for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
			{
				psCell = mpcRooms->GetCell(x, y, psRoom->uiStorey);
				if ((psCell == NULL) || (psCell->uiRoom != ui))
				{
					continue;
				}
				uiCell = Find((uint16)ui, x, y);
				if (uiCell == AIR_NONE)
				{
					uiCell = (uint32)masCells.NumElements();
					sCell.uiRoom = (uint16)ui;
					sCell.uiSquareX = (uint16)(x / AIR_SQUARE);
					sCell.uiSquareY = (uint16)(y / AIR_SQUARE);
					masCells.Add(&sCell);
					*mauiFirst.Get(ui + 1) = (uint32)masCells.NumElements();
				}
				masCells.Get(uiCell)->uiCells++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomAir::AddWay(CArrayTemplate<SAirWayMade>* pasMade, uint32 uiFrom, uint32 uiTo, float32 fIn, float32 fOut, float32 fLeaks)
{
	SAirWayMade	sMade;

	sMade.uiFrom = uiFrom;
	sMade.sWay.uiTo = uiTo;
	sMade.sWay.fIn = fIn;
	sMade.sWay.fOut = fOut;
	sMade.sWay.fLeaks = fLeaks;
	pasMade->Add(&sMade);
	sMade.uiFrom = uiTo;
	sMade.sWay.uiTo = uiFrom;
	sMade.sWay.fIn = fOut;
	sMade.sWay.fOut = fIn;
	pasMade->Add(&sMade);
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell's to the south, to the east and up, and what of it is against the outside.
//
//////////////////////////////////////////////////////////////////////////
void CRoomAir::AddWaysOf(CArrayTemplate<SAirWayMade>* pasMade, SInt32Vec3 sPlace)
{
	SRoomCell*	psCell;
	SRoomCell*	psBeside;
	SInt32Vec2	sBeside;
	uint32		uiCell;
	uint32		uiTo;
	float32		fAir;
	int32		iSide;
	uint8		uiWall;
	bool		bStair;

	psCell = mpcRooms->GetCell(sPlace.x, sPlace.y, sPlace.z);
	uiCell = Find(psCell->uiRoom, sPlace.x, sPlace.y);
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		sBeside = GetBeside(sPlace.x, sPlace.y, (ECitySide)iSide);
		psBeside = mpcRooms->GetCell(sBeside.x, sBeside.y, sPlace.z);
		if ((psBeside == NULL) || (psBeside->uiRoom == CITY_NONE))
		{
			masCells.Get(uiCell)->fOutside += HEAT_OUTSIDE;
			masCells.Get(uiCell)->fDraught += AIR_DRAUGHT;
			continue;
		}
		uiTo = Find(psBeside->uiRoom, sBeside.x, sBeside.y);
		if (((iSide != CS_East) && (iSide != CS_South)) || (uiTo == uiCell))
		{
			continue;
		}
		uiWall = mpcRooms->GetWall(sPlace.x, sPlace.y, sPlace.z, (ECitySide)iSide);
		if (mpcRooms->GetRect(mpcRooms->GetLotAt(sPlace.x, sPlace.y)) != mpcRooms->GetRect(mpcRooms->GetLotAt(sBeside.x, sBeside.y)))
		{
			uiWall = ROOM_WALL_WHOLE;		//Another building's.
		}
		fAir = (uiWall == ROOM_WALL_NONE) ? AIR_WITHIN : ((uiWall == ROOM_WALL_WAY) ? AIR_WAY : ((uiWall == ROOM_WALL_DOOR) ? AIR_DOOR : 0.0f));
		AddWay(pasMade, uiCell, uiTo, fAir, fAir, HEAT_WALL);
	}

	psBeside = mpcRooms->GetCell(sPlace.x, sPlace.y, sPlace.z + 1);
	if ((psBeside == NULL) || (psBeside->uiRoom == CITY_NONE))
	{
		masCells.Get(uiCell)->fOutside += HEAT_OUTSIDE;
		return;
	}
	bStair = (mpcRooms->GetRoom(psCell->uiRoom)->uiKind == RK_Core) && (mpcRooms->GetRoom(psBeside->uiRoom)->uiKind == RK_Core);
	AddWay(pasMade, uiCell, Find(psBeside->uiRoom, sPlace.x, sPlace.y), bStair ? AIR_STAIR_DOWN : 0.0f, bStair ? AIR_STAIR_UP : 0.0f, HEAT_FLOOR);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareWaysMade(const void* pvFirst, const void* pvSecond)
{
	const SAirWayMade*	psFirst;
	const SAirWayMade*	psSecond;

	psFirst = (const SAirWayMade*)pvFirst;
	psSecond = (const SAirWayMade*)pvSecond;
	if (psFirst->uiFrom != psSecond->uiFrom)
	{
		return (psFirst->uiFrom < psSecond->uiFrom) ? -1 : 1;
	}
	if (psFirst->sWay.uiTo != psSecond->sWay.uiTo)
	{
		return (psFirst->sWay.uiTo < psSecond->sWay.uiTo) ? -1 : 1;
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
// One for each two cells that are next to each other, whatever there is of it.
//
//////////////////////////////////////////////////////////////////////////
void CRoomAir::MakeWays(void)
{
	CArrayTemplate<SAirWayMade>	asMade;
	SCityRoom*					psRoom;
	SRoomCell*					psCell;
	SAirWayMade*				psMade;
	SAirCell*					psAir;
	SAirWay*					psWay;
	size						ui;
	int32						x;
	int32						y;

	asMade.Init();
	for (ui = 0; ui < mpcRooms->NumRooms(); ui++)
	{
		psRoom = mpcRooms->GetRoom(ui);
		for (y = psRoom->uiY; y < psRoom->uiY + psRoom->uiDepth; y++)
		{
			for (x = psRoom->uiX; x < psRoom->uiX + psRoom->uiWidth; x++)
			{
				psCell = mpcRooms->GetCell(x, y, psRoom->uiStorey);
				if ((psCell != NULL) && (psCell->uiRoom == ui))
				{
					AddWaysOf(&asMade, SInt32Vec3(x, y, psRoom->uiStorey));
				}
			}
		}
	}
	asMade.QuickSort(CompareWaysMade);

	masWays.ReInit();
	psWay = NULL;
	for (ui = 0; ui < asMade.NumElements(); ui++)
	{
		psMade = asMade.Get(ui);
		psAir = masCells.Get(psMade->uiFrom);
		if ((psWay == NULL) || (psAir->uiWays == 0) || (psWay->uiTo != psMade->sWay.uiTo))
		{
			psAir->uiFirstWay = (psAir->uiWays == 0) ? (uint32)masWays.NumElements() : psAir->uiFirstWay;
			psAir->uiWays++;
			psWay = masWays.Add();
			*psWay = psMade->sWay;
			continue;
		}
		psWay->fIn += psMade->sWay.fIn;
		psWay->fOut += psMade->sWay.fOut;
		psWay->fLeaks += psMade->sWay.fLeaks;
	}
	asMade.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CRoomAir::NumCells(void) const { return masCells.NumElements(); }
SAirCell* CRoomAir::GetCell(size uiCell) { return masCells.Get(uiCell); }
SAirWay* CRoomAir::GetWay(size uiWay) { return masWays.Get(uiWay); }
uint32 CRoomAir::GetFirst(uint16 uiRoom) { return *mauiFirst.Get(uiRoom); }
uint32 CRoomAir::NumIn(uint16 uiRoom) { return *mauiFirst.Get((size)uiRoom + 1) - *mauiFirst.Get(uiRoom); }
float32 CRoomAir::GetDegrees(uint32 uiCell) { return mfOutside + masNow.Get(uiCell)->fHot; }
float32 CRoomAir::GetSmoke(uint32 uiCell) { return masNow.Get(uiCell)->fSmoke; }
void CRoomAir::SetDegrees(uint32 uiCell, float32 fDegrees) { masNow.Get(uiCell)->fHot = fDegrees - mfOutside; }
void CRoomAir::SetSmoke(uint32 uiCell, float32 fSmoke) { masNow.Get(uiCell)->fSmoke = fSmoke; }
void CRoomAir::AddHeat(uint32 uiCell, float32 fDegrees) { *mafHeats.Get(uiCell) += fDegrees; }
void CRoomAir::AddSmoke(uint32 uiCell, float32 fSmoke) { *mafSmokes.Get(uiCell) += fSmoke; }
void CRoomAir::AddCool(uint32 uiCell, float32 fCool) { *mafCools.Get(uiCell) = fmaxf(0.0f, *mafCools.Get(uiCell) + fCool); }
void CRoomAir::Open(uint32 uiCell, float32 fMore) { masNow.Get(uiCell)->fOpen = fmaxf(0.0f, masNow.Get(uiCell)->fOpen + fMore); }
void CRoomAir::Blow(uint32 uiCell, float32 fMore) { masNow.Get(uiCell)->fBlown = fmaxf(0.0f, masNow.Get(uiCell)->fBlown + fMore); }
void CRoomAir::OpenDoor(uint32 uiCell) { masCells.Get(uiCell)->fDraught += AIR_STREET_DOOR; }


//////////////////////////////////////////////////////////////////////////
//
// The rooms are as hot as they were, and so by as much less over it as it's got warmer.
//
//////////////////////////////////////////////////////////////////////////
void CRoomAir::SetOutside(float32 fDegrees)
{
	size	ui;

	for (ui = 0; ui < masNow.NumElements(); ui++)
	{
		masNow.Get(ui)->fHot += mfOutside - fDegrees;
	}
	mfOutside = fDegrees;
}
float32 CRoomAir::GetOutside(void) { return mfOutside; }


//////////////////////////////////////////////////////////////////////////
//
// Every room's.
//
//////////////////////////////////////////////////////////////////////////
void CRoomAir::SetAllDegrees(float32 fDegrees)
{
	uint32	ui;

	for (ui = 0; ui < masNow.NumElements(); ui++)
	{
		SetDegrees(ui, fDegrees);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The cell that a game cell of a room is in, or AIR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint32 CRoomAir::Find(uint16 uiRoom, int32 x, int32 y)
{
	SAirCell*	psCell;
	uint32		ui;

	for (ui = *mauiFirst.Get(uiRoom); ui < *mauiFirst.Get((size)uiRoom + 1); ui++)
	{
		psCell = masCells.Get(ui);
		if ((psCell->uiSquareX == x / AIR_SQUARE) && (psCell->uiSquareY == y / AIR_SQUARE))
		{
			return ui;
		}
	}
	return AIR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// All of a room together.
//
//////////////////////////////////////////////////////////////////////////
float32 CRoomAir::GetRoomDegrees(uint16 uiRoom)
{
	float32	fSum;
	float32	fCells;
	uint32	ui;

	fSum = 0.0f;
	fCells = 0.0f;
	for (ui = GetFirst(uiRoom); ui < GetFirst(uiRoom) + NumIn(uiRoom); ui++)
	{
		fSum += masNow.Get(ui)->fHot * masCells.Get(ui)->uiCells;
		fCells += masCells.Get(ui)->uiCells;
	}
	return mfOutside + ((fCells > 0.0f) ? fSum / fCells : 0.0f);
}
float32 CRoomAir::GetRoomSmoke(uint16 uiRoom)
{
	float32	fSum;
	float32	fCells;
	uint32	ui;

	fSum = 0.0f;
	fCells = 0.0f;
	for (ui = GetFirst(uiRoom); ui < GetFirst(uiRoom) + NumIn(uiRoom); ui++)
	{
		fSum += masNow.Get(ui)->fSmoke * masCells.Get(ui)->uiCells;
		fCells += masCells.Get(ui)->uiCells;
	}
	return (fCells > 0.0f) ? fSum / fCells : 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// What each of them comes to in a minute.  It's what it would be if all that goes out went as it is at the end of that, so that however much air goes by it's
// never hotter than whatever it's from.
//
//////////////////////////////////////////////////////////////////////////
void CRoomAir::Work(size uiFrom, size uiEnd)
{
	const SAirCell*	psCell;
	const SAirWay*	psWay;
	const SAirNow*	pasNow;
	const SAirNow*	psNow;
	const SAirNow*	psTo;
	SAirNow*		psNext;
	float32			fBlown;
	float32			fHot;
	float32			fSmoke;
	float32			fHotOf;
	float32			fSmokeOf;
	float32			fOut;
	float32			fCools;
	size			ui;
	uint32			uiWay;

	pasNow = masNow.GetData();
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		psCell = masCells.Get(ui);
		psNow = &pasNow[ui];
		fCools = *mafCools.Get(ui);
		fHot = psNow->fHot * psCell->uiCells + *mafHeats.Get(ui) + fCools * (COOLED_DEGREES - mfOutside);
		fSmoke = psNow->fSmoke * psCell->uiCells + *mafSmokes.Get(ui);
		*mafHeats.Get(ui) = 0.0f;
		*mafSmokes.Get(ui) = 0.0f;
		fOut = (psCell->fDraught + psNow->fOpen) * (1.0f + psNow->fBlown);
		fHotOf = psCell->uiCells + fOut + psCell->fOutside + fCools;
		fSmokeOf = psCell->uiCells * (1.0f + SMOKE_SETTLES) + fOut;
		psWay = masWays.GetData() + psCell->uiFirstWay;
		for (uiWay = 0; uiWay < psCell->uiWays; uiWay++, psWay++)
		{
			psTo = &pasNow[psWay->uiTo];
			fBlown = 1.0f + psNow->fBlown + psTo->fBlown;
			fHot += psTo->fHot * (psWay->fIn * fBlown + psWay->fLeaks);
			fHotOf += psWay->fIn * fBlown + psWay->fLeaks;		//As much as comes in, so that up a stair is never hotter or colder than what's round it.
			fSmoke += psTo->fSmoke * psWay->fIn * fBlown;
			fSmokeOf += psWay->fOut * fBlown;
		}
		fHot /= fHotOf;
		fSmoke /= fSmokeOf;
		psNext = masNext.Get(ui);
		psNext->fHot = (fabsf(fHot) > AIR_SMALLEST) ? fHot : 0.0f;
		psNext->fSmoke = (fSmoke > AIR_SMALLEST) ? fSmoke : 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoomAir::Tick(void)
{
	size	ui;

	Work(masCells.NumElements() * miPart / AIR_PARTS, masCells.NumElements() * (miPart + 1) / AIR_PARTS);
	miPart++;
	if (miPart < AIR_PARTS)
	{
		return false;
	}
	miPart = 0;
	for (ui = 0; ui < masNow.NumElements(); ui++)
	{
		masNow.Get(ui)->fHot = masNext.Get(ui)->fHot;
		masNow.Get(ui)->fSmoke = masNext.Get(ui)->fSmoke;
	}
	return true;
}

