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
//////////////////////////////////////////////////////////////////////////
//
// Protection: two of a gang go round the shops on its streets every week, and are paid out of what those take.  One that won't pay has something
// broken in the end, and then its keeper's hit.  It pays after that.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "City.h"
#include "CityPlaces.h"
#include "CityProtection.h"


#define ASKED_FROM			(11 * 60)
#define ASKED_TO			(19 * 60)
#define ASKED_EACH			5			//Minutes between one look for a shop to go to and the next.
#define ASKED_COMES			30			//Game cells that somebody comes from for it,
#define ASKED_WALKS_MOST	45			//and minutes that they'd walk.
#define ASKED_BY_ONE		2			//Days past a shop's week that they wait for there to be two of them.
#define PROTECTION_PART		8			//Of 100 that it's taken so far that week.
#define PROTECTION_LEAST	50
#define PROTECTION_MOST		250
#define SMASHED				120			//What it costs to have what they broke put right.
#define SMASHED_TIMES		2			//They're only told, the first time.  After that something's broken,
#define HIT_TIMES			3			//and then somebody's hit.
#define GIVES_IN			50			//Of 100 who've had something broken, how many pay from then on.
#define SMASHED_DAYS		7			//That it's told of.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SProtected::Init(uint16 uiSetShop)
{
	uiShop = uiSetShop;
	uiAsked = 0;
	uiSmashed = 0;
	uiRefused = 0;
	uiPays = 0;
	uiPaid = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityProtection::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	masShops.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityProtection::Kill(void) { masShops.Kill(); }
bool CCityProtection::Write(CFileWriter* pcFile) { return masShops.Write(pcFile); }
bool CCityProtection::Read(CFileReader* pcFile) { return masShops.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityProtection::NumShops(void) const { return masShops.NumElements(); }
SProtected* CCityProtection::GetShop(size ui) { return masShops.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// What a gang's had to do with a shop, or NULL if it's never been asked.
//
//////////////////////////////////////////////////////////////////////////
SProtected* CCityProtection::FindProtected(uint16 uiShop)
{
	size	ui;

	for (ui = 0; ui < masShops.NumElements(); ui++)
	{
		if (masShops.Get(ui)->uiShop == uiShop)
		{
			return masShops.Get(ui);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Only somebody who's honest and has some nerve ever won't pay.  A corporation counts it among its costs.
//
//////////////////////////////////////////////////////////////////////////
bool CCityProtection::WontPayGang(uint16 uiShop)
{
	SProtected*	psShop;
	SOwner		sOwner;

	psShop = FindProtected(uiShop);
	sOwner = mpcPeople->GetOwning()->GetOfArea(uiShop);
	return (sOwner.uiKind == OW_Person) && ((psShop == NULL) || (psShop->uiPays == 0)) && (GetScaleSide(mpcPeople->GetPerson(sOwner.uiWhich)->uiScales, PSC_Honest) == SS_First) && mpcPeople->HasNerve(sOwner.uiWhich);
}


//////////////////////////////////////////////////////////////////////////
//
// How many days past its week a shop is, or -1 if it's not to be asked yet.  One that's never been asked has a day of its own in the first week.
// Nobody asks the city, or a family at its front.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityProtection::GetProtectionDue(uint16 uiShop)
{
	SProtected*	psShop;

	if (!mpcPeople->GetShops()->IsAnythingOpen(uiShop) || mpcPeople->GetBusinesses()->IsShut(uiShop) || (mpcPeople->GetOwning()->GetOfArea(uiShop).uiKind == OW_City) || mpcPeople->GetFamilies()->IsFront(uiShop))
	{
		return -1;
	}
	psShop = FindProtected(uiShop);
	if (psShop == NULL)
	{
		return (int32)mpcPeople->GetDay() - (int32)(HashMix32(mpcPeople->GetSeed() * 419 + uiShop) % DAYS_IN_WEEK);
	}
	return (int32)mpcPeople->GetDaysSince(psShop->uiAsked) - DAYS_IN_WEEK;
}


//////////////////////////////////////////////////////////////////////////
//
// Whichever of a gang could soonest be there and has nothing else to do.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityProtection::FindFromGang(uint8 uiGang, SPlace sTo, uint16 uiNot)
{
	uint16	uiWho;
	uint16	uiBest;
	int32	iFar;
	int32	iBest;

	uiBest = BEHAVIOUR_NONE;
	iBest = ASKED_COMES + 1;
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if ((mpcPeople->GetGangs()->GetOf(uiWho) != uiGang) || (uiWho == uiNot) || !mpcPeople->GetCrimes()->IsFree(uiWho) || mpcPeople->IsOutOfReach(uiWho) || mpcPeople->IsShutIn(uiWho))
		{
			continue;
		}
		iFar = GetCellsApart(GetPlaceCell(sTo), mpcPeople->GetWhereabouts(uiWho));
		if ((iFar < iBest) && (mpcPeople->GetDistance(uiWho, mpcPeople->GetPlace(uiWho), sTo) <= ASKED_WALKS_MOST))
		{
			iBest = iFar;
			uiBest = uiWho;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// The shop on a gang's streets that it's longest since they were at, of those where somebody serves now, and who goes.  False if there's none, or
// nobody to go.
//
//////////////////////////////////////////////////////////////////////////
bool CCityProtection::FindProtection(uint8 uiGang, SCrime* psDest)
{
	SPlace	sPlace;
	uint16	uiShop;
	uint16	uiKeeper;
	uint16	uiWho;
	int32	iDue;
	int32	iBest;
	bool	bGuard;

	iBest = -1;
	for (uiShop = (uint16)mpcPeople->GetParts()->pcHomes->NumDwellings(); uiShop < mpcPeople->GetParts()->pcHomes->NumAreas(); uiShop++)
	{
		if ((mpcPeople->GetArea(uiShop)->uiArea != HA_Shop) || (mpcPeople->GetGangs()->GetAt(mpcPeople->GetParts()->pcHomes->GetShopDoor(uiShop)) != uiGang))
		{
			continue;
		}
		iDue = GetProtectionDue(uiShop);
		if (iDue <= iBest)
		{
			continue;
		}
		psDest->uiWhat = uiShop;
		uiKeeper = mpcPeople->FindKeeper(psDest, &bGuard);
		uiWho = ((uiKeeper != BEHAVIOUR_NONE) && mpcPeople->GetStanding()->FindFree(uiKeeper, mpcPeople->GetPlace(uiKeeper), &sPlace)) ? FindFromGang(uiGang, sPlace, BEHAVIOUR_NONE) : (uint16)BEHAVIOUR_NONE;
		if (uiWho != BEHAVIOUR_NONE)
		{
			iBest = iDue;
			psDest->uiAgainst = uiShop;
			psDest->uiWho = uiWho;
			psDest->sPlace = sPlace;
		}
	}
	if (iBest < 0)
	{
		return false;
	}
	psDest->uiWhat = psDest->uiAgainst;
	psDest->uiAgainst = BEHAVIOUR_NONE;
	psDest->uiWith = FindFromGang(uiGang, psDest->sPlace, psDest->uiWho);
	return (psDest->uiWith != BEHAVIOUR_NONE) || (iBest >= ASKED_BY_ONE);
}


//////////////////////////////////////////////////////////////////////////
//
// Once a minute.  A gang has only two of its own out for it at once, so that they go from one shop to the next.
//
//////////////////////////////////////////////////////////////////////////
void CCityProtection::NextMinute(void)
{
	SCrime	sCrime;
	size	ui;
	uint8	uiGang;
	bool	bOut;

	if (mpcPeople->GetMinuteOfDay() == 0)
	{
		ShowSmashed();		//Those that were a week ago have been put right.
	}
	if ((mpcPeople->GetMinuteOfDay() < ASKED_FROM) || (mpcPeople->GetMinuteOfDay() >= ASKED_TO))
	{
		return;
	}
	for (uiGang = 0; uiGang < mpcPeople->GetGangs()->Num(); uiGang++)
	{
		if ((mpcPeople->GetGangs()->Get(uiGang)->uiKind == GK_Family) || ((mpcPeople->GetMinuteOfDay() + uiGang) % ASKED_EACH != 0))
		{
			continue;
		}
		bOut = false;
		for (ui = 0; ui < mpcPeople->GetCrimes()->Num(); ui++)
		{
			bOut = bOut || ((mpcPeople->GetCrimes()->Get(ui)->uiKind == CRM_Protection) && (mpcPeople->GetGangs()->GetOf(mpcPeople->GetCrimes()->Get(ui)->uiWho) == uiGang));
		}
		sCrime.Init(CRM_Protection);
		if (!bOut && FindProtection(uiGang, &sCrime))
		{
			mpcPeople->GetCrimes()->Begin(&sCrime);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever serves pays them out of what there is, or won't.
//
//////////////////////////////////////////////////////////////////////////
bool CCityProtection::AskProtection(SCrime* psCrime)
{
	SProtected*	psShop;
	SProtected	sNew;
	SPlaceBook*	psBook;
	uint16		uiKeeper;
	int32		iMoney;
	bool		bGuard;

	psCrime->uiState = CRS_Away;
	uiKeeper = mpcPeople->FindKeeper(psCrime, &bGuard);
	psBook = mpcPeople->GetMoney()->GetPlace(psCrime->uiWhat);
	if ((uiKeeper == BEHAVIOUR_NONE) || (psBook == NULL) || (mpcPeople->GetGangs()->GetOf(psCrime->uiWho) == GANG_NONE))
	{
		return false;
	}
	psShop = FindProtected(psCrime->uiWhat);
	if (psShop == NULL)
	{
		sNew.Init(psCrime->uiWhat);
		masShops.Add(&sNew);
		psShop = masShops.Tail();
	}
	psShop->uiAsked = mpcPeople->GetDay();
	if (WontPayGang(psCrime->uiWhat))
	{
		PunishShop(psCrime, psShop, uiKeeper);
		return true;
	}
	iMoney = Lesser(Greater(GetPercent(psBook->iTakings, PROTECTION_PART), PROTECTION_LEAST), PROTECTION_MOST);
	iMoney = (mpcPeople->GetOwning()->GetOfArea(psCrime->uiWhat).uiKind == OW_Person) ? Greater(Lesser(iMoney, psBook->iTill), 0) : iMoney;
	if (iMoney > 0)
	{
		mpcPeople->GetMoney()->PayPlace(mpcPeople, psCrime->uiWhat, -iMoney);
		mpcPeople->GetGangs()->Get(mpcPeople->GetGangs()->GetOf(psCrime->uiWho))->iMoney += iMoney;
		psShop->uiPaid++;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The keeper tells the police of it, unless they're frightened.
//
//////////////////////////////////////////////////////////////////////////
void CCityProtection::PunishShop(SCrime* psCrime, SProtected* psShop, uint16 uiKeeper)
{
	uint16	uiWho;

	uiWho = psCrime->uiWho;
	psShop->uiRefused++;
	if (psShop->uiRefused < SMASHED_TIMES)
	{
		return;
	}
	if (psShop->uiRefused < HIT_TIMES)
	{
		psShop->uiSmashed = mpcPeople->GetDay();
		ShowSmashed();
		psShop->uiPays = (uint8)((mpcPeople->Random(0, 99) < GIVES_IN) ? 1 : 0);
		mpcPeople->GetMoney()->PayPlace(mpcPeople, psShop->uiShop, -SMASHED);
		mpcPeople->GetMoney()->PayAway(SMASHED);
		mpcPeople->GetCases()->Add(uiWho, uiKeeper, CK_Protection, true);
		return;
	}
	psShop->uiPays = 1;
	mpcPeople->GetCases()->Add(uiWho, uiKeeper, CK_Protection, true);
	mpcPeople->GetFights()->Start(uiWho, uiKeeper);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether something was broken there not long ago because they wouldn't pay.
//
//////////////////////////////////////////////////////////////////////////
bool CCityProtection::IsSmashedLately(SProtected* psShop) { return (psShop->uiRefused >= SMASHED_TIMES) && (mpcPeople->GetDaysSince(psShop->uiSmashed) < SMASHED_DAYS); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityProtection::IsShopSmashed(uint16 uiShop)
{
	SProtected*	psShop;

	psShop = (masShops.NumElements() > 0) ? FindProtected(uiShop) : NULL;
	return (psShop != NULL) && IsSmashedLately(psShop);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's one of a shop's that is.
//
//////////////////////////////////////////////////////////////////////////
bool CCityProtection::IsRoomSmashed(uint16 uiRoom)
{
	uint16	uiHome;
	uint16	uiShop;

	uiHome = (masShops.NumElements() > 0) ? mpcPeople->GetParts()->pcCity->GetRooms()->GetRoom(uiRoom)->uiHome : (uint16)CITY_NONE;
	uiShop = (uiHome != CITY_NONE) ? mpcPeople->GetParts()->pcHomes->GetAreaOf(uiHome) : (uint16)BEHAVIOUR_NONE;
	return (uiShop != BEHAVIOUR_NONE) && IsShopSmashed(uiShop);
}


//////////////////////////////////////////////////////////////////////////
//
// Their counters look it until they've been put right.
//
//////////////////////////////////////////////////////////////////////////
void CCityProtection::ShowSmashed(void)
{
	size	ui;

	for (ui = 0; ui < mpcPeople->GetHomeThings()->NumCounters(); ui++)
	{
		mpcPeople->GetHomeThings()->ShowCounter(ui, IsShopSmashed(mpcPeople->GetHomeThings()->GetCounterArea(ui)));
	}
}

