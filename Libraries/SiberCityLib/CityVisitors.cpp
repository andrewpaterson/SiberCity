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
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityRides.h"
#include "CityVisitors.h"
#include "Valuables.h"


#define VISITOR_TICKS		5				//Between looks at who's to leave.
#define VISIT_FIRST			(7 * 60)		//They come from then on,
#define VISIT_LAST			(13 * 60)		//until then,
#define LEAVE_FIRST			(14 * 60 + 30)	//and set out for home from then
#define LEAVE_LAST			(18 * 60 + 30)	//until then.  It's a long way to a station for some, and in the evening it can be two hours to the next train.
#define VISIT_LEAST			120				//Minutes.  They don't come for less.
#define VISIT_CHANCE		45				//Of 100, on a day of the week,
#define VISIT_CHANCE_FREE	75				//and at the weekend.
#define VISIT_MONEY			60				//What they bring at least,
#define VISIT_MONEY_MORE	200				//and what some bring over it.
#define VISITORS_ABOUT		15				//Game cells from a station that those who are here when it begins are.
#define VISITOR_TRIES		20
#define VISITORS_SIT		4				//One in so many who've nothing to do sits down on a bench if there's one near.
#define LEAVE_STRENGTH		240
#define LOOK_ABOUT_STRENGTH	20
#define PRESENTS_MOST		4				//That one of them would take home.
#define PRESENT_STRENGTH	30
#define PRESENT_LEAST		12				//Nothing costs less.
#define VISIT_KEPT			30				//They keep so much for the way home and something to eat.
#define SHOP_QUARTER		15				//Minutes.
#define SHOP_SOONEST		2				//Quarters of an hour from one shop to the next at least,
#define SHOP_LATEST			6				//and at most.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityVisitors::Init(void)
{
	mpcPeople = NULL;
	mpcRides = NULL;
	masVisitors.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityVisitors::Kill(void) { masVisitors.Kill(); }
bool CCityVisitors::Write(CFileWriter* pcFile) { return masVisitors.Write(pcFile); }
bool CCityVisitors::Read(CFileReader* pcFile) { return masVisitors.Read(pcFile); }
size CCityVisitors::NumVisitors(void) const { return masVisitors.NumElements(); }
SCityVisitor* CCityVisitors::GetVisitor(size uiVisitor) { return masVisitors.Get(uiVisitor); }


//////////////////////////////////////////////////////////////////////////
//
// They're added one by one, or were read.
//
//////////////////////////////////////////////////////////////////////////
void CCityVisitors::Make(CCityBehaviour* pcPeople, CCityRides* pcRides)
{
	mpcPeople = pcPeople;
	mpcRides = pcRides;
}


//////////////////////////////////////////////////////////////////////////
//
// The hours that they keep are theirs.
//
//////////////////////////////////////////////////////////////////////////
void CCityVisitors::Add(uint16 uiWho)
{
	SCityVisitor	sVisitor;
	uint32			uiHash;

	uiHash = HashMix32(mpcPeople->GetSeed() * 337 + uiWho);
	memset(&sVisitor, 0, sizeof(SCityVisitor));
	sVisitor.uiWho = uiWho;
	sVisitor.uiFrom = (uint16)(VISIT_FIRST + uiHash % (VISIT_LAST - VISIT_FIRST));
	sVisitor.uiUntil = (uint16)(LEAVE_FIRST + (uiHash >> 12) % (LEAVE_LAST - LEAVE_FIRST));
	sVisitor.uiVisit = VS_Away;
	masVisitors.Add(&sVisitor);
	mpcPeople->GetCreature(uiWho)->sHome = GetAway(FindPlatform(&sVisitor));
	mpcPeople->SetPlace(uiWho, mpcPeople->GetCreature(uiWho)->sHome);
	SetMoney(uiWho, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL for whoever lives here.
//
//////////////////////////////////////////////////////////////////////////
SCityVisitor* CCityVisitors::Find(uint16 uiWho)
{
	size	ui;

	if (masVisitors.IsEmpty() || (uiWho < masVisitors.Get(0)->uiWho))
	{
		return NULL;
	}
	ui = (size)(uiWho - masVisitors.Get(0)->uiWho);		//They come after everybody else, one after another.
	return ((ui < masVisitors.NumElements()) && !mpcPeople->HasHome(uiWho)) ? masVisitors.Get(ui) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody isn't in the city, or only as far into it as a train has brought them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityVisitors::IsOut(uint16 uiWho)
{
	SCityVisitor*	psVisitor;

	psVisitor = Find(uiWho);
	return (psVisitor != NULL) && ((psVisitor->uiVisit == VS_Away) || (psVisitor->uiVisit == VS_Coming));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityVisitors::NumHere(void)
{
	size	uiNum;
	size	ui;

	uiNum = 0;
	for (ui = 0; ui < masVisitors.NumElements(); ui++)
	{
		uiNum += ((masVisitors.Get(ui)->uiVisit == VS_Here) || (masVisitors.Get(ui)->uiVisit == VS_Leaving)) ? 1 : 0;
	}
	return uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether this is a time that they'd come at, on a day that they come.
//
//////////////////////////////////////////////////////////////////////////
bool CCityVisitors::IsVisiting(SCityVisitor* psVisitor)
{
	uint16	uiDay;
	uint16	uiMinute;
	uint32	uiChance;

	uiDay = mpcPeople->GetDay();
	uiMinute = mpcPeople->muiMinute;
	uiChance = (uiDay % DAYS_IN_WEEK >= WORK_DAYS) ? VISIT_CHANCE_FREE : VISIT_CHANCE;
	return (psVisitor->uiVisited != uiDay) && (uiMinute >= psVisitor->uiFrom) && (uiMinute + VISIT_LEAST <= psVisitor->uiUntil) &&
		(HashMix32(mpcPeople->GetSeed() * 347 + psVisitor->uiWho * 5u + uiDay * 7919u) % 100 < uiChance);
}


//////////////////////////////////////////////////////////////////////////
//
// Where they get off, which is always the same: somebody they know, or what they come for, is near it.  CITY_NONE if there's none that can
// be got to.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityVisitors::FindPlatform(SCityVisitor* psVisitor)
{
	SRideStop*	psStop;
	uint32		uiSkip;
	uint16		uiFound;
	size		ui;
	size		uiNum;

	uiNum = 0;
	for (ui = 0; (mpcRides != NULL) && (ui < mpcRides->GetStops()->NumStops()); ui++)
	{
		psStop = mpcRides->GetStops()->Get(ui);
		uiNum += ((psStop->uiPlatform != 0) && (psStop->uiFeet > 0)) ? 1 : 0;
	}
	uiSkip = (uiNum > 0) ? HashMix32(mpcPeople->GetSeed() * 349 + psVisitor->uiWho) % (uint32)uiNum : 0;
	uiFound = CITY_NONE;
	for (ui = 0; (uiNum > 0) && (uiFound == CITY_NONE); ui++)
	{
		psStop = mpcRides->GetStops()->Get(ui);
		if ((psStop->uiPlatform != 0) && (psStop->uiFeet > 0))
		{
			uiFound = (uiSkip == 0) ? (uint16)ui : (uint16)CITY_NONE;
			uiSkip--;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Where somebody who's away is said to be: by a station, but somewhere that can't be gone into, so that they're neither seen nor met.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityVisitors::GetAway(uint16 uiPlatform)
{
	return MakeCellPlace((uiPlatform != CITY_NONE) ? mpcRides->GetStops()->Get(uiPlatform)->asFeet[0] : SInt32Vec2(0, 0), CITY_PLACE_INSIDE);
}


//////////////////////////////////////////////////////////////////////////
//
// It comes from outside the city, or goes there with them.  All of it's on them.
//
//////////////////////////////////////////////////////////////////////////
void CCityVisitors::SetMoney(uint16 uiWho, int32 iMoney)
{
	SHousehold*	psHousehold;

	psHousehold = mpcPeople->GetHouseholdOf(uiWho);
	mpcPeople->GetMoney()->PayAway(psHousehold->iMoney - iMoney);
	psHousehold->iMoney = iMoney;
	psHousehold->uiAtHome = 0;
	mpcPeople->GetHouseholds()->SetPocket(uiWho, (uint16)iMoney);
}


//////////////////////////////////////////////////////////////////////////
//
// Fed and rested, and out to enjoy themselves.
//
//////////////////////////////////////////////////////////////////////////
void CCityVisitors::Arrive(SCityVisitor* psVisitor)
{
	SCreature*	psCreature;
	uint8		ui;

	psVisitor->uiVisited = mpcPeople->GetDay();
	psCreature = mpcPeople->GetCreature(psVisitor->uiWho);
	for (ui = 0; ui < CN_Num; ui++)
	{
		psCreature->auiLevels[ui] = (uint8)mpcPeople->Random(190, 250);
	}
	psCreature->auiLevels[CN_Hunger] = (uint8)mpcPeople->Random(110, 200);
	psCreature->auiLevels[CN_Fun] = (uint8)mpcPeople->Random(60, 150);
	psCreature->uiUnwell = 0;
	mpcPeople->DressFor(psVisitor->uiWho, PDR_Street);
	SetMoney(psVisitor->uiWho, VISIT_MONEY + mpcPeople->Random(0, VISIT_MONEY_MORE));
	psVisitor->uiPresents = (uint8)mpcPeople->Random(0, PRESENTS_MOST);
	psVisitor->uiShopsAt = (uint8)(mpcPeople->muiMinute / SHOP_QUARTER + mpcPeople->Random(0, SHOP_LATEST));
}


//////////////////////////////////////////////////////////////////////////
//
// Of what they have on them.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityVisitors::GetToSpend(uint16 uiWho) { return mpcPeople->GetHouseholdOf(uiWho)->iMoney - VISIT_KEPT; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityVisitors::IsTimeToShop(SCityVisitor* psVisitor)
{
	return (psVisitor->uiPresents > 0) && (mpcPeople->muiMinute / SHOP_QUARTER >= psVisitor->uiShopsAt) && (GetToSpend(psVisitor->uiWho) >= PRESENT_LEAST);
}


//////////////////////////////////////////////////////////////////////////
//
// Any that they can pay for and haven't got yet, VALUABLE_NONE if there's none.  They look for the next after a while.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityVisitors::ChoosePresent(SCityVisitor* psVisitor)
{
	uint64	uiHas;
	uint8	uiThing;
	uint8	uiChosen;
	int32	iMost;
	int32	iSeen;

	psVisitor->uiPresents -= (psVisitor->uiPresents > 0) ? 1 : 0;
	psVisitor->uiShopsAt = (uint8)(mpcPeople->muiMinute / SHOP_QUARTER + mpcPeople->Random(SHOP_SOONEST, SHOP_LATEST));
	uiHas = mpcPeople->GetBelongings()->Get(mpcPeople->GetPerson(psVisitor->uiWho)->uiHousehold);
	iMost = GetToSpend(psVisitor->uiWho);
	uiChosen = VALUABLE_NONE;
	iSeen = 0;
	for (uiThing = 0; uiThing < VA_Num; uiThing++)
	{
		if (IsKeepsake(uiThing) && ((int32)GetValuable(uiThing)->uiWorth <= iMost) && ((uiHas & ((uint64)1 << uiThing)) == 0))
		{
			iSeen++;
			uiChosen = (mpcPeople->Random(1, (int16)iSeen) == 1) ? uiThing : uiChosen;
		}
	}
	return uiChosen;
}


//////////////////////////////////////////////////////////////////////////
//
// A bag with what they've bought, in their hand on the way home.  Whatever they were still eating is finished first.
//
//////////////////////////////////////////////////////////////////////////
void CCityVisitors::CarryPresents(uint16 uiWho)
{
	CItemStore*	pcItems;
	uint32		uiItem;
	uint32		uiFood;

	pcItems = mpcPeople->GetItems();
	uiItem = pcItems->GetFirstHeld(mpcPeople->GetHouseholdOf(uiWho)->uiThings);
	uiFood = (uiItem != ITEM_NONE) ? pcItems->FindCarried(uiWho, PIT_Food) : ITEM_NONE;
	if (uiFood != ITEM_NONE)
	{
		pcItems->Remove(uiFood);
	}
	if ((uiItem != ITEM_NONE) && (pcItems->GetFirstCarried(uiWho) == ITEM_NONE))
	{
		pcItems->PickUp(uiItem, uiWho);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// They're out of the city with them.
//
//////////////////////////////////////////////////////////////////////////
void CCityVisitors::TakePresentsHome(uint16 uiWho)
{
	CItemStore*	pcItems;
	uint32		uiThings;
	uint32		uiItem;

	pcItems = mpcPeople->GetItems();
	for (uiItem = pcItems->FindCarried(uiWho, PIT_Valuable); uiItem != ITEM_NONE; uiItem = pcItems->FindCarried(uiWho, PIT_Valuable))
	{
		pcItems->Remove(uiItem);
	}
	uiThings = mpcPeople->GetHouseholdOf(uiWho)->uiThings;
	for (uiItem = pcItems->GetFirstHeld(uiThings); uiItem != ITEM_NONE; uiItem = pcItems->GetFirstHeld(uiThings))
	{
		pcItems->Remove(uiItem);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever would have come by now is about already, not far from their station.
//
//////////////////////////////////////////////////////////////////////////
void CCityVisitors::Begin(void)
{
	SCityVisitor*	psVisitor;
	SInt32Vec2		sFoot;
	SInt32Vec2		sCell;
	uint16			uiPlatform;
	size			ui;
	int32			i;

	for (ui = 0; ui < masVisitors.NumElements(); ui++)
	{
		psVisitor = masVisitors.Get(ui);
		uiPlatform = FindPlatform(psVisitor);
		if ((uiPlatform == CITY_NONE) || !IsVisiting(psVisitor))
		{
			continue;
		}
		sFoot = mpcRides->GetStops()->Get(uiPlatform)->asFeet[0];
		sCell = sFoot;
		for (i = 0; i < VISITOR_TRIES; i++)
		{
			sCell = mpcPeople->GetOutdoors()->GetAnyNear(sFoot, VISITORS_ABOUT);
			if (mpcPeople->GetStanding()->CanStand(GetStreetPlace(sCell)) && mpcPeople->GetParts()->pcPaths->GetMeasures()->IsWithin(sFoot, sCell, 2 * VISITORS_ABOUT))
			{
				break;
			}
			sCell = sFoot;
		}
		Arrive(psVisitor);
		psVisitor->uiVisit = VS_Here;
		mpcPeople->SetPlace(psVisitor->uiWho, GetStreetPlace(sCell));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// After it was saved, which nobody's ride is.  Whoever was on their way in comes with the next train, and whoever was on their way out is still
// at the station.
//
//////////////////////////////////////////////////////////////////////////
void CCityVisitors::GoOn(void)
{
	SCityVisitor*	psVisitor;
	size			ui;

	for (ui = 0; ui < masVisitors.NumElements(); ui++)
	{
		psVisitor = masVisitors.Get(ui);
		if (psVisitor->uiVisit == VS_Coming)
		{
			SetMoney(psVisitor->uiWho, 0);
			psVisitor->uiVisit = VS_Away;
			psVisitor->uiVisited = 0;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nobody notices who isn't here, so it's only looked at now and then who's to leave.  A train comes in at one tick.
//
//////////////////////////////////////////////////////////////////////////
void CCityVisitors::Tick(void)
{
	SCityVisitor*	psVisitor;
	size			ui;
	bool			bComesIn;
	bool			bLooks;

	if (masVisitors.IsEmpty() || (mpcRides == NULL))
	{
		return;
	}
	bLooks = mpcPeople->GetTicks() % VISITOR_TICKS == 0;
	bComesIn = (mpcRides->GetVehicles()->FindComingIn(mpcRides->GetFirstTrainLine()) != CITY_NONE) || (mpcRides->GetVehicles()->FindComingIn((uint16)(mpcRides->GetFirstTrainLine() + 1)) != CITY_NONE);
	for (ui = 0; (bLooks || bComesIn) && (ui < masVisitors.NumElements()); ui++)
	{
		psVisitor = masVisitors.Get(ui);
		if (Find(psVisitor->uiWho) == NULL)
		{
			continue;
		}
		switch (psVisitor->uiVisit)
		{
		case VS_Away:
			if (bComesIn)
			{
				ComeIn(psVisitor);
			}
			break;
		case VS_Coming:
			psVisitor->uiVisit = (uint8)(mpcPeople->GetWalkers()->IsWalking(psVisitor->uiWho) ? VS_Coming : VS_Here);
			break;
		case VS_Here:
			psVisitor->uiVisit = (uint8)(((mpcPeople->muiMinute >= psVisitor->uiUntil) || (mpcPeople->GetDay() != psVisitor->uiVisited)) ? VS_Leaving : VS_Here);
			break;
		default:
			TakeTrain(psVisitor);
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// If one of the trains that are coming in now stops where they want to get off, and it's a time that they come at.
//
//////////////////////////////////////////////////////////////////////////
void CCityVisitors::ComeIn(SCityVisitor* psVisitor)
{
	uint16	uiPlatform;
	uint16	uiTrain;

	if (!IsVisiting(psVisitor))
	{
		return;
	}
	uiPlatform = FindPlatform(psVisitor);
	uiTrain = (uiPlatform != CITY_NONE) ? mpcRides->GetVehicles()->FindComingIn(mpcRides->GetPlatformLine(uiPlatform)) : (uint16)CITY_NONE;
	if ((uiTrain != CITY_NONE) && mpcPeople->GetWalkers()->GetRiding()->ComeIn(psVisitor->uiWho, uiPlatform, uiTrain))
	{
		Arrive(psVisitor);
		psVisitor->uiVisit = VS_Coming;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Up to the platform once they're at the foot of its stairs, unless there's no train any more tonight, and away once their train is.
//
//////////////////////////////////////////////////////////////////////////
void CCityVisitors::TakeTrain(SCityVisitor* psVisitor)
{
	const STaskStep*	psStep;
	SInt32Vec2			sFoot;
	uint16				uiWho;
	uint16				uiPlatform;
	uint16				uiLine;

	uiWho = psVisitor->uiWho;
	if (mpcPeople->GetWalkers()->GetRiding()->HasLeftCity(uiWho))
	{
		GoAway(psVisitor);
		return;
	}
	if (mpcPeople->GetTaskOf(uiWho) != PTA_TakeTrain)
	{
		return;
	}
	CarryPresents(uiWho);
	if (mpcPeople->IsGoing(uiWho) || mpcPeople->GetWalkers()->IsWalking(uiWho))
	{
		return;
	}
	psStep = mpcPeople->GetSteps()->GetStep(uiWho);
	if ((psStep == NULL) || (psStep->uiAct != TA_Do))
	{
		return;
	}
	uiPlatform = mpcRides->GetStops()->FindPlatformNear(GetPlaceCell(mpcPeople->GetPlace(uiWho)), &sFoot);
	uiLine = mpcRides->GetPlatformLine(uiPlatform);
	if (!mpcRides->IsOver(uiLine, mpcRides->FindCall(uiLine, uiPlatform), mpcRides->FindCall(uiLine, uiPlatform)))
	{
		mpcPeople->GetWalkers()->GetRiding()->LeaveCity(uiWho, uiPlatform, GetStreetPlace(sFoot));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With what they haven't spent, and what they've bought.
//
//////////////////////////////////////////////////////////////////////////
void CCityVisitors::GoAway(SCityVisitor* psVisitor)
{
	mpcPeople->GetWalkers()->Stop(psVisitor->uiWho);
	mpcPeople->GetSteps()->Get(psVisitor->uiWho)->Init();
	mpcPeople->SetPlace(psVisitor->uiWho, mpcPeople->GetCreature(psVisitor->uiWho)->sHome);
	SetMoney(psVisitor->uiWho, 0);
	TakePresentsHome(psVisitor->uiWho);
	psVisitor->uiVisit = VS_Away;
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody who's only visiting does: sees to whatever they need, buys presents now and then, and looks about the city until it's time to go
// home.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FindVisitorWant(uint16 uiWho, SCityVisitor* psVisitor, SWant* psWant)
{
	if (GetCases()->FindPolice(uiWho, psWant))
	{
		return;
	}
	if (psVisitor->uiVisit == VS_Leaving)
	{
		psWant->Init(PTA_TakeTrain, LEAVE_STRENGTH, ITEM_NONE, BL_Duty, PDU_Move, BEHAVIOUR_NONE);
		return;
	}
	CCreatureWorld::FindWant(uiWho, psWant);
	if (mcVisitors.IsTimeToShop(psVisitor))
	{
		WantOffer(uiWho, PTA_BuyThing, PRESENT_STRENGTH, BL_Duty, PDU_Thing, psWant);
	}
	if ((psWant->uiTask == CTA_Linger) && ((Random(1, VISITORS_SIT) != 1) || !mcOutdoors.FindBench(uiWho, psWant)))
	{
		psWant->Init(PTA_Stroll, LOOK_ABOUT_STRENGTH, ITEM_NONE, BL_Need, CN_Fun, BEHAVIOUR_NONE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Something to take home from the shop that they're in, which always has some.  False if there's none that they can pay for.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::BuyPresent(uint16 uiWho, SCityVisitor* psVisitor)
{
	uint8	uiThing;
	uint32	uiItem;

	uiThing = mcVisitors.ChoosePresent(psVisitor);
	uiItem = (uiThing != VALUABLE_NONE) ? mpItems->AddCarried(PIT_Valuable, uiThing, uiWho) : ITEM_NONE;
	if (uiItem == ITEM_NONE)
	{
		return false;
	}
	mpItems->SetOwner(uiItem, uiWho);
	return PayFor(uiWho, GetValuable(uiThing)->uiWorth);
}

