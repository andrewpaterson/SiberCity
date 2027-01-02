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
// The city's gangs: who could be in one, what they're called, whose streets are whose and when its people are about on them.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityFounding.h"
#include "GangNames.h"
#include "SavedItems.h"


#define OUT_FROM			(13 * 60)	//The first minute that anybody goes out with the others,
#define OUT_SPREAD			(4 * 60)	//the last after that,
#define OUT_LEAST			(6 * 60)	//and for how long they're about,
#define OUT_MORE			(3 * 60)	//with as much more, at most.
#define OUT_ONE_IN			6			//Evenings on which somebody stays away.
#define OUT_STRENGTH		90
#define CORNER_MINUTES		180			//Until those who stand somewhere go to other streets,
#define CORNER_STAYS		60			//and until they walk on to another corner near by,
#define CORNER_NEAR			2			//which is no more squares away.
#define CORNER_PEOPLE		10			//Who stand together, about.
#define CORNER_TRIES		24


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityGangs::Init(CPersonWorld* pcWorld)
{
	CPersonGangs::Init(pcWorld);
	mpcPeople = (CCityBehaviour*)pcWorld;
	masCrews.Init();
	mauiCrews.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityGangs::Kill(void)
{
	mauiCrews.Kill();
	masCrews.Kill();
	CPersonGangs::Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityGangs::WriteNow(CFileWriter* pcFile)
{
	ReturnOnFalse(WriteItems(pcFile, &masCrews));
	return WriteItems(pcFile, &mauiCrews);
}
bool CCityGangs::ReadNow(CFileReader* pcFile)
{
	ReturnOnFalse(ReadItems(pcFile, &masCrews, UINT16_MAX));
	return ReadAllItems(pcFile, &mauiCrews);
}


//////////////////////////////////////////////////////////////////////////
//
// Each street gang's people by twos, threes and fours, in their own order so that those who live near each other are together.  Half the
// crews are of two.  Somebody who's left over at the end goes with the crew before, if there's room.
//
//////////////////////////////////////////////////////////////////////////
void CCityGangs::FindCrews(void)
{
	CArrayTemplate<uint16>	auiNow;
	SGangCrew*				psCrew;
	uint32					uiChance;
	uint16					uiWho;
	uint16					uiCrew;
	uint16					uiLast;
	size					ui;
	uint8					uiGang;
	int32					i;

	masCrews.ReInit();
	mauiCrews.ReInit();
	uiCrew = CREW_NONE;
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		mauiCrews.Add(&uiCrew);
	}
	auiNow.Init();			//By gang, the crew that isn't full yet.
	for (ui = 0; ui < Num(); ui++)
	{
		auiNow.Add(&uiCrew);
	}
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		uiGang = GetOf(uiWho);
		if ((uiGang == GANG_NONE) || (Get(uiGang)->uiKind == GK_Family))
		{
			continue;
		}
		if ((*auiNow.Get(uiGang) == CREW_NONE) || (masCrews.Get(*auiNow.Get(uiGang))->uiNum == masCrews.Get(*auiNow.Get(uiGang))->uiWanted))
		{
			*auiNow.Get(uiGang) = (uint16)masCrews.NumElements();
			uiChance = HashMix32(mpcPeople->GetSeed() * 401 + uiWho) % 10;
			psCrew = masCrews.Add();
			memset(psCrew, 0, sizeof(SGangCrew));
			psCrew->uiGang = uiGang;
			psCrew->uiWanted = (uint8)((uiChance < 5) ? CREW_LEAST : ((uiChance < 8) ? 3 : CREW_MOST));
		}
		psCrew = masCrews.Get(*auiNow.Get(uiGang));
		psCrew->auiWhos[psCrew->uiNum] = uiWho;
		psCrew->uiNum++;
		*mauiCrews.Get(uiWho) = *auiNow.Get(uiGang);
	}
	for (ui = 0; ui < auiNow.NumElements(); ui++)
	{
		psCrew = (*auiNow.Get(ui) != CREW_NONE) ? masCrews.Get(*auiNow.Get(ui)) : NULL;
		if ((psCrew == NULL) || (psCrew->uiNum != 1))
		{
			continue;
		}
		uiLast = CREW_NONE;
		for (i = 0; i < *auiNow.Get(ui); i++)
		{
			uiLast = ((masCrews.Get(i)->uiGang == ui) && (masCrews.Get(i)->uiNum < CREW_MOST)) ? (uint16)i : uiLast;
		}
		if (uiLast != CREW_NONE)
		{
			masCrews.Get(uiLast)->auiWhos[masCrews.Get(uiLast)->uiNum] = psCrew->auiWhos[0];
			masCrews.Get(uiLast)->uiNum++;
			*mauiCrews.Get(psCrew->auiWhos[0]) = uiLast;
			psCrew->uiNum = 0;
		}
	}
	auiNow.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if they aren't in any.
//
//////////////////////////////////////////////////////////////////////////
SGangCrew* CCityGangs::GetCrewOf(uint16 uiWho) { return ((uiWho < mauiCrews.NumElements()) && (*mauiCrews.Get(uiWho) != CREW_NONE)) ? masCrews.Get(*mauiCrews.Get(uiWho)) : NULL; }
SGangCrew* CCityGangs::GetCrew(size uiCrew) { return masCrews.Get(uiCrew); }
size CCityGangs::NumCrews(void) const { return masCrews.NumElements(); }
uint16 CCityGangs::GetFirstOf(uint16 uiWho) { return (GetCrewOf(uiWho) != NULL) ? GetCrewOf(uiWho)->auiWhos[0] : uiWho; }


//////////////////////////////////////////////////////////////////////////
//
// Which slum somebody lives in, by its block, or CITY_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityGangs::GetSlumOf(uint16 uiWho)
{
	CCityLayout*	pcLayout;
	SLayoutLot*		psLot;
	uint16			uiHome;

	uiHome = mpcPeople->GetHomeArea(uiWho)->uiHome;
	if (!mpcPeople->HasHome(uiWho) || (uiHome == CITY_NONE))
	{
		return CITY_NONE;
	}
	pcLayout = mpcPeople->GetParts()->pcCity->GetLayout();
	psLot = pcLayout->GetLots()->Get(mpcPeople->GetParts()->pcCity->GetRooms()->GetHome(uiHome)->uiLot);
	return (pcLayout->GetDistrictOf(psLot) == CD_Slum) ? (uint16)psLot->uiBlock : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Gangs that aren't free are paid for out of their family's front, and pay for what they ask of shops.
//
//////////////////////////////////////////////////////////////////////////
void CCityGangs::Fund(uint8 uiGang) { mpcPeople->GetFamilies()->FundGang(uiGang); }


//////////////////////////////////////////////////////////////////////////
//
// A free gang's are all from its own slum, one that's owned has people who live in good flats, and a family's have the best homes.  Nobody with
// a child at home is in a gang, and nobody who has a business is in either.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGangs::MayJoin(uint16 uiWho, uint8 uiGang)
{
	SGang*	psGang;
	uint8	uiKind;

	if (!CPersonGangs::MayJoin(uiWho, uiGang) || !mpcPeople->HasHome(uiWho))
	{
		return false;
	}
	psGang = Get(uiGang);
	uiKind = mpcPeople->GetHomeArea(uiWho)->uiKind;
	if (psGang->uiKind == GK_Family)
	{
		if ((uiKind != HK_FamilyFlat) && (uiKind != HK_House) && (uiKind != HK_OpenPlan) && (uiKind != HK_Penthouse))
		{
			return false;
		}
	}
	else if ((psGang->uiKind == GK_Free) ? (GetSlumOf(uiWho) != psGang->uiFrom) : ((uiKind != HK_Studio) && (uiKind != HK_SharedFlat) && (uiKind != HK_FamilyFlat) && (uiKind != HK_House) && (uiKind != HK_OpenPlan)))
	{
		return false;
	}
	if ((psGang->uiKind != GK_Family) && HasChildAtHome(uiWho))
	{
		return false;
	}
	return (mpcPeople->GetOwners()->FindCorporationOf(uiWho) == CORPORATION_NONE) && !OwnsPlace(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever moves out of a free gang's slum isn't in it any more, nor is whoever moves into a slum in one that's owned or in a family's.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGangs::MayStay(uint16 uiWho, uint8 uiGang)
{
	SGang*	psGang;

	psGang = Get(uiGang);
	return (GetSlumOf(uiWho) == ((psGang->uiKind == GK_Free) ? psGang->uiFrom : (uint16)CITY_NONE)) && ((psGang->uiKind == GK_Family) || !HasChildAtHome(uiWho));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityGangs::HasChildAtHome(uint16 uiWho)
{
	uint16	uiOther;

	for (uiOther = mpcPeople->GetHouseholdOf(uiWho)->uiFirst; uiOther != BEHAVIOUR_NONE; uiOther = mpcPeople->GetHouseholds()->GetNext(uiOther))
	{
		if (mpcPeople->GetCreature(uiOther)->uiAge < CAG_Grown)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// In game cells, to the nearest of its streets or to its front.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityGangs::GetFarFrom(uint16 uiWho, uint8 uiGang)
{
	SInt32Vec2	sHome;
	SGang*		psGang;
	int32		iFar;

	psGang = Get(uiGang);
	sHome = mpcPeople->GetHomeCell(uiWho);
	if (psGang->uiKind == GK_Family)
	{
		return GetCellsApart(sHome, mpcPeople->GetParts()->pcHomes->GetShopDoor(mpcPeople->GetFamilies()->GetFamily(psGang->uiFrom)->uiFront));
	}
	iFar = mpcPeople->GetLayers()->GetFarFrom(psGang->uiColour, sHome);
	return (iFar == INT32_MAX) ? 0 : iFar;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a shop, a stall or anything else that isn't a corporation's is theirs.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGangs::OwnsPlace(uint16 uiWho)
{
	CArrayTemplate<SOwner>	asOwners;
	size					ui;
	bool					bOwns;

	bOwns = false;
	asOwners.Init();
	mpcPeople->GetOwners()->AddAll(&asOwners);
	for (ui = 0; ui < asOwners.NumElements(); ui++)
	{
		bOwns = bOwns || ((asOwners.Get(ui)->uiKind == OW_Person) && (asOwners.Get(ui)->uiWhich == uiWho));
	}
	asOwners.Kill();
	return bOwns;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityGangs::AppendName(CChars* pszDest, uint8 uiGang)
{
	if (Get(uiGang)->uiKind == GK_Family)
	{
		mpcPeople->GetFamilies()->AppendFamilyName(pszDest, mpcPeople->GetFamilies()->GetFamily(Get(uiGang)->uiFrom));
		return;
	}
	pszDest->Append(gasGangNames[Get(uiGang)->uiColour].szName);
}


//////////////////////////////////////////////////////////////////////////
//
// Whose streets those are, or GANG_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint8 CCityGangs::GetAt(SInt32Vec2 sCell)
{
	uint8	uiColour;
	uint8	uiGang;

	uiColour = mpcPeople->GetLayers()->GetGang(sCell);
	for (uiGang = 0; (uiColour != GANG_NONE) && (uiGang < Num()); uiGang++)
	{
		if (Get(uiGang)->uiColour == uiColour)
		{
			return uiGang;
		}
	}
	return GANG_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they're about with the others now, or at their front if they run a family.  Each crew goes out at a time of its own from the afternoon on, some until long after
// midnight, and somebody stays away now and then.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGangs::IsOut(uint16 uiWho)
{
	uint32	uiChance;
	uint32	uiMinute;
	uint32	uiFrom;

	if (GetOf(uiWho) == GANG_NONE)
	{
		return false;
	}
	if (Get(GetOf(uiWho))->uiKind == GK_Family)
	{
		return mpcPeople->GetFamilies()->IsFrontTime(uiWho);
	}
	uiMinute = mpcPeople->GetMinuteOfAll() + MINUTES_IN_DAY - OUT_FROM;	//So that a night is all of one day.
	if (HashMix32(mpcPeople->GetSeed() * 389 + uiWho + uiMinute / MINUTES_IN_DAY * 65599u) % OUT_ONE_IN == 0)
	{
		return false;
	}
	uiChance = HashMix32(mpcPeople->GetSeed() * 383 + GetFirstOf(uiWho) + uiMinute / MINUTES_IN_DAY * 65599u);
	uiFrom = uiChance % OUT_SPREAD;
	uiMinute %= MINUTES_IN_DAY;
	return (uiMinute >= uiFrom) && (uiMinute < uiFrom + OUT_LEAST + (uiChance >> 10) % OUT_MORE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityGangs::FindWant(uint16 uiWho, SWant* psWant)
{
	SWant	sWant;

	if ((GetOf(uiWho) == GANG_NONE) || !mpcPeople->IsWell(uiWho) || (mpcPeople->GetCreature(uiWho)->uiUnwell != 0) || (psWant->sReason.uiLevel == BL_Reaction) || mpcPeople->GetGrief()->StaysHome(uiWho) || !IsOut(uiWho))
	{
		return;
	}
	sWant.Init(PTA_KeepStreets, OUT_STRENGTH, ITEM_NONE, BL_Tie, CN_Company, BEHAVIOUR_NONE);
	if (mpcPeople->IsPutOff(uiWho, &sWant))
	{
		return;		//Nobody let them in there a while ago.
	}
	KeepStronger(psWant, &sWant);
	mpcPeople->DressFirst(uiWho, psWant);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the corners that their gang stands on is theirs.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityGangs::GetCornerOf(uint16 uiWho)
{
	uint32	uiCorners;

	uiCorners = (uint32)Greater(Get(GetOf(uiWho))->uiMost / CORNER_PEOPLE, 1);
	return HashMix32(mpcPeople->GetSeed() * 397 + GetFirstOf(uiWho)) % uiCorners;
}


//////////////////////////////////////////////////////////////////////////
//
// The minute, for whoever stands at their corner.  Not all of a gang's corners are left at once.
//
//////////////////////////////////////////////////////////////////////////
uint32 CCityGangs::GetCornerMinute(uint16 uiWho) { return mpcPeople->GetMinuteOfAll() + HashMix32(GetCornerOf(uiWho) * 53 + GetOf(uiWho)) % CORNER_STAYS; }


//////////////////////////////////////////////////////////////////////////
//
// Whether whoever stands about has been where they are since before the others were to go on, so that they set off together.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGangs::IsTimeToGoOn(uint16 uiWho)
{
	if ((GetOf(uiWho) == GANG_NONE) || (Get(GetOf(uiWho))->uiKind == GK_Family))
	{
		return false;
	}
	return mpcPeople->GetMinutesAt(uiWho) > GetCornerMinute(uiWho) % CORNER_STAYS;
}


//////////////////////////////////////////////////////////////////////////
//
// Another of their squares that's near one.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CCityGangs::FindSquareNear(CArrayTemplate<SInt32Vec2>* pasSquares, SInt32Vec2 sSquare, uint32 uiChance)
{
	SInt32Vec2	sNear;
	size		ui;
	int32		iNear;

	sNear = sSquare;
	iNear = 0;
	for (ui = 0; ui < pasSquares->NumElements(); ui++)
	{
		if (GetLongerWay(*pasSquares->Get(ui), sSquare) <= CORNER_NEAR * LAYER_CELLS)
		{
			iNear++;
			sNear = (HashMix32(uiChance + (uint32)ui * 31) % (uint32)iNear == 0) ? *pasSquares->Get(ui) : sNear;		//Each as likely.
		}
	}
	return sNear;
}


//////////////////////////////////////////////////////////////////////////
//
// Where they stand about now.  A crew stands together, and maybe with another, and all walk on to another corner near by now and then, and
// somewhere else on their streets after longer, or to where those of somebody they have something against begin.
//
//////////////////////////////////////////////////////////////////////////
bool CCityGangs::FindCorner(uint16 uiWho, SPlace* psDest)
{
	CArrayTemplate<SInt32Vec2>	asSquares;
	SInt32Vec2					sCell;
	SInt32Vec2					sTheirs;
	uint32						uiChance;
	uint8						uiGang;
	int32						i;
	bool						bFound;
	bool						bTheirs;

	uiGang = GetOf(uiWho);
	if (uiGang == GANG_NONE)
	{
		return false;
	}
	if (Get(uiGang)->uiKind == GK_Family)
	{
		return mpcPeople->GetFamilies()->FindAtFront(uiWho, psDest);
	}
	asSquares.Init();
	mpcPeople->GetLayers()->FindSquaresOf(Get(uiGang)->uiColour, &asSquares);
	uiChance = HashMix32(GetCornerOf(uiWho) * 65599u + GetCornerMinute(uiWho) / CORNER_MINUTES + uiGang * 811u);
	bTheirs = mpcPeople->GetFeuds()->FindProwl(uiGang, uiChance, &sTheirs);
	bFound = false;
	for (i = 0; (i < CORNER_TRIES) && !bFound && (asSquares.NumElements() != 0); i++)
	{
		sCell = bTheirs ? sTheirs : *asSquares.Get(uiChance % asSquares.NumElements());
		sCell = (!bTheirs && (i < CORNER_TRIES / 2)) ? FindSquareNear(&asSquares, sCell, uiChance + GetCornerMinute(uiWho) / CORNER_STAYS * 1009u) : sCell;
		sCell.x += (int32)((uiChance >> 12) % LAYER_CELLS);
		sCell.y += (int32)((uiChance >> 18) % LAYER_CELLS);
		bFound = mpcPeople->GetStanding()->CanStand(MakeCellPlace(sCell)) && !mpcPeople->GetParts()->pcPaths->GetRoom()->IsRoad(sCell.x, sCell.y) && (mpcPeople->GetParts()->pcWays->GetRoomAt(MakeCellPlace(sCell)) == CITY_NONE);	//Not in anybody's home.
		*psDest = bFound ? MakeCellPlace(sCell) : *psDest;
		uiChance = HashMix32(uiChance + 1);
	}
	asSquares.Kill();
	return bFound;
}
