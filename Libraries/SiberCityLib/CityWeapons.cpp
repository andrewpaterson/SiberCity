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
// Who has a weapon in a city, who'd buy one, and where they're to be had.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "ProceduralLib/PersonTasks.h"
#include "CityBehaviour.h"
#include "CitySimulation.h"
#include "TableRows.h"
#include "Valuables.h"


#define BEATEN_BADLY		35		//Of 100 who come off worse in a fight.
#define ARMED_OF			1000	//What SArmedTerms' chances are out of.
#define ARMED_RICH			3		//The rung of the ladder of homes from which somebody's rich.
#define ARMED_ROBBED		2		//Things stolen from a shop, for whoever minds their own to want a gun.
#define AFRAID_ARMS_ONE_IN	5		//Of those who've been robbed not long ago.
#define WEAPONS_ON_SHELF	5		//In a shop that sells any,
#define WEAPON_TRIES		16		//as long as there are any to be had.
#define WEAPON_DEAR_ONE_IN	4		//Of the times that a shop would've got a heavy gun.


//How many of ARMED_OF have something as a matter of course.
struct SArmedTerms
{
	uint8	uiThing;		//EValuable.
	uint8	uiCrooked;
	uint8	uiRich;			//Who aren't that,
	uint8	uiOther;		//and everybody else.
};


static const SArmedTerms gasArmed[] =
{
	{ VA_Pipe,				90,		0,		10 },
	{ VA_Knife,				160,	10,		30 },
	{ VA_Pistol,			30,		45,		6 },
	{ VA_SmuggledPistol,	70,		0,		0 },
	{ VA_Shotgun,			4,		16,		1 },
	{ VA_SmuggledShotgun,	18,		0,		0 },
	{ VA_Automatic,			0,		4,		0 },
	{ VA_SmuggledAutomatic,	6,		0,		0 },
};


//The same of 100, for those in a gang.
struct SGangArms
{
	uint8	uiThing;
	uint8	auiOf[GK_Num];	//By EGangKind.
};


