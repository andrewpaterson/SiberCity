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
#include "CityBehaviour.h"
#include "City.h"
#include "CityPlaces.h"
#include "RoomsNow.h"
#include "SavedItems.h"


#define SERVED_TICKS	40		//Since somebody last stood at a counter.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomsNow::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	mauiUp.Init();
	mauiPrivate.Init();
	mauiWorking.Init();
	mauiCustomers.Init();
	masBlinds.Init();
	mauiRoomOf.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CRoomsNow::Kill(void)
{
	mauiRoomOf.Kill();
	masBlinds.Kill();
	mauiCustomers.Kill();
	mauiWorking.Kill();
	mauiPrivate.Kill();
	mauiUp.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CRoomsNow::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(WriteItems(pcFile, &mauiUp));
	ReturnOnFalse(WriteItems(pcFile, &mauiPrivate));
	ReturnOnFalse(WriteItems(pcFile, &mauiWorking));
	ReturnOnFalse(WriteItems(pcFile, &mauiCustomers));
	ReturnOnFalse(WriteItems(pcFile, &masBlinds));
	return WriteItems(pcFile, &mauiRoomOf);
}
bool CRoomsNow::Read(CFileReader* pcFile)
{
	ReturnOnFalse(ReadAllItems(pcFile, &mauiUp));
	ReturnOnFalse(ReadAllItems(pcFile, &mauiPrivate));
	ReturnOnFalse(ReadAllItems(pcFile, &mauiWorking));
	ReturnOnFalse(ReadAllItems(pcFile, &mauiCustomers));
	ReturnOnFalse(ReadAllItems(pcFile, &masBlinds));
	mauiRoomOf.Resize(mpcPeople->NumWhos());
	return ReadAllItems(pcFile, &mauiRoomOf);
}


