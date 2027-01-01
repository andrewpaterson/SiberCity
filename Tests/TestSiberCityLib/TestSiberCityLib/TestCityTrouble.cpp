/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/IntegerHelper.h"
#include "ProceduralLib/PersonTasks.h"
#include "SiberCityLib/CitySights.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/PersonCard.h"
#include "StandardLib/Objects.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define TROUBLE_THEFTS		20
#define ROB_FAR				8			//Game cells.
#define TROUBLE_WAIT		(12 * 60)	//Minutes.
#define TROUBLE_FIND		120			//The same, until there are enough people about.
#define SIGHTS_MOST			500
#define CHASE_LATEST		(4 * TICKS_IN_MINUTE)	//Until an officer who's sent has broken off, or done what can't be broken off.
#define TROUBLE_FAR			80			//Game cells: further than that and nobody tells the police of it.


/** The first police station's front door. **/
static SInt32Vec2 FindStation(CCity* pcCity)
{
	SCityLot*	psLot;
	size		ui;

	for (ui = 0; ui < pcCity->GetRecords()->NumLots(); ui++)
	{
		psLot = pcCity->GetRecords()->GetLot(ui);
		if (psLot->uiUse == LU_Police)
		{
			return SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY);
		}
	}
	return SInt32Vec2(-1, -1);
}


/** Somebody near the one that's given whose pocket they could pick, or BEHAVIOUR_NONE. **/
static uint16 FindPocketNear(CCityBehaviour* pcPeople, uint16 uiWho)
{
	SInt32Vec2	sCell;
	uint16		uiOther;

	sCell = GetPlaceCell(pcPeople->GetPlace(uiWho));
	for (uiOther = 0; uiOther < pcPeople->NumWhos(); uiOther++)
	{
		if ((uiOther != uiWho) && (pcPeople->GetPerson(uiOther)->uiHousehold != pcPeople->GetPerson(uiWho)->uiHousehold) && (GetCellsApart(sCell, GetPlaceCell(pcPeople->GetPlace(uiOther))) <= ROB_FAR) && pcPeople->GetCrimes()->MayBeRobbed(uiOther))
		{
			return uiOther;
		}
	}
	return BEHAVIOUR_NONE;
}


/** Some near the police station have picked a pocket twice, as it's only a fine the first time, and whoever saw it is neither of the two.
    Returns how many of them somebody means to tell of. **/
