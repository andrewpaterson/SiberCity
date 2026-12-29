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
#include <stdlib.h>
#include "CityFounding.h"
#include "HomeTables.h"
#include "ServiceHours.h"


#define SWAP_FROM			30		//Game cells to work that somebody would like to be less.
#define SWAP_SAVES			400		//The least that two have to save between them, in the squares of their ways: one long way is worse than two short ones.
#define SWAP_TRIES			4000	//About the most others that somebody asks.
#define SWAP_ROUNDS			3
#define SWAP_FAR_MOST		10000	//Its square's still small enough to add up.
#define SWAP_WAGES_OF_10	3		//How much of the better wage one of them can be short of it.
#define NIGHT_ASKED			20		//How many of those who live nearest to night work are asked to do it instead of what they do by day.
#define LATE_RIDE_MOST		120		//Minutes for a ride that work leaves which begins early or ends late.


//////////////////////////////////////////////////////////////////////////
//
// Everybody's found the nearest work that was left, so those who came last live far from theirs.  Two whose work pays about the
// same swap, if that makes their ways to it shorter between them.  The police only do with each other.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::ShareOutWork(void)
{
	SWorkWays				sWays;
	CArrayTemplate<uint16>	auiWorkers;
	uint16					uiWho;
	uint16					uiOther;
	uint16					uiColumn;
	uint16					uiMost;
	size					uiEvery;
	size					ui;
	int32					iRound;

	auiWorkers.Init();
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if (mpcPeople->IsJob(uiWho))
		{
			auiWorkers.Add(&uiWho);
		}
	}
	MeasureWays(&sWays, &auiWorkers);
	uiEvery = auiWorkers.NumElements() / SWAP_TRIES + 1;
	for (iRound = 0; iRound < SWAP_ROUNDS; iRound++)
	{
		for (ui = 0; ui < auiWorkers.NumElements(); ui++)
		{
			uiWho = *auiWorkers.Get(ui);
			if (sWays.Get(uiWho, uiWho) < SWAP_FROM)
			{
				continue;
			}
			uiOther = FindSwap(uiWho, &auiWorkers, &sWays, (ui + (size)iRound) % uiEvery, uiEvery);
			if (uiOther != BEHAVIOUR_NONE)
			{
				SwapPosts(uiWho, uiOther);
				uiColumn = *sWays.auiWork.Get(uiWho);
				*sWays.auiWork.Get(uiWho) = *sWays.auiWork.Get(uiOther);
				*sWays.auiWork.Get(uiOther) = uiColumn;
				uiMost = *sWays.auiMost.Get(uiWho);
				*sWays.auiMost.Get(uiWho) = *sWays.auiMost.Get(uiOther);
				*sWays.auiMost.Get(uiOther) = uiMost;
			}
		}
	}
	sWays.Kill();
	auiWorkers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// On foot or by bus, from each door that any of them live behind to each that any of them work behind.  What there is of the way
