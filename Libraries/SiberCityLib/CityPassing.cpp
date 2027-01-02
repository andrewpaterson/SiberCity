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
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Numbers.h"
#include "CityPassing.h"
#include "TableRows.h"
#include "CityTraffic.h"
#include "CityUnits.h"
#include "CityWalkers.h"
#include "SavedItems.h"


#define PASS_BUCKET_WIDE	3072	//WALK_UNITS: as far as two who walk towards each other see.
#define PASS_HIGH			256		//Two aren't in each other's way if one's this much higher,
#define PASS_STOREY			(LEVELS_IN_STOREY * PATTERN_SIZE * WALK_UNITS)	//and don't see each other if it's a storey.
#define PASS_ONE_PLACE		(WALK_UNITS / 2)	//Two who are so near stand in one place.
#define PASS_ASIDE_PART		8		//They go aside by one of so many parts of their pace,
#define PASS_ASIDE_STOOD	2		//or of so many if they've stopped to let somebody by.
#define PASS_COST_KEEP		1		//For each unit from where they'd keep,
#define PASS_COST_CHANGE	1		//and from where they've already said they'll be.
#define PASS_COST_EASE		160		//For each part of their pace that's lost: they'd sooner overtake than walk behind someone slower.
#define PASS_COST_NEAR		8		//For each unit that two are too near by,
#define PASS_COST_TOUCH		3000	//and if they'd be nearer than brushing by.
#define PASS_SOON			3		//How many samples ahead they'd stop for somebody who comes towards them or across,
#define PASS_SOON_BEHIND	1		//and to come up behind somebody or before one who stands.
#define PASS_LATER_PART		7		//What a meeting after that costs: one of so many parts.
#define PASS_SQUEEZE_TICKS	30
#define PASS_SLACK			4		//Of how near anybody gets, for where a step ends.
#define PASS_ROUND_MOST		12		//How many may be held up each by the next, and the last by the first, for that to be found out.
#define PASS_IN_HEAP		24		//Two are in one place if they're so much nearer than anybody gets.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void SPassing::Init(void)
{
	iKeep = PASS_LANE_KEPT;
	memset(auiNear, 0, sizeof(auiNear));
	Clear();
}


