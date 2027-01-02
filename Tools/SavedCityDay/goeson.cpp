/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SavedCityDay

Codaphela SavedCityDay is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SavedCityDay is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SavedCityDay.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
// goeson save|load FOLDER SEED MINUTE SAVED UNTIL THREADS WATCHED LOOK: compare.py runs it.
//
// save makes a city, whose people begin at that minute of the day, saves it after SAVED ticks and goes on without loading it.  load goes on with a copy of
// what the other saved.  Both say what each part of the city is, as a hash: at every tick of the minute after it was saved, and then at every minute's.
// With a LOOK over 0 that's at each tick of the minute up to it, and the bytes of what was going on are kept too, as TICK.PART in this folder.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
//What's going on is written by parts that only their own class can get at.
#define protected public
#include "BaseLib/FileBasic.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/FNVHash.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/SavedCity.h"
#include "SiberCityLib/SavedItems.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "TestCityHelpers.h"
#include "TestCityParts.h"
#undef protected


#define GOES_ON_THREADS		4		//That make the city.


//In the order of CCityBehaviour::WriteNow and CCitySimulation::WriteNow, but for the tick that the people's begins with.
enum ENowPart
{
	NP_Ways,
	NP_Traffic,
	NP_Railway,
	NP_Rides,
	NP_PeopleNow,
	NP_Walkers,
	NP_Standing,
	NP_Troubles,
	NP_Shown,
	NP_Vehicles,
	NP_Drives,
	NP_Crews,
	NP_Staff,
	NP_Buskers,
	NP_GivenLifts,
	NP_Pools,
	NP_RoomsNow,
	NP_RoomAir,
	NP_Bins,
	NP_Shops,
	NP_Rounds,
	NP_Moods,
	NP_Accidents,
	NP_Shots,
	NP_Hurt,
	NP_Gangs,
	NP_Paths,
	NP_Max
};


