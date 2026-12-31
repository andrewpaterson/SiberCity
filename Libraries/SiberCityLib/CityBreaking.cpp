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
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityBreaking.h"
#include "CityMaker.h"
#include "CityPlaces.h"
#include "HomeTables.h"
#include "Props.h"
#include "TableRows.h"
#include "WorkTables.h"


#define TELEVISION_BREAKS	300		//One breaks on a day of so many,
#define MACHINE_BREAKS		40		//and a machine.
#define TELEVISION_MENDED	6		//What mending one costs is what it's worth over this.
#define MACHINE_MENDED		240
#define THROWN_OUT_DAYS		21		//After which what nobody has paid for the mending of is thrown out.
#define NOBODY_DAYS			2		//After which somebody comes for it from outside the city.
#define OUTSIDE_MINUTE		(5 * 60)
#define MENDED_FROM			(8 * 60)	//The hours that somebody's sent for in.
#define MENDED_TO			(20 * 60)
#define MEND_EACH			5		//Minutes from one look for somebody to the next.
#define MEND_LASTS			30		//Of their own hours that a repairer has to have left once they're there.
#define MEND_FAR			110		//Game cells from their shop.


static bool IsRepairer(const SWorkKind* psKind) { return (psKind != NULL) && (psKind->uiRoom == RK_RepairShop); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBrokenThings::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	masBroken.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBrokenThings::Kill(void) { masBroken.Kill(); }
bool CBrokenThings::Write(CFileWriter* pcFile) { return masBroken.Write(pcFile); }
bool CBrokenThings::Read(CFileReader* pcFile) { return masBroken.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CBrokenThings::NumBroken(void) const { return masBroken.NumElements(); }
SBrokenThing* CBrokenThings::GetBroken(size uiBroken) { return masBroken.Get(uiBroken); }
bool CBrokenThings::IsBroken(uint32 uiItem) { return FindBrokenItem(uiItem) != NULL; }


//////////////////////////////////////////////////////////////////////////
//
// NULL for what works.
//
//////////////////////////////////////////////////////////////////////////
SBrokenThing* CBrokenThings::FindBrokenItem(uint32 uiItem)
{
	size	ui;

	for (ui = 0; ui < masBroken.NumElements(); ui++)
	{
		if ((uiItem != ITEM_NONE) && (masBroken.Get(ui)->uiItem == uiItem))
		{
			return masBroken.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What they've been sent to mend, or NULL.
//
//////////////////////////////////////////////////////////////////////////
SBrokenThing* CBrokenThings::FindToMend(uint16 uiWho)
{
	size	ui;

	for (ui = 0; ui < masBroken.NumElements(); ui++)
	{
		if (masBroken.Get(ui)->uiMender == uiWho)
		{
			return masBroken.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that stands there in the city, or NULL if it works.
//
//////////////////////////////////////////////////////////////////////////
SBrokenThing* CBrokenThings::FindBrokenAt(SInt32Vec2 sCell, const SCityProp* psProp)
{
	SHomeThing*	psThing;
	size		ui;

	for (ui = 0; ui < masBroken.NumElements(); ui++)
	{
		psThing = FindBrokenThing(masBroken.Get(ui));
		if ((psThing != NULL) && (psThing->sCell.x == sCell.x) && (psThing->sCell.y == sCell.y) && (psThing->psProp->uiProp == psProp->uiProp) && (psThing->psProp->uiLevel == psProp->uiLevel))
		{
			return masBroken.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// One of what stands in their home that they own such a thing for, and that would look broken.  NULL if there's none.
//
//////////////////////////////////////////////////////////////////////////
SHomeThing* CBrokenThings::FindThingOf(uint16 uiHousehold, uint8 uiThing)
{
	SHomeThing*	psThing;
	uint16		uiDwelling;
	size		ui;

	uiDwelling = mpcPeople->GetHouseholds()->Get(uiHousehold)->uiDwelling;
	for (ui = 0; (uiDwelling != BEHAVIOUR_NONE) && (ui < mpcPeople->GetHomeThings()->NumThings(uiDwelling)); ui++)
	{
		psThing = mpcPeople->GetHomeThings()->GetThing(uiDwelling, ui);
		if ((psThing->uiThing == uiThing) && (GetBrokenProp(psThing->psProp->uiProp) != psThing->psProp->uiProp))
		{
			return psThing;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where it stands in the city.  NULL for a home's that has nowhere to stand since they moved.
//
//////////////////////////////////////////////////////////////////////////
SHomeThing* CBrokenThings::FindBrokenThing(SBrokenThing* psBroken)
{
	if (psBroken->uiItem == ITEM_NONE)
	{
		return mpcPeople->GetHomeThings()->GetMachine((size)psBroken->uiMachine);
	}
	return IsStillBroken(psBroken) ? FindThingOf(psBroken->uiHousehold, mpcPeople->GetItems()->GetState(psBroken->uiItem)) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A bit for each EValuable that they have and that doesn't work.
//
//////////////////////////////////////////////////////////////////////////
uint64 CBrokenThings::GetBrokenIn(uint16 uiHousehold)
{
	uint64	uiBroken;
	size	ui;

	uiBroken = 0;
	for (ui = 0; ui < masBroken.NumElements(); ui++)
	{
		if ((masBroken.Get(ui)->uiHousehold == uiHousehold) && IsStillBroken(masBroken.Get(ui)))
		{
			uiBroken |= (uint64)1 << mpcPeople->GetItems()->GetState(masBroken.Get(ui)->uiItem);
		}
	}
	return uiBroken;
}


//////////////////////////////////////////////////////////////////////////
//
// False for a home's that isn't there any more.
//
//////////////////////////////////////////////////////////////////////////
bool CBrokenThings::IsStillBroken(SBrokenThing* psBroken)
{
	return (psBroken->uiItem == ITEM_NONE) || (mpcPeople->GetItems()->IsItem(psBroken->uiItem) && (mpcPeople->GetItems()->GetKind(psBroken->uiItem) == PIT_Valuable) && (mpcPeople->GetItems()->GetWhere(psBroken->uiItem) == IW_Held) &&
		(mpcPeople->GetItems()->GetWhose(psBroken->uiItem) == mpcPeople->GetHouseholds()->Get(psBroken->uiHousehold)->uiThings));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBrokenThings::AddBroken(uint32 uiItem, uint32 uiMachine, uint16 uiHousehold, uint16 uiAsk)
{
	SBrokenThing	sBroken;

	sBroken.uiItem = uiItem;
	sBroken.uiMachine = uiMachine;
	sBroken.uiHousehold = uiHousehold;
	sBroken.uiSince = mpcPeople->GetDay();
	sBroken.uiAsk = uiAsk;
	sBroken.uiMender = BEHAVIOUR_NONE;
	masBroken.Add(&sBroken);
}


//////////////////////////////////////////////////////////////////////////
//
// Something of a household's, that's seen to be broken from then on.  Those who rent have to ask their landlord, who may have it mended the
// same day or put it off, as that one always does.  False if there's nothing to be seen of it there, or it is already.
//
//////////////////////////////////////////////////////////////////////////
bool CBrokenThings::BreakItem(uint16 uiHousehold, uint32 uiItem)
{
	static const uint16	auiPutsOff[] = {0, 0, 2, 9};
	SOwner				sPayer;
	uint16				uiAsk;

	if (IsBroken(uiItem) || (FindThingOf(uiHousehold, mpcPeople->GetItems()->GetState(uiItem)) == NULL))
	{
		return false;
	}
	AddBroken(uiItem, 0, uiHousehold, mpcPeople->GetDay());
	sPayer = GetPayerOfMending(masBroken.Tail());
	uiAsk = (sPayer.uiKind == OW_Household) ? (uint16)0 : auiPutsOff[HashMix32(((uint32)sPayer.uiKind << 16) + sPayer.uiWhich) % NUM_ROWS(auiPutsOff)];
	masBroken.Tail()->uiAsk = (uint16)(mpcPeople->GetDay() + uiAsk);
	mpcPeople->GetBelongings()->Changed(uiHousehold);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBrokenThings::BreakMachine(size uiMachine)
{
	AddBroken(ITEM_NONE, (uint32)uiMachine, BEHAVIOUR_NONE, mpcPeople->GetDay());
	mpcPeople->GetHomeThings()->ShowMachine(uiMachine, true);
}


//////////////////////////////////////////////////////////////////////////
//
// The works that it stands in.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBrokenThings::GetWorkOfMachine(size uiMachine)
{
	SHomeThing*	psThing;

	psThing = mpcPeople->GetHomeThings()->GetMachine(uiMachine);
	return mpcPeople->GetParts()->pcHomes->GetAreaAt(mpcPeople->GetOwning()->GetPlaceOfProp(psThing->sCell, psThing->psProp));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CBrokenThings::GetMendingPrice(SBrokenThing* psBroken) { return (uint16)((psBroken->uiItem != ITEM_NONE) ? mpcPeople->GetBelongings()->GetWorth(psBroken->uiItem) / TELEVISION_MENDED : MACHINE_MENDED); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever has the works, or lets the home.  Whoever lives in their own, or somewhere that's nobody's to let, pays for it themselves.
//
//////////////////////////////////////////////////////////////////////////
SOwner CBrokenThings::GetPayerOfMending(SBrokenThing* psBroken)
{
	SOwner	sOwner;
	uint16	uiDwelling;

	if (psBroken->uiItem == ITEM_NONE)
	{
		return mpcPeople->GetOwning()->GetOfArea(GetWorkOfMachine((size)psBroken->uiMachine));
	}
	uiDwelling = mpcPeople->GetHouseholds()->Get(psBroken->uiHousehold)->uiDwelling;
	sOwner = (uiDwelling != BEHAVIOUR_NONE) ? mpcPeople->GetOwning()->GetOfArea(uiDwelling) : MakeOwner(OW_Nobody);
	return (sOwner.uiKind == OW_Nobody) ? MakeOwner(OW_Household, psBroken->uiHousehold) : sOwner;
}


//////////////////////////////////////////////////////////////////////////
//
// A landlord always can, sooner or later.
//
//////////////////////////////////////////////////////////////////////////
bool CBrokenThings::CanPayMending(SBrokenThing* psBroken)
{
	return (psBroken->uiItem == ITEM_NONE) || (GetPayerOfMending(psBroken).uiKind != OW_Household) || (mpcPeople->GetHouseholds()->Get(psBroken->uiHousehold)->iMoney >= (int32)GetMendingPrice(psBroken));
}


//////////////////////////////////////////////////////////////////////////
//
// To the shop that sent them, or to a caretaker who did it themselves.  It's to whoever comes from outside if uiWho's BEHAVIOUR_NONE.  False
// if they can't.
//
//////////////////////////////////////////////////////////////////////////
bool CBrokenThings::PayMending(SBrokenThing* psBroken, uint16 uiWho)
{
	SOwner	sPayer;
	uint16	uiPrice;
	uint16	uiPost;

	uiPrice = GetMendingPrice(psBroken);
	sPayer = GetPayerOfMending(psBroken);
	if (psBroken->uiItem == ITEM_NONE)
	{
		mpcPeople->GetMoney()->PayPlace(mpcPeople, GetWorkOfMachine((size)psBroken->uiMachine), -(int32)uiPrice);
	}
	else if (sPayer.uiKind != OW_Household)
	{
		mpcPeople->GetMoney()->PayOwner(mpcPeople, sPayer, -(int32)uiPrice);
	}
	else if (!mpcPeople->GetHouseholds()->Pay(psBroken->uiHousehold, mpcPeople->GetHouseholds()->Get(psBroken->uiHousehold)->uiFirst, uiPrice, false))
	{
		return false;
	}
	uiPost = (uiWho != BEHAVIOUR_NONE) ? mpcPeople->GetPerson(uiWho)->uiPost : (uint16)BEHAVIOUR_NONE;
	if (uiWho == BEHAVIOUR_NONE)
	{
		mpcPeople->GetMoney()->PayPool(MP_Works, uiPrice);
	}
	else if ((uiPost != BEHAVIOUR_NONE) && IsRepairer(mpcPeople->GetWorkOf(uiPost)))
	{
		mpcPeople->GetMoney()->PayPlace(mpcPeople, mpcPeople->GetWork()->Get(uiPost)->uiWorkplace, uiPrice);
	}
	else
	{
		mpcPeople->GetHouseholds()->EarnCash(mpcPeople->GetPerson(uiWho)->uiHousehold, uiWho, uiPrice);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// It's whoever has it now's, if those whose it was have moved in with somebody and brought it.
//
//////////////////////////////////////////////////////////////////////////
void CBrokenThings::FollowBroken(SBrokenThing* psBroken)
{
	uint32	uiHolder;
	uint16	uiWas;
	uint16	ui;

	if ((psBroken->uiItem == ITEM_NONE) || IsStillBroken(psBroken) || !mpcPeople->GetItems()->IsItem(psBroken->uiItem) || (mpcPeople->GetItems()->GetWhere(psBroken->uiItem) != IW_Held))
	{
		return;
	}
	uiHolder = mpcPeople->GetItems()->GetWhose(psBroken->uiItem);
	uiWas = psBroken->uiHousehold;
	for (ui = 0; ui < mpcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		if (mpcPeople->GetHouseholds()->Get(ui)->uiThings == uiHolder)
		{
			psBroken->uiHousehold = ui;
			mpcPeople->GetBelongings()->Changed(uiWas);
			mpcPeople->GetBelongings()->Changed(ui);
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It works, or it isn't there any more.
//
//////////////////////////////////////////////////////////////////////////
void CBrokenThings::EndBroken(size uiBroken)
{
	SBrokenThing	sBroken;

	sBroken = *masBroken.Get(uiBroken);
	masBroken.RemoveAt(uiBroken);
	if (sBroken.uiItem == ITEM_NONE)
	{
		mpcPeople->GetHomeThings()->ShowMachine((size)sBroken.uiMachine, false);
	}
	else
	{
		mpcPeople->GetBelongings()->Changed(sBroken.uiHousehold);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody counts it against a repairer that they were away for it.
//
//////////////////////////////////////////////////////////////////////////
bool CBrokenThings::Mend(uint16 uiWho)
{
	SBrokenThing*	psBroken;

	psBroken = FindToMend(uiWho);
	if ((psBroken == NULL) || !IsStillBroken(psBroken) || !PayMending(psBroken, uiWho))
	{
		return false;
	}
	if ((mpcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) && IsRepairer(mpcPeople->GetWorkOf(mpcPeople->GetPerson(uiWho)->uiPost)))
	{
		mpcPeople->GetPerson(uiWho)->uiAtPost = mpcPeople->GetNow();
	}
	EndBroken((size)(psBroken - masBroken.GetData()));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
EBrokenWait CBrokenThings::GetBrokenWait(SBrokenThing* psBroken)
{
	if (psBroken->uiMender != BEHAVIOUR_NONE)
	{
		return BW_Mender;
	}
	if (!IsDayPast(mpcPeople->GetDay(), psBroken->uiAsk))
	{
		return BW_Landlord;
	}
	return CanPayMending(psBroken) ? BW_Nobody : BW_Money;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CBrokenThings::MayBeSentToMend(uint16 uiWho) { return (uiWho != BEHAVIOUR_NONE) && (mpcPeople->GetCreature(uiWho)->uiAge >= CAG_Grown) && (mpcPeople->GetCreature(uiWho)->uiUnwell == 0) && (FindToMend(uiWho) == NULL); }


//////////////////////////////////////////////////////////////////////////
//
// One who's at home in the same building with nothing that they have to do.  BEHAVIOUR_NONE if there's none.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBrokenThings::FindCaretaker(uint16 uiDwelling)
{
	uint16	uiHousehold;
	uint16	uiWho;
	uint16	ui;

	for (ui = 0; ui < mpcPeople->GetParts()->pcHomes->NumDwellings(); ui++)
	{
		uiHousehold = ((mpcPeople->GetArea(ui)->uiKind == HK_Caretaker) && (mpcPeople->GetArea(ui)->uiLot == mpcPeople->GetArea(uiDwelling)->uiLot)) ? mpcPeople->GetHouseholds()->GetDwelling(ui)->uiHousehold : (uint16)BEHAVIOUR_NONE;
		uiWho = (uiHousehold != BEHAVIOUR_NONE) ? mpcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst : (uint16)BEHAVIOUR_NONE;
		for (; uiWho != BEHAVIOUR_NONE; uiWho = mpcPeople->GetHouseholds()->GetNext(uiWho))
		{
			if (MayBeSentToMend(uiWho) && mpcPeople->IsFreeToGo(uiWho) && mpcPeople->IsHome(uiWho) && !mpcPeople->IsAsleep(uiWho))
			{
				return uiWho;
			}
		}
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest who's at work at a repair shop, with enough of their day left.  BEHAVIOUR_NONE if there's none near enough.
//
//////////////////////////////////////////////////////////////////////////
uint16 CBrokenThings::FindRepairer(SInt32Vec2 sCell)
{
	uint16	uiNearest;
	uint16	uiWho;
	uint16	ui;
	int32	iFar;
	int32	iNearest;

	uiNearest = BEHAVIOUR_NONE;
	iNearest = MEND_FAR + 1;
	for (ui = 0; ui < mpcPeople->GetWork()->Num(); ui++)
	{
		uiWho = mpcPeople->GetWork()->Get(ui)->uiWho;
		if ((uiWho == BEHAVIOUR_NONE) || !IsRepairer(mpcPeople->GetWorkOf(ui)))
		{
			continue;
		}
		iFar = GetCellsApart(sCell, GetPlaceCell(mpcPeople->GetWork()->Get(ui)->sPlace));
		if ((iFar < iNearest) && MayBeSentToMend(uiWho) && mpcPeople->GetWork()->IsWorking(uiWho) && mpcPeople->GetWork()->IsAtPost(uiWho) && mpcPeople->GetWork()->IsDue(uiWho, (uint16)(iFar * WALK_CELL_TICKS / TICKS_IN_MINUTE + MEND_LASTS)))
		{
			uiNearest = uiWho;
			iNearest = iFar;
		}
	}
	return uiNearest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CBrokenThings::FindMender(SBrokenThing* psBroken)
{
	uint16	uiWho;

	uiWho = ((psBroken->uiItem != ITEM_NONE) && (mpcPeople->GetHouseholds()->Get(psBroken->uiHousehold)->uiDwelling != BEHAVIOUR_NONE)) ? FindCaretaker(mpcPeople->GetHouseholds()->Get(psBroken->uiHousehold)->uiDwelling) : (uint16)BEHAVIOUR_NONE;
	return (uiWho != BEHAVIOUR_NONE) ? uiWho : FindRepairer(GetBrokenCell(psBroken));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CBrokenThings::GetBrokenCell(SBrokenThing* psBroken)
{
	SHomeThing*	psThing;

	psThing = FindBrokenThing(psBroken);
	return (psThing != NULL) ? psThing->sCell : mpcPeople->GetDwellingCell(mpcPeople->GetHouseholds()->Get(psBroken->uiHousehold)->uiDwelling);
}


//////////////////////////////////////////////////////////////////////////
//
// Beside it, or about the home if there's nowhere there that isn't somebody's.  False if they've nothing to mend, or can't get at it.
//
//////////////////////////////////////////////////////////////////////////
bool CBrokenThings::FindByBroken(uint16 uiWho, SStepAt* psAt)
{
	SBrokenThing*	psBroken;
	SHomeThing*		psThing;
	SPlace			sPlace;

	psBroken = FindToMend(uiWho);
	if ((psBroken == NULL) || !IsStillBroken(psBroken))
	{
		return false;
	}
	psThing = FindBrokenThing(psBroken);
	if (psThing != NULL)
	{
		sPlace = mpcPeople->GetOwning()->GetPlaceOfProp(psThing->sCell, psThing->psProp);
		if (mpcPeople->GetStanding()->FindFree(uiWho, sPlace, &sPlace) && mpcPeople->GetStanding()->Take(uiWho, sPlace))
		{
			psAt->sPlace = sPlace;
			return true;
		}
	}
	return (psBroken->uiItem != ITEM_NONE) && (mpcPeople->GetHouseholds()->Get(psBroken->uiHousehold)->uiDwelling != BEHAVIOUR_NONE) && mpcPeople->FindDwellingPlace(mpcPeople->GetHouseholds()->Get(psBroken->uiHousehold)->uiDwelling, &psAt->sPlace);
}


//////////////////////////////////////////////////////////////////////////
//
// It comes before whatever they were at, and before a meal: somebody's waiting for them.
//
//////////////////////////////////////////////////////////////////////////
void CBrokenThings::FindMending(uint16 uiWho, SWant* psWant)
{
	if ((psWant->sReason.uiLevel != BL_Reaction) && !masBroken.IsEmpty() && (FindToMend(uiWho) != NULL))
	{
		psWant->Init(PTA_Mend, 255, ITEM_NONE, BL_Duty, PDU_Mend, BEHAVIOUR_NONE);
		mpcPeople->DressFirst(uiWho, psWant);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the machine that they work at is broken.
//
//////////////////////////////////////////////////////////////////////////
bool CBrokenThings::IsWorkBroken(uint16 uiWho)
{
	SHomeThing*	psThing;
	SRoomSpot*	psSpot;
	uint32		uiSpot;
	size		ui;

	uiSpot = mpcPeople->GetWork()->GetSpotOf(mpcPeople->GetPerson(uiWho)->uiPost);
	for (ui = 0; (uiSpot != HOME_SPOTS_NONE) && (ui < masBroken.NumElements()); ui++)
	{
		psThing = (masBroken.Get(ui)->uiItem == ITEM_NONE) ? mpcPeople->GetHomeThings()->GetMachine((size)masBroken.Get(ui)->uiMachine) : NULL;
		psSpot = mpcPeople->GetSpot(uiSpot);
		if ((psThing != NULL) && (psThing->psProp->uiProp == psSpot->uiProp) && (GetCellsApart(psThing->sCell, GetPlaceCell(psSpot->sPlace)) <= 1) &&
			(GetPlaceStorey(mpcPeople->GetOwning()->GetPlaceOfProp(psThing->sCell, psThing->psProp)) == GetPlaceStorey(psSpot->sPlace)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Each home's and each works' has a minute of its own in the day.  Nothing breaks while somebody watches it, but a machine that's worked at
// does.
//
//////////////////////////////////////////////////////////////////////////
void CBrokenThings::BreakSome(void)
{
	uint32	uiItem;
	uint32	uiToday;
	uint16	uiHousehold;
	uint16	uiWho;
	size	ui;
	bool	bWatched;

	uiToday = HashMix32(mpcPeople->GetSeed() * 263 + mpcPeople->GetDay());
	for (uiHousehold = mpcPeople->GetMinuteOfDay(); uiHousehold < mpcPeople->GetHouseholds()->NumHouseholds(); uiHousehold = (uint16)(uiHousehold + MINUTES_IN_DAY))
	{
		if ((mpcPeople->GetHouseholds()->Get(uiHousehold)->uiPeople == 0) || (mpcPeople->GetHouseholds()->Get(uiHousehold)->uiDwelling == BEHAVIOUR_NONE))
		{
			continue;
		}
		bWatched = false;
		for (uiWho = mpcPeople->GetHouseholds()->Get(uiHousehold)->uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = mpcPeople->GetHouseholds()->GetNext(uiWho))
		{
			bWatched |= mpcPeople->GetTaskOf(uiWho) == PTA_Television;
		}
		for (uiItem = mpcPeople->GetItems()->GetFirstHeld(mpcPeople->GetHouseholds()->Get(uiHousehold)->uiThings); !bWatched && (uiItem != ITEM_NONE); uiItem = mpcPeople->GetItems()->GetNext(uiItem))
		{
			if (HashMix32(uiToday + uiItem) % TELEVISION_BREAKS == 0)
			{
				BreakItem(uiHousehold, uiItem);
			}
		}
	}
	for (ui = mpcPeople->GetMinuteOfDay(); ui < mpcPeople->GetHomeThings()->NumMachines(); ui += MINUTES_IN_DAY)
	{
		if ((HashMix32(uiToday ^ (uint32)(ui * 7919 + 1)) % MACHINE_BREAKS == 0) && ((mpcPeople->GetHomeThings()->GetMachine(ui)->psProp->uiState & PROP_BROKEN) == 0))
		{
			BreakMachine(ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Somebody's sent for it once it's to be paid for, and somebody else if they never got there.  Where there's nobody to do it in the city it's
// done from outside, and what can't be paid for is thrown out in the end.
//
//////////////////////////////////////////////////////////////////////////
void CBrokenThings::PassBroken(size uiBroken)
{
	SBrokenThing*	psBroken;
	uint16			uiTask;

	psBroken = masBroken.Get(uiBroken);
	if (psBroken->uiMender != BEHAVIOUR_NONE)
	{
		uiTask = mpcPeople->GetTaskOf(psBroken->uiMender);
		psBroken->uiMender = ((uiTask == PTA_Mend) || IsDressTask(uiTask)) ? psBroken->uiMender : (uint16)BEHAVIOUR_NONE;
	}
	if ((psBroken->uiMender != BEHAVIOUR_NONE) || !IsDayPast(mpcPeople->GetDay(), psBroken->uiAsk))
	{
		return;
	}
	if (!CanPayMending(psBroken))
	{
		if (mpcPeople->GetDaysSince(psBroken->uiSince) >= THROWN_OUT_DAYS)
		{
			mpcPeople->GetItems()->Remove(psBroken->uiItem);
			EndBroken(uiBroken);
		}
	}
	else if ((mpcPeople->GetDaysSince(psBroken->uiAsk) >= NOBODY_DAYS) && (mpcPeople->GetMinuteOfDay() == OUTSIDE_MINUTE))
	{
		if (PayMending(psBroken, BEHAVIOUR_NONE))
		{
			EndBroken(uiBroken);
		}
	}
	else if ((mpcPeople->GetMinuteOfDay() >= MENDED_FROM) && (mpcPeople->GetMinuteOfDay() < MENDED_TO) && ((uiBroken + mpcPeople->GetMinuteOfDay()) % MEND_EACH == 0))
	{
		psBroken->uiMender = FindMender(psBroken);
		if (psBroken->uiMender != BEHAVIOUR_NONE)
		{
			mpcPeople->Decide(psBroken->uiMender);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CBrokenThings::NextMinute(void)
{
	size	ui;

	for (ui = masBroken.NumElements(); ui > 0; ui--)
	{
		FollowBroken(masBroken.Get(ui - 1));
		if (IsStillBroken(masBroken.Get(ui - 1)))
		{
			PassBroken(ui - 1);
		}
		else
		{
			EndBroken(ui - 1);
		}
	}
	BreakSome();
}