//////////////////////////////////////////////////////////////////////////
//
// They're on their line, with nobody in their way.
//
//////////////////////////////////////////////////////////////////////////
void SPassing::Clear(void)
{
	sAside.Init(0, 0);
	iLane = iKeep;
	uiHeldBy = PASS_NONE;
	uiHeld = 0;
	uiBackTo = 0;
	uiState = PS_None;
	uiLeft = 0;
	uiFor = PASS_NONE;
	uiEase = PASS_EASE_WHOLE;
	uiEaseTo = PASS_EASE_WHOLE;
	uiSqueeze = 0;
	uiSideways = 0;
	uiShoulder = 0;
	uiRoadside = RO_None;
	uiRoadFor = 0;
	uiRoadBy = VK_Max;
	bRoadRuns = false;
	bMisjudges = false;
	uiShoved = 0;
	uiStuck = 0;
	sShove.Init(0, 0);
	iDown = 0;
	bCrowd = false;
	uiNear = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// They don't stand before anybody any more, go back or wait aside, and haven't been held up.
//
//////////////////////////////////////////////////////////////////////////
void SPassing::EndMeeting(void)
{
	uiState = PS_None;
	uiHeld = 0;
	uiStuck = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether they let others nearer than they'd like.
//
//////////////////////////////////////////////////////////////////////////
bool SPassing::IsClose(void) const { return bCrowd || (uiSideways > 0); }


//////////////////////////////////////////////////////////////////////////
//
// How long it is, near enough, without a root.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetLong(int32 iX, int32 iY)
{
	int32	iMore;
	int32	iLess;

	iMore = Greater(abs(iX), abs(iY));
	iLess = Lesser(abs(iX), abs(iY));
	return Greater(iMore, (iMore * 7 + iLess * 4) / 8);
}


//////////////////////////////////////////////////////////////////////////
//
// The bigger of how far apart they are along x and along y, whatever their heights.
//
//////////////////////////////////////////////////////////////////////////
int32 GetWalkFar(SInt32Vec3 sOne, SInt32Vec3 sOther) { return GetLongerWay(GetFlat(sOne), GetFlat(sOther)); }


//////////////////////////////////////////////////////////////////////////
//
// How far apart two are, or no end of it if one's over the other's head.
//
//////////////////////////////////////////////////////////////////////////
int32 GetPassFar(SInt32Vec3 sOne, SInt32Vec3 sOther)
{
	return (abs(sOne.z - sOther.z) < PASS_HIGH) ? GetLong(sOne.x - sOther.x, sOne.y - sOther.y) : INT32_MAX;
}


//////////////////////////////////////////////////////////////////////////
//
// To the left of the line from one place to another, 256 long, and how far it is to iLane that way.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetPassLeft(SInt32Vec3 sFrom, SInt32Vec3 sTo)
{
	int32	iLong;

	iLong = Greater(GetLong(sTo.x - sFrom.x, sTo.y - sFrom.y), 1);
	return SInt32Vec2((sTo.y - sFrom.y) * 256 / iLong, (sFrom.x - sTo.x) * 256 / iLong);
}
SInt32Vec2 GetPassOffset(SInt32Vec2 sLeft, int32 iLane) { return SInt32Vec2(sLeft.x * iLane / 256, sLeft.y * iLane / 256); }
SInt32Vec3 GetPassBeside(SInt32Vec3 sPlace, SInt32Vec2 sLeft, int32 iLane) { return SInt32Vec3(sPlace.x + sLeft.x * iLane / 256, sPlace.y + sLeft.y * iLane / 256, sPlace.z); }


//////////////////////////////////////////////////////////////////////////
//
// How much of sAside is to the left.
//
//////////////////////////////////////////////////////////////////////////
int32 GetPassLane(SInt32Vec2 sAside, SInt32Vec2 sLeft)
{
	return (sAside.x * sLeft.x + sAside.y * sLeft.y) / 256;
}


//////////////////////////////////////////////////////////////////////////
//
// How far to the left of the line a lane is where there's so much room to each side.  Lanes are from the middle of that, as
// a way round furniture or along a wall has all its room to one side.
//
//////////////////////////////////////////////////////////////////////////
int32 GetPassAside(int32 iLane, int32 iLeft, int32 iRight)
{
	return Lesser(Greater((iLeft - iRight) / 2 + iLane, -iRight), iLeft);
}


//////////////////////////////////////////////////////////////////////////
//
// The lanes that those who wait at a kerb stand in, from the one that's furthest to the right.
//
//////////////////////////////////////////////////////////////////////////
int32 GetPassQueueLane(int32 iLane) { return (2 * iLane - (PASS_QUEUE_WIDE - 1)) * PASS_QUEUE_LANE / 2; }


//////////////////////////////////////////////////////////////////////////
//
// How far aside they go in a tick.
//
//////////////////////////////////////////////////////////////////////////
int32 GetPassOver(int32 iPace, bool bStands)
{
	return Greater(iPace / (bStands ? PASS_ASIDE_STOOD : PASS_ASIDE_PART), 1);
}


//////////////////////////////////////////////////////////////////////////
//
// How far to the left of the line they're to be: in the road if that's where they walk and there's room, or else as far as a lane is.
//
//////////////////////////////////////////////////////////////////////////
int32 GetPassTo(SPassing* psPassing, int32 iLane, int32 iLeft, int32 iRight, int32 iRoad)
{
	return ((psPassing->uiRoadside == RO_Out) && (iRoad != 0) && (iRoad != PASS_ROAD_UNKNOWN)) ? iRoad : GetPassAside(iLane, iLeft, iRight);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPassing::Init(void)
{
	masPassed.Init();
	mauiIndex.Init();
	memset(mauiBuckets, 0xff, sizeof(mauiBuckets));
	muiSqueezes = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPassing::Kill(void)
{
	mauiIndex.Kill();
	masPassed.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityPassing::Write(CFileWriter* pcFile)
{
	SPassed*	psPassed;
	size		ui;

	ReturnOnFalse(pcFile->WriteInt32((uint32)muiSqueezes));
	ReturnOnFalse(pcFile->WriteData(mauiBuckets, sizeof(mauiBuckets)));
	ReturnOnFalse(pcFile->WriteInt32((uint32)masPassed.NumElements()));
	for (ui = 0; ui < masPassed.NumElements(); ui++)
	{
		psPassed = masPassed.Get(ui);
		ReturnOnFalse(WriteItem<SPassedAt>(pcFile, psPassed));
		ReturnOnFalse(pcFile->WriteBool(psPassed->psPassing != NULL));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityPassing::Read(CFileReader* pcFile, CCityWalkers* pcWalkers)
{
	SPassed*	psPassed;
	uint32		uiSqueezes;
	uint32		uiPassed;
	uint32		ui;
	bool		bWalks;

	Begin();
	ReturnOnFalse(pcFile->ReadInt32(&uiSqueezes));
	muiSqueezes = uiSqueezes;
	ReturnOnFalse(pcFile->ReadData(mauiBuckets, sizeof(mauiBuckets)));
	ReturnOnFalse(pcFile->ReadInt32(&uiPassed));
	for (ui = 0; ui < uiPassed; ui++)
	{
		psPassed = masPassed.Add();
		ReturnOnFalse(ReadItem<SPassedAt>(pcFile, psPassed));
		ReturnOnFalse(pcFile->ReadBool(&bWalks));
		psPassed->psPassing = bWalks ? &pcWalkers->Get(psPassed->uiWho)->sPassing : NULL;
		*mauiIndex.Get(psPassed->uiWho) = (uint16)ui;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPassing::Make(size uiPeople)
{
	uint16	uiNone;
	size	ui;

	Kill();
	Init();
	uiNone = PASS_NONE;
	for (ui = 0; ui < uiPeople; ui++)
	{
		mauiIndex.Add(&uiNone);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
SPassed* CCityPassing::Get(uint16 uiWho) { return (*mauiIndex.Get(uiWho) != PASS_NONE) ? masPassed.Get(*mauiIndex.Get(uiWho)) : NULL; }
size CCityPassing::Num(void) const { return masPassed.NumElements(); }
SPassed* CCityPassing::GetPassed(size ui) { return masPassed.Get(ui); }
bool CCityPassing::IsWalker(uint16 uiWho) { return (Get(uiWho) != NULL) && (Get(uiWho)->psPassing != NULL); }
size CCityPassing::NumSqueezes(void) const { return muiSqueezes; }
size CCityPassing::GetBucket(int32 iX, int32 iY) const { return (size)((uint32)(iX * 31 + iY) % PASS_BUCKETS); }


//////////////////////////////////////////////////////////////////////////
//
// Nobody's there until they're added again.
//
//////////////////////////////////////////////////////////////////////////
void CCityPassing::Begin(void)
{
	size	ui;

	for (ui = 0; ui < masPassed.NumElements(); ui++)
	{
		*mauiIndex.Get(masPassed.Get(ui)->uiWho) = PASS_NONE;
	}
	masPassed.ReInit();
	memset(mauiBuckets, 0xff, sizeof(mauiBuckets));
}


//////////////////////////////////////////////////////////////////////////
//
// Someone who stands still has no psPassing.
//
//////////////////////////////////////////////////////////////////////////
SPassed* CCityPassing::Add(uint16 uiWho, SPassing* psPassing, SInt32Vec3 sPlace, int32 iPace)
{
	SPassed*	psPassed;
	uint16*		puiBucket;
	int32		i;

	psPassed = masPassed.Add();
	psPassed->sPlace = sPlace;
	psPassed->sGoal = sPlace;
	psPassed->psPassing = psPassing;
	psPassed->iPace = iPace;
	psPassed->uiWho = uiWho;
	psPassed->uiBeside = PASS_NONE;
	psPassed->bRunning = false;
	psPassed->bWaits = false;
	psPassed->bOnStair = false;
	psPassed->bToKerb = false;
	psPassed->sKerb.Init(0, 0);
	psPassed->bEnds = false;
	psPassed->uiSpare = 0;
	for (i = 0; i <= PASS_SAMPLES; i++)
	{
		psPassed->asAt[i].sPlace = sPlace;
		psPassed->asAt[i].sLeft.Init(0, 0);
		psPassed->asAt[i].iLeft = 0;
		psPassed->asAt[i].iRight = 0;
		psPassed->asAt[i].iRoad = 0;
		psPassed->asAt[i].iSpare = 0;
	}
	puiBucket = &mauiBuckets[GetBucket(sPlace.x / PASS_BUCKET_WIDE, sPlace.y / PASS_BUCKET_WIDE)];
	psPassed->uiNext = *puiBucket;
	*puiBucket = (uint16)(masPassed.NumElements() - 1);
	*mauiIndex.Get(uiWho) = *puiBucket;
	return psPassed;
}


//////////////////////////////////////////////////////////////////////////
//
// Where their line takes them, from sLine by way of the places from uiRoom on.
//
//////////////////////////////////////////////////////////////////////////
void CCityPassing::FindAhead(SPassed* psPassed, SInt32Vec3 sLine, CArrayTemplate<SWayRoom>* pasRoom, size uiRoom)
{
	SPassAt*	psAt;
	SWayRoom*	psRoom;
	SInt32Vec3	sTo;
	SInt32Vec2	sLeft;
	int32		iGo;
	int32		iFar;
	int32		i;

	sLeft.Init(0, 0);
	for (i = 0; i <= PASS_SAMPLES; i++)
	{
		iGo = (i == 0) ? 0 : psPassed->iPace * PASS_SAMPLE_TICKS;
		for (; uiRoom < pasRoom->NumElements(); uiRoom++)
		{
			sTo = pasRoom->Get(uiRoom)->sPlace;
			iFar = GetWalkFar(sTo, sLine);
			if (iFar > 0)
			{
				sLeft = GetPassLeft(sLine, sTo);
			}
			if (iFar > iGo)
			{
				sLine.Init(sLine.x + (sTo.x - sLine.x) * iGo / iFar, sLine.y + (sTo.y - sLine.y) * iGo / iFar, sLine.z + (sTo.z - sLine.z) * iGo / iFar);
				break;
			}
			sLine = sTo;
			iGo -= iFar;
		}
		psRoom = (uiRoom < pasRoom->NumElements()) ? pasRoom->Get(uiRoom) : NULL;
		psAt = &psPassed->asAt[i];
		psAt->sPlace = sLine;
		psAt->sLeft = sLeft;
		psAt->iLeft = (psRoom != NULL) ? psRoom->iLeft : (int16)0;
		psAt->iRight = (psRoom != NULL) ? psRoom->iRight : (int16)0;
		psAt->iRoad = ((psRoom != NULL) && (psRoom->iRoad != PASS_ROAD_UNKNOWN)) ? psRoom->iRoad : (int16)0;
	}
	psPassed->sGoal = sLine;
}


//////////////////////////////////////////////////////////////////////////
//
// They're there now.  They stay in the bucket that they were in when they were added, which is near enough.
//
//////////////////////////////////////////////////////////////////////////
void CCityPassing::Move(uint16 uiWho, SInt32Vec3 sPlace)
{
	SPassed*	psPassed;

	psPassed = Get(uiWho);
	if (psPassed != NULL)
	{
		psPassed->sPlace = sPlace;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody looks ahead.  Those who run do it last, so it's the others who make way for them.
//
//////////////////////////////////////////////////////////////////////////
void CCityPassing::Look(void)
{
	SPassed*	psPassed;
	size		ui;
	int32		iRunning;

	for (iRunning = 0; iRunning < 2; iRunning++)
	{
		for (ui = 0; ui < masPassed.NumElements(); ui++)
		{
			psPassed = masPassed.Get(ui);
			if ((psPassed->psPassing != NULL) && (psPassed->bRunning == (iRunning == 1)))
			{
				LookFrom(psPassed);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether two go the same way more or less, whether they'll wait at the same kerb, and whether either of them lets the other near.
// Those who wait together don't, however many they are: there's all the pavement behind them.  Two who are both on a stair do.
//
//////////////////////////////////////////////////////////////////////////
static bool IsSameWay(SPassed* psOne, SPassed* psOther) { return psOne->asAt[0].sLeft.x * psOther->asAt[0].sLeft.x + psOne->asAt[0].sLeft.y * psOther->asAt[0].sLeft.y > 0; }
static bool IsSameKerb(SPassed* psOne, SPassed* psOther) { return psOne->bToKerb && psOther->bToKerb && (GetLongerWay(psOne->sKerb, psOther->sKerb) <= 1); }
static bool IsEitherClose(SPassed* psWalks, SPassed* psOther)
{
	return !IsSameKerb(psWalks, psOther) && ((psWalks->bOnStair && psOther->bOnStair) || psWalks->psPassing->IsClose() || ((psOther->psPassing != NULL) && psOther->psPassing->IsClose()));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone's anything to them.  Whoever comes up from behind goes round by themselves, unless they run.  If somebody
// stands at the very place that they're going to there's nowhere else for them to go.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPassing::IsMinded(SPassed* psMe, SPassed* psOther)
{
	SInt32Vec2	sLeft;
	bool		bOther;		//They don't go the same way.
	bool		bAhead;

	if ((psOther == psMe) || (psOther->uiBeside == psMe->uiWho) || (abs(psMe->sPlace.z - psOther->sPlace.z) >= PASS_STOREY))
	{
		return false;
	}
	if (psOther->psPassing == NULL)
	{
		return !psMe->bEnds || (GetPassFar(psMe->sGoal, psOther->sPlace) >= PASS_BODY);
	}
	sLeft = psMe->asAt[0].sLeft;
	bOther = !IsSameWay(psMe, psOther);
	bAhead = (psOther->sPlace.y - psMe->sPlace.y) * sLeft.x - (psOther->sPlace.x - psMe->sPlace.x) * sLeft.y > 0;
	return bOther || bAhead || psOther->bRunning;
}


//////////////////////////////////////////////////////////////////////////
//
// The nearest of those who are minded.
//
//////////////////////////////////////////////////////////////////////////
void CCityPassing::FindNear(SPassed* psMe, SPassNear* psDest)
{
	SPassed*	psOther;
	size		auiSeen[9];
	size		uiSeen;
	size		uiBucket;
	size		uiNear;
	size		ui;
	int32		aiFar[PASS_NEAR];
	int32		iFar;
	int32		x;
	int32		y;
	uint16		uiIndex;
	bool		bSeen;

	uiNear = 0;
	uiSeen = 0;
	for (y = -1; y <= 1; y++)
	{
		for (x = -1; x <= 1; x++)
		{
			uiBucket = GetBucket(psMe->sPlace.x / PASS_BUCKET_WIDE + x, psMe->sPlace.y / PASS_BUCKET_WIDE + y);
			bSeen = false;
			for (ui = 0; ui < uiSeen; ui++)
			{
				bSeen = bSeen || (auiSeen[ui] == uiBucket);
			}
			if (bSeen)
			{
				continue;
			}
			auiSeen[uiSeen++] = uiBucket;
			for (uiIndex = mauiBuckets[uiBucket]; uiIndex != PASS_NONE; uiIndex = psOther->uiNext)
			{
				psOther = masPassed.Get(uiIndex);
				iFar = GetLong(psOther->sPlace.x - psMe->sPlace.x, psOther->sPlace.y - psMe->sPlace.y);
				if ((iFar > PASS_BUCKET_WIDE) || ((uiNear == PASS_NEAR) && (iFar >= aiFar[uiNear - 1])) || !IsMinded(psMe, psOther))
				{
					continue;
				}
				uiNear = (uiNear < PASS_NEAR) ? uiNear + 1 : uiNear;
				for (ui = uiNear - 1; (ui > 0) && (aiFar[ui - 1] > iFar); ui--)
				{
					aiFar[ui] = aiFar[ui - 1];
					psDest->apsNear[ui] = psDest->apsNear[ui - 1];
				}
				aiFar[ui] = iFar;
				psDest->apsNear[ui] = psOther;
			}
		}
	}
	psDest->uiNear = uiNear;
}


//////////////////////////////////////////////////////////////////////////
//
// Where they'd be at each time ahead if they went over to a lane at a part of their pace.
//
//////////////////////////////////////////////////////////////////////////
void CCityPassing::FindPlaces(SPassed* psPassed, int32 iLane, int32 iEase, SInt32Vec3* asDest)
{
	SPassAt*	psAt;
	SPassAt*	psTo;
	int32		iNow;
	int32		iAside;
	int32		iAt;
	int32		iPart;
	int32		iOver;
	int32		i;

	asDest[0] = psPassed->sPlace;
	if ((psPassed->psPassing == NULL) || psPassed->bWaits)
	{
		for (i = 1; i <= PASS_SAMPLES; i++)
		{
			asDest[i] = psPassed->sPlace;
		}
		return;
	}
	iNow = GetPassLane(psPassed->psPassing->sAside, psPassed->asAt[0].sLeft);
	iOver = GetPassOver(psPassed->iPace, (iEase == 0) || (psPassed->psPassing->uiRoadside != RO_None)) * PASS_SAMPLE_TICKS;
	for (i = 1; i <= PASS_SAMPLES; i++)
	{
		iAt = i * iEase / PASS_EASE_WHOLE;
		iPart = i * iEase % PASS_EASE_WHOLE;
		psAt = &psPassed->asAt[iAt];
		psTo = &psPassed->asAt[Lesser(iAt + 1, PASS_SAMPLES)];
		iAside = GetPassTo(psPassed->psPassing, iLane, psAt->iLeft, psAt->iRight, psAt->iRoad);
		iNow = (iNow < iAside) ? Lesser(iNow + iOver, iAside) : Greater(iNow - iOver, iAside);
		iAside = (psPassed->psPassing->uiRoadside == RO_None) ? Lesser(Greater(iNow, -psAt->iRight), psAt->iLeft) : iNow;
		asDest[i].Init(psAt->sPlace.x + (psTo->sPlace.x - psAt->sPlace.x) * iPart / PASS_EASE_WHOLE + psAt->sLeft.x * iAside / 256,
			psAt->sPlace.y + (psTo->sPlace.y - psAt->sPlace.y) * iPart / PASS_EASE_WHOLE + psAt->sLeft.y * iAside / 256, psAt->sPlace.z);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What two cost by how near they get.  0 if they never touch, or only draw apart.  What's some way off is worth moving over for
// but not stopping for, as it may have gone by then: piLater is made as much as that if it was less.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityPassing::GetMeeting(SInt32Vec3* asMe, SInt32Vec3* asOther, bool bClose, bool bQueue, int32 iSoon, int32* piLater)
{
	int32	iBody;
	int32	iBrush;
	int32	iNearest;
	int32	iX;
	int32	iY;
	int32	iByX;
	int32	iByY;
	int32	iLong;
	int32	iPart;
	int32	iFar;
	int32	iHigh;
	int32	iFirst;
	int32	iCost;
	int32	iWorst;
	int32	i;

	iBody = bClose ? PASS_BODY_CLOSE : (bQueue ? PASS_QUEUE : PASS_BODY);
	iBrush = bClose ? PASS_BRUSH_CLOSE : PASS_BRUSH;
	iNearest = (bClose ? PASS_NEAREST_CLOSE : PASS_NEAREST) + PASS_SLACK;
	iWorst = 0;
	iFirst = GetLong(asMe[0].x - asOther[0].x, asMe[0].y - asOther[0].y);
	for (i = 0; i < PASS_SAMPLES; i++)
	{
		iX = asMe[i].x - asOther[i].x;
		iY = asMe[i].y - asOther[i].y;
		iByX = asMe[i + 1].x - asOther[i + 1].x - iX;
		iByY = asMe[i + 1].y - asOther[i + 1].y - iY;
		if ((abs(iX) >= iBody + abs(iByX)) || (abs(iY) >= iBody + abs(iByY)))
		{
			continue;
		}
		iLong = (iByX * iByX + iByY * iByY) / 16;
		iPart = (iLong > 0) ? Lesser(Greater(-(iX * iByX + iY * iByY) / iLong, 0), 16) : 0;
		iFar = GetLong(iX + iByX * iPart / 16, iY + iByY * iPart / 16);
		iHigh = ((asMe[i].z - asOther[i].z) * (16 - iPart) + (asMe[i + 1].z - asOther[i + 1].z) * iPart) / 16;
		if (abs(iHigh) >= PASS_HIGH)
		{
			continue;
		}
		if ((iFar >= iBody) || ((iFar + 8 >= iFirst) && ((iFar >= iNearest) || (iFirst < iNearest - PASS_IN_HEAP) || (iFar >= iFirst))))
		{
			continue;
		}
		iCost = (iBody - iFar) * PASS_COST_NEAR + ((iFar < iBrush) ? PASS_COST_TOUCH : 0);
		if (i < iSoon)
		{
			iWorst = Greater(iWorst, iCost);
		}
		else
		{
			*piLater = Greater(*piLater, iCost * (2 * PASS_SAMPLES - i) / (2 * PASS_SAMPLES * PASS_LATER_PART));
		}
	}
	return iWorst;
}


//////////////////////////////////////////////////////////////////////////
//
// What meeting everybody who's near would cost, and whom they'd be in the way of the most: that's not asked if puiWorst is NULL.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityPassing::GetCost(SPassed* psMe, int32 iLane, int32 iEase, SPassNear* psNear, uint16* puiWorst)
{
	SInt32Vec3	asMe[PASS_SAMPLES + 1];
	int32		iCost;
	int32		iMeeting;
	int32		iLater;
	int32		iWasLater;
	int32		iWorst;
	uint16		uiWorst;
	size		ui;

	FindPlaces(psMe, iLane, iEase, asMe);
	iCost = 0;
	iLater = 0;
	iWorst = 0;
	uiWorst = PASS_NONE;
	for (ui = 0; ui < psNear->uiNear; ui++)
	{
		iWasLater = iLater;
		iMeeting = GetMeeting(asMe, psNear->aasPlaces[ui], IsEitherClose(psMe, psNear->apsNear[ui]) || psMe->bOnStair || psNear->apsNear[ui]->bOnStair, IsSameKerb(psMe, psNear->apsNear[ui]), GetSoon(psMe, psNear->apsNear[ui]), &iLater);
		iCost += iMeeting;
		iMeeting = ((iMeeting == 0) && (iLater > iWasLater)) ? iLater : iMeeting;
		if (iMeeting > iWorst)
		{
			iWorst = iMeeting;
			uiWorst = psNear->apsNear[ui]->uiWho;
		}
	}
	if (puiWorst != NULL)
	{
		*puiWorst = uiWorst;
	}
	return iCost + iLater;
}


//////////////////////////////////////////////////////////////////////////
//
// For how many samples ahead they'd slow down for someone.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityPassing::GetSoon(SPassed* psMe, SPassed* psOther)
{
	if ((psOther->psPassing == NULL) || psOther->bWaits || (psOther->psPassing->uiEaseTo == 0))
	{
		return PASS_SOON_BEHIND;
	}
	return IsSameWay(psMe, psOther) ? PASS_SOON_BEHIND : PASS_SOON;
}


//////////////////////////////////////////////////////////////////////////
//
// Settles where to the side of their line they'll be and how fast they'll go.  Most of the time nobody's in their way, and they
// keep to where they'd rather be.
//
//////////////////////////////////////////////////////////////////////////
void CCityPassing::LookFrom(SPassed* psMe)
{
	static const int32	aiEases[] = {8, 7, 6, 4, 2, 0};
	SPassNear			sNear;
	SPassing*			psPassing;
	SPassing*			psTheirs;
	size				ui;
	int32				iKeep;
	int32				iLane;
	int32				iMost;
	int32				iEaseCost;
	int32				iCost;
	int32				iBest;
	int32				iBestLane;
	uint16				uiInWay;

	psPassing = psMe->psPassing;
	FindNear(psMe, &sNear);
	psPassing->uiNear = (uint8)sNear.uiNear;
	psPassing->bCrowd = (sNear.uiNear >= PASS_CROWD) && (GetPassFar(psMe->sPlace, sNear.apsNear[PASS_CROWD - 1]->sPlace) < PASS_CROWD_FAR);
	iKeep = psPassing->bCrowd ? PASS_LANE_KEPT : psPassing->iKeep;		//In a crowd nobody strays,
	iKeep = psMe->bToKerb ? GetPassQueueLane(psMe->uiWho % PASS_QUEUE_WIDE) : iKeep;		//but they spread out to wait.
	iMost = psMe->bToKerb ? GetPassQueueLane(PASS_QUEUE_WIDE - 1) : PASS_LANE_MOST;
	for (ui = 0; ui < sNear.uiNear; ui++)
	{
		psPassing->auiNear[ui] = sNear.apsNear[ui]->uiWho;
		psTheirs = sNear.apsNear[ui]->psPassing;
		FindPlaces(sNear.apsNear[ui], (psTheirs != NULL) ? psTheirs->iLane : 0, (psTheirs != NULL) ? psTheirs->uiEaseTo : 0, sNear.aasPlaces[ui]);
	}
	if (psPassing->uiState != PS_None)
	{
		return;
	}
	if (psMe->bWaits || (GetCost(psMe, iKeep, PASS_EASE_WHOLE, &sNear, &uiInWay) == 0))
	{
		psPassing->iLane = psMe->bWaits ? psPassing->iLane : (int16)iKeep;
		psPassing->uiEaseTo = PASS_EASE_WHOLE;
		psPassing->uiHeldBy = PASS_NONE;
		return;
	}

	iBest = INT32_MAX;
	iBestLane = psPassing->iLane;
	for (ui = 0; ui < NUM_ROWS(aiEases); ui++)
	{
		iEaseCost = (PASS_EASE_WHOLE - aiEases[ui]) * PASS_COST_EASE;
		for (iLane = -iMost; (iLane <= iMost) && (iEaseCost < iBest); iLane += PASS_LANE_STEP)
		{
			if ((psPassing->uiRoadside == RO_Out) && (iLane != 0))
			{
				continue;		//There's only room for one there.
			}
			iCost = iEaseCost + abs(iLane - iKeep) * PASS_COST_KEEP + abs(iLane - psPassing->iLane) * PASS_COST_CHANGE;
			iCost += (iCost < iBest) ? GetCost(psMe, iLane, aiEases[ui], &sNear, NULL) : 0;
			if (iCost < iBest)
			{
				iBest = iCost;
				iBestLane = iLane;
				psPassing->uiEaseTo = (uint8)aiEases[ui];
			}
		}
	}
	psPassing->iLane = (int16)iBestLane;
	psPassing->uiHeldBy = (psPassing->uiEaseTo < PASS_EASE_WHOLE) ? uiInWay : (uint16)PASS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// False if they'd be nearer to somebody than two can brush by, and nearer than they are.  Those who are in one place already, as
// they began there, walk out of it whichever way they're going.  Nobody squeezes by those who wait at the kerb that they're going to.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPassing::CanMove(uint16 uiWho, SInt32Vec3 sTo, uint16* puiBy)
{
	SPassed*	psMe;
	SPassed*	psOther;
	size		ui;
	int32		iFar;
	int32		iNow;
	int32		iNearest;
	bool		bQueue;

	*puiBy = PASS_NONE;
	psMe = Get(uiWho);
	if (!IsWalker(uiWho) || ((psMe->psPassing->uiSqueeze > 0) && !psMe->bToKerb))
	{
		return true;
	}
	for (ui = 0; ui < psMe->psPassing->uiNear; ui++)
	{
		psOther = Get(psMe->psPassing->auiNear[ui]);
		if (psOther != NULL)
		{
			iFar = GetPassFar(sTo, psOther->sPlace);
			iNow = GetPassFar(psMe->sPlace, psOther->sPlace);
			bQueue = IsSameKerb(psMe, psOther);
			iNearest = IsEitherClose(psMe, psOther) ? PASS_NEAREST_CLOSE : (bQueue ? PASS_QUEUE : PASS_NEAREST);
			if ((bQueue || (psMe->psPassing->uiSqueeze == 0)) && (iFar < iNearest) && (iFar < iNow) && (iNow >= (bQueue ? PASS_NEAREST_CLOSE : iNearest) - PASS_IN_HEAP))
			{
				*puiBy = psOther->uiWho;
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whom they're blocked by, if following who's held up by whom leads back to them: nobody in that round will move by themselves.
// PASS_NONE if somebody will.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityPassing::FindBlocker(uint16 uiWho)
{
	SPassed*	psPassed;
	uint16		uiBy;
	int32		i;

	uiBy = uiWho;
	for (i = 0; i < PASS_ROUND_MOST; i++)
	{
		psPassed = Get(uiBy);
		if (!IsWalker(uiBy) || (psPassed->psPassing->uiHeld == 0) || psPassed->bWaits)
		{
			return PASS_NONE;
		}
		uiBy = psPassed->psPassing->uiHeldBy;
		if (uiBy == uiWho)
		{
			return Get(uiWho)->psPassing->uiHeldBy;
		}
		if (uiBy == PASS_NONE)
		{
			return PASS_NONE;
		}
	}
	return PASS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody's held up by another only because they'll both have to wait at the kerb ahead.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPassing::IsInQueue(uint16 uiWho, uint16 uiOther) { return (uiOther != PASS_NONE) && IsWalker(uiWho) && IsWalker(uiOther) && IsSameKerb(Get(uiWho), Get(uiOther)); }


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody that they mind is as near as that and comes the other way.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPassing::IsMetClose(uint16 uiWho, int32 iFar)
{
	SPassed*	psMe;
	SPassed*	psOther;
	size		ui;

	psMe = Get(uiWho);
	for (ui = 0; IsWalker(uiWho) && (ui < psMe->psPassing->uiNear); ui++)
	{
		psOther = Get(psMe->psPassing->auiNear[ui]);
		if ((psOther != NULL) && (psOther->psPassing != NULL) && !IsSameWay(psMe, psOther) && (GetPassFar(psMe->sPlace, psOther->sPlace) < iFar))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether somebody who's on their way will get by someone who stands there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPassing::IsClearOf(SInt32Vec3 sPlace, uint16 uiOther)
{
	SInt32Vec3	asPlaces[PASS_SAMPLES + 1];
	SPassed*	psOther;
	int32		i;

	psOther = Get(uiOther);
	if (!IsWalker(uiOther))
	{
		return true;
	}
	FindPlaces(psOther, 0, PASS_EASE_WHOLE, asPlaces);
	for (i = 0; i <= PASS_SAMPLES; i++)
	{
		if (GetPassFar(sPlace, asPlaces[i]) < PASS_BRUSH)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's nobody as near as that to a place.
//
//////////////////////////////////////////////////////////////////////////
bool CCityPassing::IsRoomAt(SInt32Vec3 sPlace, int32 iNearest)
{
	size	ui;

	for (ui = 0; ui < masPassed.NumElements(); ui++)
	{
		if (GetPassFar(masPassed.Get(ui)->sPlace, sPlace) < iNearest)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Who stands at that very place, or PASS_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityPassing::FindStander(SInt32Vec3 sPlace)
{
	SPassed*	psOther;
	uint16		uiIndex;

	for (uiIndex = mauiBuckets[GetBucket(sPlace.x / PASS_BUCKET_WIDE, sPlace.y / PASS_BUCKET_WIDE)]; uiIndex != PASS_NONE; uiIndex = psOther->uiNext)
	{
		psOther = masPassed.Get(uiIndex);
		if ((psOther->psPassing == NULL) && (psOther->uiBeside == PASS_NONE) && (GetPassFar(psOther->sPlace, sPlace) < PASS_ONE_PLACE))
		{
			return psOther->uiWho;
		}
	}
	return PASS_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// They push by whoever's there, which is counted but in a crowd, where that's to be expected.
//
//////////////////////////////////////////////////////////////////////////
void CCityPassing::Squeeze(SPassing* psPassing)
{
	Push(psPassing);
	muiSqueezes += psPassing->bCrowd ? 0 : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// They get by, whoever's there.
//
//////////////////////////////////////////////////////////////////////////
void CCityPassing::Push(SPassing* psPassing)
{
	psPassing->uiSqueeze = PASS_SQUEEZE_TICKS;
	psPassing->uiHeld = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How many of those they mind are in front of them on the pavement, no further off than iFar nor than iWide from their line.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityPassing::CountAhead(uint16 uiWho, int32 iFar, int32 iWide)
{
	SPassed*	psMe;
	SPassed*	psOther;
	SInt32Vec2	sLeft;
	size		ui;
	int32		iAhead;
	int32		iCount;
	int32		iX;
	int32		iY;

	psMe = Get(uiWho);
	sLeft = psMe->asAt[0].sLeft;
	iCount = 0;
	for (ui = 0; ui < psMe->psPassing->uiNear; ui++)
	{
		psOther = Get(psMe->psPassing->auiNear[ui]);
		if ((psOther == NULL) || ((psOther->psPassing != NULL) && (psOther->psPassing->uiRoadside == RO_Out)))
		{
			continue;
		}
		iX = psOther->sPlace.x - psMe->sPlace.x + psMe->psPassing->sAside.x;
		iY = psOther->sPlace.y - psMe->sPlace.y + psMe->psPassing->sAside.y;
		iAhead = (iY * sLeft.x - iX * sLeft.y) / 256;
		iCount += ((iAhead > 0) && (iAhead <= iFar) && (abs(iX * sLeft.x + iY * sLeft.y) / 256 <= iWide)) ? 1 : 0;
	}
	return iCount;
}


//////////////////////////////////////////////////////////////////////////
//
// How many walk in the road within so far of a place.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityPassing::CountInRoad(SInt32Vec3 sPlace, int32 iFar)
{
	SPassed*	psPassed;
	size		ui;
	int32		iCount;

	iCount = 0;
	for (ui = 0; ui < masPassed.NumElements(); ui++)
	{
		psPassed = masPassed.Get(ui);
		iCount += ((psPassed->psPassing != NULL) && (psPassed->psPassing->uiRoadside != RO_None) && (GetPassFar(psPassed->sPlace, sPlace) < iFar)) ? 1 : 0;
	}
	return iCount;
}