static const char* const	gaszNowParts[NP_Max] = {"Ways", "Traffic", "Railway", "Rides", "PeopleNow", "Walkers", "Standing", "Troubles", "Shown", "Vehicles", "Drives", "Crews", "Staff", "Buskers", "GivenLifts", "Pools", "RoomsNow", "RoomAir", "Bins", "Shops", "Rounds", "Moods", "Accidents", "Shots", "Hurt", "Gangs", "Paths"};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool WriteNowPart(CCitySimulation* pcSimulation, int iPart, CFileWriter* pcFile)
{
	CCityBehaviour*	pcPeople;

	pcPeople = pcSimulation->GetBehaviour();
	switch (iPart)
	{
	case NP_Ways: return pcSimulation->mcWays.Write(pcFile);
	case NP_Traffic: return pcSimulation->mcTraffic.Write(pcFile);
	case NP_Railway: return pcSimulation->mcRailway.Write(pcFile);
	case NP_Rides: return pcSimulation->mcRides.Write(pcFile);
	case NP_PeopleNow: return WriteItems(pcFile, &pcPeople->masNow);
	case NP_Walkers: return pcPeople->mcWalkers.Write(pcFile);
	case NP_Standing: return pcPeople->mcStanding.Write(pcFile);
	case NP_Troubles: return pcPeople->mcTroubles.Write(pcFile);
	case NP_Shown: return pcPeople->mcShown.Write(pcFile);
	case NP_Vehicles: return pcPeople->mcVehicles.WriteNow(pcFile);
	case NP_Drives: return pcPeople->mcDrives.Write(pcFile);
	case NP_Crews: return pcPeople->mcCrews.WriteNow(pcFile);
	case NP_Staff: return pcPeople->mcStaff.Write(pcFile);
	case NP_Buskers: return pcPeople->mcBuskers.Write(pcFile);
	case NP_GivenLifts: return pcPeople->mcGivenLifts.Write(pcFile);
	case NP_Pools: return pcPeople->mcPools.Write(pcFile);
	case NP_RoomsNow: return pcPeople->mcRoomsNow.Write(pcFile);
	case NP_RoomAir: return pcPeople->mcRoomAir.WriteNow(pcFile);
	case NP_Bins: return pcPeople->mcBins.Write(pcFile);
	case NP_Shops: return pcPeople->mcShops.Write(pcFile);
	case NP_Rounds: return pcPeople->mcRounds.Write(pcFile);
	case NP_Moods: return pcPeople->mcMoods.Write(pcFile);
	case NP_Accidents: return pcPeople->mcAccidents.Write(pcFile);
	case NP_Shots: return pcPeople->mcShots.WriteNow(pcFile);
	case NP_Hurt: return pcPeople->GetHurt()->WriteNow(pcFile);
	case NP_Gangs: return pcPeople->GetGangs()->WriteNow(pcFile);
	case NP_Paths: return pcSimulation->mcPaths.Write(pcFile);
	default: return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One of them, or all of what's going on if iPart is NP_Max.  Returns how many bytes that is.  They're kept in a file if it has a name.
//
//////////////////////////////////////////////////////////////////////////
static size_t HashNow(CCitySimulation* pcSimulation, int iPart, uint32* puiHash, const char* szKeep)
{
	CMemoryFile	cMemoryFile;
	CFileBasic	cFile;
	FILE*		pFile;
	size_t		uiLength;

	cMemoryFile.Init();
	cFile.Init(&cMemoryFile);
	if (!cFile.Open(EFM_Write_Create) || !((iPart == NP_Max) ? pcSimulation->WriteNow(&cFile) : WriteNowPart(pcSimulation, iPart, &cFile)))
	{
		fprintf(stderr, "goeson: %s can't be written\n", (iPart == NP_Max) ? "what's going on" : gaszNowParts[iPart]);
		_Exit(1);
	}
	uiLength = (size_t)cMemoryFile.GetBufferSize();
	*puiHash = FNVHash32(cMemoryFile.GetBufferPointer(), (lsize)uiLength, FNV_HASH32_START);
	if (szKeep != NULL)
	{
		pFile = fopen(szKeep, "wb");
		if ((pFile == NULL) || (fwrite(cMemoryFile.GetBufferPointer(), 1, uiLength, pFile) != uiLength) || (fclose(pFile) != 0))
		{
			fprintf(stderr, "goeson: %s can't be kept\n", szKeep);
			_Exit(1);
		}
	}
	cFile.Close();
	cFile.Kill();
	cMemoryFile.Kill();
	return uiLength;
}


//////////////////////////////////////////////////////////////////////////
//
// All of its parts on a line, after the tick.
//
//////////////////////////////////////////////////////////////////////////
static void Say(int iTick, CCity* pcCity, CCitySimulation* pcSimulation, bool bKeep)
{
	SCityParted	sParted;
	char		szKeep[64];
	uint32		uiHash;
	int			i;

	printf("%d", iTick);
	FindParted(&sParted, pcCity, pcSimulation);
	for (i = 0; i < CP_Max; i++)
	{
		printf(" %s=%08x", GetCityPartName(i), sParted.auiHashes[i]);
	}
	for (i = 0; i < NP_Max; i++)
	{
		snprintf(szKeep, sizeof(szKeep), "%d.%s", iTick, gaszNowParts[i]);
		HashNow(pcSimulation, i, &uiHash, bKeep ? szKeep : NULL);
		printf(" %s=%08x", gaszNowParts[i], uiHash);
	}
	printf("\n");
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
// Something new that's going on has to be added here too, or a difference in it has no name.
//
//////////////////////////////////////////////////////////////////////////
static void CheckParts(CCitySimulation* pcSimulation)
{
	size_t	uiParts;
	size_t	uiAll;
	uint32	uiHash;
	int		i;

	uiParts = sizeof(uint32);		//The people's tick.
	for (i = 0; i < NP_Max; i++)
	{
		uiParts += HashNow(pcSimulation, i, &uiHash, NULL);
	}
	uiAll = HashNow(pcSimulation, NP_Max, &uiHash, NULL);
	if (uiParts != uiAll)
	{
		fprintf(stderr, "goeson: its parts are %zu bytes, and WriteNow's %zu: ENowPart isn't what that writes any more\n", uiParts, uiAll);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int main(int argc, char** argv)
{
	Ptr<CCitySimulation>	pSimulation;
	CFileUtil				cFileUtil;
	CSavedCity				cSaved;
	CCity					cCity;
	SSavedView				sView;
	const char*				szFolder;
	int						iSaved;
	int						iUntil;
	int						iThreads;
	int						iLook;
	int						i;
	bool					bDone;

	if ((argc != 10) || ((strcmp(argv[1], "save") != 0) && (strcmp(argv[1], "load") != 0)))
	{
		fprintf(stderr, "goeson save|load FOLDER SEED MINUTE SAVED UNTIL THREADS WATCHED LOOK\n");
		return 1;
	}
	szFolder = argv[2];
	iSaved = atoi(argv[5]);
	iUntil = atoi(argv[6]);
	iThreads = atoi(argv[7]);
	iLook = atoi(argv[9]);

	InitTotalStatistics();
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ImageChannelDescriptorInit();
	cCity.Init();
	cSaved.Init();
	memset(&sView, 0, sizeof(SSavedView));
	cFileUtil.TouchDir(szFolder);
	if (cSaved.Open(szFolder, DS_No) != SO_Opened)
	{
		fprintf(stderr, "goeson: %s can't be opened\n", szFolder);
		return 1;
	}
	if (strcmp(argv[1], "save") == 0)
	{
		MakeCity(&cCity, atoi(argv[3]), CITY_CELLS_ACROSS, CITY_CELLS_ACROSS, CITY_RELIEF, GOES_ON_THREADS);
		pSimulation = OPMalloc<CCitySimulation>(&cCity, atoi(argv[4]), (size)SIMULATION_PEOPLE_MOST, (size)TRAFFIC_VEHICLES_MOST, iThreads);
		if (atoi(argv[8]) != 0)
		{
			ShowWholeCity(pSimulation->GetBehaviour(), &cCity);
		}
		for (i = 0; i < iSaved; i++)
		{
			pSimulation->Tick();
		}
		bDone = cSaved.Save(pSimulation, &sView, true) && cSaved.CopyAside();		//As this one goes on with the folder.
	}
	else
	{
		pSimulation = cSaved.Load(&sView);
		bDone = pSimulation.IsNotNull();
		if (bDone)
		{
			RemakeCity(&cCity, pSimulation->GetRecipe(), GOES_ON_THREADS);
			bDone = pSimulation->GoOn(&cCity, iThreads);
		}
	}
	if (!bDone)
	{
		fprintf(stderr, "goeson: the city couldn't be %s\n", (strcmp(argv[1], "save") == 0) ? "saved" : "loaded");
		_Exit(1);
	}
	CheckParts(&pSimulation);
	printf("ready\n");
	fflush(stdout);

	for (i = iSaved; i <= iUntil; i++)
	{
		if (iLook > 0)
		{
			if ((i > iLook - TICKS_IN_MINUTE) && (i <= iLook))
			{
				Say(i, &cCity, &pSimulation, true);
			}
		}
		else if ((i < iSaved + TICKS_IN_MINUTE) || (i % TICKS_IN_MINUTE == 0) || (i == iUntil))
		{
			Say(i, &cCity, &pSimulation, false);
		}
		if (i < iUntil)
		{
			pSimulation->Tick();
		}
	}
	_Exit(0);		//Whatever's going on in a full city takes a while to free.
}
