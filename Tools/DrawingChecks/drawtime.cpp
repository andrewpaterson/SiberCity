/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela DrawingChecks

Codaphela DrawingChecks is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela DrawingChecks is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela DrawingChecks.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include "BaseLib/ArrayTemplatePrimitive.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/Numbers.h"
#include "BaseLib/QuickSort.h"
#include "BaseLib/Timer.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "SiberCityLib/AreaScene.h"
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/PictureStore.h"


//drawtime PICTURES MINUTE X,Y...: how long the game takes to find what moves and to draw a big window full of the city round each of those game
//cells, as it does it (CAreaScene), with the city going on meanwhile.  MINUTE is the minute of the day.
#define DRAW_TIME_SEED		1
#define DRAW_TIME_WIDTH		2560
#define DRAW_TIME_HEIGHT	1440
#define DRAW_TIME_THREADS	6		//As many as the game has at most.
#define DRAW_TIME_TICKS		400		//Before the first frame: people have set off by then.
#define DRAW_TIME_WARM		20		//Frames that aren't counted.  The air comes to rest and pictures are read.
#define DRAW_TIME_FRAMES	100


enum EDrawTime
{
	DT_Tick,
	DT_Find,
	DT_Draw,
	DT_Max,
};


//////////////////////////////////////////////////////////////////////////
//
// The middle one of them and the one that only one in twenty is longer than, in milliseconds.
//
//////////////////////////////////////////////////////////////////////////
static void PrintTimes(const char* szName, int64* piMicroseconds)
{
	QuickSort(&ComparePrimitive<int64>, piMicroseconds, sizeof(int64), DRAW_TIME_FRAMES);
	printf("  %s %.2f (%.2f)", szName, (double)piMicroseconds[DRAW_TIME_FRAMES / 2] / 1000, (double)piMicroseconds[DRAW_TIME_FRAMES * 19 / 20] / 1000);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TimePlace(CCity* pcCity, CCitySimulation* pcSimulation, CAreaScene* pcScene, Ptr<CCityArea> pArea, SInt32Vec2 sMiddle, int64* piMilliseconds)
{
	int64	aaiTimes[DT_Max][DRAW_TIME_FRAMES];
	int64	aiAt[DT_Max + 1];
	int64	iChoose;
	int32	iFrame;
	int32	i;

	iChoose = GetDebugMicroseconds();
	pArea->Choose(sMiddle, CITY_AREA_ALL_LEVELS, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
	pcScene->Find(pArea, pcCity, pcSimulation->GetThreads());
	iChoose = GetDebugMicroseconds() - iChoose;

	for (iFrame = -DRAW_TIME_WARM; iFrame < DRAW_TIME_FRAMES; iFrame++)
	{
		*piMilliseconds += 1000 / SIMULATION_TICKS_IN_SECOND;
		aiAt[DT_Tick] = GetDebugMicroseconds();
		pcSimulation->Tick();
		aiAt[DT_Find] = GetDebugMicroseconds();
		pcScene->FindMovers(pArea, pcSimulation, *piMilliseconds);
		aiAt[DT_Draw] = GetDebugMicroseconds();
		pcScene->Draw(pArea, pcSimulation, *piMilliseconds, 1.0f, false, false);
		aiAt[DT_Max] = GetDebugMicroseconds();
		for (i = 0; (iFrame >= 0) && (i < DT_Max); i++)
		{
			aaiTimes[i][iFrame] = aiAt[i + 1] - aiAt[i];
		}
	}

	printf("%d,%d:", sMiddle.x, sMiddle.y);
	PrintTimes("tick", aaiTimes[DT_Tick]);
	PrintTimes("find", aaiTimes[DT_Find]);
	PrintTimes("draw", aaiTimes[DT_Draw]);
	printf("  choose %.1f\n", (double)iChoose / 1000);
	fflush(stdout);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void TimePlaces(const char* szPictures, int32 iMinute, int iPlaces, char* aszPlaces[])
{
	Ptr<CCitySimulation>	pSimulation;
	Ptr<CCityArea>			pArea;
	CCity					cCity;
	CPictureStore			cStore;
	CAreaScene				cScene;
	SInt32Vec2				sMiddle;
	int64					iMilliseconds;
	int32					i;

	cCity.Init();
	MakeCity(&cCity, DRAW_TIME_SEED);
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), szPictures);
	pSimulation = OPMalloc<CCitySimulation>(&cCity, iMinute, (size)SIMULATION_PEOPLE_MOST, (size)TRAFFIC_VEHICLES_MOST, Lesser(NumHardwareThreads(), DRAW_TIME_THREADS));
	cScene.Init(&cCity, pSimulation->GetBehaviour(), &cStore, szPictures);
	pArea = OTMalloc<CCityArea>(cCity.GetGrid(), &cStore, DRAW_TIME_WIDTH, DRAW_TIME_HEIGHT, pSimulation->GetThreads());
	pArea->SetSteps(cCity.GetRecords(), cCity.GetRooms());
	for (i = 0; i < DRAW_TIME_TICKS; i++)
	{
		pSimulation->Tick();
	}

	printf("Milliseconds: the middle one of %d frames, and in brackets what one in twenty is longer than\n", DRAW_TIME_FRAMES);
	iMilliseconds = 0;
	for (i = 0; i < iPlaces; i++)
	{
		if (sscanf(aszPlaces[i], "%d,%d", &sMiddle.x, &sMiddle.y) == 2)
		{
			TimePlace(&cCity, &pSimulation, &cScene, pArea, sMiddle, &iMilliseconds);
		}
		else
		{
			printf("%s isn't X,Y\n", aszPlaces[i]);
		}
	}

	pArea = NULL;
	cScene.Kill();
	pSimulation = NULL;
	cStore.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
int main(int argc, char* argv[])
{
	int32	iMinute;

	if ((argc < 4) || (sscanf(argv[2], "%d", &iMinute) != 1) || (iMinute < 0) || (iMinute >= MINUTES_IN_DAY))
	{
		printf("drawtime PICTURES MINUTE X,Y...\n");
		return 1;
	}

	gcLogger.Init((const char*)NULL);
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();
	ImageChannelDescriptorInit();

	TimePlaces(argv[1], iMinute, argc - 3, argv + 3);

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	gcLogger.Kill();
	return 0;
}

