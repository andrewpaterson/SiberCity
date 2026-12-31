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
#include <math.h>
#include "AreaChanges.h"
#include "CityBehaviour.h"
#include "CityFires.h"
#include "CityNumbers.h"
#include "CityWind.h"
#include "PropPictures.h"
#include "WindowOpening.h"
#include "SmokeSources.h"


#define SMOKE_ROOFS_ONE_IN	3		//How many of the vents on roofs steam.

#define ROOM_FAN_MIDDLE		PATTERN_SIZE			//Fine cells over a room's floor that the middle of a fan in a wall is.
#define ROOM_FAN_RADIUS		1.8f					//Fine cells from there that its hole goes.
#define ROOM_VENT_RADIUS	1.6f					//The same for the top of a vent on a roof,
#define CHIMNEY_MOUTH_RADIUS	2.1f				//and for a chimney's.
#define ROOM_OPENING_EDGE	0.85f					//How much of the way to the edge of an opening the middle of a puff may be.
#define ROOM_EXIT_IN		0.3f					//Metres from a wall that it goes out through, and
#define ROOM_EXIT_OUT		0.25f					//from the other side of it that it's first seen in the street.
#define ROOM_AIRS_FROM		0.04f					//How smoky a room is from where that's seen in the street, and
#define ROOM_AIRS_FULL		0.6f					//where there's as much of it as there can be.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SSmokeSpread::Init(void)
{
	sAcross.Init(0.0f, 0.0f, 0.0f);
	sUp.Init(0.0f, 0.0f, 0.0f);
	bRound = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SSmokeSpread::InitMouth(float32 fRadius)
{
	sAcross.Init(fRadius * FINE_CELL_METRES, 0.0f, 0.0f);
	sUp.Init(0.0f, fRadius * FINE_CELL_METRES, 0.0f);
	bRound = true;
}


//////////////////////////////////////////////////////////////////////////
//
// As likely in any part of it as in another.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 SSmokeSpread::GetAt(uint32 uiOwn) const
{
	float32	fAcross;
	float32	fUp;
	float32	fFar;
	float32	fRound;

	fAcross = 2.0f * GetSmokePart(uiOwn, 4) - 1.0f;
	fUp = 2.0f * GetSmokePart(uiOwn, 5) - 1.0f;
	if (bRound)
	{
		fFar = sqrtf(GetSmokePart(uiOwn, 4));
		fRound = 2.0f * 3.14159f * GetSmokePart(uiOwn, 5);
		fAcross = fFar * cosf(fRound);
		fUp = fFar * sinf(fRound);
	}
	fAcross *= ROOM_OPENING_EDGE;
	fUp *= ROOM_OPENING_EDGE;
	return SFloat32Vec3(sAcross.x * fAcross + sUp.x * fUp, sAcross.y * fAcross + sUp.y * fUp, sAcross.z * fAcross + sUp.z * fUp);
}


//////////////////////////////////////////////////////////////////////////
//
// The street's.
//
//////////////////////////////////////////////////////////////////////////
void CSmokeSources::Init(CCityGrid* pcGrid, bool bBlack)
{
	int32	x;
	int32	y;

	mpcGrid = pcGrid;
	mpcPeople = NULL;
	mbBlack = bBlack;
	masSources.Init();
	mauiFirst.Init();
	msBlocks.Init(0, 0);
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			FindSources(x, y);
		}
	}
	muiStreet = masSources.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSmokeSources::Kill(void)
{
	mauiFirst.Kill();
	masSources.Kill();
	mpcPeople = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The street's vents, some of the roofs', and the uppermost piece of each chimney.
//
//////////////////////////////////////////////////////////////////////////
void CSmokeSources::FindSources(int32 x, int32 y)
{
	SSmokeSource		sSource;
	SCityProp*			psProps;
	const SPropShape*	psShape;
	SInt32Vec3			sPlace;
	SInt32Vec3			sTop;
	size				uiProps;
	size				ui;
	size				uiOver;
	ESmokeKind			eKind;
	bool				bUnder;

	uiProps = mpcGrid->GetProps(x, y, &psProps);
	for (ui = 0; ui < uiProps; ui++)
	{
		sSource.uiOwn = GetOwnNumber((uint16)x, (uint16)y, psProps[ui].uiLevel);
		eKind = FindKind(x, y, &psProps[ui], sSource.uiOwn);
		if (eKind == SO_Max)
		{
			continue;
		}
		psShape = mpcGrid->GetPropTable()->Get(psProps[ui].uiProp);
		sPlace = mpcGrid->GetPropPlace(x, y, &psProps[ui]);
		sTop = GetTop(psShape, GetPropTurn(&psProps[ui]));
		bUnder = false;
		for (uiOver = 0; (eKind == SO_White) && (uiOver < uiProps); uiOver++)
		{
			bUnder |= (psProps[uiOver].uiProp == PR_Chimney) && (mpcGrid->GetPropPlace(x, y, &psProps[uiOver]).z >= sPlace.z + psShape->iHeight);
		}
		if (!bUnder)
		{
			sSource.sPlace.Init((sPlace.x + sTop.x) * FINE_CELL_METRES, (sPlace.y + sTop.y) * FINE_CELL_METRES, (sPlace.z + sTop.z) * FINE_CELL_METRES);
			sSource.sPlace.z += GetSmokeKind((uint8)eKind)->fOver;
			sSource.sSpread.Init();
			if (eKind == SO_White)
			{
				sSource.sSpread.InitMouth(CHIMNEY_MOUTH_RADIUS);
			}
			sSource.uiX = (uint16)x;
			sSource.uiY = (uint16)y;
			sSource.uiLevel = psProps[ui].uiLevel;
			sSource.uiKind = (uint8)eKind;
			sSource.uiPad = 0;
			sSource.uiFire = GetFireNumber(mpcGrid, x, y, &psProps[ui]);
			sSource.uiRoom = CITY_NONE;
			sSource.uiExit = RE_None;
			sSource.uiWhich = 0;
			sSource.uiNext = SMOKE_SOURCE_NONE;
			SetSourceApart(&sSource);
			masSources.Add(&sSource);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// SO_Max if nothing comes out of it.
//
//////////////////////////////////////////////////////////////////////////
ESmokeKind CSmokeSources::FindKind(int32 x, int32 y, const SCityProp* psProp, uint32 uiOwn)
{
	switch (psProp->uiProp)
	{
	case PR_SteamVent:
		return SO_Steam;

	case PR_RoofVent:
		return (uiOwn % SMOKE_ROOFS_ONE_IN == 0) ? SO_Steam : SO_Max;

	case PR_Chimney:
		return SO_White;

	case PR_OilDrum:
		switch (GetFire(mpcGrid, x, y, psProp))
		{
		case CF_Wood:
			return SO_Wood;

		case CF_Oil:
			return mbBlack ? SO_Oil : SO_Wood;

		default:
			return SO_Max;
		}

	default:
		return SO_Max;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's its own of how it steams or smokes.  Each part of that goes its own way, so that a small one may be tall, and a large one
// thin.
//
//////////////////////////////////////////////////////////////////////////
void CSmokeSources::SetSourceApart(SSmokeSource* psSource)
{
	const SSmokeKind*	psKind;
	float32				fLarge;

	psKind = GetSmokeKind(psSource->uiKind);
	fLarge = GetSmokePart(psSource->uiOwn, 1);
	fLarge = fLarge * fLarge * fLarge;
	psSource->fSize = psKind->fSmallest + (psKind->fLargest - psKind->fSmallest) * fLarge;
	psSource->fRises = 1.0f + psKind->fUneven * (0.6f * GetSmokePart(psSource->uiOwn, 2) - 0.45f + 0.3f * fLarge);
	psSource->fThick = 1.0f + psKind->fUneven * (0.7f * GetSmokePart(psSource->uiOwn, 3) - 0.35f);
	psSource->fLasts = 1.0f - psKind->fUneven * 0.6f * (1.0f - fLarge) * GetSmokePart(psSource->uiOwn, 4);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of a kind of thing is lit is the behaviour's to know, as is which windows are open and which fans on.
//
//////////////////////////////////////////////////////////////////////////
void CSmokeSources::AddRooms(CCityBehaviour* pcPeople)
{
	SCityWindow*	psWindow;
	SCityFan*		psFan;
	SSmokeSpread	sSpread;
	SFloat32Vec3	sPlace;
	uint32			ui;

	mpcPeople = pcPeople;
	msBlocks.Init((mpcGrid->GetWidth() + SMOKE_BLOCK - 1) / SMOKE_BLOCK, (mpcGrid->GetDepth() + SMOKE_BLOCK - 1) / SMOKE_BLOCK);
	mauiFirst.Resize((size)msBlocks.x * msBlocks.y);
	for (ui = 0; ui < mauiFirst.NumElements(); ui++)
	{
		*mauiFirst.Get(ui) = SMOKE_SOURCE_NONE;
	}
	for (ui = 0; ui < pcPeople->GetHeats()->NumSources(); ui++)
	{
		AddRoomSource(ui);
	}
	for (ui = 0; ui < pcPeople->GetWindows()->GetWindows()->NumWindows(); ui++)
	{
		psWindow = pcPeople->GetWindows()->GetWindows()->Get(ui);
		if (psWindow->uiOpens != WN_Shut)
		{
			sPlace = GetWindowPlace(psWindow, ROOM_EXIT_OUT, &sSpread);
			AddRoomExit(RE_Window, ui, psWindow->uiX, psWindow->uiY, psWindow->uiStorey, psWindow->uiRoom, psWindow->uiSide, sPlace, &sSpread);
		}
	}
	for (ui = 0; ui < pcPeople->GetFans()->GetFans()->NumFans(); ui++)
	{
		psFan = pcPeople->GetFans()->GetFans()->Get(ui);
		if ((psFan->uiKind == FN_Wall) && (psFan->uiRoom != CITY_NONE))
		{
			sPlace = GetFanPlace(psFan, ROOM_EXIT_OUT, &sSpread);
			AddRoomExit(RE_Fan, ui, psFan->uiX, psFan->uiY, psFan->uiLevel / LEVELS_IN_STOREY, psFan->uiRoom, psFan->uiSide, sPlace, &sSpread);
		}
		else if (psFan->uiKind == FN_Duct)
		{
			AddRoomVent(ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only what's seen to smoke.  A furnace has a flue, and a welder's sparks have their own (WeldSparks.h).
//
//////////////////////////////////////////////////////////////////////////
void CSmokeSources::AddRoomSource(uint32 uiHeat)
{
	SSmokeSource	sSource;
	SHeatSource*	psHeat;
	SCityProp*		psProps;
	SInt32Vec3		sPlace;
	SInt32Vec3		sTop;
	size			uiProps;
	size			ui;
	uint16			uiLevel;

	psHeat = mpcPeople->GetHeats()->Get(uiHeat);
	if ((psHeat->psKind->fSmoke <= 0.0f) || (psHeat->uiProp == PR_Furnace) || (psHeat->uiProp == PR_WeldingBench))
	{
		return;
	}
	uiLevel = (uint16)(psHeat->uiLevel + mpcGrid->GetGroundLevel(psHeat->uiX, psHeat->uiY));
	uiProps = mpcGrid->GetProps(psHeat->uiX, psHeat->uiY, &psProps);
	for (ui = 0; (ui < uiProps) && ((psProps[ui].uiProp != psHeat->uiProp) || (psProps[ui].uiLevel != uiLevel)); ui++)
	{
	}
	if (ui == uiProps)
	{
		return;
	}
	sPlace = mpcGrid->GetPropPlace(psHeat->uiX, psHeat->uiY, &psProps[ui]);
	sTop = GetTop(mpcGrid->GetPropTable()->Get(psHeat->uiProp), GetPropTurn(&psProps[ui]));
	sSource.uiKind = (uint8)((psHeat->uiProp == PR_FireDrum) ? SO_Wisp : SO_Cooking);
	sSource.sSpread.Init();
	sSource.sPlace.Init((sPlace.x + sTop.x) * FINE_CELL_METRES, (sPlace.y + sTop.y) * FINE_CELL_METRES, (sPlace.z + sTop.z) * FINE_CELL_METRES + GetSmokeKind(sSource.uiKind)->fOver);
	sSource.uiX = psHeat->uiX;
	sSource.uiY = psHeat->uiY;
	sSource.uiLevel = (uint8)uiLevel;
	sSource.uiPad = 0;
	sSource.uiOwn = MixNumber(GetOwnNumber(psHeat->uiX, psHeat->uiY, uiLevel) + psHeat->uiProp);
	sSource.uiFire = GetFireNumber(mpcGrid, psHeat->uiX, psHeat->uiY, &psProps[ui]);
	sSource.uiRoom = mpcPeople->GetAir()->GetCell(psHeat->uiCell)->uiRoom;
	sSource.uiExit = RE_None;
	sSource.uiWhich = uiHeat;
	AddInBlock(&sSource);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a room's smoke is first seen in the street.
//
//////////////////////////////////////////////////////////////////////////
void CSmokeSources::AddRoomExit(ERoomExit eExit, uint32 uiWhich, int32 x, int32 y, int32 iStorey, uint16 uiRoom, uint8 uiSide, SFloat32Vec3 sPlace, const SSmokeSpread* psSpread)
{
	AddExitAt(eExit, uiWhich, uiRoom, SInt32Vec2(x, y), mpcGrid->GetStoreyLevel(x, y, iStorey),
		MixNumber(GetOwnNumber((uint16)x, (uint16)y, (uint16)(iStorey * CS_Max + uiSide)) + eExit), sPlace, psSpread);
}


//////////////////////////////////////////////////////////////////////////
//
// The top of the vent on the roof that a galley's extractor blows out by.
//
//////////////////////////////////////////////////////////////////////////
void CSmokeSources::AddRoomVent(uint32 uiFan)
{
	SCityFan*		psFan;
	SCityProp*		psProp;
	SInt32Vec3		sPlace;
	SInt32Vec3		sTop;
	SFloat32Vec3	sFrom;
	SSmokeSpread	sSpread;
	size			uiProps;

	psFan = mpcPeople->GetFans()->GetFans()->Get(uiFan);
	for (uiProps = mpcGrid->GetProps(psFan->uiVentX, psFan->uiVentY, &psProp); (uiProps > 0) && (psProp->uiProp != PR_RoofVent); uiProps--)
	{
		psProp++;
	}
	if (uiProps == 0)
	{
		return;
	}
	sPlace = mpcGrid->GetPropPlace(psFan->uiVentX, psFan->uiVentY, psProp);
	sTop = GetTop(mpcGrid->GetPropTable()->Get(psProp->uiProp), GetPropTurn(psProp));
	sFrom.Init((sPlace.x + sTop.x) * FINE_CELL_METRES, (sPlace.y + sTop.y) * FINE_CELL_METRES, (sPlace.z + sTop.z) * FINE_CELL_METRES);
	sSpread.InitMouth(ROOM_VENT_RADIUS);
	AddExitAt(RE_Fan, uiFan, psFan->uiRoom, SInt32Vec2(psFan->uiVentX, psFan->uiVentY), psProp->uiLevel, MixNumber(GetOwnNumber(psFan->uiVentX, psFan->uiVentY, psProp->uiLevel) + RE_Fan), sFrom, &sSpread);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSmokeSources::AddExitAt(ERoomExit eExit, uint32 uiWhich, uint16 uiRoom, SInt32Vec2 sCell, int32 iLevel, uint32 uiOwn, SFloat32Vec3 sPlace, const SSmokeSpread* psSpread)
{
	SSmokeSource	sSource;

	sSource.sPlace = sPlace;
	sSource.sSpread = *psSpread;
	sSource.uiX = (uint16)sCell.x;
	sSource.uiY = (uint16)sCell.y;
	sSource.uiLevel = (uint8)iLevel;
	sSource.uiKind = SO_Airing;
	sSource.uiPad = 0;
	sSource.uiOwn = uiOwn;
	sSource.uiFire = 0;
	sSource.uiRoom = uiRoom;
	sSource.uiExit = (uint8)eExit;
	sSource.uiWhich = uiWhich;
	AddInBlock(&sSource);
}


//////////////////////////////////////////////////////////////////////////
//
// There's one for each window that opens, which is far too many to look through in every frame.
//
//////////////////////////////////////////////////////////////////////////
void CSmokeSources::AddInBlock(SSmokeSource* psSource)
{
	uint32*	puiFirst;

	SetSourceApart(psSource);
	puiFirst = mauiFirst.Get((size)(psSource->uiY / SMOKE_BLOCK) * msBlocks.x + psSource->uiX / SMOKE_BLOCK);
	psSource->uiNext = *puiFirst;
	*puiFirst = (uint32)masSources.NumElements();
	masSources.Add(psSource);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CCityGrid* CSmokeSources::GetGrid(void) { return mpcGrid; }
CCityRooms* CSmokeSources::GetRooms(void) { return mpcPeople->GetParts()->pcCity->GetRooms(); }
size CSmokeSources::NumSources(void) const { return masSources.NumElements(); }
size CSmokeSources::NumInStreet(void) const { return muiStreet; }
SSmokeSource* CSmokeSources::GetSource(size uiSource) { return masSources.Get(uiSource); }


//////////////////////////////////////////////////////////////////////////
//
// The blocks of the city that there are for the rooms' sources each way, none if there are no such sources, and the first of those in one.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CSmokeSources::GetBlocks(void) { return msBlocks; }
uint32 CSmokeSources::GetFirstIn(int32 iBlockX, int32 iBlockY) { return *mauiFirst.Get((size)iBlockY * msBlocks.x + iBlockX); }


//////////////////////////////////////////////////////////////////////////
//
// The middle of the part of a window that's open, so many metres outside the wall that it's in, or inside it if that's under 0, and how far it goes from there.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 CSmokeSources::GetWindowPlace(SCityWindow* psWindow, float32 fOut, SSmokeSpread* psSpread)
{
	const SGlassBox*	psOpen;
	float32				fWide;
	bool				bAlongY;

	psOpen = &psWindow->sOpen;
	bAlongY = (psWindow->uiSide == CS_East) || (psWindow->uiSide == CS_West);
	fWide = (psOpen->uiRight - psOpen->uiLeft) * 0.5f * CELL_METRES / GLASS_WIDTH;
	psSpread->Init();
	psSpread->sAcross.Init(bAlongY ? 0.0f : fWide, bAlongY ? fWide : 0.0f, 0.0f);
	psSpread->sUp.z = (psOpen->uiEnd - psOpen->uiTop) * 0.5f * STOREY_HEIGHT * FINE_CELL_METRES / GLASS_HEIGHT;
	return GetWallPlace(psWindow->uiX, psWindow->uiY, psWindow->uiStorey, psWindow->uiSide, (psOpen->uiLeft + psOpen->uiRight) * 0.5f / GLASS_WIDTH,
		(GLASS_HEIGHT - (psOpen->uiTop + psOpen->uiEnd) * 0.5f) * STOREY_HEIGHT / GLASS_HEIGHT, fOut);
}


//////////////////////////////////////////////////////////////////////////
//
// The same for a fan in a wall.  An extractor has no side, and smoke only goes to the middle of it.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 CSmokeSources::GetFanPlace(SCityFan* psFan, float32 fOut, SSmokeSpread* psSpread)
{
	bool	bAlongY;

	psSpread->Init();
	if (psFan->uiKind == FN_Wall)
	{
		bAlongY = (psFan->uiSide == CS_East) || (psFan->uiSide == CS_West);
		psSpread->sAcross.Init(bAlongY ? 0.0f : (ROOM_FAN_RADIUS * FINE_CELL_METRES), bAlongY ? (ROOM_FAN_RADIUS * FINE_CELL_METRES) : 0.0f, 0.0f);
		psSpread->sUp.z = ROOM_FAN_RADIUS * FINE_CELL_METRES;
		psSpread->bRound = true;
	}
	return GetWallPlace(psFan->uiX, psFan->uiY, psFan->uiLevel / LEVELS_IN_STOREY, psFan->uiSide, 0.5f, ROOM_FAN_MIDDLE, fOut);
}


//////////////////////////////////////////////////////////////////////////
//
// A place on a storey's wall: fAlong is from 0 to 1 across its game cell from the left, seen from outside, and fUp in fine cells from the floor.  In the middle of
// the cell if there's no side.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 CSmokeSources::GetWallPlace(int32 x, int32 y, int32 iStorey, uint8 uiSide, float32 fAlong, float32 fUp, float32 fOut)
{
	SFloat32Vec2	sIn;		//From the game cell's corner.

	switch (uiSide)
	{
	case CS_North:	sIn.Init((1.0f - fAlong) * CELL_METRES, -fOut);					break;
	case CS_East:	sIn.Init(CELL_METRES + fOut, (1.0f - fAlong) * CELL_METRES);	break;
	case CS_South:	sIn.Init(fAlong * CELL_METRES, CELL_METRES + fOut);				break;
	case CS_West:	sIn.Init(-fOut, fAlong * CELL_METRES);							break;
	default:		sIn.Init(0.5f * CELL_METRES, 0.5f * CELL_METRES);				break;
	}
	return SFloat32Vec3(x * CELL_METRES + sIn.x, y * CELL_METRES + sIn.y, (mpcGrid->GetStoreyHeight(x, y, iStorey) + fUp) * FINE_CELL_METRES);
}


//////////////////////////////////////////////////////////////////////////
//
// How much smoke there is at this moment of something in a room, or of the room itself in the street, from 0 to 1.
//
//////////////////////////////////////////////////////////////////////////
float32 CSmokeSources::GetNow(SSmokeSource* psSource)
{
	SCityFan*	psFan;
	SInt32Vec2	sCell;
	float32		fSmoke;
	bool		bOpen;

	if (psSource->uiExit == RE_None)
	{
		return mpcPeople->GetHeats()->Get(psSource->uiWhich)->bOn ? 1.0f : 0.0f;
	}
	bOpen = (psSource->uiExit == RE_Window) ? mpcPeople->GetWindows()->IsOpen(psSource->uiWhich) : mpcPeople->GetFans()->IsOn(psSource->uiWhich);
	if (!bOpen)
	{
		return 0.0f;
	}
	sCell.Init(psSource->uiX, psSource->uiY);
	if (psSource->uiExit == RE_Fan)		//It's in the room, and a duct's vent isn't.
	{
		psFan = mpcPeople->GetFans()->GetFans()->Get(psSource->uiWhich);
		sCell.Init(psFan->uiX, psFan->uiY);
	}
	fSmoke = mpcPeople->GetAir()->GetSmoke(mpcPeople->GetAir()->Find(psSource->uiRoom, sCell.x, sCell.y));
	return (fSmoke > ROOM_AIRS_FROM) ? fminf(1.0f, fSmoke / ROOM_AIRS_FULL) : 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest way out of a room that there is now, but a fan before any window, and just inside it or in the middle of an extractor.  RE_None if everything's shut.
//
//////////////////////////////////////////////////////////////////////////
ERoomExit CSmokeSources::FindExit(uint16 uiRoom, SFloat32Vec3 sFrom, SFloat32Vec3* psExit, SSmokeSpread* psSpread)
{
	CCityWindows*	pcWindows;
	CCityFans*		pcFans;
	SCityWindow*	psWindow;
	SCityFan*		psFan;
	SFloat32Vec3	sPlace;
	SSmokeSpread	sSpread;
	ERoomExit		eExit;
	float32			fNearest;
	float32			fFar;
	uint32			uiWindow;
	uint32			ui;

	eExit = RE_None;
	fNearest = 0.0f;
	pcFans = mpcPeople->GetFans()->GetFans();
	for (ui = 0; ui < pcFans->NumIn(uiRoom); ui++)
	{
		psFan = pcFans->Get(pcFans->GetIn(uiRoom, ui));
		if (((psFan->uiKind == FN_Wall) || (psFan->uiKind == FN_Duct)) && mpcPeople->GetFans()->IsOn(pcFans->GetIn(uiRoom, ui)))
		{
			sPlace = GetFanPlace(psFan, -ROOM_EXIT_IN, &sSpread);
			fFar = fabsf(sPlace.x - sFrom.x) + fabsf(sPlace.y - sFrom.y);
			if ((eExit == RE_None) || (fFar < fNearest))
			{
				eExit = RE_Fan;
				fNearest = fFar;
				*psExit = sPlace;
				*psSpread = sSpread;
			}
		}
	}
	if (eExit == RE_Fan)
	{
		return eExit;
	}
	pcWindows = mpcPeople->GetWindows()->GetWindows();
	uiWindow = pcWindows->GetFirst(uiRoom);
	for (ui = 0; ui < pcWindows->NumIn(uiRoom); ui++, uiWindow++)
	{
		if (mpcPeople->GetWindows()->IsOpen(uiWindow))
		{
			psWindow = pcWindows->Get(uiWindow);
			sPlace = GetWindowPlace(psWindow, -ROOM_EXIT_IN, &sSpread);
			fFar = fabsf(sPlace.x - sFrom.x) + fabsf(sPlace.y - sFrom.y);
			if ((eExit == RE_None) || (fFar < fNearest))
			{
				eExit = RE_Window;
				fNearest = fFar;
				*psExit = sPlace;
				*psSpread = sSpread;
			}
		}
	}
	return eExit;
}
