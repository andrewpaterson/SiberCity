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
#include "BaseLib/FileReader.h"
#include "BaseLib/FileWriter.h"
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityFamilies.h"
#include "PersonDescription.h"


#define FUNDS_LEAST			5			//Days of what its people are paid, below which the front pays a gang, up to FUNDS_MOST.  What it has over that goes to the front.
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
void CCityFamilies::Init(CCityBehaviour* pcPeople)
{
	mpcPeople = pcPeople;
	masFamilies.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFamilies::Kill(void) { masFamilies.Kill(); }
bool CCityFamilies::Write(CFileWriter* pcFile) { return masFamilies.Write(pcFile); }
bool CCityFamilies::Read(CFileReader* pcFile) { return masFamilies.Read(pcFile); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityFamilies::NumFamilies(void) const { return masFamilies.NumElements(); }
SFamily* CCityFamilies::GetFamily(size uiFamily) { return masFamilies.Get(uiFamily); }
SFamily* CCityFamilies::AddFamily(SFamily* psFamily) { return masFamilies.Add(psFamily); }
void CCityFamilies::AppendFamilyName(CChars* pszDest, SFamily* psFamily) { pszDest->Append(GetPersonFamily(mpcPeople, psFamily->uiNamed))->Append(" family"); }


//////////////////////////////////////////////////////////////////////////
//
// Whose somebody is: who runs it, whoever's in a gang that it owns, and whoever's paid to help or look away.  NULL for nobody's.
//
//////////////////////////////////////////////////////////////////////////
SFamily* CCityFamilies::FindFamilyOf(uint16 uiWho)
{
	SFamily*	psFamily;
	SGang*		psGang;
	size		ui;
	int32		i;

	if (mpcPeople->GetGangs()->GetOf(uiWho) != GANG_NONE)
	{
		psGang = mpcPeople->GetGangs()->Get(mpcPeople->GetGangs()->GetOf(uiWho));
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
// Which family a gang's of, or NULL for a free one.
//
//////////////////////////////////////////////////////////////////////////
SFamily* CCityFamilies::FindFamilyOfGang(uint8 uiGang) { return ((mpcPeople->GetGangs()->Get(uiGang)->uiKind != GK_Free) && (mpcPeople->GetGangs()->Get(uiGang)->uiFrom < masFamilies.NumElements())) ? masFamilies.Get(mpcPeople->GetGangs()->Get(uiGang)->uiFrom) : NULL; }


//////////////////////////////////////////////////////////////////////////
//
// Whether it's one's, whose books its money goes through.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFamilies::IsFront(uint16 uiArea)
{
	size	ui;

	for (ui = 0; ui < masFamilies.NumElements(); ui++)
	{
		if (masFamilies.Get(ui)->uiFront == uiArea)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityFamilies::IsBoughtOfficer(uint16 uiWho)
{
	SFamily*	psFamily;

	psFamily = (mpcPeople->GetGangs()->GetOf(uiWho) == GANG_NONE) ? FindFamilyOf(uiWho) : NULL;
	return (psFamily != NULL) && (psFamily->uiDoctor != uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// The one with the least standing.  BEHAVIOUR_NONE if there's only the boss.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFamilies::GetBookkeeper(SFamily* psFamily)
{
	uint16	uiWho;
	uint16	uiFound;

	uiFound = BEHAVIOUR_NONE;
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if ((mpcPeople->GetGangs()->GetOf(uiWho) == psFamily->uiGang) && !mpcPeople->GetGangs()->IsLeader(uiWho) && ((uiFound == BEHAVIOUR_NONE) || (mpcPeople->GetGangs()->GetStanding(uiWho) < mpcPeople->GetGangs()->GetStanding(uiFound))))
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
int32 CCityFamilies::GetGangCost(uint8 uiGang) { return mpcPeople->GetGangs()->Count(uiGang) * mpcPeople->GetGangs()->GetWage(uiGang) + ((mpcPeople->GetGangs()->Get(uiGang)->uiKind == GK_Family) ? RETAINER * (FAMILY_OFFICERS + 1) : 0); }


//////////////////////////////////////////////////////////////////////////
//
// What's more than a gang needs goes through the front's books as if its customers had paid it, and what it's short of comes out of them.  A
// family also pays those who help it, and guns are brought in once a week.
//
//////////////////////////////////////////////////////////////////////////
void CCityFamilies::FundGang(uint8 uiGang)
{
	SFamily*	psFamily;
	SGang*		psGang;
	int32		iDay;
	int32		iMoved;

	psGang = mpcPeople->GetGangs()->Get(uiGang);
	if ((psGang->uiKind == GK_Free) || (psGang->uiFrom >= masFamilies.NumElements()))
	{
		return;
	}
	psFamily = masFamilies.Get(psGang->uiFrom);
	if (psGang->uiKind == GK_Family)
	{
		PayHelpers(psFamily);
	}
	if (mpcPeople->GetDay() % 7 == ARMS_DAY)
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
		mpcPeople->GetMoney()->PayPlace(mpcPeople, psFamily->uiFront, iMoved);
		psGang->iMoney -= iMoved;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's hurt is well in half the time, with a doctor who comes to them and tells nobody.
//
//////////////////////////////////////////////////////////////////////////
void CCityFamilies::HealGang(uint8 uiGang)
{
	uint16	uiWho;

	for (uiWho = 0; (masFamilies.Get(mpcPeople->GetGangs()->Get(uiGang)->uiFrom)->uiDoctor != BEHAVIOUR_NONE) && (uiWho < mpcPeople->NumWhos()); uiWho++)
	{
		if ((mpcPeople->GetGangs()->GetOf(uiWho) == uiGang) && (mpcPeople->GetCreature(uiWho)->uiLife == CLF_Well) && (mpcPeople->GetCreature(uiWho)->uiUnwell > 1))
		{
			mpcPeople->GetCreature(uiWho)->uiUnwell--;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A doctor and some officers, others for those who are gone or don't do that work any more, and what each has a day.
//
//////////////////////////////////////////////////////////////////////////
void CCityFamilies::PayHelpers(SFamily* psFamily)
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
void CCityFamilies::PayHelper(SFamily* psFamily, uint16 uiWho)
{
	SGang*	psGang;

	psGang = mpcPeople->GetGangs()->Get(psFamily->uiGang);
	if ((uiWho != BEHAVIOUR_NONE) && (psGang->iMoney >= RETAINER))
	{
		psGang->iMoney -= RETAINER;
		mpcPeople->EarnCash(uiWho, RETAINER, MW_Person);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An officer who isn't honest, or a medic who isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFamilies::IsHelperFor(uint16 uiWho, bool bOfficer)
{
	uint8	uiDress;

	if ((uiWho == BEHAVIOUR_NONE) || (mpcPeople->GetPerson(uiWho)->uiPost == BEHAVIOUR_NONE) || (mpcPeople->GetCreature(uiWho)->uiLife == CLF_Dead) || mpcPeople->GetPrison()->IsIn(uiWho))
	{
		return false;
	}
	uiDress = mpcPeople->GetWork()->GetOf(uiWho)->uiDress;
	return (GetScaleSide(mpcPeople->GetPerson(uiWho)->uiScales, PSC_Honest) != SS_First) && (bOfficer ? (uiDress == PDR_Police) : ((uiDress == PDR_Medical) || (uiDress == PDR_StreetMedic)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's the most likely to and is nobody's yet, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFamilies::FindHelper(bool bOfficer)
{
	uint32	uiScore;
	uint32	uiBest;
	uint16	uiFound;
	uint16	uiPost;
	uint16	uiWho;

	uiFound = BEHAVIOUR_NONE;
	uiBest = 0;
	for (uiPost = 0; uiPost < mpcPeople->GetWork()->Num(); uiPost++)
	{
		uiWho = mpcPeople->GetWork()->Get(uiPost)->uiWho;
		if (!IsHelperFor(uiWho, bOfficer) || (FindFamilyOf(uiWho) != NULL))
		{
			continue;
		}
		uiScore = mpcPeople->GetGangs()->GetStanding(uiWho) + 1;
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
uint16 CCityFamilies::FindNextBoss(uint16 uiWho)
{
	SFamily*	psFamily;
	size		ui;
	uint16		uiCorporation;
	uint16		uiNext;

	uiCorporation = mpcPeople->GetOwners()->FindCorporationOf(uiWho);
	for (ui = 0; ui < masFamilies.NumElements(); ui++)
	{
		psFamily = masFamilies.Get(ui);
		if ((uiCorporation == CORPORATION_NONE) || !IsSameOwner(mpcPeople->GetOwnerOfArea(psFamily->uiFront), MakeOwner(OW_Corporation, uiCorporation)))
		{
			continue;
		}
		if (mpcPeople->GetGangs()->GetOf(uiWho) == psFamily->uiGang)
		{
			mpcPeople->GetGangs()->Leave(uiWho);
		}
		uiNext = mpcPeople->GetGangs()->Get(psFamily->uiGang)->uiLeader;
		return ((uiNext != BEHAVIOUR_NONE) && (mpcPeople->GetOwners()->FindCorporationOf(uiNext) == CORPORATION_NONE)) ? uiNext : (uint16)BEHAVIOUR_NONE;
	}
	return BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// From outside the city, for those who've lost theirs or have just come.
//
//////////////////////////////////////////////////////////////////////////
void CCityFamilies::BringArms(uint8 uiGang)
{
	SGang*	psGang;
	uint16	uiWho;
	uint8	uiThing;
	int32	iPrice;

	psGang = mpcPeople->GetGangs()->Get(uiGang);
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if ((mpcPeople->GetGangs()->GetOf(uiWho) != uiGang) || mpcPeople->GetPrison()->IsIn(uiWho) || !mpcPeople->HasHome(uiWho) || (mpcPeople->GetWeapons()->Get(uiWho) != WE_None))
		{
			continue;
		}
		uiThing = mpcPeople->GetWeapons()->GetKept(uiWho);
		iPrice = (uiThing != VALUABLE_NONE) ? GetValuable(uiThing)->uiWorth : 0;
		if ((iPrice > 0) && (psGang->iMoney >= iPrice))
		{
			psGang->iMoney -= iPrice;
			mpcPeople->GetMoney()->PayAway(iPrice);
			mpcPeople->GetBelongings()->Add(mpcPeople->GetPerson(uiWho)->uiHousehold, uiThing, uiWho);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a family's people would be at their front now.  Now and then one isn't.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFamilies::IsFrontTime(uint16 uiWho)
{
	uint32	uiNight;

	uiNight = (mpcPeople->GetMinuteOfAll() + MINUTES_IN_DAY - FRONT_UNTIL) / MINUTES_IN_DAY;
	return ((mpcPeople->GetMinuteOfDay() >= FRONT_FROM) || (mpcPeople->GetMinuteOfDay() < FRONT_UNTIL)) && (HashMix32(mpcPeople->GetSeed() * 401 + uiWho + uiNight * 65599u) % FRONT_ONE_IN != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// By one of those who work there, if it's open.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFamilies::FindAtFront(uint16 uiWho, SPlace* psDest)
{
	SFamily*	psFamily;
	SPost*		psPost;
	uint32		uiFirst;
	uint32		ui;

	psFamily = FindFamilyOf(uiWho);
	if ((psFamily == NULL) || (mpcPeople->GetWork()->Num() == 0) || !mpcPeople->IsAnythingOpen(psFamily->uiFront))
	{
		return false;
	}
	uiFirst = HashMix32(uiWho * 31u + mpcPeople->GetDay()) % (uint32)mpcPeople->GetWork()->Num();
	for (ui = 0; ui < mpcPeople->GetWork()->Num(); ui++)
	{
		psPost = mpcPeople->GetWork()->Get((uint16)((uiFirst + ui) % mpcPeople->GetWork()->Num()));
		if ((psPost->uiWorkplace == psFamily->uiFront) && (psPost->uiWho != BEHAVIOUR_NONE))
		{
			return mpcPeople->GetStanding()->FindFree(uiWho, psPost->sPlace, psDest);
		}
	}
	return false;
}

