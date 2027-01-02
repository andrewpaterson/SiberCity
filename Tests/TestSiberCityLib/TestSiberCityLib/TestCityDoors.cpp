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
#include "BaseLib/Logger.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/BelongingsCard.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define DOORS_PEOPLE		2000
#define DOORS_EVENINGS	5
#define DOORS_FROM			(17 * 60)
#define DOORS_MINUTES		200
#define DOORS_HELD_MOST		(TICKS_IN_MINUTE * 30)
#define DOORS_GAVE_UP		190		//Ticks at one that nobody opens before they go away, or a few more.
#define DOORS_TIMES_MOST	3		//That anybody comes back to the door they were shut out of.


//////////////////////////////////////////////////////////////////////////
//
// Every home but a shack or a squat has a code.  Changing one gives another, and whoever was told the old one doesn't know it.
//
//////////////////////////////////////////////////////////////////////////
static void TestDoorCodes(CCity* pcCity)
{
	CDoorCodes	cCodes;
	SCityHome*	psHome;
	uint16		uiUnit;
	uint16		uiOther;
	uint16		uiCode;
	uint16		ui;
	int32		iLocks;
	int32		iWrong;

	cCodes.Init();
	AssertInt(DOOR_NO_LOCK, cCodes.GetCode(3));
	cCodes.Make(pcCity->GetRooms(), 7);
	AssertSize(pcCity->GetRooms()->NumHomes(), cCodes.NumUnits());
	uiUnit = CITY_NONE;
	uiOther = CITY_NONE;
	iLocks = 0;
	iWrong = 0;
	for (ui = 0; ui < cCodes.NumUnits(); ui++)
	{
		psHome = pcCity->GetRooms()->GetHome(ui);
		iWrong += (((psHome->uiKind == HK_Shack) || (psHome->uiKind == HK_Squat) || (psHome->uiKind == HK_Police)) && cCodes.HasLock(ui)) ? 1 : 0;
		iWrong += (((psHome->uiKind == HK_FamilyFlat) || (psHome->uiKind == HK_Pods) || (psHome->uiKind == HK_Firm)) && !cCodes.HasLock(ui)) ? 1 : 0;
		iWrong += (cCodes.GetCode(ui) > DOOR_CODES) ? 1 : 0;
		if (cCodes.HasLock(ui))
		{
			iLocks++;
			uiOther = uiUnit;
			uiUnit = ui;
		}
	}
	AssertInt(0, iWrong);
	AssertTrue(iLocks > 100);

	cCodes.Tell(5, uiUnit);
	cCodes.Tell(5, uiUnit);
	cCodes.Tell(6, uiUnit);
	cCodes.Tell(5, uiOther);
	AssertSize(3, cCodes.NumTold());
	AssertTrue(cCodes.IsTold(5, uiUnit));
	AssertFalse(cCodes.IsTold(7, uiUnit));
	for (ui = 0; ui < 200; ui++)
	{
		uiCode = cCodes.GetCode(uiUnit);
		cCodes.Change(uiUnit);
		iWrong += ((cCodes.GetCode(uiUnit) == uiCode) || (cCodes.GetCode(uiUnit) == DOOR_NO_LOCK) || (cCodes.GetCode(uiUnit) > DOOR_CODES)) ? 1 : 0;
	}
	AssertInt(0, iWrong);
	AssertFalse(cCodes.IsTold(5, uiUnit));
	AssertFalse(cCodes.IsTold(6, uiUnit));
	AssertTrue(cCodes.IsTold(5, uiOther));
	AssertSize(1, cCodes.NumTold());
	cCodes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many of what an area has are behind a door that somebody doesn't know the code of.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountShut(CCityBehaviour* pcPeople, uint16 uiWho, uint16 uiArea)
{
	SHomeArea*	psArea;
	uint32		uiSpot;
	uint16		uiUnit;
	int32		iShut;

	if (uiArea == BEHAVIOUR_NONE)
	{
		return 0;
	}
	iShut = 0;
	psArea = pcPeople->GetParts()->pcHomes->GetArea(uiArea);
	for (uiSpot = psArea->uiFirstSpot; uiSpot < psArea->uiFirstSpot + psArea->uiSpots; uiSpot++)
	{
		uiUnit = pcPeople->GetDoors()->GetUnitAt(pcPeople->GetParts()->pcHomes->GetSpot(uiSpot)->sPlace);
		iShut += ((uiUnit != CITY_NONE) && !pcPeople->GetDoors()->KnowsCode(uiWho, uiUnit)) ? 1 : 0;
	}
	return iShut;
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody can get to what they share with others in their building, such as where a dormitory eats, and whoever serves at a stall
// to the toilet they use.
//
//////////////////////////////////////////////////////////////////////////
static void TestDoorsShared(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SHomeArea*				psArea;
	uint16					uiWho;
	uint16					uiWork;
	int32					iSharing;
	int32					iServing;
	int32					iShut;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, DOORS_FROM, DOORS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	iSharing = 0;
	iServing = 0;
	iShut = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		if (!pcPeople->HasHome(uiWho))
		{
			continue;		//They're visitors.
		}
		psArea = pcPeople->GetParts()->pcHomes->GetArea(pcPeople->GetCreature(uiWho)->uiHome);
		iSharing += (psArea->uiShared != BEHAVIOUR_NONE) ? 1 : 0;
		iShut += CountShut(pcPeople, uiWho, psArea->uiShared);
		uiWork = (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE) ? pcPeople->GetWork()->Get(pcPeople->GetPerson(uiWho)->uiPost)->uiWorkplace : (uint16)POST_NO_WORKPLACE;
		if (uiWork != POST_NO_WORKPLACE)
		{
			psArea = pcPeople->GetParts()->pcHomes->GetArea(uiWork);
			iServing += (psArea->uiToilet != BEHAVIOUR_NONE) ? 1 : 0;
			iShut += CountShut(pcPeople, uiWho, psArea->uiShared) + CountShut(pcPeople, uiWho, psArea->uiStaff) + CountShut(pcPeople, uiWho, psArea->uiToilet);
		}
	}
	gcLogger.Info2(IntToString(iSharing), " share rooms with others and ", IntToString(iServing), " serve at stalls", NULL);
	AssertTrue(iSharing > 100);
	AssertTrue(iServing > 0);
	AssertInt(0, iShut);
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Everybody can get in where they live and where they work, and a neighbour can't.  Once a household's moved in the code's another,
// that they know and a friend who knew the old one doesn't.
//
//////////////////////////////////////////////////////////////////////////
static void TestDoorsKnown(CCity* pcCity)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CDoorCodes*				pcCodes;
	SHomeArea*				psArea;
	CBelongingsCard			cCard;
	uint16					uiWho;
	uint16					uiFriend;
	uint16					uiNeighbour;
	uint16					uiUnit;
	uint16					uiCode;
	int32					iHomes;
	int32					iShutOut;
	int32					iStrangers;
	int32					iKnown;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, DOORS_FROM, DOORS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcCodes = pcPeople->GetCodes();
	iHomes = 0;
	iShutOut = 0;
	iStrangers = 0;
	iKnown = 0;
	uiFriend = BEHAVIOUR_NONE;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		uiNeighbour = (uint16)((uiWho + 500) % pcPeople->NumWhos());
		if (!pcPeople->HasHome(uiWho) || !pcPeople->HasHome(uiNeighbour))
		{
			continue;		//One of them's a visitor.
		}
		psArea = pcPeople->GetParts()->pcHomes->GetArea(pcPeople->GetCreature(uiWho)->uiHome);
		iHomes += pcCodes->HasLock(psArea->uiHome) ? 1 : 0;
		iShutOut += pcPeople->GetDoors()->KnowsCode(uiWho, psArea->uiHome) ? 0 : 1;
		if (pcPeople->GetPerson(uiWho)->uiPost != BEHAVIOUR_NONE)
		{
			uiUnit = pcPeople->GetDoors()->GetUnitAt(pcPeople->GetWork()->Get(pcPeople->GetPerson(uiWho)->uiPost)->sPlace);
			iShutOut += ((uiUnit != CITY_NONE) && !pcPeople->GetDoors()->KnowsCode(uiWho, uiUnit)) ? 1 : 0;
		}
		uiUnit = pcPeople->GetParts()->pcHomes->GetArea(pcPeople->GetCreature(uiNeighbour)->uiHome)->uiHome;
		if (pcCodes->HasLock(uiUnit) && (uiUnit != psArea->uiHome) && !pcPeople->GetDoors()->IsLetInAnywhere(uiWho))		//As the police and medics are.
		{
			iStrangers++;
			iKnown += pcPeople->GetDoors()->KnowsCode(uiWho, uiUnit) ? 1 : 0;
		}
		if ((psArea->uiKind == HK_FamilyFlat) && (uiFriend == BEHAVIOUR_NONE))
		{
			uiFriend = uiWho;
		}
	}
	gcLogger.Info2(IntToString(iHomes), " live behind a lock, ", IntToString(iShutOut), " don't know a code they need, ", IntToString(iKnown), " of ", IntToString(iStrangers), " know somebody else's and ", IntToString((int32)pcCodes->NumTold()), " have been told one", NULL);
	AssertTrue(iHomes > DOORS_PEOPLE / 2);
	AssertInt(0, iShutOut);
	AssertTrue(iKnown * 10 < iStrangers);

	AssertTrue(uiFriend != BEHAVIOUR_NONE);
	if (uiFriend == BEHAVIOUR_NONE)
	{
		return;
	}
	uiWho = uiFriend;
	uiUnit = pcPeople->GetParts()->pcHomes->GetArea(pcPeople->GetCreature(uiWho)->uiHome)->uiHome;
	for (uiFriend = 0; (uiFriend < pcPeople->NumWhos()) && pcPeople->GetDoors()->KnowsCode(uiFriend, uiUnit); uiFriend++)
	{
	}
	AssertTrue(uiFriend < pcPeople->NumWhos());
	if (uiFriend == pcPeople->NumWhos())
	{
		return;
	}
	uiCode = pcCodes->GetCode(uiUnit);
	pcCodes->Tell(uiFriend, uiUnit);
	AssertTrue(pcPeople->GetDoors()->KnowsCode(uiFriend, uiUnit));
	cCard.Init();
	cCard.Make(pcPeople, uiWho);
	AssertInt(uiUnit, cCard.asDoors.Get(0)->uiUnit);
	AssertInt(uiCode, cCard.asDoors.Get(0)->uiCode);
	AssertTrue(cCard.cTold.szText.StartsWith("Their own code's been told to "));
	cCard.Kill();
	pcPeople->Settle(pcPeople->GetPerson(uiWho)->uiHousehold);
	AssertTrue(pcCodes->GetCode(uiUnit) != uiCode);
	AssertTrue(pcPeople->GetDoors()->KnowsCode(uiWho, uiUnit));
	AssertFalse(pcPeople->GetDoors()->KnowsCode(uiFriend, uiUnit));
	pSimulation = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// An evening with everybody seen: whoever doesn't know the code of where they're going stops at its door and is let in or goes
// away, and nobody goes in without either.  Nobody stands at one for long, or keeps coming back to it.  Gives how many knocked, and adds how many
// went away to piGoneAway.
//
//////////////////////////////////////////////////////////////////////////
static int32 TestDoorsKnocked(CCity* pcCity, int32 iFrom, int32* piGoneAway)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	CCityWalkers*			pcWalkers;
	SCityWalker*			psWalker;
	CArrayTemplate<uint16>	auiAt;			//By person, whose door they were on their way to be let in at,
	CArrayTemplate<uint16>	auiHeld;		//for how many ticks they've stood at one,
	CArrayTemplate<uint16>	auiTimes;		//how often they've gone away from one,
	CArrayTemplate<uint8>	auiOutside;		//and whether they were outside it.
	uint16					uiWho;
	int32					iTick;
	int32					iKnocks;
	int32					iLetIn;
	int32					iGoneAway;
	int32					iBroken;
	bool					bIn;
	int32					iHeldMost;
	int32					iTimesMost;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, iFrom, DOORS_PEOPLE);
	pcPeople = pSimulation->GetBehaviour();
	pcWalkers = pcPeople->GetWalkers();
	ShowWholeCity(pcPeople, pcCity);
	InitFilled(&auiAt, pcPeople->NumWhos(), (uint16)CITY_NONE);
	InitFilled(&auiHeld, pcPeople->NumWhos(), (uint16)0);
	InitFilled(&auiTimes, pcPeople->NumWhos(), (uint16)0);
	InitFilled(&auiOutside, pcPeople->NumWhos(), (uint8)0);
	iKnocks = 0;
	iLetIn = 0;
	iGoneAway = 0;
	iBroken = 0;
	iHeldMost = 0;
	iTimesMost = 0;
	for (iTick = 0; iTick < DOORS_MINUTES * TICKS_IN_MINUTE; iTick++)
	{
		pSimulation->Tick();
		for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
		{
			psWalker = pcWalkers->Get(uiWho);
			if ((*auiHeld.Get(uiWho) > 0) && (!pcWalkers->IsWalking(uiWho) || (psWalker->uiKnocks == CITY_NONE) || (psWalker->uiKnocked == 0)))
			{
				iLetIn += (*auiHeld.Get(uiWho) < DOORS_GAVE_UP) ? 1 : 0;
				if (*auiHeld.Get(uiWho) >= DOORS_GAVE_UP)
				{
					iGoneAway++;
					(*auiTimes.Get(uiWho))++;
					iTimesMost = Greater(iTimesMost, (int32)*auiTimes.Get(uiWho));
				}
				*auiHeld.Get(uiWho) = 0;
			}
			if (!pcWalkers->IsWalking(uiWho) || (psWalker->uiKnocks == CITY_NONE))
			{
				*auiAt.Get(uiWho) = CITY_NONE;
				continue;
			}
			bIn = pcPeople->GetDoors()->GetUnitAt(pcWalkers->GetPlace(uiWho)) == psWalker->uiKnocks;
			iBroken += (bIn && (*auiAt.Get(uiWho) == psWalker->uiKnocks) && (*auiOutside.Get(uiWho) != 0)) ? 1 : 0;
			*auiAt.Get(uiWho) = psWalker->uiKnocks;
			*auiOutside.Get(uiWho) = (uint8)(bIn ? 0 : 1);
			if (psWalker->uiKnocked > 0)
			{
				iKnocks += (*auiHeld.Get(uiWho) == 0) ? 1 : 0;
				(*auiHeld.Get(uiWho))++;
				iHeldMost = Greater(iHeldMost, (int32)*auiHeld.Get(uiWho));
			}
		}
	}
	gcLogger.Info2(IntToString(iKnocks), " knocked, ", IntToString(iLetIn), " were let in and ", IntToString(iGoneAway), " went away; ", IntToString(iBroken), " went in without, and ", IntToString(iHeldMost), " ticks at most at a door", NULL);
	AssertTrue(iLetIn > 0);
	AssertInt(0, iBroken);
	AssertTrue(iHeldMost < DOORS_HELD_MOST);
	AssertTrue(iTimesMost <= DOORS_TIMES_MOST);
	*piGoneAway += iGoneAway;
	auiOutside.Kill();
	auiTimes.Kill();
	auiHeld.Kill();
	auiAt.Kill();
	pSimulation = NULL;
	return iKnocks;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityDoors(void)
{
	CCity		cCity;
	int32		iKnocks;
	int32		iGoneAway;
	int32		i;

	BeginTests();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, 2, 192, 160);
	TestDoorCodes(&cCity);
	TestDoorsKnown(&cCity);
	cCity.Kill();

	cCity.Init();
	MakeCity(&cCity, 5, 192, 160);		//Late enough that some find nobody up.
	iKnocks = 0;
	iGoneAway = 0;
	for (i = 0; (i < DOORS_EVENINGS) && (iGoneAway == 0); i++)		//Few knock in one, and in most of them all are let in.
	{
		iKnocks += TestDoorsKnocked(&cCity, 19 * 60 + 15 + i * 6, &iGoneAway);
	}
	AssertTrue(iKnocks > 5);
	AssertTrue(iGoneAway > 0);
	cCity.Kill();

	cCity.Init();
	MakeCity(&cCity, 8, 192, 160);		//Where hundreds live in dormitories.
	TestDoorsShared(&cCity);
	iKnocks = 0;
	for (i = 0; (i < DOORS_EVENINGS) && (iKnocks <= 5); i++)		//From 4 to 15 do in one.
	{
		iKnocks += TestDoorsKnocked(&cCity, DOORS_FROM + i * 6, &iGoneAway);
	}
	AssertTrue(iKnocks > 5);
	cCity.Kill();

	ObjectsKill(false);
	TestStatistics();
}

