/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MeasureCity

Codaphela MeasureCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MeasureCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MeasureCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <time.h>
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/LeakDetector.h"
#include "BaseLib/Logger.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/ProgramOptions.h"
#include "StandardLib/Objects.h"


//Runs a city for some days with nobody looking and says how it gets on, so that a change to it can be compared with how it was before.
//
//A line for each day, as it is at 21:00 unless it says otherwise:
//
//	people	in the city
//	jobs	the posts at work that somebody has, and after the stroke those that nobody has
//	working	how many are at their post at 11:00
//	hungry	as badly as TestCityMeals counts it
//	dead	how many have died since the start
//	crimes	how many have been begun since the start
//	city	the city's money, and its tax of 100
//	homes	what every household has between them
//	ms		for a tick, over the day, by clock(): on Windows that's all the time that passed, so compare it with nothing else running
//
//Before them it says how many lots there are of each use (ELotUse), the game cells they cover, and what the rooms come to.
#define MEASURE_HUNGRY		30
#define MEASURE_WORKING		(11 * 60)
#define MEASURE_EVENING		(21 * 60)
#define MEASURE_START		(6 * 60)
#define MEASURE_DAYS_MOST	365


enum EMeasureOption
{
	MO_Seed,
	MO_Size,
	MO_People,
	MO_Days,

	MO_Max,
};


static const SProgramOption	gasOptions[MO_Max] =
{
	{"--seed", "<seed>"},
	{"--size", "<game cells a side>"},
	{"--people", "<the most>"},
	{"--days", "<how many, 0 for only what's built>"},
};


struct SMeasureOptions
{
	uint32	uiSeed;
	int32	iSize;
	int32	iPeople;
	int32	iDays;
};


//What's counted as the city goes on.
struct SMeasured
{
	int32					iWorking;	//At MEASURE_WORKING.
	int32					iCrimes;
	CArrayTemplate<uint8>	auiCrimes;	//By person, the kind of crime that they were at a minute ago, and 1, or 0.
};


