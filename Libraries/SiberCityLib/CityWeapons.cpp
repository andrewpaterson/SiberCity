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
#define SHOT_FAR			16		//Cells: no gun reaches further.
#define SHOT_BY_THEM		3		//Fine cells from each of them that aren't looked at.
#define CHEST_HIGH			6		//The same, over their feet.
#define SHOT_PAST			96		//The same: how much further a shot goes that hits nobody.
#define SHOTS_SPREAD		3		//The same: how far from each other those of an automatic hit.
#define SHOT_MARK_DAYS		5		//Until they're mended.
#define SHOT_MARKS_MOST		400		//In all of the city: the oldest are mended sooner if there'd be more.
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
// What somebody has always had, or VALUABLE_NONE for most.  Always the same for one person.  Nobody young, and nobody whose work is to heal or to
// keep the law, which gives them what they need.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::GetWeaponKept(uint16 uiWho)
{
	const SArmedTerms*	psTerms;
	uint8				uiGang;
	uint32				uiChance;
	uint8				uiDress;
	uint8				uiOf;
	bool				bCrooked;
	bool				bRich;
	size				ui;

	if ((GetCreature(uiWho)->uiAge != CAG_Grown) || !HasHome(uiWho))
	{
		return VALUABLE_NONE;
	}
	uiGang = GetGangOf(uiWho);
	if (uiGang != GANG_NONE)
	{
		uiChance = HashMix32((uint32)uiWho * 7927 + 619) % 100;
		for (ui = 0; ui < NUM_ROWS(gasGangArms); ui++)
		{
			uiOf = gasGangArms[ui].auiOf[GetGang(uiGang)->uiKind];
			if (uiChance < uiOf)
			{
				return gasGangArms[ui].uiThing;
			}
			uiChance -= uiOf;
		}
		return VALUABLE_NONE;
	}
	uiDress = (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? GetPost(GetPerson(uiWho)->uiPost)->uiDress : (uint8)PDR_Street;
	if (IsDressOfLaw(uiDress) || (uiDress == PDR_Medical) || (uiDress == PDR_StreetMedic) || (uiDress == PDR_Warder))
	{
		return VALUABLE_NONE;
	}
	bCrooked = GetScaleSide(GetPerson(uiWho)->uiScales, PSC_Honest) == SS_Second;
	bRich = mpHouseholds->GetDwelling(GetHouseholdOf(uiWho)->uiDwelling)->uiRung >= ARMED_RICH;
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
uint8 CCityBehaviour::GetWeaponWanted(uint16 uiWho)
{
	SPost*			psPost;
	SOwner			sOwner;
	uint16			uiShop;
	uint8			uiKept;
	size			ui;
	int32			iStolen;

	if ((GetCreature(uiWho)->uiAge != CAG_Grown) || (GetWeapon(uiWho) != WE_None))
	{
		return VALUABLE_NONE;
	}
	uiKept = GetWeaponKept(uiWho);
	if (uiKept != VALUABLE_NONE)
	{
		return uiKept;
	}
	psPost = (GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? GetPost(GetPerson(uiWho)->uiPost) : NULL;
	if ((psPost != NULL) && (IsDressOfLaw(psPost->uiDress) || (psPost->uiDress == PDR_Medical) || (psPost->uiDress == PDR_StreetMedic) || (psPost->uiDress == PDR_Warder)))
	{
		return VALUABLE_NONE;
	}
	uiShop = (psPost != NULL) ? msParts.pcHomes->GetAreaAt(psPost->sPlace) : (uint16)BEHAVIOUR_NONE;
	if ((uiShop != BEHAVIOUR_NONE) && (GetArea(uiShop)->uiArea == HA_Shop))
	{
		sOwner = GetOwnerOfArea(uiShop);
		iStolen = 0;
		for (ui = 0; (ui < NumStolen()) && (sOwner.uiKind == OW_Person) && (sOwner.uiWhich == uiWho); ui++)
		{
			iStolen += (GetStolen(ui)->uiShop == uiShop) ? 1 : 0;
		}
		if (iStolen >= ARMED_ROBBED)
		{
			return (uint8)((GetScaleSide(GetCreature(uiWho)->uiScales, CSC_Bold) == SS_First) ? VA_Shotgun : VA_Pistol);
		}
	}
	if (FeelsUnsafe(uiWho) && (HashMix32((uint32)uiWho * 104729 + 17) % AFRAID_ARMS_ONE_IN == 0))
	{
		return (uint8)((GetToSpend(GetPerson(uiWho)->uiHousehold, false) >= (int32)GetValuable(VA_Pistol)->uiWorth) ? VA_Pistol : VA_Knife);
	}
	return VALUABLE_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they'd settle for it: whatever does no more than what they want, but not a pipe if that's a gun.  Only the crooked buy a smuggled one.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsWeaponFor(uint16 uiWho, uint8 uiThing)
{
	uint8	uiWanted;

	uiWanted = GetWeaponWanted(uiWho);
	if ((uiWanted == VALUABLE_NONE) || (IsSmuggled(uiThing) && (GetScaleSide(GetPerson(uiWho)->uiScales, PSC_Honest) != SS_Second)))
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
void CCityBehaviour::AddWeapons(void)
{
	uint16	ui;

	for (ui = 0; ui < mauiShelves.NumElements(); ui++)
	{
		if (*mauiShelves.Get(ui) != ITEM_NONE)
		{
			AddWeaponsTo(ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a shop has of them beside the rest.  Which they are goes by the day and the shop.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddWeaponsTo(uint16 uiShop)
{
	const SValuable*	psValuable;
	uint32				uiShelf;
	uint32				uiItem;
	uint32				uiChance;
	uint8				uiSold;
	uint8				uiThing;
	int32				iWanting;
	int32				iTry;

	uiSold = GetSoldAt(uiShop);
	uiSold |= (((uiSold & SOLD_PAWN) != 0) && IsFence(uiShop)) ? SOLD_CROOKED : 0;
	uiShelf = GetShelf(uiShop);
	iWanting = WEAPONS_ON_SHELF;
	for (uiItem = mpItems->GetFirstHeld(uiShelf); uiItem != ITEM_NONE; uiItem = mpItems->GetNext(uiItem))
	{
		iWanting -= (GetWeaponKind(uiItem) != WE_None) ? 1 : 0;
	}
	for (iTry = 0; (iTry < WEAPON_TRIES) && (iWanting > 0); iTry++)
	{
		uiChance = HashMix32(HashMix32(muiSeed * 211 + (uint32)muiDay * 0x10000 + uiShop) + (uint32)iTry);
		uiThing = (uint8)(VA_Pipe + uiChance % (VA_Num - VA_Pipe));
		psValuable = GetValuable(uiThing);
		if (((psValuable->uiSold & uiSold) != 0) && ((psValuable->uiWeapon < WE_Shotgun) || (HashMix32(uiChance) % WEAPON_DEAR_ONE_IN == 0)))
		{
			mpItems->AddHeld(PIT_Valuable, uiThing, uiShelf);
			iWanting--;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::GetBeatenOf(void) { return BEATEN_BADLY; }


//////////////////////////////////////////////////////////////////////////
//
// Cells in a straight line.  More than any gun reaches if they aren't both on the same storey, or out of doors.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetShotFar(uint16 uiWho, uint16 uiAt) { return IsWithin(uiWho, uiAt, SHOT_FAR) ? GetCellsApart(GetPlaceCell(GetPlace(uiWho)), GetPlaceCell(GetPlace(uiAt))) : INT32_MAX; }


//////////////////////////////////////////////////////////////////////////
//
// Where somebody's chest is, in fine cells.  It goes by their place, which is the same whether anybody watches or not.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec3 CCityBehaviour::GetChest(uint16 uiWho)
{
	SInt32Vec2	sFine;

	sFine = GetPlaceFine(GetPlace(uiWho));
	return SInt32Vec3(sFine.x, sFine.y, msParts.pcWays->GetFloorHeight(sFine, GetPlaceStorey(GetPlace(uiWho))) / WALK_UNITS + CHEST_HIGH);
}


//////////////////////////////////////////////////////////////////////////
//
// The first solid fine cell on the way from one to the other, from so many cells along it to so many, which may be past it.  False if
// there's none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::FollowShot(SInt32Vec3 sFrom, SInt32Vec3 sTo, int32 iFirst, int32 iMost, SInt32Vec3* psHit)
{
	SInt32Vec3	sAt;
	int32		iSteps;
	int32		i;

	iSteps = Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y));
	if (iSteps == 0)
	{
		return false;
	}
	for (i = iFirst; i <= iMost; i++)
	{
		sAt.Init(sFrom.x + (sTo.x - sFrom.x) * i / iSteps, sFrom.y + (sTo.y - sFrom.y) * i / iSteps, sFrom.z + (sTo.z - sFrom.z) * i / iSteps);
		if (msParts.pcCity->mcGrid.HasSolid(sAt.x, sAt.y, sAt.z, 1))
		{
			*psHit = sAt;
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nothing solid's between them.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsShotClear(uint16 uiWho, uint16 uiAt)
{
	SInt32Vec3	sFrom;
	SInt32Vec3	sTo;
	SInt32Vec3	sHit;

	sFrom = GetChest(uiWho);
	sTo = GetChest(uiAt);
	return !FollowShot(sFrom, sTo, SHOT_BY_THEM, Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y)) - SHOT_BY_THEM, &sHit);
}


//////////////////////////////////////////////////////////////////////////
//
// On whatever solid's between them, or behind whoever it was meant for.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::LeaveMarks(uint16 uiWho, uint16 uiAt, uint8 uiShots)
{
	SInt32Vec3	sFrom;
	SInt32Vec3	sTo;
	SInt32Vec3	sHit;
	SShotMark	sMark;
	uint32		uiSpread;
	uint16		uiKind;
	uint8		ui;

	sFrom = GetChest(uiWho);
	for (ui = 0; ui < uiShots; ui++)
	{
		uiSpread = HashMix32(muiSeed + (uint32)muiNow * 31 + uiWho * 977 + ui);
		sTo = GetChest(uiAt);
		sTo.x += (ui > 0) ? (int32)(uiSpread % (SHOTS_SPREAD * 2 + 1)) - SHOTS_SPREAD : 0;
		sTo.y += (ui > 0) ? (int32)(uiSpread / 64 % (SHOTS_SPREAD * 2 + 1)) - SHOTS_SPREAD : 0;
		if (!FollowShot(sFrom, sTo, SHOT_BY_THEM, Greater(abs(sTo.x - sFrom.x), abs(sTo.y - sFrom.y)) + SHOT_PAST, &sHit))
		{
			continue;
		}
		uiKind = msParts.pcCity->mcGrid.GetPatternKind(sHit.x, sHit.y, sHit.z);
		sMark.iFineX = sHit.x;
		sMark.iFineY = sHit.y;
		sMark.iFineZ = sHit.z;
		sMark.uiDay = muiDay;
		sMark.uiGlass = (uint8)((GetFineKind(uiKind)->eClass == FC_Glass) ? 1 : 0);
		if (abs(sTo.x - sFrom.x) >= abs(sTo.y - sFrom.y))
		{
			sMark.uiSide = (uint8)((sTo.x > sFrom.x) ? CS_West : CS_East);
		}
		else
		{
			sMark.uiSide = (uint8)((sTo.y > sFrom.y) ? CS_North : CS_South);
		}
		AddShotMark(&sMark);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The oldest is mended if there'd be too many.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::AddShotMark(SShotMark* psMark)
{
	if (masShotMarks.NumElements() >= SHOT_MARKS_MOST)
	{
		masShotMarks.RemoveAt(0);
	}
	masShotMarks.Add(psMark);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityBehaviour::NumShotMarks(void) const { return masShotMarks.NumElements(); }
SShotMark* CCityBehaviour::GetShotMark(size ui) { return masShotMarks.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever owns the wall has it mended.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassShotMarks(void)
{
	while ((masShotMarks.NumElements() > 0) && ((uint16)(muiDay - masShotMarks.Get(0)->uiDay) >= SHOT_MARK_DAYS))
	{
		masShotMarks.RemoveAt(0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It's remembered for as long as there's something of it to see.
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::Fired(uint16 uiWho, uint16 uiAt, uint8 uiWeapon)
{
	SShotFired	sShot;

	if (mbRunningUp)
	{
		return;
	}
	sShot.uiTick = muiTicks;
	sShot.uiWho = uiWho;
	sShot.uiAt = uiAt;
	sShot.uiWeapon = uiWeapon;
	masShotsFired.Add(&sShot);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityBehaviour::PassShotsFired(void)
{
	while ((masShotsFired.NumElements() > 0) && (muiTicks - masShotsFired.Get(0)->uiTick > SIMULATION_TICKS_IN_SECOND))
	{
		masShotsFired.RemoveAt(0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The last by them, or NULL if they haven't fired in this last minute.
//
//////////////////////////////////////////////////////////////////////////
SShotFired* CCityBehaviour::FindShotBy(uint16 uiWho)
{
	size	ui;

	for (ui = masShotsFired.NumElements(); ui > 0; ui--)
	{
		if (masShotsFired.Get(ui - 1)->uiWho == uiWho)
		{
			return masShotsFired.Get(ui - 1);
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CCityBehaviour::NumShotsFired(void) const { return masShotsFired.NumElements(); }
SShotFired* CCityBehaviour::GetShotFired(size ui) { return masShotsFired.Get(ui); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever has just fired still has it out, whatever they do next, unless they're down.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityBehaviour::GetInHand(uint16 uiWho)
{
	SShotFired*	psShot;

	psShot = FindShotBy(uiWho);
	return ((psShot != NULL) && (GetCreature(uiWho)->uiLife == CLF_Well)) ? psShot->uiWeapon : CPersonWorld::GetInHand(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Out of doors it's heard streets away.  Indoors nobody can tell where it was.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityBehaviour::GetHeardFar(uint16 uiWho, uint16 uiOther) { return IsInStreet(uiOther) ? GetCellsApart(GetPlaceCell(GetPlace(uiWho)), GetPlaceCell(GetPlace(uiOther))) : INT32_MAX; }


//////////////////////////////////////////////////////////////////////////
//
// Not on a stair, on a crossing, on a ride or in a vehicle, where they can't stop: they're away from it as soon as anybody.
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::MayTakeFright(uint16 uiWho)
{
	SCityWalker*	psWalker;

	if (IsShutIn(uiWho) || IsOutOfReach(uiWho) || HasStretcher(uiWho))
	{
		return false;
	}
	psWalker = mcWalkers.Get(uiWho);
	return !mcWalkers.IsWalking(uiWho) || (((psWalker->uiLeg == WK_Hidden) || mcWalkers.IsOnFoot(psWalker)) && (psWalker->uiLeg != WK_Over) && !mcWalkers.IsCrossing(uiWho) && !mcWalkers.IsInRoad(uiWho) && !mcWalkers.IsOnStair(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsWithChild(uint16 uiWho) { return HasChildAlong(uiWho); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityBehaviour::IsRegistered(uint32 uiItem) { return !IsSmuggled(mpItems->GetState(uiItem)); }


//////////////////////////////////////////////////////////////////////////
//
// Where an officer waits: outside the street door if whoever has a gun is indoors.
//
//////////////////////////////////////////////////////////////////////////
SPlace CCityBehaviour::GetBackFrom(uint16 uiWho, uint16 uiFrom)
{
	if ((uiFrom == BEHAVIOUR_NONE) || IsInStreet(uiFrom))
	{
		return GetPlace(uiWho);
	}
	return MakeCellPlace(msParts.pcWays->GetStreetCell(GetPlace(uiFrom)));
}
