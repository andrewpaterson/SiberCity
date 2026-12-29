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
// Organised crime: who runs a family, what's theirs, who they pay and what's brought in for their people.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityFounding.h"
#include "CityGangs.h"
#include "CityMaker.h"
#include "PersonDescription.h"
#include "ShopTables.h"
#include "WorkTables.h"


#define FAMILY_PEOPLE		5			//With the boss: some lieutenants and a bookkeeper.
#define FUNDS_LEAST			5			//Days of what its people are paid, below which the front pays a gang,
#define FUNDS_MOST			10			//up to this many.  What it has over that goes to the front.
#define RETAINER			40			//A day, for whoever's paid to say nothing.
#define ARMS_DAY			2			//Of the week, that guns are brought in.
#define FRONT_FROM			(20 * 60)	//When a family's people are at their front,
#define FRONT_UNTIL			(2 * 60)
#define FRONT_ONE_IN		3			//and how often one isn't.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityBehaviour::NumFamilies(void) const { return masFamilies.NumElements(); }
SFamily* CCityBehaviour::GetFamily(size uiFamily) { return masFamilies.Get(uiFamily); }
void CCityBehaviour::AppendFamilyName(CChars* pszDest, SFamily* psFamily) { pszDest->Append(GetPersonFamily(this, psFamily->uiNamed))->Append(" family"); }


