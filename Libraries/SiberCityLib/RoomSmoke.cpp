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
#include "AreaChanges.h"
#include "CityBehaviour.h"
#include "CityFires.h"
#include "CityLayout.h"
#include "CitySmoke.h"
#include "PropPictures.h"


#define ROOM_SMOKE_CEILING	(2 * PATTERN_SIZE - 2)	//Fine cells over a room's floor that smoke stays under,
#define ROOM_WINDOW_MIDDLE	10						//that the middle of a window is, and
#define ROOM_FAN_MIDDLE		PATTERN_SIZE			//that of a fan in a wall.
#define ROOM_EXIT_IN		0.3f					//Metres from a wall that it goes out through, and
#define ROOM_EXIT_OUT		0.25f					//from the other side of it that it's first seen in the street.
#define ROOM_EXIT_NEAR		0.35f					//Metres from there that it's as good as out.
#define ROOM_WINDOW_DRAWS	0.55f					//Metres a second that it goes to an open window by,
#define ROOM_FAN_DRAWS		1.2f					//and to a fan that's on.
#define ROOM_DRAWS_FROM		0.9f					//Seconds until it goes as fast as that.
#define ROOM_SPREADS		0.18f					//Metres a second that it spreads below a ceiling by.
#define ROOM_SMOKE_ASKS		100						//Milliseconds until a puff asks again.
#define ROOM_AIRS_FROM		0.04f					//How smoky a room is from where that's seen in the street, and
#define ROOM_AIRS_FULL		0.6f					//where there's as much of it as there can be.
#define ROOM_BLOCK			16						//Game cells along each side of a block.


