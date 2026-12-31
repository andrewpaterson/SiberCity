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
// Which streets change hands when two gangs fight, who goes after whom for somebody who was killed, and what becomes of the free gangs: they pay
// a family, are bought up or driven out, and others come up in the slums.
//
//////////////////////////////////////////////////////////////////////////
#include "BaseLib/HashOf.h"
#include "CityBehaviour.h"
#include "CityFounding.h"
#include "CityLayout.h"
#include "City.h"
#include "GangNames.h"


#define FACE_CELLS			3		//Game cells between two who face each other.
#define GLARE_TICKS			60
#define REVENGE_COMES		40		//Game cells that somebody comes from for it,
#define REVENGE_WALKS_MOST	50		//and minutes that they'd walk.
#define REVENGE_ARMED		12		//Game cells that each worse weapon makes up for.
#define STREETS_KEPT		4		//Squares that no fight takes from a gang.
#define STREETS_FULL		80		//That a gang doesn't spread beyond.
#define STREETS_NEW			12		//That a new one has,
#define PEOPLE_NEW			8		//and who's in it from the start.
#define TAKEN_ONE_IN		3		//Of the fights that a gang wins, how often it has any of the other's streets for it.
#define PROWL_HEAT			20		//That there has to be before a gang stands about on another's streets,
#define PROWL_ONE_IN		6		//of the times that it stands about,
#define PROWL_FAR			5		//and how many squares they go for it.
#define FATE_DAY			3		//Of the week.
#define FATE_MINUTE			(12 * 60)
#define FATE_HEAT			45		//How much there has to be between a free gang and a family's for something to come of it.
#define FATE_PAYS			45		//Of 100, how often it pays from then on,
#define FATE_BOUGHT			20		//or is bought up.  Otherwise they go on fighting.
#define FATE_LEAST			5		//Members or squares, below which it's driven out.
#define TRIBUTE_PART		4		//It pays one part in so many of what it has, each week.
#define TRIBUTE_ENDS		8		//One in so many weeks it won't any more.
#define TRIBUTE_HEAT		40
#define BOUGHT_FOR			500
#define OWNED_MOST			3		//Gangs of one family.
#define NEW_ONE_IN			2		//Weeks, until another comes up.
#define POACHED_ONE_IN		2		//Of the weeks that an owned one's short of somebody.
#define POACHED_HEAT		10


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFeuds::Init(CPersonWorld* pcWorld)
{
	CPersonFeuds::Init(pcWorld);
	mpcPeople = (CCityBehaviour*)pcWorld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityFeuds::IsFaceToFace(uint16 uiWho, uint16 uiOther)
{
	if ((GetCellsApart(mpcPeople->GetWhereabouts(uiWho), mpcPeople->GetWhereabouts(uiOther)) > FACE_CELLS) || mpcPeople->IsOutOfReach(uiWho) || mpcPeople->IsOutOfReach(uiOther))
	{
		return false;
	}
	return (mpcPeople->GetRoomAt(mpcPeople->GetPlace(uiWho)) == CITY_NONE) && (mpcPeople->GetRoomAt(mpcPeople->GetPlace(uiOther)) == CITY_NONE) && mpcPeople->GetWeapons()->IsShotClear(uiWho, uiOther);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFeuds::Glare(uint16 uiWho, uint16 uiAt)
{
	mpcPeople->SetMood(uiWho, CMO_Angry, uiAt, GLARE_TICKS);
	mpcPeople->SetMood(uiAt, (uint8)(mpcPeople->HasNerve(uiAt) ? CMO_Angry : CMO_Cowed), uiWho, GLARE_TICKS);
}


//////////////////////////////////////////////////////////////////////////
//
// How many squares there are between two gangs' streets, or INT32_MAX if one has none.  Which of the other's is the nearest is given back.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityFeuds::GetStreetsApart(uint8 uiGang, uint8 uiOther, SInt32Vec2* psNearest)
{
	CArrayTemplate<SInt32Vec2>	asMine;
	CArrayTemplate<SInt32Vec2>	asTheirs;
	size						ui;
	size						uiTheirs;
	int32						iFar;
	int32						iBest;

	asMine.Init();
	asTheirs.Init();
	mpcPeople->GetLayers()->FindSquaresOf(mpcPeople->GetGangs()->Get(uiGang)->uiColour, &asMine);
	mpcPeople->GetLayers()->FindSquaresOf(mpcPeople->GetGangs()->Get(uiOther)->uiColour, &asTheirs);
	iBest = INT32_MAX;
	for (ui = 0; ui < asMine.NumElements(); ui++)
	{
		for (uiTheirs = 0; uiTheirs < asTheirs.NumElements(); uiTheirs++)
		{
			iFar = (abs(asMine.Get(ui)->x - asTheirs.Get(uiTheirs)->x) + abs(asMine.Get(ui)->y - asTheirs.Get(uiTheirs)->y)) / LAYER_CELLS;
			if (iFar < iBest)
			{
				iBest = iFar;
				*psNearest = *asTheirs.Get(uiTheirs);
			}
		}
	}
	asTheirs.Kill();
	asMine.Kill();
	return iBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Now and then the other gang's nearest square is theirs from then on, if it's beside theirs, or else they come a square nearer to it.
//
//////////////////////////////////////////////////////////////////////////
void CCityFeuds::Won(uint8 uiWon, uint8 uiLost)
{
	CArrayTemplate<SInt32Vec2>	asSquares;
	SInt32Vec2					sNearest;
	SInt32Vec2					sCell;
	SInt32Vec2					sBest;
	size						ui;
	size						uiLeft;
	int32						iSide;
	int32						iFar;
	int32						iBest;

	iFar = (mpcPeople->Random(1, TAKEN_ONE_IN) == 1) ? GetStreetsApart(uiWon, uiLost, &sNearest) : INT32_MAX;
	if (iFar == INT32_MAX)
	{
		return;
	}
	asSquares.Init();
	mpcPeople->GetLayers()->FindSquaresOf(mpcPeople->GetGangs()->Get(uiLost)->uiColour, &asSquares);
	uiLeft = asSquares.NumElements();
	if (iFar == 1)
	{
		if (uiLeft > STREETS_KEPT)
		{
			mpcPeople->GetLayers()->SetGang(sNearest, mpcPeople->GetGangs()->Get(uiWon)->uiColour);
		}
		asSquares.Kill();
		return;
	}
	asSquares.ReInit();
	mpcPeople->GetLayers()->FindSquaresOf(mpcPeople->GetGangs()->Get(uiWon)->uiColour, &asSquares);
	iBest = INT32_MAX;
	for (ui = 0; (ui < asSquares.NumElements()) && (asSquares.NumElements() < STREETS_FULL); ui++)
	{
		for (iSide = 0; iSide < 4; iSide++)
		{
			sCell.x = asSquares.Get(ui)->x + ((iSide == 0) ? LAYER_CELLS : ((iSide == 1) ? -LAYER_CELLS : 0));
			sCell.y = asSquares.Get(ui)->y + ((iSide == 2) ? LAYER_CELLS : ((iSide == 3) ? -LAYER_CELLS : 0));
			if ((sCell.x < 0) || (sCell.y < 0) || (sCell.x >= mpcPeople->GetParts()->pcCity->GetLayout()->GetWidth()) || (sCell.y >= mpcPeople->GetParts()->pcCity->GetLayout()->GetDepth()) || (mpcPeople->GetLayers()->GetGang(sCell) != GANG_NONE))
			{
				continue;
			}
			if (GetCellsApart(sCell, sNearest) < iBest)
			{
				iBest = GetCellsApart(sCell, sNearest);
				sBest = sCell;
			}
		}
	}
	if (iBest != INT32_MAX)
	{
		mpcPeople->GetLayers()->SetGang(sBest, mpcPeople->GetGangs()->Get(uiWon)->uiColour);
	}
	asSquares.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Some of the times that a gang stands about it's where another's streets begin, if there's something between them.  False if it isn't now.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFeuds::FindProwl(uint8 uiGang, uint32 uiChance, SInt32Vec2* psDest)
{
	SInt32Vec2	sNearest;
	uint8		uiOther;
	uint8		uiMost;
	bool		bFound;

	if ((uiChance >> 6) % PROWL_ONE_IN != 0)
	{
		return false;
	}
	uiMost = PROWL_HEAT;
	bFound = false;
	for (uiOther = 0; uiOther < mpcPeople->GetGangs()->Num(); uiOther++)
	{
		if (IsRivals(uiGang, uiOther) && (GetHeat(uiGang, uiOther) >= uiMost) && (GetStreetsApart(uiGang, uiOther, &sNearest) <= PROWL_FAR))
		{
			uiMost = GetHeat(uiGang, uiOther);
			*psDest = sNearest;
			bFound = true;
		}
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
// The best armed of a gang who could be there soon, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFeuds::FindAvenger(uint8 uiGang, uint16 uiOn, uint16 uiNot)
{
	uint16	uiWho;
	uint16	uiBest;
	int32	iFar;
	int32	iScore;
	int32	iBest;

	uiBest = BEHAVIOUR_NONE;
	iBest = INT32_MIN;
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if ((mpcPeople->GetGangs()->GetOf(uiWho) != uiGang) || (uiWho == uiNot) || !mpcPeople->GetCrimes()->IsFree(uiWho) || mpcPeople->IsOutOfReach(uiWho) || mpcPeople->IsShutIn(uiWho))
		{
			continue;
		}
		iFar = GetCellsApart(mpcPeople->GetWhereabouts(uiWho), mpcPeople->GetWhereabouts(uiOn));
		iScore = (int32)mpcPeople->GetWeapons()->Get(uiWho) * REVENGE_ARMED - iFar;
		if ((iFar <= REVENGE_COMES) && (iScore > iBest) && (mpcPeople->GetDistance(uiWho, mpcPeople->GetPlace(uiWho), mpcPeople->GetPlace(uiOn)) <= REVENGE_WALKS_MOST))
		{
			iBest = iScore;
			uiBest = uiWho;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever did it if they can be got at, or else any of their gang who can.  Nobody's gone for at home, asleep or with a child.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFeuds::FindRevenge(SOwed* psOwed, SCrime* psDest)
{
	uint16	uiOn;
	int32	i;

	for (i = -1; i < (int32)mpcPeople->NumWhos(); i++)
	{
		uiOn = (i < 0) ? psOwed->uiBy : (uint16)i;
		if ((mpcPeople->GetGangs()->GetOf(uiOn) != psOwed->uiOf) || mpcPeople->GetCrimes()->IsAimedAt(uiOn) || !mpcPeople->GetCrimes()->MayBeRobbed(uiOn) || !mpcPeople->GetWeapons()->MayBeAttacked(uiOn) || (mpcPeople->GetRoomAt(mpcPeople->GetPlace(uiOn)) != CITY_NONE) || mpcPeople->IsOutOfReach(uiOn))
		{
			continue;
		}
		psDest->uiWho = FindAvenger(psOwed->uiGang, uiOn, BEHAVIOUR_NONE);
		if (psDest->uiWho != BEHAVIOUR_NONE)
		{
			psDest->uiAgainst = uiOn;
			psDest->uiWith = FindAvenger(psOwed->uiGang, uiOn, psDest->uiWho);
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's still a gang of that number.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFeuds::IsGangLeft(uint8 uiGang) { return mpcPeople->GetGangs()->Get(uiGang)->uiMost != 0; }


//////////////////////////////////////////////////////////////////////////
//
// Those of a family that has as many as that already aren't counted among those that could have another.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityFeuds::CountGangsOf(uint8 uiKind, uint16 uiFrom)
{
	uint8	uiGang;
	int32	iGangs;

	iGangs = 0;
	for (uiGang = 0; uiGang < mpcPeople->GetGangs()->Num(); uiGang++)
	{
		iGangs += (IsGangLeft(uiGang) && (mpcPeople->GetGangs()->Get(uiGang)->uiKind == uiKind) && ((uiFrom == BEHAVIOUR_NONE) || (mpcPeople->GetGangs()->Get(uiGang)->uiFrom == uiFrom))) ? 1 : 0;
	}
	return iGangs;
}


//////////////////////////////////////////////////////////////////////////
//
// Its people go their own ways, and what it had is the other's.  GANG_NONE for nobody's.
//
//////////////////////////////////////////////////////////////////////////
void CCityFeuds::DriveOut(uint8 uiGang, uint8 uiBy)
{
	CArrayTemplate<SInt32Vec2>	asSquares;
	SGang*						psGang;
	uint16						uiWho;
	uint8						uiOther;
	size						ui;

	psGang = mpcPeople->GetGangs()->Get(uiGang);
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if (mpcPeople->GetGangs()->GetOf(uiWho) == uiGang)
		{
			mpcPeople->GetGangs()->Leave(uiWho);
		}
	}
	for (uiOther = 0; uiOther < mpcPeople->GetGangs()->Num(); uiOther++)
	{
		End(uiGang, uiOther);
	}
	asSquares.Init();
	mpcPeople->GetLayers()->FindSquaresOf(psGang->uiColour, &asSquares);
	for (ui = 0; ui < asSquares.NumElements(); ui++)
	{
		mpcPeople->GetLayers()->SetGang(*asSquares.Get(ui), (uint8)((uiBy != GANG_NONE) ? mpcPeople->GetGangs()->Get(uiBy)->uiColour : GANG_NONE));
	}
	asSquares.Kill();
	if (uiBy != GANG_NONE)
	{
		mpcPeople->GetGangs()->Get(uiBy)->iMoney += psGang->iMoney;
	}
	psGang->iMoney = 0;
	psGang->uiMost = 0;
	psGang->uiColour = GANG_NONE;
	psGang->uiPays = 0;
	psGang->uiLeader = BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// What comes this week of a free gang that a family's have it in for: it pays them, is bought up, or it goes on.
//
//////////////////////////////////////////////////////////////////////////
void CCityFeuds::PassFate(uint8 uiGang)
{
	CArrayTemplate<SInt32Vec2>	asSquares;
	SGang*						psGang;
	SFamily*					psFamily;
	uint8						uiOther;
	uint8						uiWorst;
	size						uiSquares;
	int32						iChance;
	int32						iPaid;

	psGang = mpcPeople->GetGangs()->Get(uiGang);
	asSquares.Init();
	mpcPeople->GetLayers()->FindSquaresOf(psGang->uiColour, &asSquares);
	uiSquares = asSquares.NumElements();
	asSquares.Kill();
	uiWorst = GANG_NONE;
	for (uiOther = 0; uiOther < mpcPeople->GetGangs()->Num(); uiOther++)
	{
		uiWorst = ((GetHeat(uiGang, uiOther) != 0) && ((uiWorst == GANG_NONE) || (GetHeat(uiGang, uiOther) > GetHeat(uiGang, uiWorst)))) ? uiOther : uiWorst;
	}
	if ((mpcPeople->GetGangs()->Count(uiGang) < FATE_LEAST) || (uiSquares < FATE_LEAST))
	{
		DriveOut(uiGang, uiWorst);
		return;
	}
	if (psGang->uiPays != 0)
	{
		psFamily = mpcPeople->GetFamilies()->GetFamily((size)psGang->uiPays - 1);
		iPaid = psGang->iMoney / TRIBUTE_PART;
		psGang->iMoney -= iPaid;
		mpcPeople->GetGangs()->Get(psFamily->uiGang)->iMoney += iPaid;
		if (mpcPeople->Random(1, TRIBUTE_ENDS) == 1)
		{
			psGang->uiPays = 0;
			for (uiOther = 0; uiOther < mpcPeople->GetGangs()->Num(); uiOther++)
			{
				if ((mpcPeople->GetGangs()->Get(uiOther)->uiKind == GK_Owned) && (mpcPeople->GetFamilies()->FindFamilyOfGang(uiOther) == psFamily))
				{
					AddHeat(uiGang, uiOther, TRIBUTE_HEAT);
				}
			}
		}
		return;
	}
	if ((uiWorst == GANG_NONE) || (mpcPeople->GetGangs()->Get(uiWorst)->uiKind != GK_Owned) || (GetHeat(uiGang, uiWorst) < FATE_HEAT))
	{
		return;
	}
	psFamily = mpcPeople->GetFamilies()->FindFamilyOfGang(uiWorst);
	iChance = mpcPeople->Random(0, 99);
	if ((iChance >= FATE_PAYS + FATE_BOUGHT) || (psFamily == NULL))
	{
		return;
	}
	if (iChance < FATE_PAYS)
	{
		psGang->uiPays = (uint8)(mpcPeople->GetGangs()->Get(uiWorst)->uiFrom + 1);
	}
	else if ((CountGangsOf(GK_Owned, mpcPeople->GetGangs()->Get(uiWorst)->uiFrom) < OWNED_MOST) && (mpcPeople->GetGangs()->Get(psFamily->uiGang)->iMoney >= BOUGHT_FOR))
	{
		psGang->uiKind = GK_Owned;
		psGang->uiFrom = mpcPeople->GetGangs()->Get(uiWorst)->uiFrom;
		psGang->iMoney += BOUGHT_FOR;
		mpcPeople->GetGangs()->Get(psFamily->uiGang)->iMoney -= BOUGHT_FOR;
	}
	for (uiOther = 0; uiOther < mpcPeople->GetGangs()->Num(); uiOther++)
	{
		if ((uiOther != uiGang) && (GetSide(uiOther) == GetSide(uiGang)) && (GetSide(uiGang) != 0))
		{
			End(uiGang, uiOther);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The best of a free gang goes over to one that pays better and is short of somebody.  The others don't take it well.
//
//////////////////////////////////////////////////////////////////////////
void CCityFeuds::PoachFor(uint8 uiGang)
{
	uint16	uiWho;
	uint16	uiBest;
	uint8	uiFrom;

	uiBest = BEHAVIOUR_NONE;
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if ((mpcPeople->GetGangs()->GetOf(uiWho) != GANG_NONE) && (mpcPeople->GetGangs()->Get(mpcPeople->GetGangs()->GetOf(uiWho))->uiKind == GK_Free) && !mpcPeople->GetGangs()->IsLeader(uiWho) && (mpcPeople->GetCreature(uiWho)->uiLife == CLF_Well) && !mpcPeople->GetPrison()->IsIn(uiWho) && ((uiBest == BEHAVIOUR_NONE) || (mpcPeople->GetGangs()->GetStanding(uiWho) > mpcPeople->GetGangs()->GetStanding(uiBest))))
		{
			uiBest = uiWho;
		}
	}
	if (uiBest == BEHAVIOUR_NONE)
	{
		return;
	}
	uiFrom = mpcPeople->GetGangs()->GetOf(uiBest);
	mpcPeople->GetGangs()->Leave(uiBest);
	mpcPeople->GetGangs()->PutIn(uiBest, uiGang);
	AddHeat(uiFrom, uiGang, POACHED_HEAT);
}


//////////////////////////////////////////////////////////////////////////
//
// Which slum has the fewest free gangs, or CITY_NONE if the city has as many as it began with.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFeuds::FindSlumForGang(void)
{
	CCityLayout*	pcLayout;
	uint16			ui;
	uint16			uiBest;
	int32			iSlums;

	pcLayout = mpcPeople->GetParts()->pcCity->GetLayout();
	uiBest = CITY_NONE;
	iSlums = 0;
	for (ui = 0; ui < pcLayout->GetBlocks()->NumElements(); ui++)
	{
		if (pcLayout->GetBlocks()->Get(ui)->eDistrict != CD_Slum)
		{
			continue;
		}
		iSlums++;
		uiBest = ((uiBest == CITY_NONE) || (CountGangsOf(GK_Free, ui) < CountGangsOf(GK_Free, uiBest))) ? ui : uiBest;
	}
	return (CountGangsOf(GK_Free, BEHAVIOUR_NONE) < ((iSlums > 1) ? GANGS_FREE_BIG : 1)) ? uiBest : (uint16)CITY_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// One takes a corner of a slum for itself, from whoever has it now.
//
//////////////////////////////////////////////////////////////////////////
void CCityFeuds::RaiseGang(uint16 uiSlum)
{
	CInt32Rect*	pcRect;
	SInt32Vec2	sCorner;
	SInt32Vec2	sCell;
	SInt32Vec2	sBest;
	SGang*		psGang;
	uint8		uiGang;
	uint16		uiWho;
	uint8		uiColour;
	uint32		uiChance;
	int32		i;
	int32		iBest;

	uiChance = HashMix32(mpcPeople->GetSeed() * 443 + mpcPeople->GetDay());
	for (uiGang = 0; (uiGang < mpcPeople->GetGangs()->Num()) && IsGangLeft(uiGang); uiGang++)
	{
	}
	for (uiColour = (uint8)(uiChance % GANG_NAMES); IsColourUsed(uiColour); uiColour = (uint8)((uiColour + 1) % GANG_NAMES))
	{
	}
	if (uiGang == mpcPeople->GetGangs()->Num())
	{
		uiGang = mpcPeople->GetGangs()->Add(GK_Free, uiColour, GANG_LEAST, uiSlum);
	}
	if (uiGang == GANG_NONE)
	{
		return;
	}
	psGang = mpcPeople->GetGangs()->Get(uiGang);
	psGang->uiKind = GK_Free;
	psGang->uiColour = uiColour;
	psGang->uiMost = GANG_LEAST;
	psGang->uiFrom = uiSlum;
	pcRect = &mpcPeople->GetParts()->pcCity->GetLayout()->GetBlocks()->Get(uiSlum)->cRect;
	sCorner.x = ((uiChance >> 8) & 1) ? pcRect->GetLeft() : pcRect->GetRight() - 1;
	sCorner.y = ((uiChance >> 9) & 1) ? pcRect->GetTop() : pcRect->GetBottom() - 1;
	for (i = 0; i < STREETS_NEW; i++)
	{
		iBest = INT32_MAX;
		for (sCell.y = pcRect->GetTop(); sCell.y < pcRect->GetBottom(); sCell.y += LAYER_CELLS)
		{
			for (sCell.x = pcRect->GetLeft(); sCell.x < pcRect->GetRight(); sCell.x += LAYER_CELLS)
			{
				if ((mpcPeople->GetLayers()->GetGang(sCell) != uiColour) && (GetCellsApart(sCell, sCorner) < iBest))
				{
					iBest = GetCellsApart(sCell, sCorner);
					sBest = sCell;
				}
			}
		}
		if (iBest != INT32_MAX)
		{
			mpcPeople->GetLayers()->SetGang(sBest, uiColour);
		}
	}
	uiWho = mpcPeople->GetGangs()->FindRecruit(uiGang);
	for (i = 0; (i < PEOPLE_NEW) && (uiWho != BEHAVIOUR_NONE); i++)
	{
		mpcPeople->GetGangs()->Join(uiWho, uiGang);
		uiWho = mpcPeople->GetGangs()->FindRecruit(uiGang);
	}
	mpcPeople->GetGangs()->ChooseLeader(uiGang);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityFeuds::IsColourUsed(uint8 uiColour)
{
	uint8	uiGang;

	for (uiGang = 0; uiGang < mpcPeople->GetGangs()->Num(); uiGang++)
	{
		if (IsGangLeft(uiGang) && (mpcPeople->GetGangs()->Get(uiGang)->uiColour == uiColour))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Once a week.
//
//////////////////////////////////////////////////////////////////////////
void CCityFeuds::PassFates(void)
{
	uint16	uiSlum;
	uint8	uiGang;

	if ((mpcPeople->GetDay() % DAYS_IN_WEEK != FATE_DAY) || (mpcPeople->GetMinuteOfDay() != FATE_MINUTE) || (mpcPeople->GetGangs()->Num() == 0))
	{
		return;
	}
	for (uiGang = 0; uiGang < mpcPeople->GetGangs()->Num(); uiGang++)
	{
		if (!IsGangLeft(uiGang))
		{
			continue;
		}
		if (mpcPeople->GetGangs()->Get(uiGang)->uiKind == GK_Free)
		{
			PassFate(uiGang);
		}
		else if ((mpcPeople->GetGangs()->Get(uiGang)->uiKind == GK_Owned) && (mpcPeople->GetGangs()->Count(uiGang) < mpcPeople->GetGangs()->Get(uiGang)->uiMost) && (mpcPeople->Random(1, POACHED_ONE_IN) == 1))
		{
			PoachFor(uiGang);
		}
	}
	uiSlum = FindSlumForGang();
	if ((uiSlum != CITY_NONE) && (mpcPeople->Random(1, NEW_ONE_IN) == 1))
	{
		RaiseGang(uiSlum);
	}
}