static int32 RobSome(CCityBehaviour* pcPeople, SInt32Vec2 sStation)
{
	SInt32Vec2	sCell;
	uint16		uiWho;
	uint16		uiFrom;
	uint16		uiWitness;
	int32		iThefts;
	int32		iWrong;

	iThefts = 0;
	iWrong = 0;
	for (uiWho = 0; (uiWho < pcPeople->NumWhos()) && (iThefts < TROUBLE_THEFTS); uiWho++)
	{
		if ((pcPeople->GetCreature(uiWho)->uiAge != CAG_Grown) || pcPeople->IsHome(uiWho) || pcPeople->IsAsleep(uiWho) || pcPeople->GetWork()->IsWorking(uiWho))
		{
			continue;
		}
		sCell = GetPlaceCell(pcPeople->GetPlace(uiWho));
		if (abs(sCell.x - sStation.x) + abs(sCell.y - sStation.y) > TROUBLE_FAR)
		{
			continue;
		}
		uiFrom = FindPocketNear(pcPeople, uiWho);
		if (uiFrom == BEHAVIOUR_NONE)
		{
			continue;
		}
		uiWitness = pcPeople->GetCases()->FindWitness(uiWho, uiFrom);
		iWrong += ((uiWitness == uiWho) || (uiWitness == uiFrom)) ? 1 : 0;
		iThefts += (pcPeople->GetCases()->AddReport(uiWho, uiFrom, CK_Theft, uiFrom) && pcPeople->GetCases()->AddReport(uiWho, uiFrom, CK_Theft, uiFrom)) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	return iThefts;
}


//////////////////////////////////////////////////////////////////////////
//
// How many ticks officers have been at the side of whom they've caught since they first got there, and how many of those a pace from them.
// What's kept is by who's caught: a case's place changes when one before it is over.  Whenever they've moved since the last tick
// they're drawn walking.
//
//////////////////////////////////////////////////////////////////////////
static void CheckEscorts(CCityBehaviour* pcPeople, CArrayTemplate<bool>* pabThere, CArrayTemplate<uint32>* pauiWalked, int32* piBeside, int32* piNear, int32* piSlides)
{
	CCityWalkers*	pcWalkers;
	SCase*			psCase;
	SPersonShown	sShown;
	bool*			pbThere;
	uint32			uiWalked;
	uint8			ui;
	bool			bNear;

	pcWalkers = pcPeople->GetWalkers();
	for (ui = 0; ui < pcPeople->GetCases()->Num(); ui++)
	{
		psCase = pcPeople->GetCases()->Get(ui);
		pbThere = pabThere->Get(psCase->uiWho);
		if ((psCase->uiState != CS_Caught) || (psCase->uiOfficer == BEHAVIOUR_NONE) || !pcWalkers->GetCompany()->IsBeside(psCase->uiOfficer) || !pcWalkers->IsSeen(psCase->uiOfficer))
		{
			*pbThere = false;
			continue;
		}
		bNear = GetPassFar(pcWalkers->Get(psCase->uiOfficer)->sPlace, pcWalkers->Get(psCase->uiWho)->sPlace) <= 2 * WALK_UNITS;
		uiWalked = pcWalkers->Get(psCase->uiOfficer)->uiWalked;
		*piSlides += (*pbThere && (uiWalked != *pauiWalked->Get(psCase->uiWho)) && pcPeople->GetPeopleShown()->GetShown(psCase->uiOfficer, &sShown) && (sShown.ePose < PO_Walking)) ? 1 : 0;
		*pauiWalked->Get(psCase->uiWho) = uiWalked;
		*pbThere = *pbThere || bNear;
		*piBeside += *pbThere ? 1 : 0;
		*piNear += bNear ? 1 : 0;
	}
}


/** Whoever's sent after somebody breaks off what they were at, and runs until they have them unless they're one of the few who wouldn't. **/
static void CheckChases(CCityBehaviour* pcPeople, CArrayTemplate<uint16>* pauiLate, int32* piChased, uint16* puiLatest)
{
	uint16*	puiLate;
	SCase*	psCase;
	SDoing*	psDoing;
	uint16	uiOfficer;
	uint8	ui;
	bool	bBusy;

	for (ui = 0; ui < pcPeople->GetCases()->Num(); ui++)
	{
		psCase = pcPeople->GetCases()->Get(ui);
		uiOfficer = psCase->uiOfficer;
		puiLate = pauiLate->Get(psCase->uiWho);
		if (psCase->uiState != CS_Sent)
		{
			*puiLate = 0;
			continue;
		}
		psDoing = pcPeople->GetSteps()->Get(uiOfficer);
		bBusy = pcPeople->GetWalkers()->IsCrossing(uiOfficer) || pcPeople->GetWalkers()->IsAboard(uiOfficer);
		*puiLate = (IsArrestTask(psDoing->sWant.uiTask) || bBusy) ? (uint16)0 : (uint16)(*puiLate + 1);
		*puiLatest = Greater(*puiLatest, *puiLate);
		if ((psDoing->sWant.uiTask == PTA_Arrest) && (psDoing->uiStep == 0) && pcPeople->GetWalkers()->IsWalking(uiOfficer) && !bBusy)
		{
			(*piChased)++;
			AssertTrue(pcPeople->GetWalkers()->Get(uiOfficer)->bRunning);
		}
	}
}


/** What's done is seen and told of, an officer goes after somebody, and they lie on a cell's bunk until they're let go. **/
static void TestCityThefts(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityHomes*				pcHomes;
	SPersonShown			sShown;
	CPersonCard				cCard;
	SInt32Vec2				sStation;
	SPlace					sPlace;
	SPlace					sCell;
	uint32					uiSpot;
	uint16					uiHeld;
	uint16					uiWho;
	uint8					uiMost;
	size					ui;
	int32					iMinute;
	int32					i;
	int32					iChased;
	int32					iBeside;
	int32					iNear;
	int32					iSlides;
	int32					iCells;
	int32					iTaken;
	CArrayTemplate<uint16>	auiLate;
	CArrayTemplate<uint32>	auiWalked;
	uint16					uiLatest;
	CArrayTemplate<bool>	abThere;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 8 * 60, 20000, 0);		//Its few officers are at work by day.
	pcPeople = pSimulation->GetBehaviour();
	pcHomes = pSimulation->GetHomes();
	sStation = FindStation(pcCity);
	AssertTrue(sStation.x >= 0);
	iTaken = RobSome(pcPeople, sStation);
	for (iMinute = 0; (iMinute < TROUBLE_FIND) && (iTaken <= 5); iMinute++)
	{
		for (i = 0; i < TICKS_IN_MINUTE; i++)
		{
			pSimulation->Tick();
		}
		iTaken = RobSome(pcPeople, sStation);
	}
	AssertTrue(iTaken > 5);

	uiMost = 0;
	iChased = 0;
	iBeside = 0;
	iNear = 0;
	iSlides = 0;
	uiLatest = 0;
	InitFilled(&auiLate, pcPeople->NumWhos(), (uint16)0);
	InitFilled(&auiWalked, pcPeople->NumWhos(), (uint32)0);
	InitFilled(&abThere, pcPeople->NumWhos(), false);
	uiHeld = BEHAVIOUR_NONE;
	for (iMinute = 0; (iMinute < TROUBLE_WAIT) && ((uiHeld == BEHAVIOUR_NONE) || (iChased == 0) || (iBeside == 0)); iMinute++)		//Whoever's sent first may be one who doesn't run.
	{
		if ((iMinute % 60 == 0) && (iMinute > 0))
		{
			RobSome(pcPeople, sStation);
		}
		for (i = 0; i < TICKS_IN_MINUTE; i++)
		{
			pSimulation->Tick();
			CheckChases(pcPeople, &auiLate, &iChased, &uiLatest);
			CheckEscorts(pcPeople, &abThere, &auiWalked, &iBeside, &iNear, &iSlides);
		}
		uiMost = (pcPeople->GetCases()->Num() > uiMost) ? pcPeople->GetCases()->Num() : uiMost;
		uiHeld = BEHAVIOUR_NONE;
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			uiHeld = pcPeople->GetCases()->IsLockedUp(uiWho) ? uiWho : uiHeld;
		}
	}
	AssertTrue(uiMost > 0);
	AssertTrue(iChased > 0);
	AssertTrue(iBeside > 0);
	AssertTrue(iNear >= iBeside * 95 / 100);
	AssertInt(0, iSlides);
	AssertTrue(uiLatest <= CHASE_LATEST);
	AssertTrue(uiHeld != BEHAVIOUR_NONE);
	if (uiHeld != BEHAVIOUR_NONE)
	{
		sPlace = pcPeople->GetPlace(uiHeld);
		uiSpot = HOME_SPOTS_NONE;
		iCells = 0;
		for (ui = 0; ui < pcHomes->NumSpots(); ui++)
		{
			iCells += (pcHomes->GetSpot((uint32)ui)->uiAt == PAT_Cell) ? 1 : 0;
			uiSpot = ((pcHomes->GetSpot((uint32)ui)->uiAt == PAT_Cell) && pcHomes->GetSpot((uint32)ui)->sPlace.Is(sPlace)) ? (uint32)ui : uiSpot;
		}
		AssertTrue(uiSpot != HOME_SPOTS_NONE);
		iTaken = 0;
		for (ui = 0; ui < pcPeople->GetCases()->Num(); ui++)
		{
			iTaken += (pcPeople->GetCases()->Get((uint8)ui)->uiState == CS_Caught) ? 1 : 0;
		}
		AssertBool(iTaken < iCells, pcPeople->GetCases()->FindCell(uiHeld, &sCell, false));
		AssertTrue((iTaken >= iCells) || !sCell.Is(sPlace));
		AssertTrue(pcPeople->IsServed(uiHeld));
		AssertTrue(pcPeople->GetPeopleShown()->GetShown(uiHeld, &sShown));
		AssertInt(PO_Lying, sShown.ePose);
		AssertInt(pcHomes->GetSpot(uiSpot)->sBody.x, sShown.sPlace.x);
		cCard.Init();
		cCard.Make(pcPeople, uiHeld);
		AssertString("Held by the police", cCard.cDoing.szText.Text());
		AssertTrue(cCard.cReason.szText.Contains("For picking the pocket of ") || cCard.cReason.szText.Contains("For hitting "));
		cCard.Kill();
	}
	abThere.Kill();
	auiWalked.Kill();
	auiLate.Kill();
	pSimulation = NULL;
}