//////////////////////////////////////////////////////////////////////////
//
// With nobody in any of them, and every blind up.
//
//////////////////////////////////////////////////////////////////////////
void CRoomsNow::Make(size uiRooms)
{
	SRoomBlinds*	psBlinds;
	size			ui;

	mauiUp.ReInit();
	mauiUp.AddNum(uiRooms);
	mauiUp.Zero();
	mauiPrivate.ReInit();
	mauiPrivate.AddNum(uiRooms);
	mauiPrivate.Zero();
	mauiWorking.ReInit();
	mauiWorking.AddNum(uiRooms);
	mauiWorking.Zero();
	mauiCustomers.ReInit();
	mauiCustomers.AddNum(uiRooms);
	mauiCustomers.Zero();
	masBlinds.ReInit();
	for (ui = 0; ui < uiRooms; ui++)
	{
		psBlinds = masBlinds.Add();
		psBlinds->bDown = false;
		memset(psBlinds->auiSpare, 0, sizeof(psBlinds->auiSpare));
		psBlinds->uiMoved = mpcPeople->GetTicks() - BLINDS_DOWN;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many are awake in one, whether anybody's at work there, and which one somebody's up in, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
size CRoomsNow::NumRooms(void) const { return mauiUp.NumElements(); }
uint8 CRoomsNow::NumUp(size uiRoom) { return *mauiUp.Get(uiRoom); }
bool CRoomsNow::IsWorkedIn(size uiRoom) { return *mauiWorking.Get(uiRoom) != 0; }
uint16 CRoomsNow::GetRoomOf(uint16 uiWho) { return ((size)uiWho < mauiRoomOf.NumElements()) ? *mauiRoomOf.Get(uiWho) : (uint16)CITY_NONE; }


//////////////////////////////////////////////////////////////////////////
//
// Whoever's awake, whoever's at work, and whoever wouldn't be seen, by the room they're in.  Blinds that have to move begin to at uiMoved.
//
//////////////////////////////////////////////////////////////////////////
void CRoomsNow::Count(uint32 uiMoved)
{
	SRoomCell*	psCell;
	SInt32Vec2	sCell;
	uint16		uiWho;
	uint8		uiLeg;
	uint8*		puiCount;
	bool		bUp;
	bool		bPrivate;

	mauiUp.Zero();
	mauiPrivate.Zero();
	mauiWorking.Zero();
	if (mauiRoomOf.NumElements() != mpcPeople->NumWhos())
	{
		mauiRoomOf.Resize(mpcPeople->NumWhos());
	}
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		*mauiRoomOf.Get(uiWho) = CITY_NONE;
		uiLeg = mpcPeople->GetWalkers()->Get(uiWho)->uiLeg;
		if ((uiLeg != WK_None) && (uiLeg != WK_Waiting) && (uiLeg != WK_Indoors))
		{
			continue;
		}
		sCell = GetPlaceCell(mpcPeople->GetPlace(uiWho));
		psCell = mpcPeople->GetParts()->pcCity->GetRooms()->GetCell(sCell.x, sCell.y, GetPlaceStorey(mpcPeople->GetPlace(uiWho)));
		if ((psCell != NULL) && (psCell->uiRoom != CITY_NONE))
		{
			bUp = !mpcPeople->IsAsleep(uiWho);
			bPrivate = mpcPeople->IsPrivate(uiWho);
			*mauiRoomOf.Get(uiWho) = bUp ? psCell->uiRoom : (uint16)CITY_NONE;
			mpcPeople->GetAir()->AddHeat(mpcPeople->GetAir()->Find(psCell->uiRoom, sCell.x, sCell.y), PERSON_HEAT);
			puiCount = mauiUp.Get(psCell->uiRoom);
			*puiCount = (uint8)Lesser(*puiCount + (bUp ? 1 : 0), 255);
			puiCount = mauiWorking.Get(psCell->uiRoom);
			*puiCount = (uint8)Lesser(*puiCount + ((bUp && mpcPeople->GetWork()->IsWorking(uiWho)) ? 1 : 0), 255);
			puiCount = mauiPrivate.Get(psCell->uiRoom);
			*puiCount = (uint8)Lesser(*puiCount + (bPrivate ? 1 : 0), 255);
		}
	}
	MoveBlinds(uiMoved);
}


//////////////////////////////////////////////////////////////////////////
//
// Down where somebody wouldn't be seen, and up again when nobody's left there who wouldn't.
//
//////////////////////////////////////////////////////////////////////////
void CRoomsNow::MoveBlinds(uint32 uiMoved)
{
	SRoomBlinds*	psBlinds;
	size			ui;
	bool			bDown;

	for (ui = 0; ui < masBlinds.NumElements(); ui++)
	{
		psBlinds = masBlinds.Get(ui);
		bDown = *mauiPrivate.Get(ui) != 0;
		if (bDown != psBlinds->bDown)
		{
			psBlinds->bDown = bDown;
			psBlinds->uiMoved = uiMoved;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far down a room's are, of BLINDS_DOWN.  They take as many ticks.
//
//////////////////////////////////////////////////////////////////////////
int32 CRoomsNow::GetBlinds(uint16 uiRoom)
{
	SRoomBlinds*	psBlinds;
	int32			iMoved;

	psBlinds = masBlinds.Get(uiRoom);
	iMoved = (int32)Lesser(mpcPeople->GetTicks() - psBlinds->uiMoved, (uint32)BLINDS_DOWN);
	return psBlinds->bDown ? iMoved : (BLINDS_DOWN - iMoved);
}


//////////////////////////////////////////////////////////////////////////
//
// While somebody's up in it.  The lights are always on in what's everybody's to walk through, and where there are only
// machines that take coins.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomsNow::IsLit(uint16 uiRoom)
{
	uint8	uiKind;

	uiKind = mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(uiRoom)->uiKind;
	switch (uiKind)
	{
	case RK_Corridor:
	case RK_Lobby:
	case RK_Core:
	case RK_Passage:
	case RK_Reception:
	case RK_Laundrette:
	case RK_Games:
		return true;

	default:
		return NumUp(uiRoom) != 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// That there's a customer in a room, for whoever stands behind the counter.
//
//////////////////////////////////////////////////////////////////////////
void CRoomsNow::PassCustomers(void)
{
	const STaskStep*	psStep;
	SDoing*				psDoing;
	uint16				uiWho;
	uint16				uiRoom;

	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		psDoing = mpcPeople->GetSteps()->Get(uiWho);
		if (mpcPeople->GetSteps()->IsFree(uiWho) || (psDoing->sWant.uiOffer == ITEM_NONE))
		{
			continue;
		}
		psStep = mpcPeople->GetSteps()->GetStep(uiWho);
		if ((psStep != NULL) && (psStep->uiAt == AT_Offer) && (psStep->uiAct != TA_Go))
		{
			uiRoom = mpcPeople->GetRoomAt(mpcPeople->GetOffers()->Get(psDoing->sWant.uiOffer)->sPlace);
			if (uiRoom != CITY_NONE)
			{
				*mauiCustomers.Get(uiRoom) = mpcPeople->GetTicks();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's at a counter in it, or was a moment ago.
//
//////////////////////////////////////////////////////////////////////////
bool CRoomsNow::HasCustomers(uint16 uiRoom) { return mpcPeople->GetTicks() < *mauiCustomers.Get(uiRoom) + SERVED_TICKS; }