static const SGangArms gasGangArms[] =
{
	{ VA_Pipe,				{35,	10,		0} },
	{ VA_Knife,				{35,	20,		5} },
	{ VA_SmuggledPistol,	{8,		46,		60} },
	{ VA_SmuggledShotgun,	{1,		6,		5} },
	{ VA_SmuggledAutomatic,	{0,		4,		10} },
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWeapons::Init(CPersonWorld* pcWorld)
{
	CPersonWeapons::Init(pcWorld);
	mpcPeople = (CCityBehaviour*)pcWorld;
}


//////////////////////////////////////////////////////////////////////////
//
// What somebody has always had, or VALUABLE_NONE for most.  Always the same for one person.  Nobody young, and nobody whose work is to heal or to
// keep the law, which gives them what they need.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityWeapons::GetKept(uint16 uiWho)
{
	const SArmedTerms*	psTerms;
	uint8				uiGang;
	uint32				uiChance;
	uint8				uiDress;
	uint8				uiOf;
	bool				bCrooked;
	bool				bRich;
	size				ui;

	if ((mpcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || !mpcPeople->HasHome(uiWho))
	{
		return VALUABLE_NONE;
	}
	uiGang = mpcPeople->GetGangs()->GetOf(uiWho);
	if (uiGang != GANG_NONE)
	{
		uiChance = HashMix32((uint32)uiWho * 7927 + 619) % 100;
		for (ui = 0; ui < NUM_ROWS(gasGangArms); ui++)
		{
			uiOf = gasGangArms[ui].auiOf[mpcPeople->GetGangs()->Get(uiGang)->uiKind];
			if (uiChance < uiOf)
			{
				return gasGangArms[ui].uiThing;
			}
			uiChance -= uiOf;
		}
		return VALUABLE_NONE;
	}
	uiDress = (mpcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? mpcPeople->GetWork()->GetOf(uiWho)->uiDress : (uint8)PDR_Street;
	if (IsDressOfLaw(uiDress) || (uiDress == PDR_Medical) || (uiDress == PDR_StreetMedic) || (uiDress == PDR_Warder))
	{
		return VALUABLE_NONE;
	}
	bCrooked = GetScaleSide(mpcPeople->GetPerson(uiWho)->uiScales, PSC_Honest) == SS_Second;
	bRich = mpcPeople->GetHouseholds()->GetDwelling(mpcPeople->GetHouseholdOf(uiWho)->uiDwelling)->uiRung >= ARMED_RICH;
	uiChance = HashMix32((uint32)uiWho * 7919 + 613) % ARMED_OF;
	for (ui = 0; ui < NUM_ROWS(gasArmed); ui++)
	{
		psTerms = &gasArmed[ui];
		uiOf = bCrooked ? psTerms->uiCrooked : (bRich ? psTerms->uiRich : psTerms->uiOther);
		if (uiChance < uiOf)
		{
			return psTerms->uiThing;
		}
		uiChance -= uiOf;
	}
	return VALUABLE_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What they'd buy if they've nothing of the kind: that again, a gun once their own shop has been stolen from twice, or something to feel safer
// with after they've been robbed.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityWeapons::GetWanted(uint16 uiWho)
{
	SPost*			psPost;
	SOwner			sOwner;
	uint16			uiShop;
	uint8			uiKept;
	size			ui;
	int32			iStolen;

	if ((mpcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || (Get(uiWho) != WE_None))
	{
		return VALUABLE_NONE;
	}
	uiKept = GetKept(uiWho);
	if (uiKept != VALUABLE_NONE)
	{
		return uiKept;
	}
	psPost = mpcPeople->GetWork()->GetOf(uiWho);
	if ((psPost != NULL) && (IsDressOfLaw(psPost->uiDress) || (psPost->uiDress == PDR_Medical) || (psPost->uiDress == PDR_StreetMedic) || (psPost->uiDress == PDR_Warder)))
	{
		return VALUABLE_NONE;
	}
	uiShop = (psPost != NULL) ? mpcPeople->GetParts()->pcHomes->GetAreaAt(psPost->sPlace) : (uint16)BEHAVIOUR_NONE;
	if ((uiShop != BEHAVIOUR_NONE) && (mpcPeople->GetArea(uiShop)->uiArea == HA_Shop))
	{
		sOwner = mpcPeople->GetOwning()->GetOfArea(uiShop);
		iStolen = 0;
		for (ui = 0; (ui < mpcPeople->GetStealing()->Num()) && (sOwner.uiKind == OW_Person) && (sOwner.uiWhich == uiWho); ui++)
		{
			iStolen += (mpcPeople->GetStealing()->Get(ui)->uiShop == uiShop) ? 1 : 0;
		}
		if (iStolen >= ARMED_ROBBED)
		{
			return (uint8)((GetScaleSide(mpcPeople->GetCreature(uiWho)->uiScales, CSC_Bold) == SS_First) ? VA_Shotgun : VA_Pistol);
		}
	}
	if (mpcPeople->GetCrimes()->FeelsUnsafe(uiWho) && (HashMix32((uint32)uiWho * 104729 + 17) % AFRAID_ARMS_ONE_IN == 0))
	{
		return (uint8)((mpcPeople->GetBelongings()->GetToSpend(mpcPeople->GetPerson(uiWho)->uiHousehold, false) >= (int32)GetValuable(VA_Pistol)->uiWorth) ? VA_Pistol : VA_Knife);
	}
	return VALUABLE_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd settle for it: whatever does no more than what they want, but not a pipe if that's a gun.  Only the crooked buy a smuggled one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWeapons::IsFor(uint16 uiWho, uint8 uiThing)
{
	uint8	uiWanted;

	uiWanted = GetWanted(uiWho);
	if ((uiWanted == VALUABLE_NONE) || (IsSmuggled(uiThing) && (GetScaleSide(mpcPeople->GetPerson(uiWho)->uiScales, PSC_Honest) != SS_Second)))
	{
		return false;
	}
	return (GetValuable(uiThing)->uiWeapon <= GetValuable(uiWanted)->uiWeapon) && ((uiThing != VA_Pipe) || (uiWanted <= VA_Knife));
}


//////////////////////////////////////////////////////////////////////////
//
// Once a week, to every shop that has a shelf.
//
//////////////////////////////////////////////////////////////////////////
void CCityWeapons::StockShops(void)
{
	uint16	ui;

	for (ui = 0; ui < mpcPeople->GetParts()->pcHomes->NumAreas(); ui++)
	{
		if (mpcPeople->GetBelongings()->FindShelfOf((uint16)ui) != ITEM_NONE)
		{
			StockShop(ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a shop has of them beside the rest.  Which they are goes by the day and the shop.
//
//////////////////////////////////////////////////////////////////////////
void CCityWeapons::StockShop(uint16 uiShop)
{
	const SValuable*	psValuable;
	uint32				uiShelf;
	uint32				uiItem;
	uint32				uiChance;
	uint8				uiSold;
	uint8				uiThing;
	int32				iWanting;
	int32				iTry;

	uiSold = mpcPeople->GetBelongings()->GetSoldAt(uiShop);
	uiSold |= (((uiSold & SOLD_PAWN) != 0) && mpcPeople->GetCrimes()->IsFence(uiShop)) ? SOLD_CROOKED : 0;
	uiShelf = mpcPeople->GetBelongings()->FindShelfOf(uiShop);
	iWanting = WEAPONS_ON_SHELF;
	for (uiItem = mpcPeople->GetItems()->GetFirstHeld(uiShelf); uiItem != ITEM_NONE; uiItem = mpcPeople->GetItems()->GetNext(uiItem))
	{
		iWanting -= (GetKind(uiItem) != WE_None) ? 1 : 0;
	}
	for (iTry = 0; (iTry < WEAPON_TRIES) && (iWanting > 0); iTry++)
	{
		uiChance = HashMix32(HashMix32(mpcPeople->GetSeed() * 211 + (uint32)mpcPeople->GetDay() * 0x10000 + uiShop) + (uint32)iTry);
		uiThing = (uint8)(VA_Pipe + uiChance % (VA_Num - VA_Pipe));
		psValuable = GetValuable(uiThing);
		if (((psValuable->uiSold & uiSold) != 0) && ((psValuable->uiWeapon < WE_Shotgun) || (HashMix32(uiChance) % WEAPON_DEAR_ONE_IN == 0)))
		{
			mpcPeople->GetItems()->AddHeld(PIT_Valuable, uiThing, uiShelf);
			iWanting--;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityWeapons::GetBeatenOf(void) { return BEATEN_BADLY; }


//////////////////////////////////////////////////////////////////////////
//
// What they're shot with, and what it leaves.  Nobody sees what happens before the city is shown.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWeapons::GetShotFar(uint16 uiWho, uint16 uiAt) { return mpcPeople->GetShots()->GetFar(uiWho, uiAt); }
bool CCityWeapons::IsShotClear(uint16 uiWho, uint16 uiAt) { return mpcPeople->GetShots()->IsClear(uiWho, uiAt); }
void CCityWeapons::LeaveMarks(uint16 uiWho, uint16 uiAt, uint8 uiShots) { mpcPeople->GetShots()->LeaveMarks(uiWho, uiAt, uiShots); }
void CCityWeapons::Fired(uint16 uiWho, uint16 uiAt, uint8 uiWeapon)
{
	if (!mpcPeople->IsRunningUp())
	{
		mpcPeople->GetShots()->Fired(uiWho, uiAt, uiWeapon);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has just fired still has it out, whatever they do next, unless they're down.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityWeapons::GetInHand(uint16 uiWho)
{
	SShotFired*	psShot;

	psShot = mpcPeople->GetShots()->FindBy(uiWho);
	return ((psShot != NULL) && mpcPeople->IsWell(uiWho)) ? psShot->uiWeapon : CPersonWeapons::GetInHand(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Out of doors it's heard streets away.  Indoors nobody can tell where it was.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWeapons::GetHeardFar(uint16 uiWho, uint16 uiOther) { return mpcPeople->IsInStreet(uiOther) ? GetCellsApart(GetPlaceCell(mpcPeople->GetPlace(uiWho)), GetPlaceCell(mpcPeople->GetPlace(uiOther))) : INT32_MAX; }


//////////////////////////////////////////////////////////////////////////
//
// Not on a stair, on a crossing, on a ride or in a vehicle, where they can't stop: they're away from it as soon as anybody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWeapons::MayTakeFright(uint16 uiWho)
{
	SCityWalker*	psWalker;

	if (mpcPeople->IsShutIn(uiWho) || mpcPeople->IsOutOfReach(uiWho) || mpcPeople->GetGivenLifts()->HasStretcher(uiWho))
	{
		return false;
	}
	psWalker = mpcPeople->GetWalkers()->Get(uiWho);
	return !mpcPeople->GetWalkers()->IsWalking(uiWho) || (((psWalker->uiLeg == WK_Hidden) || mpcPeople->GetWalkers()->IsOnFoot(psWalker)) && (psWalker->uiLeg != WK_Over) && !mpcPeople->GetWalkers()->IsCrossing(uiWho) && !mpcPeople->GetWalkers()->GetRoadside()->IsInRoad(uiWho) && !mpcPeople->GetWalkers()->GetMeetings()->IsOnStair(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWeapons::IsWithChild(uint16 uiWho) { return mpcPeople->GetChildren()->HasAlong(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWeapons::IsRegistered(uint32 uiItem) { return !IsSmuggled(mpcPeople->GetItems()->GetState(uiItem)); }


//////////////////////////////////////////////////////////////////////////
//
// Where an officer waits: outside the street door if whoever has a gun is indoors.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityWeapons::GetBackFrom(uint16 uiWho, uint16 uiFrom)
{
	if ((uiFrom == BEHAVIOUR_NONE) || mpcPeople->IsInStreet(uiFrom))
	{
		return mpcPeople->GetPlace(uiWho);
	}
	return MakeCellPlace(mpcPeople->GetParts()->pcWays->GetDoors()->GetStreetCell(mpcPeople->GetPlace(uiFrom)));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's a child to wait for, who's on the way to it or is still to come.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWeapons::IsWithChild(uint16 uiVehicle, uint16 uiDriver)
{
	uint16	uiChild;

	if (!mpcPeople->GetChildren()->IsChildrensDriver(uiVehicle, uiDriver))
	{
		return false;
	}
	for (uiChild = mpcPeople->GetHouseholdOf(uiDriver)->uiFirst; uiChild != BEHAVIOUR_NONE; uiChild = mpcPeople->GetHouseholds()->GetNext(uiChild))
	{
		if ((mpcPeople->GetCreature(uiChild)->uiAge == CAG_Child) && mpcPeople->GetDrives()->IsRider(uiVehicle, uiChild))
		{
			return true;
		}
	}
	return mpcPeople->GetChildren()->IsComing(uiVehicle, uiDriver);
}