/** Of an evening there's something to see: whoever's there is there and doing it, trouble that's happening comes first, and nothing's gone to
    twice until all of it's been seen. **/
static void TestCitySights(CCity* pcCity)
{
	Ptr<CCitySimulation>		pSimulation;
	CCityBehaviour*				pcPeople;
	CCitySights					cSights;
	CArrayTemplate<SCitySight>	asAll;
	SCitySight					sFirst;
	SCitySight					sSight;
	SCitySight*					psSight;
	CChars						szText;
	size						ui;
	int32						iBest;
	int32						iWrong;
	int32						iKinds;
	int32						iAgain;
	int32						i;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, 19 * 60);
	pcPeople = pSimulation->GetBehaviour();
	TickMinutes(&pSimulation, 90);

	asAll.Init();
	FindCitySights(pcPeople, &asAll);
	AssertTrue(asAll.NumElements() > 5);
	iBest = 0;
	iWrong = 0;
	iKinds = 0;
	for (ui = 0; ui < asAll.NumElements(); ui++)
	{
		psSight = asAll.Get(ui);
		iBest = Greater(iBest, psSight->iWorth);
		iKinds |= (psSight->uiKind < SG_Gathering) ? 1 : ((psSight->uiKind < SG_Crowd) ? 2 : 4);
		iWrong += (GetPlaceStorey(psSight->sPlace) == CITY_PLACE_INSIDE) ? 1 : 0;
		if (psSight->uiKind < SG_Gathering)
		{
			iWrong += ((psSight->uiMany != 1) || psSight->bOpen || (psSight->bComing != pcPeople->GetWalkers()->IsWalking(psSight->uiWho))) ? 1 : 0;
			continue;
		}
		iWrong += ((psSight->uiMany < SIGHT_PEOPLE_LEAST) && (psSight->uiKind != SG_Busking) && (psSight->uiKind != SG_Chess) && (psSight->uiKind != SG_Picnic)) ? 1 : 0;
		iWrong += (((psSight->uiKind == SG_Platform) || (psSight->uiKind == SG_Motorway)) != (psSight->iRaised > 0)) ? 1 : 0;
		if (!psSight->bOpen)
		{
			iWrong += (pcPeople->GetParts()->pcWays->GetRoomAt(psSight->sPlace) != pcPeople->GetParts()->pcWays->GetRoomAt(pcPeople->GetPlace(psSight->uiWho))) ? 1 : 0;
		}
	}
	AssertInt(0, iWrong);
	AssertInt(7, iKinds);  //Trouble, people doing the same, and a lot of them or of vehicles.

	cSights.Init();
	AssertTrue(cSights.Next(pcPeople, &sFirst));
	AssertInt(iBest, sFirst.iWorth);
	iAgain = 0;
	for (i = 1; (i < SIGHTS_MOST) && (iAgain == 0); i++)
	{
		AssertTrue(cSights.Next(pcPeople, &sSight));
		iAgain = ((sSight.uiWhere == sFirst.uiWhere) && (sSight.uiKind == sFirst.uiKind)) ? i : 0;
	}
	AssertInt((int32)asAll.NumElements(), iAgain);
	cSights.Forget();
	AssertTrue(cSights.Next(pcPeople, &sSight));
	AssertTrue((sSight.uiWhere == sFirst.uiWhere) && (sSight.uiKind == sFirst.uiKind));
	cSights.Kill();
	asAll.Kill();

	szText.Init();
	sSight.uiKind = SG_Dancing;
	sSight.uiMany = 9;
	sSight.bComing = false;
	AppendCitySight(&szText, &sSight);
	AssertString("dancing, 9 people", szText.Text());
	szText.Kill();
	szText.Init();
	sSight.uiKind = SG_Traffic;
	AppendCitySight(&szText, &sSight);
	AssertString("traffic, 9 vehicles", szText.Text());
	szText.Kill();
	szText.Init();
	sSight.uiKind = SG_Busking;
	sSight.uiMany = 1;
	AppendCitySight(&szText, &sSight);
	AssertString("singing for money", szText.Text());
	szText.Kill();
	szText.Init();
	sSight.uiKind = SG_Theft;
	sSight.bComing = true;
	AppendCitySight(&szText, &sSight);
	AssertString("someone out to steal", szText.Text());
	szText.Kill();
	pSimulation = NULL;
}