//////////////////////////////////////////////////////////////////////////
//
// Whose somebody is: who runs it, whoever's in a gang that it owns, and whoever's paid to help or look away.  NULL for nobody's.
//
//////////////////////////////////////////////////////////////////////////
SFamily* CCityBehaviour::FindFamilyOf(uint16 uiWho)
{
	SFamily*	psFamily;
	SGang*		psGang;
	size		ui;
	int32		i;

	if (GetGangOf(uiWho) != GANG_NONE)
	{
		psGang = GetGang(GetGangOf(uiWho));
		return ((psGang->uiKind != GK_Free) && (psGang->uiFrom < masFamilies.NumElements())) ? masFamilies.Get(psGang->uiFrom) : NULL;
	}
	for (ui = 0; ui < masFamilies.NumElements(); ui++)
	{
		psFamily = masFamilies.Get(ui);
		if (psFamily->uiDoctor == uiWho)
		{
			return psFamily;
		}
		for (i = 0; i < FAMILY_OFFICERS; i++)
		{
			if (psFamily->auiOfficers[i] == uiWho)
			{
				return psFamily;
			}
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsBoughtOfficer(uint16 uiWho)
{
	SFamily*	psFamily;

	psFamily = (GetGangOf(uiWho) == GANG_NONE) ? FindFamilyOf(uiWho) : NULL;
	return (psFamily != NULL) && (psFamily->uiDoctor != uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// The one with the least standing.  BEHAVIOUR_NONE if there's only the boss.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::GetBookkeeper(SFamily* psFamily)
{
	uint16	uiWho;
	uint16	uiFound;

	uiFound = BEHAVIOUR_NONE;
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if ((GetGangOf(uiWho) == psFamily->uiGang) && !IsGangLeader(uiWho) && ((uiFound == BEHAVIOUR_NONE) || (GetGangStanding(uiWho) < GetGangStanding(uiFound))))
		{
			uiFound = uiWho;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// A day of it, with whoever a family pays besides its own.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetGangCost(uint8 uiGang) { return CountGang(uiGang) * GetGangWage(uiGang) + ((GetGang(uiGang)->uiKind == GK_Family) ? RETAINER * (FAMILY_OFFICERS + 1) : 0); }


//////////////////////////////////////////////////////////////////////////
//
// What's more than a gang needs goes through the front's books as if its customers had paid it, and what it's short of comes out of them.  A
// family also pays those who help it, and guns are brought in once a week.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::FundGang(uint8 uiGang)
{
	SFamily*	psFamily;
	SGang*		psGang;
	int32		iDay;
	int32		iMoved;

	psGang = GetGang(uiGang);
	if ((psGang->uiKind == GK_Free) || (psGang->uiFrom >= masFamilies.NumElements()))
	{
		return;
	}
	psFamily = masFamilies.Get(psGang->uiFrom);
	if (psGang->uiKind == GK_Family)
	{
		PayHelpers(psFamily);
	}
	if (muiDay % 7 == ARMS_DAY)
	{
		BringArms(uiGang);
	}
	HealGang(uiGang);
	iDay = GetGangCost(uiGang);
	iMoved = 0;
	if ((psGang->iMoney > iDay * FUNDS_MOST) || (psGang->iMoney < iDay * FUNDS_LEAST))
	{
		iMoved = psGang->iMoney - iDay * FUNDS_MOST;
	}
	if (iMoved != 0)
	{
		mcMoney.PayPlace(this, psFamily->uiFront, iMoved);
		psGang->iMoney -= iMoved;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's hurt is well in half the time, with a doctor who comes to them and tells nobody.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::HealGang(uint8 uiGang)
{
	uint16	uiWho;

	for (uiWho = 0; (masFamilies.Get(GetGang(uiGang)->uiFrom)->uiDoctor != BEHAVIOUR_NONE) && (uiWho < NumWhos()); uiWho++)
	{
		if ((GetGangOf(uiWho) == uiGang) && (GetCreature(uiWho)->uiLife == CLF_Well) && (GetCreature(uiWho)->uiUnwell > 1))
		{
			GetCreature(uiWho)->uiUnwell--;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A doctor and some officers, others for those who are gone or don't do that work any more, and what each has a day.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PayHelpers(SFamily* psFamily)
{
	int32	i;

	if (!IsHelperFor(psFamily->uiDoctor, false))
	{
		psFamily->uiDoctor = FindHelper(false);
	}
	PayHelper(psFamily, psFamily->uiDoctor);
	for (i = 0; i < FAMILY_OFFICERS; i++)
	{
		if (!IsHelperFor(psFamily->auiOfficers[i], true))
		{
			psFamily->auiOfficers[i] = ((i == 0) || (masFamilies.NumElements() > 1)) ? FindHelper(true) : (uint16)BEHAVIOUR_NONE;
		}
		PayHelper(psFamily, psFamily->auiOfficers[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PayHelper(SFamily* psFamily, uint16 uiWho)
{
	SGang*	psGang;

	psGang = GetGang(psFamily->uiGang);
	if ((uiWho != BEHAVIOUR_NONE) && (psGang->iMoney >= RETAINER))
	{
		psGang->iMoney -= RETAINER;
		EarnCash(uiWho, RETAINER, MW_Person);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An officer who isn't honest, or a medic who isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsHelperFor(uint16 uiWho, bool bOfficer)
{
	uint8	uiDress;

	if ((uiWho == BEHAVIOUR_NONE) || (GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) || (GetCreature(uiWho)->uiLife == CLF_Dead) || IsInPrison(uiWho))
	{
		return false;
	}
	uiDress = GetPost(GetPerson(uiWho)->uiPost)->uiDress;
	return (GetScaleSide(GetPerson(uiWho)->uiScales, PSC_Honest) != SS_First) && (bOfficer ? (uiDress == PDR_Police) : ((uiDress == PDR_Medical) || (uiDress == PDR_StreetMedic)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's the most likely to and is nobody's yet, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindHelper(bool bOfficer)
{
	uint32	uiScore;
	uint32	uiBest;
	uint16	uiFound;
	uint16	uiPost;
	uint16	uiWho;

	uiFound = BEHAVIOUR_NONE;
	uiBest = 0;
	for (uiPost = 0; uiPost < NumPosts(); uiPost++)
	{
		uiWho = GetPost(uiPost)->uiWho;
		if (!IsHelperFor(uiWho, bOfficer) || (FindFamilyOf(uiWho) != NULL))
		{
			continue;
		}
		uiScore = GetGangStanding(uiWho) + 1;
		if (uiScore > uiBest)
		{
			uiBest = uiScore;
			uiFound = uiWho;
		}
	}
	return uiFound;
}


//////////////////////////////////////////////////////////////////////////
//
// Who runs a family after its boss, who may have left it already.  BEHAVIOUR_NONE for anybody else.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityBehaviour::FindNextBoss(uint16 uiWho)
{
	SFamily*	psFamily;
	size		ui;
	uint16		uiCorporation;
	uint16		uiNext;

	uiCorporation = mcOwners.FindCorporationOf(uiWho);
	for (ui = 0; ui < masFamilies.NumElements(); ui++)
	{
		psFamily = masFamilies.Get(ui);
		if ((uiCorporation == CORPORATION_NONE) || !IsSameOwner(GetOwnerOfArea(psFamily->uiFront), MakeOwner(OW_Corporation, uiCorporation)))
		{
			continue;
		}
		if (GetGangOf(uiWho) == psFamily->uiGang)
		{
			LeaveGang(uiWho);
		}
		uiNext = GetGang(psFamily->uiGang)->uiLeader;
		return ((uiNext != BEHAVIOUR_NONE) && (mcOwners.FindCorporationOf(uiNext) == CORPORATION_NONE)) ? uiNext : (uint16)BEHAVIOUR_NONE;
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// From outside the city, for those who've lost theirs or have just come.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::BringArms(uint8 uiGang)
{
	SGang*	psGang;
	uint16	uiWho;
	uint8	uiThing;
	int32	iPrice;

	psGang = GetGang(uiGang);
	for (uiWho = 0; uiWho < NumWhos(); uiWho++)
	{
		if ((GetGangOf(uiWho) != uiGang) || IsInPrison(uiWho) || !HasHome(uiWho) || (GetWeapon(uiWho) != WE_None))
		{
			continue;
		}
		uiThing = GetWeaponKept(uiWho);
		iPrice = (uiThing != VALUABLE_NONE) ? GetValuable(uiThing)->uiWorth : 0;
		if ((iPrice > 0) && (psGang->iMoney >= iPrice))
		{
			psGang->iMoney -= iPrice;
			mcMoney.PayAway(iPrice);
			AddThing(GetPerson(uiWho)->uiHousehold, uiThing, uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a family's people would be at their front now.  Now and then one isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsFrontTime(uint16 uiWho)
{
	uint32	uiNight;

	uiNight = (GetMinuteOfAll() + MINUTES_IN_DAY - FRONT_UNTIL) / MINUTES_IN_DAY;
	return ((muiMinute >= FRONT_FROM) || (muiMinute < FRONT_UNTIL)) && (HashMix32(muiSeed * 401 + uiWho + uiNight * 65599u) % FRONT_ONE_IN != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// By one of those who work there, if it's open.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FindAtFront(uint16 uiWho, SPlace* psDest)
{
	SFamily*	psFamily;
	SPost*		psPost;
	uint32		uiFirst;
	uint32		ui;

	psFamily = FindFamilyOf(uiWho);
	if ((psFamily == NULL) || (NumPosts() == 0) || (*mauiOpen.Get(psFamily->uiFront) == 0))
	{
		return false;
	}
	uiFirst = HashMix32(uiWho * 31u + muiDay) % (uint32)NumPosts();
	for (ui = 0; ui < NumPosts(); ui++)
	{
		psPost = GetPost((uint16)((uiFirst + ui) % NumPosts()));
		if ((psPost->uiWorkplace == psFamily->uiFront) && (psPost->uiWho != BEHAVIOUR_NONE))
		{
			return mcStanding.FindFree(uiWho, psPost->sPlace, psDest);
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// One for each that has a gang.  Once there are corporations, and before any of them has a book.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddFamilies(void)
{
	SFamily	sFamily;
	SGang*	psGang;
	uint16	uiBoss;
	uint16	uiRecruit;
	uint16	uiFamilies;
	uint8	uiGang;
	int32	i;

	uiFamilies = 0;
	for (uiGang = 0; uiGang < mpcPeople->NumGangs(); uiGang++)
	{
		psGang = mpcPeople->GetGang(uiGang);
		uiFamilies = ((psGang->uiKind == GK_Owned) && (psGang->uiFrom >= uiFamilies)) ? (uint16)(psGang->uiFrom + 1) : uiFamilies;
	}
	for (; uiFamilies > 0; uiFamilies--)
	{
		memset(&sFamily, 0xff, sizeof(SFamily));
		if (!FindFront(&sFamily, &uiBoss))
		{
			break;
		}
		sFamily.uiNamed = mpcPeople->GetNamed(uiBoss);
		sFamily.uiWorkshop = FindWorkshop();
		sFamily.uiGang = mpcPeople->AddGang(GK_Family, GANG_NONE, FAMILY_PEOPLE, (uint16)mpcPeople->masFamilies.NumElements());
		mpcPeople->masFamilies.Add(&sFamily);
		mpcPeople->PutInGang(uiBoss, sFamily.uiGang);
		mpcPeople->GetGang(sFamily.uiGang)->uiLeader = uiBoss;
		for (i = 1; i < FAMILY_PEOPLE; i++)
		{
			uiRecruit = mpcPeople->FindRecruit(sFamily.uiGang);
			if (uiRecruit != BEHAVIOUR_NONE)
			{
				mpcPeople->JoinGang(uiRecruit, sFamily.uiGang);
			}
		}
		mpcPeople->GetGang(sFamily.uiGang)->iMoney = mpcPeople->GetGangCost(sFamily.uiGang) * FUNDS_MOST;
		mpcPeople->PayHelpers(mpcPeople->masFamilies.Tail());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A club or a bathhouse, and whoever has a corporation, isn't a boss yet and lives the nearest to it, whose it is from now on.  Not whoever has
// the greatest one, unless that's all there is.  False if there's no more of either.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::FindFront(SFamily* psFamily, uint16* puiBoss)
{
	SHomeArea*	psArea;
	uint16		uiArea;
	uint16		uiCorporation;
	uint16		uiOwner;
	size		uiNum;
	int32		iFar;
	int32		iBest;

	*puiBoss = BEHAVIOUR_NONE;
	iBest = INT32_MAX;
	uiNum = mpcPeople->mcOwners.NumCorporations();
	for (uiCorporation = (uint16)((uiNum > 1) ? 1 : 0); uiCorporation < uiNum; uiCorporation++)
	{
		uiOwner = mpcPeople->mcOwners.GetCorporation(uiCorporation)->uiOwner;
		if ((mpcPeople->GetGangOf(uiOwner) != GANG_NONE) || (mpcPeople->GetCreature(uiOwner)->uiAge != CAG_Grown) || !mpcPeople->HasHome(uiOwner))
		{
			continue;
		}
		for (uiArea = 0; uiArea < msParts.pcHomes->NumAreas(); uiArea++)
		{
			psArea = msParts.pcHomes->GetArea(uiArea);
			if ((psArea->uiArea != HA_Shop) || ((psArea->uiServices & (((uint32)1 << SV_Club) | ((uint32)1 << SV_Baths))) == 0) || IsFront(uiArea))
			{
				continue;
			}
			iFar = GetCellsApart(mpcPeople->GetHomeCell(uiOwner), msParts.pcHomes->GetShopDoor(uiArea));
			if (iFar < iBest)
			{
				iBest = iFar;
				psFamily->uiFront = uiArea;
				*puiBoss = uiOwner;
			}
		}
	}
	if (*puiBoss == BEHAVIOUR_NONE)
	{
		return false;
	}
	mpcPeople->mcOwners.SetOfArea(psFamily->uiFront, MakeOwner(OW_Corporation, mpcPeople->mcOwners.FindCorporationOf(*puiBoss)));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::IsFront(uint16 uiArea)
{
	size	ui;

	for (ui = 0; ui < mpcPeople->masFamilies.NumElements(); ui++)
	{
		if (mpcPeople->masFamilies.Get(ui)->uiFront == uiArea)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Somewhere that isn't another family's: with a mechanic if there is one, or else a workshop, or a depot.  BEHAVIOUR_NONE without any.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFounding::FindWorkshop(void)
{
	const SWorkKind*	psKind;
	uint16				uiPost;
	uint16				uiArea;
	uint16				uiFound;
	size				ui;
	int32				iGood;
	int32				iBest;

	uiFound = BEHAVIOUR_NONE;
	iBest = 0;
	for (uiPost = 0; uiPost < mpcPeople->NumPosts(); uiPost++)
	{
		psKind = mpcPeople->GetWorkOf(uiPost);
		uiArea = mpcPeople->GetPost(uiPost)->uiWorkplace;
		if ((psKind == NULL) || (uiArea == BEHAVIOUR_NONE))
		{
			continue;
		}
		iGood = (psKind->uiRoom == RK_Garage) ? 3 : ((psKind->uiRoom == RK_Workshop) ? 2 : ((msParts.pcHomes->GetArea(uiArea)->uiKind == HK_Depot) ? 1 : 0));
		for (ui = 0; ui < mpcPeople->masFamilies.NumElements(); ui++)
		{
			iGood = (mpcPeople->masFamilies.Get(ui)->uiWorkshop == uiArea) ? 0 : iGood;
		}
		if (iGood > iBest)
		{
			iBest = iGood;
			uiFound = uiArea;
		}
	}
	return uiFound;
}