//////////////////////////////////////////////////////////////////////////
//
// Whether any of a kind of thing is lit is the behaviour's to know, as is which windows are open and which fans on.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::AddRooms(CCityBehaviour* pcPeople)
{
	SCityWindow*	psWindow;
	SCityFan*		psFan;
	uint32			ui;

	mpcPeople = pcPeople;
	mauiFirst.Resize((size)((mpcGrid->GetWidth() + ROOM_BLOCK - 1) / ROOM_BLOCK) * ((mpcGrid->GetDepth() + ROOM_BLOCK - 1) / ROOM_BLOCK));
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
			AddRoomExit(RE_Window, ui, psWindow->uiX, psWindow->uiY, psWindow->uiStorey, psWindow->uiRoom, psWindow->uiSide);
		}
	}
	for (ui = 0; ui < pcPeople->GetFans()->GetFans()->NumFans(); ui++)
	{
		psFan = pcPeople->GetFans()->GetFans()->Get(ui);
		if ((psFan->uiKind == FN_Wall) && (psFan->uiRoom != CITY_NONE))
		{
			AddRoomExit(RE_Fan, ui, psFan->uiX, psFan->uiY, psFan->uiLevel / LEVELS_IN_STOREY, psFan->uiRoom, psFan->uiSide);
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
void CCitySmoke::AddRoomSource(uint32 uiHeat)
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
	sTop = GetTop(mpcGrid->GetPropTable()->Get(psHeat->uiProp), psProps[ui].uiPlace >> PROP_TURN_SHIFT);
	sSource.uiKind = (uint8)((psHeat->uiProp == PR_FireDrum) ? SO_Wisp : SO_Cooking);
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
	sSource.fNow = 0.0f;
	sSource.iOff = INT64_MIN;
	sSource.iOn = -1;
	SetSourceApart(&sSource);
	AddInBlock(&sSource);
}


//////////////////////////////////////////////////////////////////////////
//
// Where a room's smoke is first seen in the street.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::AddRoomExit(ERoomExit eExit, uint32 uiWhich, int32 x, int32 y, int32 iStorey, uint16 uiRoom, uint8 uiSide)
{
	AddExitAt(eExit, uiWhich, uiRoom, SInt32Vec2(x, y), mpcGrid->GetGroundLevel(x, y) + iStorey * LEVELS_IN_STOREY,
		MixNumber(GetOwnNumber((uint16)x, (uint16)y, (uint16)(iStorey * CS_Max + uiSide)) + eExit), GetExitPlace(eExit, x, y, iStorey, uiSide, ROOM_EXIT_OUT));
}


//////////////////////////////////////////////////////////////////////////
//
// The top of the vent on the roof that a galley's extractor blows out by.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::AddRoomVent(uint32 uiFan)
{
	SCityFan*		psFan;
	SCityProp*		psProp;
	SInt32Vec3		sPlace;
	SInt32Vec3		sTop;
	SFloat32Vec3	sFrom;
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
	sTop = GetTop(mpcGrid->GetPropTable()->Get(psProp->uiProp), psProp->uiPlace >> PROP_TURN_SHIFT);
	sFrom.Init((sPlace.x + sTop.x) * FINE_CELL_METRES, (sPlace.y + sTop.y) * FINE_CELL_METRES, (sPlace.z + sTop.z) * FINE_CELL_METRES);
	AddExitAt(RE_Fan, uiFan, psFan->uiRoom, SInt32Vec2(psFan->uiVentX, psFan->uiVentY), psProp->uiLevel, MixNumber(GetOwnNumber(psFan->uiVentX, psFan->uiVentY, psProp->uiLevel) + RE_Fan), sFrom);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::AddExitAt(ERoomExit eExit, uint32 uiWhich, uint16 uiRoom, SInt32Vec2 sCell, int32 iLevel, uint32 uiOwn, SFloat32Vec3 sPlace)
{
	SSmokeSource	sSource;

	sSource.sPlace = sPlace;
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
	sSource.fNow = 0.0f;
	sSource.iOff = INT64_MIN;
	sSource.iOn = -1;
	SetSourceApart(&sSource);
	AddInBlock(&sSource);
}


//////////////////////////////////////////////////////////////////////////
//
// There's one for each window that opens, which is far too many to look through in every frame.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::AddInBlock(SSmokeSource* psSource)
{
	uint32*	puiFirst;

	puiFirst = mauiFirst.Get((size)(psSource->uiY / ROOM_BLOCK) * ((mpcGrid->GetWidth() + ROOM_BLOCK - 1) / ROOM_BLOCK) + psSource->uiX / ROOM_BLOCK);
	psSource->uiNext = *puiFirst;
	*puiFirst = (uint32)masSources.NumElements();
	masSources.Add(psSource);
}


//////////////////////////////////////////////////////////////////////////
//
// The plumes of those near enough to be seen that smoke, or did until so lately that some of it's left.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::WantRooms(CCityArea* pcArea, int32 iReach, int64 iMilliseconds)
{
	SSmokeSource*	psSource;
	SInt32Vec2		sMiddle;
	uint32			ui;
	int32			iWidth;
	int32			iDepth;
	int32			x;
	int32			y;

	sMiddle = pcArea->GetMiddle();
	iWidth = (mpcGrid->GetWidth() + ROOM_BLOCK - 1) / ROOM_BLOCK;
	iDepth = (mpcGrid->GetDepth() + ROOM_BLOCK - 1) / ROOM_BLOCK;
	for (y = Greater(sMiddle.y - iReach, 0) / ROOM_BLOCK; y <= Lesser((sMiddle.y + iReach) / ROOM_BLOCK, iDepth - 1); y++)
	{
		for (x = Greater(sMiddle.x - iReach, 0) / ROOM_BLOCK; x <= Lesser((sMiddle.x + iReach) / ROOM_BLOCK, iWidth - 1); x++)
		{
			for (ui = *mauiFirst.Get((size)y * iWidth + x); ui != SMOKE_SOURCE_NONE; ui = psSource->uiNext)
			{
				psSource = masSources.Get(ui);
				if (IsShown(pcArea, psSource, iReach))
				{
					SetNow(psSource, iMilliseconds);
					if ((psSource->iOn >= 0) && (iMilliseconds - psSource->iOn <= GetSmokeKind(psSource->uiKind)->iLife))
					{
						WantPlume(ui)->bWanted = true;
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of a window or a fan, so many metres outside the wall that it's in, or inside it if that's under 0.
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 CCitySmoke::GetExitPlace(ERoomExit eExit, int32 x, int32 y, int32 iStorey, uint8 uiSide, float32 fOut)
{
	SFloat32Vec3	sPlace;

	sPlace.Init((x + 0.5f) * CELL_METRES, (y + 0.5f) * CELL_METRES, 0.0f);
	sPlace.x += (uiSide == CS_East) ? CELL_METRES * 0.5f + fOut : ((uiSide == CS_West) ? -CELL_METRES * 0.5f - fOut : 0.0f);
	sPlace.y += (uiSide == CS_South) ? CELL_METRES * 0.5f + fOut : ((uiSide == CS_North) ? -CELL_METRES * 0.5f - fOut : 0.0f);
	sPlace.z = (mpcGrid->GetBase(x, y) + (mpcGrid->GetGroundLevel(x, y) + iStorey * LEVELS_IN_STOREY) * PATTERN_SIZE + ((eExit == RE_Fan) ? ROOM_FAN_MIDDLE : ROOM_WINDOW_MIDDLE)) * FINE_CELL_METRES;
	return sPlace;
}


//////////////////////////////////////////////////////////////////////////
//
// How much smoke there is of something in a room, or of the room itself in the street, from 0 to 1.
//
//////////////////////////////////////////////////////////////////////////
float32 CCitySmoke::GetNow(SSmokeSource* psSource)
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
// What's seen to begin smoking has no smoke from before that, and what stops still has what had left it.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::SetNow(SSmokeSource* psSource, int64 iNow)
{
	psSource->fNow = GetNow(psSource);
	if ((psSource->iOff > iNow) || (psSource->iOn > iNow))
	{
		psSource->iOff = INT64_MIN;
		psSource->iOn = -1;
	}
	if (psSource->fNow > 0.0f)
	{
		psSource->iOn = iNow;
	}
	else
	{
		psSource->iOff = iNow;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest way out of a room that there is now, but a fan before any window, and just inside it or in the middle of an extractor.  RE_None if everything's shut.
//
//////////////////////////////////////////////////////////////////////////
ERoomExit CCitySmoke::FindExit(uint16 uiRoom, SFloat32Vec3 sFrom, SFloat32Vec3* psExit)
{
	CCityWindows*	pcWindows;
	CCityFans*		pcFans;
	SCityWindow*	psWindow;
	SCityFan*		psFan;
	SFloat32Vec3	sPlace;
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
			sPlace = GetExitPlace(RE_Fan, psFan->uiX, psFan->uiY, psFan->uiLevel / LEVELS_IN_STOREY, psFan->uiSide, -ROOM_EXIT_IN);
			fFar = fabsf(sPlace.x - sFrom.x) + fabsf(sPlace.y - sFrom.y);
			if ((eExit == RE_None) || (fFar < fNearest))
			{
				eExit = RE_Fan;
				fNearest = fFar;
				*psExit = sPlace;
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
			sPlace = GetExitPlace(RE_Window, psWindow->uiX, psWindow->uiY, psWindow->uiStorey, psWindow->uiSide, -ROOM_EXIT_IN);
			fFar = fabsf(sPlace.x - sFrom.x) + fabsf(sPlace.y - sFrom.y);
			if ((eExit == RE_None) || (fFar < fNearest))
			{
				eExit = RE_Window;
				fNearest = fFar;
				*psExit = sPlace;
			}
		}
	}
	return eExit;
}


//////////////////////////////////////////////////////////////////////////
//
// AskAir, for what's in a room.  It never goes through a wall.
//
//////////////////////////////////////////////////////////////////////////
void CCitySmoke::AskRoom(SSmokePuff* psPuff, SSmokeSource* psSource)
{
	const SSmokeKind*	psKind;
	CCityRooms*			pcRooms;
	SFloat32Vec3		sExit;
	ERoomExit			eExit;
	float32				fAge;
	float32				fTurn;
	float32				fFar;
	float32				fDraws;
	float32				fSeconds;
	float32				fCeiling;
	int32				iStorey;
	int32				x;
	int32				y;

	psKind = GetSmokeKind(psSource->uiKind);
	fAge = psPuff->iAge * 0.001f;
	fSeconds = ROOM_SMOKE_ASKS * 0.001f;
	psPuff->iAsks = psPuff->iAge + ROOM_SMOKE_ASKS;
	fTurn = (psPuff->uiOwn & 0xff) * (2.0f * 3.14159f / 256.0f) + fAge * 1.3f;
	psPuff->sSpeed.x = fminf(fAge, 1.0f) * ROOM_SPREADS * sinf(fTurn);
	psPuff->sSpeed.y = fminf(fAge, 1.0f) * ROOM_SPREADS * cosf(fTurn);
	psPuff->sSpeed.z = (psKind->fDrifts + (psKind->fRises - psKind->fDrifts) * expf(-fAge)) * psSource->fRises;

	eExit = FindExit(psSource->uiRoom, psPuff->sPlace, &sExit);
	if (eExit != RE_None)
	{
		sExit.x -= psPuff->sPlace.x;
		sExit.y -= psPuff->sPlace.y;
		sExit.z -= psPuff->sPlace.z;
		fFar = sqrtf(sExit.x * sExit.x + sExit.y * sExit.y + sExit.z * sExit.z);
		if (fFar < ROOM_EXIT_NEAR)
		{
			psPuff->fThick = 0.0f;
			psPuff->sSpeed.Init(0.0f, 0.0f, 0.0f);
			return;
		}
		fDraws = fminf(fAge / ROOM_DRAWS_FROM, 1.0f);
		psPuff->sSpeed.z *= 1.0f - fDraws * 0.6f;
		fDraws *= ((eExit == RE_Fan) ? ROOM_FAN_DRAWS : ROOM_WINDOW_DRAWS) / fFar;
		psPuff->sSpeed.x += sExit.x * fDraws;
		psPuff->sSpeed.y += sExit.y * fDraws;
		psPuff->sSpeed.z += sExit.z * fDraws;
	}

	pcRooms = &mpcPeople->GetParts()->pcCity->mcRooms;
	iStorey = pcRooms->GetRoom(psSource->uiRoom)->uiStorey;
	fCeiling = (mpcGrid->GetBase(psSource->uiX, psSource->uiY) + (mpcGrid->GetGroundLevel(psSource->uiX, psSource->uiY) + iStorey * LEVELS_IN_STOREY) * PATTERN_SIZE + ROOM_SMOKE_CEILING) * FINE_CELL_METRES;
	psPuff->sSpeed.z = fminf(psPuff->sSpeed.z, (fCeiling - psPuff->sPlace.z) / fSeconds);

	x = (int32)floorf((psPuff->sPlace.x + psPuff->sSpeed.x * fSeconds) / CELL_METRES);
	y = (int32)floorf((psPuff->sPlace.y + psPuff->sSpeed.y * fSeconds) / CELL_METRES);
	if ((pcRooms->GetCell(x, y, iStorey) == NULL) || (pcRooms->GetCell(x, y, iStorey)->uiRoom != psSource->uiRoom))
	{
		psPuff->sSpeed.x = 0.0f;
		psPuff->sSpeed.y = 0.0f;
	}
}