/** The same way at a run takes about half as long. **/
static void TestCityRunning(STestCity* psCity)
{
	CCityWalkers	cWalkers;
	SCityLot*		psLot;
	SPlace			sFrom;
	SPlace			sTo;
	size			ui;
	int32			aiTicks[2];
	int32			iFound;
	int32			i;

	cWalkers.Init();
	cWalkers.Make(&psCity->cPaths, &psCity->cWays, &psCity->cRoutes, NULL, 1, 1);

	iFound = 0;
	for (ui = 0; (ui < psCity->cCity.GetRecords()->NumLots()) && (iFound < 2); ui++)
	{
		psLot = psCity->cCity.GetRecords()->GetLot(ui);
		if (psCity->cPaths.IsWalkable(psLot->uiDoorX, psLot->uiDoorY))
		{
			sFrom = (iFound == 0) ? MakeCityPlace(SInt32Vec2(psLot->uiDoorX * PATTERN_SIZE + 4, psLot->uiDoorY * PATTERN_SIZE + 4), 0) : sFrom;
			sTo = MakeCityPlace(SInt32Vec2(psLot->uiDoorX * PATTERN_SIZE + 4, psLot->uiDoorY * PATTERN_SIZE + 4), 0);
			iFound++;
		}
	}
	AssertInt(2, iFound);
	for (i = 0; i < 2; i++)
	{
		aiTicks[i] = 0;
		cWalkers.SetRunning(0, i == 1);
		cWalkers.Start(0, sFrom, sTo);
		while ((aiTicks[i] < 100000) && !cWalkers.Advance(0, 1))
		{
			aiTicks[i]++;
		}
		AssertInt(GetPlaceCell(sTo).x, GetPlaceCell(cWalkers.GetPlace(0)).x);
		AssertInt(GetPlaceCell(sTo).y, GetPlaceCell(cWalkers.GetPlace(0)).y);
		cWalkers.Stop(0);
	}
	AssertTrue(aiTicks[0] > 20);
	AssertTrue((aiTicks[1] * 2 <= aiTicks[0] + 4) && (aiTicks[1] * 5 >= aiTicks[0] * 2));

	cWalkers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityTrouble(void)
{
	STestCity	sCity;

	BeginTests();
	ObjectsInit();

	InitTestCity(&sCity, 2, 192, 160);

	TestCityRunning(&sCity);
	TestCityThefts(&sCity.cCity);
	TestCitySights(&sCity.cCity);

	KillTestCity(&sCity);
	ObjectsKill(false);
	TestStatistics();
}