//////////////////////////////////////////////////////////////////////////
//
// False if what comes after it isn't what it wants.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadOption(SMeasureOptions* psOptions, int32 iOption, const char* szValue)
{
	switch (iOption)
	{
	case MO_Seed:
		return ReadOptionSeed(szValue, &psOptions->uiSeed);

	case MO_Size:
		return ReadOptionNumber(szValue, 96, CITY_CELLS_ACROSS, &psOptions->iSize) && (psOptions->iSize % 16 == 0);

	case MO_People:
		return ReadOptionNumber(szValue, 1, SIMULATION_PEOPLE_MOST, &psOptions->iPeople);

	default:
		return ReadOptionNumber(szValue, 0, MEASURE_DAYS_MOST, &psOptions->iDays);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool ReadOptions(int argc, char* argv[], SMeasureOptions* psOptions)
{
	const char*	szValue;
	int			iArgument;
	int32		iOption;

	psOptions->uiSeed = 1;
	psOptions->iSize = CITY_CELLS_ACROSS;
	psOptions->iPeople = SIMULATION_PEOPLE_MOST;
	psOptions->iDays = 14;
	iArgument = 1;
	while (iArgument < argc)
	{
		iOption = ReadProgramOption(gasOptions, MO_Max, argc, argv, &iArgument, &szValue);
		if ((iOption == PROGRAM_OPTION_BAD) || !ReadOption(psOptions, iOption, szValue))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void PrintBuilt(CCity* pcCity)
{
	int32		aiLots[LU_Max];
	int32		aiCells[LU_Max];
	SLayoutLot*	psLot;
	CChars		szRooms;
	size		ui;
	int32		i;

	for (i = 0; i < LU_Max; i++)
	{
		aiLots[i] = 0;
		aiCells[i] = 0;
	}
	for (ui = 0; ui < pcCity->GetLayout()->GetLots()->NumElements(); ui++)
	{
		psLot = pcCity->GetLayout()->GetLots()->Get(ui);
		aiLots[psLot->eUse]++;
		aiCells[psLot->eUse] += psLot->cRect.GetWidth() * psLot->cRect.GetHeight();
	}
	printf("lots (and game cells) by use:");
	for (i = 0; i < LU_Max; i++)
	{
		printf(" %d:%d(%d)", (int)i, (int)aiLots[i], (int)aiCells[i]);
	}
	szRooms.Init();
	pcCity->GetRooms()->Report(&szRooms);
	printf("\n%s", szRooms.Text());
	szRooms.Kill();
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// Those that weren't there a minute ago.  One that's begun and over within the minute is missed.
//
//////////////////////////////////////////////////////////////////////////
static void CountCrimes(CCityBehaviour* pcPeople, SMeasured* psMeasured)
{
	SCrime*	psCrime;
	uint16	uiWho;
	uint8	uiWas;
	uint8	uiNow;

	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		psCrime = pcPeople->GetCrimes()->FindBy(uiWho);
		uiNow = (uint8)(((psCrime == NULL) || (psCrime->uiWho != uiWho)) ? 0 : psCrime->uiKind + 1);
		uiWas = 0;
		if (uiWho >= psMeasured->auiCrimes.NumElements())
		{
			psMeasured->auiCrimes.Add(&uiNow);
		}
		else
		{
			uiWas = *psMeasured->auiCrimes.Get(uiWho);
			*psMeasured->auiCrimes.Get(uiWho) = uiNow;
		}
		psMeasured->iCrimes += ((uiNow != 0) && (uiNow != uiWas)) ? 1 : 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// None of those at school.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountWorking(CCityBehaviour* pcPeople)
{
	int32	iWorking;
	uint16	uiWho;

	iWorking = 0;
	for (uiWho = 0; uiWho < pcPeople->NumWhos(); uiWho++)
	{
		iWorking += (pcPeople->GetWork()->IsJob(uiWho) && pcPeople->GetWork()->IsAtPost(uiWho)) ? 1 : 0;
	}
	return iWorking;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void PrintDay(CCityBehaviour* pcPeople, SMeasured* psMeasured, int32 iDay, double fMilliseconds)
{
	SPost*	psPost;
	int64	iHomes;
	int32	iFilled;
	int32	iEmpty;
	int32	iHungry;
	uint16	ui;

	iFilled = 0;
	iEmpty = 0;
	for (ui = 0; ui < pcPeople->GetWork()->Num(); ui++)
	{
		psPost = pcPeople->GetWork()->Get(ui);
		iFilled += ((psPost->uiWage != 0) && (psPost->uiWho != BEHAVIOUR_NONE)) ? 1 : 0;
		iEmpty += ((psPost->uiWage != 0) && (psPost->uiWho == BEHAVIOUR_NONE)) ? 1 : 0;
	}
	iHungry = 0;
	for (ui = 0; ui < pcPeople->NumWhos(); ui++)
	{
		iHungry += (pcPeople->GetCreature(ui)->auiLevels[CN_Hunger] < MEASURE_HUNGRY) ? 1 : 0;
	}
	iHomes = 0;
	for (ui = 0; ui < pcPeople->GetHouseholds()->NumHouseholds(); ui++)
	{
		iHomes += pcPeople->GetHouseholds()->Get(ui)->iMoney;
	}
	printf("day %d: people %d jobs %d/%d working %d hungry %d dead %d crimes %d city %d tax %d homes %lld ms %.2f\n", (int)iDay, (int)pcPeople->NumWhos(), (int)iFilled, (int)iEmpty, (int)psMeasured->iWorking, (int)iHungry,
		(int)pcPeople->GetEstate()->NumDead(), (int)psMeasured->iCrimes, (int)pcPeople->GetMoney()->GetCity()->iMoney, (int)pcPeople->GetMoney()->GetCity()->uiTax, (long long)iHomes, fMilliseconds);
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void RunDays(CCity* pcCity, SMeasureOptions* psOptions)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	SMeasured				sMeasured;
	clock_t					tStarted;
	int32					iMinutes;	//Since it was last said how long they take.
	int32					iMinute;
	int32					i;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, MEASURE_START, psOptions->iPeople);
	ORoot()->Add(pSimulation);
	pcPeople = pSimulation->GetBehaviour();
	sMeasured.iWorking = 0;
	sMeasured.iCrimes = 0;
	sMeasured.auiCrimes.Init();
	tStarted = clock();
	iMinutes = 0;
	for (iMinute = MEASURE_START; iMinute <= (psOptions->iDays - 1) * MINUTES_IN_DAY + MEASURE_EVENING; iMinute++)
	{
		CountCrimes(pcPeople, &sMeasured);
		if (iMinute % MINUTES_IN_DAY == MEASURE_WORKING)
		{
			sMeasured.iWorking = CountWorking(pcPeople);
		}
		if (iMinute % MINUTES_IN_DAY == MEASURE_EVENING)
		{
			PrintDay(pcPeople, &sMeasured, iMinute / MINUTES_IN_DAY + 1, (double)(clock() - tStarted) * 1000.0 / CLOCKS_PER_SEC / (iMinutes * TICKS_IN_MINUTE));
			tStarted = clock();
			iMinutes = 0;
		}
		for (i = 0; i < TICKS_IN_MINUTE; i++)
		{
			pSimulation->Tick();
		}
		iMinutes++;
	}
	sMeasured.auiCrimes.Kill();
	ORoot()->Remove(pSimulation);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: each tool starts the libraries that it uses, and ends them the other way round.
int __cdecl main(int argc, char* argv[])
{
	SMeasureOptions	sOptions;
	CCity			cCity;

	if (!ReadOptions(argc, argv, &sOptions))
	{
		PrintUsage("MeasureCity", gasOptions, MO_Max);
		return 1;
	}

	gcLogger.Init((const char*)NULL);
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();

	cCity.Init();
	MakeCity(&cCity, sOptions.uiSeed, sOptions.iSize, sOptions.iSize);
	printf("city %u, %d game cells a side\n", (unsigned)sOptions.uiSeed, (int)sOptions.iSize);
	PrintBuilt(&cCity);
	if (sOptions.iDays > 0)
	{
		RunDays(&cCity, &sOptions);
	}
	cCity.Kill();

	ObjectsKill(false);
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	LeakDetection();
	gcLogger.Kill();
	return 0;
}