// indoors is the same whoever they swap with.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::MeasureWays(SWorkWays* psDest, CArrayTemplate<uint16>* pauiWorkers)
{
	CArrayTemplate<SInt32Vec2>	asHomes;
	CArrayTemplate<SInt32Vec2>	asWork;
	uint16						uiWho;
	uint16						uiFar;
	size						ui;
	size						uiTo;
	int32						iRide;

	psDest->Init(mpcPeople->NumWhos());
	asHomes.Init();
	asWork.Init();
	for (ui = 0; ui < pauiWorkers->NumElements(); ui++)
	{
		uiWho = *pauiWorkers->Get(ui);
		*psDest->auiHome.Get(uiWho) = AddCellOnce(&asHomes, mpcPeople->GetHomeCell(uiWho));
		*psDest->auiWork.Get(uiWho) = AddCellOnce(&asWork, msParts.pcWays->GetStreetCell(mpcPeople->GetPost(mpcPeople->GetPerson(uiWho)->uiPost)->sPlace));
		*psDest->auiMost.Get(uiWho) = (uint16)(GetRideMost(&mpcPeople->GetPost(mpcPeople->GetPerson(uiWho)->uiPost)->sHours) * TICKS_IN_MINUTE / WALK_CELL_TICKS);
	}
	psDest->uiAcross = asWork.NumElements();
	for (ui = 0; ui < asHomes.NumElements(); ui++)
	{
		msParts.pcPaths->Measure(&asHomes, ui);
		for (uiTo = 0; uiTo < asWork.NumElements(); uiTo++)
		{
			uiFar = (uint16)Lesser((int32)msParts.pcPaths->GetMeasured(*asWork.Get(uiTo)), SWAP_FAR_MOST);
			psDest->auiFar.Add(&uiFar);
			iRide = mpcPeople->GetRideTicks(*asHomes.Get(ui), *asWork.Get(uiTo));
			uiFar = (uint16)((iRide != INT32_MAX) ? Lesser(iRide / WALK_CELL_TICKS, SWAP_FAR_MOST) : SWAP_FAR_MOST);
			psDest->auiRide.Add(&uiFar);
		}
	}
	asWork.Kill();
	asHomes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Its number among them.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFounding::AddCellOnce(CArrayTemplate<SInt32Vec2>* pasCells, SInt32Vec2 sCell)
{
	size	ui;

	for (ui = 0; ui < pasCells->NumElements(); ui++)
	{
		if ((pasCells->Get(ui)->x == sCell.x) && (pasCells->Get(ui)->y == sCell.y))
		{
			return (uint16)ui;
		}
	}
	pasCells->Add(&sCell);
	return (uint16)ui;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever it saves the most to swap with, of every so many of them.  BEHAVIOUR_NONE if there's nobody.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityFounding::FindSwap(uint16 uiWho, CArrayTemplate<uint16>* pauiWorkers, SWorkWays* psWays, size uiFirst, size uiEvery)
{
	SPost*	psPost;
	SPost*	psOthers;
	uint16	uiOther;
	uint16	uiBest;
	size	ui;
	int32	iWage;
	int32	iOthersWage;
	int32	iSaves;
	int32	iMost;

	psPost = mpcPeople->GetPost(mpcPeople->GetPerson(uiWho)->uiPost);
	iWage = psPost->uiWage;
	uiBest = BEHAVIOUR_NONE;
	iMost = SWAP_SAVES - 1;
	for (ui = uiFirst; ui < pauiWorkers->NumElements(); ui += uiEvery)
	{
		uiOther = *pauiWorkers->Get(ui);
		iSaves = psWays->GetSquared(uiWho, uiWho) + psWays->GetSquared(uiOther, uiOther) - psWays->GetSquared(uiWho, uiOther) - psWays->GetSquared(uiOther, uiWho);
		if (iSaves <= iMost)
		{
			continue;
		}
		psOthers = mpcPeople->GetPost(mpcPeople->GetPerson(uiOther)->uiPost);
		iOthersWage = psOthers->uiWage;
		if ((IsDressOfLaw(psPost->uiDress) == IsDressOfLaw(psOthers->uiDress)) && (abs(iWage - iOthersWage) * 10 <= Greater(iWage, iOthersWage) * SWAP_WAGES_OF_10) &&
			mpcPeople->MayTakePost(uiWho, mpcPeople->GetPerson(uiOther)->uiPost) && mpcPeople->MayTakePost(uiOther, mpcPeople->GetPerson(uiWho)->uiPost))
		{
			iMost = iSaves;
			uiBest = uiOther;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SWorkWays::Init(size uiWhos)
{
	auiHome.Init();
	auiHome.AddNum(uiWhos);
	auiWork.Init();
	auiWork.AddNum(uiWhos);
	auiMost.Init();
	auiMost.AddNum(uiWhos);
	auiFar.Init();
	auiRide.Init();
	uiAcross = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SWorkWays::Kill(void)
{
	auiRide.Kill();
	auiFar.Kill();
	auiMost.Kill();
	auiWork.Kill();
	auiHome.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// From where one of them lives to where another works, who may be the same one.  Rides are as many game cells as could be walked in the same time.
//
//////////////////////////////////////////////////////////////////////////
int32 SWorkWays::Get(uint16 uiWho, uint16 uiWorks)
{
	size	uiAt;
	uint16	uiFar;
	uint16	uiRide;

	uiAt = *auiHome.Get(uiWho) * uiAcross + *auiWork.Get(uiWorks);
	uiFar = *auiFar.Get(uiAt);
	uiRide = *auiRide.Get(uiAt);
	return ((uiRide < uiFar) && (uiRide <= *auiMost.Get(uiWorks))) ? uiRide : uiFar;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 SWorkWays::GetSquared(uint16 uiWho, uint16 uiWorks)
{
	int32	iFar;

	iFar = Get(uiWho, uiWorks);
	return iFar * iFar;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::SwapPosts(uint16 uiWho, uint16 uiOther)
{
	uint16	uiPost;
	uint16	uiOthers;

	uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
	uiOthers = mpcPeople->GetPerson(uiOther)->uiPost;
	mpcPeople->CPersonWorld::GivePost(uiOther, BEHAVIOUR_NONE);
	mpcPeople->CPersonWorld::GivePost(uiWho, uiOthers);
	mpcPeople->CPersonWorld::GivePost(uiOther, uiPost);
}


//////////////////////////////////////////////////////////////////////////
//
// Each knows one other who works where they do.  Whoever has moved up since then has left their post empty.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::AddWorkmates(CArrayTemplate<SWorkmates>* pasWorkmates)
{
	SWorkmates*	psWorkmates;
	uint16		uiWho;
	uint16		uiOther;
	size		ui;

	for (ui = 0; ui < pasWorkmates->NumElements(); ui++)
	{
		psWorkmates = pasWorkmates->Get(ui);
		uiWho = mpcPeople->GetPost(psWorkmates->uiPost)->uiWho;
		uiOther = mpcPeople->GetPost(psWorkmates->uiBefore)->uiWho;
		if ((uiWho != BEHAVIOUR_NONE) && (uiOther != BEHAVIOUR_NONE))
		{
			AddTie(uiWho, uiOther, PTI_Workmate, -20, 45, CTR_TimeTogether);
			AddTie(uiOther, uiWho, PTI_Workmate, -20, 45, CTR_TimeTogether);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// There's no bus or train to work whose hours begin or end at night, so that's for those who live near it.  Most of them will have found something by
// day, and whoever looks after them can't get there, nor to whatever else is wanted at the same place once that's filled.  So somebody who lives near it
// does it, and whoever found no work has theirs.  Then the same for work that begins so early or ends so late that there's little time for a ride.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::FillNightWork(CArrayTemplate<SCityWork>* pasWork, CArrayTemplate<SJobless>* pasSeekers)
{
	FillHardWork(pasWork, pasSeekers, 0);
	FillHardWork(pasWork, pasSeekers, LATE_RIDE_MOST);
}


//////////////////////////////////////////////////////////////////////////
//
// Work whose hours leave no more than iRideMost minutes for a ride, and what's wanted at the same place after it.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::FillHardWork(CArrayTemplate<SCityWork>* pasWork, CArrayTemplate<SJobless>* pasSeekers, int32 iRideMost)
{
	SCityWork*	psWork;
	size		ui;
	bool		bFilled;

	for (ui = 0; ui < pasWork->NumElements(); ui++)
	{
		psWork = pasWork->Get(ui);
		bFilled = (psWork->uiKind != WORK_KIND_NONE) && (GetRideMostIn(psWork) <= iRideMost);
		while (bFilled && (psWork->uiPlaces > 0) && !pasSeekers->IsEmpty())
		{
			msParts.pcPaths->Measure(GetDoorOf(psWork->uiLot));
			bFilled = FillPlace(psWork, pasSeekers) || ((GetRideMostIn(psWork) <= iRideMost) && FillByAnother(psWork, pasSeekers, iRideMost));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// By whoever of them's nearest, who's taken out of pasSeekers.  False if none of them can get there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::FillPlace(SCityWork* psWork, CArrayTemplate<SJobless>* pasSeekers)
{
	const SWorkKind*	psKind;
	uint16				uiWho;
	size				uiSeeker;

	uiSeeker = FindNearestSeeker(pasSeekers, GetDoorOf(psWork->uiLot), GetRideMostIn(psWork));
	if (uiSeeker == pasSeekers->NumElements())
	{
		return false;
	}
	psKind = GetWorkKind(psWork->uiKind);
	uiWho = pasSeekers->Get(uiSeeker)->uiWho;
	pasSeekers->RemoveAt(uiSeeker);
	mpcPeople->GivePost(uiWho, AddPostIn(psWork, (uint16)mpcPeople->Random((int16)psKind->uiWageLeast, (int16)psKind->uiWageMost)));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same as FindNearestFree by the way that they'd really go, which has been measured from sWork.
//
//////////////////////////////////////////////////////////////////////////
size CCityFounding::FindNearestSeeker(CArrayTemplate<SJobless>* pasSeekers, SInt32Vec2 sWork, int32 iRideMost)
{
	SJobless*	psSeeker;
	size		uiBest;
	size		ui;
	int32		iRide;
	int32		iFar;
	int32		iBest;

	uiBest = pasSeekers->NumElements();
	iBest = WAY_TO_POST_MOST + 1;
	for (ui = 0; ui < pasSeekers->NumElements(); ui++)
	{
		psSeeker = pasSeekers->Get(ui);
		iRide = (iRideMost > 0) ? mpcPeople->GetRideTicks(psSeeker->sHome, sWork) : INT32_MAX;
		iFar = Lesser((int32)msParts.pcPaths->GetMeasured(psSeeker->sHome), WAY_TO_POST_MOST + 1);
		iFar = (iRide <= iRideMost * TICKS_IN_MINUTE) ? Lesser(iFar, iRide / WALK_CELL_TICKS) : iFar;
		if (iFar < iBest)
		{
			iBest = iFar;
			uiBest = ui;
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// By somebody who lives near and whose own work leaves more than iRideMost minutes for a ride, if one of pasSeekers can get to that.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFounding::FillByAnother(SCityWork* psWork, CArrayTemplate<SJobless>* pasSeekers, int32 iRideMost)
{
	CArrayTemplate<uint16>	auiAsked;
	SInt32Vec2				sWork;
	uint16					uiWho;
	uint16					uiPost;
	uint16					uiOther;
	size					uiSeeker;
	size					ui;
	bool					bFilled;

	auiAsked.Init();
	FindDayWorkers(psWork, iRideMost, &auiAsked);
	bFilled = false;
	for (ui = 0; !bFilled && (ui < auiAsked.NumElements()); ui++)
	{
		uiWho = *auiAsked.Get(ui);
		uiPost = mpcPeople->GetPerson(uiWho)->uiPost;
		sWork = msParts.pcWays->GetStreetCell(mpcPeople->GetPost(uiPost)->sPlace);
		msParts.pcPaths->Measure(sWork);
		uiSeeker = FindNearestSeeker(pasSeekers, sWork, GetRideMost(&mpcPeople->GetPost(uiPost)->sHours));
		if (uiSeeker < pasSeekers->NumElements())
		{
			uiOther = pasSeekers->Get(uiSeeker)->uiWho;
			pasSeekers->RemoveAt(uiSeeker);
			mpcPeople->GivePost(uiWho, AddPostIn(psWork, mpcPeople->GetPost(uiPost)->uiWage));
			mpcPeople->GivePost(uiOther, uiPost);
			bFilled = true;
		}
	}
	auiAsked.Kill();
	return bFilled;
}


//////////////////////////////////////////////////////////////////////////
//
// The NIGHT_ASKED who live nearest, the nearest first, of those who earn about what's paid there.  The police and medics keep their own work.  The ways
// have been measured from there.
//
//////////////////////////////////////////////////////////////////////////
void CCityFounding::FindDayWorkers(SCityWork* psWork, int32 iRideMost, CArrayTemplate<uint16>* pauiDest)
{
	const SWorkKind*		psKind;
	CArrayTemplate<int32>	aiFar;		//By how many of them there are so far.
	SPost*					psPost;
	uint16					uiWho;
	size					ui;
	int32					iFar;
	int32					iWage;

	psKind = GetWorkKind(psWork->uiKind);
	aiFar.Init();
	for (uiWho = 0; uiWho < mpcPeople->NumWhos(); uiWho++)
	{
		if (!mpcPeople->IsJob(uiWho))
		{
			continue;
		}
		iFar = (int32)msParts.pcPaths->GetMeasured(mpcPeople->GetHomeCell(uiWho));
		psPost = mpcPeople->GetPost(mpcPeople->GetPerson(uiWho)->uiPost);
		iWage = Lesser(Greater((int32)psPost->uiWage, (int32)psKind->uiWageLeast), (int32)psKind->uiWageMost);
		if ((iFar < 0) || (iFar > WAY_TO_POST_MOST) || IsDressOfLaw(psPost->uiDress) || (psPost->uiDress == PDR_Medical) || (psPost->uiDress == PDR_StreetMedic) || (GetRideMost(&psPost->sHours) <= iRideMost) ||
			(abs(iWage - psPost->uiWage) * 10 > Greater(iWage, (int32)psPost->uiWage) * SWAP_WAGES_OF_10))
		{
			continue;
		}
		for (ui = aiFar.NumElements(); (ui > 0) && (*aiFar.Get(ui - 1) > iFar); ui--)
		{
		}
		if (ui < NIGHT_ASKED)
		{
			aiFar.InsertAt(&iFar, ui);
			pauiDest->InsertAt(&uiWho, ui);
		}
		if (aiFar.NumElements() > NIGHT_ASKED)
		{
			aiFar.RemoveTail();
			pauiDest->RemoveTail();
		}
	}
	aiFar.Kill();
}
