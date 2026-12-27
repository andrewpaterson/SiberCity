/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MakeCity

Codaphela MakeCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MakeCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MakeCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/LeakDetector.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "SiberCityLib/AreaChanges.h"
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityFile.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityMap.h"
#include "SiberCityLib/CityReport.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/PeoplePictures.h"
#include "SiberCityLib/PictureScreen.h"
#include "SiberCityLib/PictureStore.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "SupportLib/PNGWriter.h"


//MakeCity [--make city|kinds] [--seed <seed>] [--relief <fine cells>] [--pictures <folder>] [--paint <most>] [--screen <x,y>]
//    [--cut <file>] [--out <file>] [--view <x,y,width,height> --to <files>] [--frames <how many>] [--minute <of the day>]
//    [--map <file>] [--rooms <x,y,storey>] [--homes <of each kind>] [--levels <how many>] [--where <a prop's number>]
//
//Makes a city from the seed (1 if it isn't given) and says how big it is.  Kinds are every kind of building side by side,
//and not a city.  With a folder of pictures, the finished ones
//are read from its folder Finished and anything wrong with them is said; with --paint, the guides, sheets and masks of
//the first so many pictures still to make are written into it, with Pictures.txt, the list of them all, and the sheets of
//the buildings' walls.  With --out the
//city is written as the file the boards run it from (CityFormat.h), with everyone who lives in it as they are at --minute.
//
//--screen is for painting many pictures at once: the place round a game cell is written as one picture into the folder
//Screens, and what's in it is said.  With --cut as well, the file it names is that picture painted, and each picture
//that isn't finished is cut out of it into the folder Finished.
//
//--view saves what's seen round a game cell, in full colour and with everyone who's out, as <files>.png.  With --frames
//it's as many pictures, <files>-0000.png and on, each a little later than the last.
//
//--map saves the whole city from above as a .png, coloured by what each lot is for, two pixels to a game cell.
//
//--levels is how many levels of buildings --view shows, from the ground up, so that what's in them is seen.
//
//--where writes out which game cells a prop is in, by its number in Props.h, and how high.
//
//--homes writes out where a few of each kind of home are, as --rooms has them.
//
//--rooms writes out the plan of a storey of the building a game cell is in.  Storey 0 is the ground's.
#define MAKE_CITY_MAP_SCALE		2
#define MAKE_CITY_VIEW_TICKS	2		//Between two pictures: 10 a second.
#define MAKE_CITY_USAGE		"MakeCity [--make city|kinds] [--seed <seed>] [--relief <fine cells>] [--pictures <folder>] [--paint <most>] [--screen <x,y>] [--cut <file>] [--out <file>] [--view <x,y,width,height> --to <files>] [--frames <how many>] [--minute <of the day>] [--map <file>] [--rooms <x,y,storey>] [--homes <of each kind>] [--levels <how many>] [--where <a prop's number>]\n"


struct SMakeCityOptions
{
	bool		bKinds;
	uint32		uiSeed;
	int32		iRelief;
	const char*	szPictures;
	size		uiPaint;
	bool		bScreen;
	SInt32Vec2	sScreen;
	const char*	szCut;
	const char*	szOut;
	bool		bView;
	SInt32Vec2	sView;
	SInt32Vec2	sViewSize;
	const char*	szViewTo;
	int32		iFrames;		//0: one picture, without a number.
	int32		iMinute;
	int32		iLevels;
	int32		iWhere;			//The number of a prop, or -1.
	const char*	szMap;
	bool		bRooms;
	int32		iHomes;		//Of each kind, to say where they are.
	SInt32Vec2	sRooms;
	int32		iStorey;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool ReadOptions(int argc, char* argv[], SMakeCityOptions* psOptions)
{
	int	i;
	int	x;
	int	y;
	int	iWidth;
	int	iHeight;
	int	iStorey;

	psOptions->bKinds = false;
	psOptions->uiSeed = 1;
	psOptions->iRelief = CITY_RELIEF;
	psOptions->szPictures = NULL;
	psOptions->uiPaint = 0;
	psOptions->bScreen = false;
	psOptions->szCut = NULL;
	psOptions->szOut = NULL;
	psOptions->bView = false;
	psOptions->szViewTo = NULL;
	psOptions->iFrames = 0;
	psOptions->iMinute = 8 * 60;
	psOptions->iLevels = CITY_LEVELS_MAX;
	psOptions->iWhere = -1;
	psOptions->szMap = NULL;
	psOptions->bRooms = false;
	psOptions->iHomes = 0;
	for (i = 1; i + 1 < argc; i += 2)
	{
		if (StringCompare(argv[i], "--seed") == 0)
		{
			psOptions->uiSeed = (uint32)strtoul(argv[i + 1], NULL, 10);
		}
		else if ((StringCompare(argv[i], "--make") == 0) && ((StringCompare(argv[i + 1], "city") == 0) || (StringCompare(argv[i + 1], "kinds") == 0)))
		{
			psOptions->bKinds = StringCompare(argv[i + 1], "kinds") == 0;
		}
		else if (StringCompare(argv[i], "--relief") == 0)
		{
			psOptions->iRelief = (int32)strtoul(argv[i + 1], NULL, 10);
		}
		else if (StringCompare(argv[i], "--pictures") == 0)
		{
			psOptions->szPictures = argv[i + 1];
		}
		else if (StringCompare(argv[i], "--paint") == 0)
		{
			psOptions->uiPaint = (size)strtoul(argv[i + 1], NULL, 10);
		}
		else if ((StringCompare(argv[i], "--screen") == 0) && (sscanf(argv[i + 1], "%d,%d", &x, &y) == 2))
		{
			psOptions->bScreen = true;
			psOptions->sScreen.Init(x, y);
		}
		else if (StringCompare(argv[i], "--cut") == 0)
		{
			psOptions->szCut = argv[i + 1];
		}
		else if (StringCompare(argv[i], "--out") == 0)
		{
			psOptions->szOut = argv[i + 1];
		}
		else if ((StringCompare(argv[i], "--view") == 0) && (sscanf(argv[i + 1], "%d,%d,%d,%d", &x, &y, &iWidth, &iHeight) == 4) && (iWidth > 0) && (iHeight > 0))
		{
			psOptions->bView = true;
			psOptions->sView.Init(x, y);
			psOptions->sViewSize.Init(iWidth, iHeight);
		}
		else if (StringCompare(argv[i], "--to") == 0)
		{
			psOptions->szViewTo = argv[i + 1];
		}
		else if (StringCompare(argv[i], "--levels") == 0)
		{
			psOptions->iLevels = atoi(argv[i + 1]);
		}
		else if (StringCompare(argv[i], "--where") == 0)
		{
			psOptions->iWhere = atoi(argv[i + 1]);
		}
		else if (StringCompare(argv[i], "--map") == 0)
		{
			psOptions->szMap = argv[i + 1];
		}
		else if (StringCompare(argv[i], "--homes") == 0)
		{
			psOptions->iHomes = atoi(argv[i + 1]);
		}
		else if ((StringCompare(argv[i], "--rooms") == 0) && (sscanf(argv[i + 1], "%d,%d,%d", &x, &y, &iStorey) == 3))
		{
			psOptions->bRooms = true;
			psOptions->sRooms.Init(x, y);
			psOptions->iStorey = (int32)iStorey;
		}
		else if (StringCompare(argv[i], "--frames") == 0)
		{
			psOptions->iFrames = (int32)strtoul(argv[i + 1], NULL, 10);
		}
		else if (StringCompare(argv[i], "--minute") == 0)
		{
			psOptions->iMinute = (int32)strtoul(argv[i + 1], NULL, 10);
		}
		else
		{
			return false;
		}
	}
	if (((psOptions->szCut != NULL) && !psOptions->bScreen) || (psOptions->bView != (psOptions->szViewTo != NULL)))
	{
		return false;
	}
	return (i == argc) && (((psOptions->uiPaint == 0) && !psOptions->bScreen) || (psOptions->szPictures != NULL));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool WriteScreen(CPictureScreen* pcScreen, SMakeCityOptions* psOptions)
{
	CFileUtil	cFileUtil;
	CChars		szReport;
	CChars		szFileName;
	bool		bResult;

	szReport.Init();
	pcScreen->Report(&szReport);
	szFileName.Init(psOptions->szPictures);
	szFileName.Append(_FS_ "Screens");
	cFileUtil.TouchDir(szFileName.Text());
	szFileName.Append(_FS_)->Append(psOptions->sScreen.x)->Append(",")->Append(psOptions->sScreen.y)->Append(".png");
	bResult = pcScreen->GetPicture()->Save(szFileName.Text());
	printf(bResult ? "%s%s is to be painted\n" : "%s%s: can't be written\n", szReport.Text(), szFileName.Text());
	szFileName.Kill();
	szReport.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool CutScreen(CPictureScreen* pcScreen, SMakeCityOptions* psOptions)
{
	CColourPicture	cPainted;
	bool			bResult;

	cPainted.Init();
	bResult = cPainted.Load(psOptions->szCut) && (cPainted.GetWidth() == PAINTED_SCREEN_SIZE) && (cPainted.GetHeight() == PAINTED_SCREEN_SIZE);
	if (bResult)
	{
		printf("%d pictures are cut out of %s\n", (int)pcScreen->CutAll(&cPainted), psOptions->szCut);
	}
	else
	{
		printf("%s: can't be read, or isn't a screen's size\n", psOptions->szCut);
	}
	cPainted.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool PaintScreen(CCityMaker* pcMaker, CPictureStore* pcStore, SMakeCityOptions* psOptions)
{
	CPictureScreen	cScreen;
	bool			bResult;

	if (!pcMaker->mcGrid.IsInside(psOptions->sScreen.x, psOptions->sScreen.y))
	{
		printf("%d,%d isn't in the city\n", (int)psOptions->sScreen.x, (int)psOptions->sScreen.y);
		return false;
	}

	cScreen.Init(&pcMaker->mcGrid, pcStore, psOptions->sScreen, PAINTED_SCREEN_SIZE, PAINTED_SCREEN_SIZE);
	bResult = (psOptions->szCut != NULL) ? CutScreen(&cScreen, psOptions) : WriteScreen(&cScreen, psOptions);
	cScreen.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SaveView(CCityMaker* pcMaker, CPictureStore* pcStore, SMakeCityOptions* psOptions)
{
	Ptr<CCitySimulation>	pSimulation;
	CAreaMovers				cMovers;
	CAreaChanges			cChanges;
	Ptr<CCityArea>			pArea;
	char					szFileName[1024];
	int32					iFrame;
	int32					iTick;
	bool					bResult;

	pSimulation = OPMalloc<CCitySimulation>(pcMaker, psOptions->iMinute);
	cMovers.Init(&pcMaker->mcGrid, pcStore, psOptions->szPictures);
	cChanges.Init(&pcMaker->mcGrid, pcStore, &pcMaker->mcRooms);
	pArea = OTMalloc<CCityArea>(&pcMaker->mcGrid, pcStore, psOptions->sViewSize.x, psOptions->sViewSize.y, BD_Max);
	bResult = pArea->Show(psOptions->sView, psOptions->iLevels);
	cChanges.Find(pArea);
	iFrame = 0;
	do
	{
		cChanges.Draw(pArea->GetImage(), &pSimulation, pSimulation->GetTicks());
		cMovers.Draw(pArea->GetImage(), pArea, &pSimulation);
		snprintf(szFileName, sizeof(szFileName), (psOptions->iFrames > 0) ? "%s-%04d.png" : "%s.png", psOptions->szViewTo, (int)iFrame);
		bResult = bResult && SavePNG(pArea->GetImage(), szFileName);
		cMovers.Erase(pArea->GetImage());
		for (iTick = 0; iTick < MAKE_CITY_VIEW_TICKS; iTick++)
		{
			pSimulation->Tick();
		}
		iFrame++;
	}
	while (bResult && (iFrame < psOptions->iFrames));
	printf(bResult ? "%s has the view\n" : "%s: can't be written\n", psOptions->szViewTo);
	pArea = NULL;
	cChanges.Kill();
	cMovers.Kill();
	pSimulation = NULL;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool PrintRooms(CCityMaker* pcMaker, SMakeCityOptions* psOptions)
{
	CChars	szPlan;

	if (pcMaker->mcRooms.GetCell(psOptions->sRooms.x, psOptions->sRooms.y, psOptions->iStorey) == NULL)
	{
		printf("%d,%d has no rooms on storey %d\n", (int)psOptions->sRooms.x, (int)psOptions->sRooms.y, (int)psOptions->iStorey);
		return false;
	}
	szPlan.Init();
	pcMaker->mcRooms.DrawPlan(&szPlan, pcMaker->mcLayout.GetCell(psOptions->sRooms.x, psOptions->sRooms.y)->uiLot, psOptions->iStorey);
	printf("%s", szPlan.Text());
	szPlan.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void PrintWhere(CCityMaker* pcMaker, int32 iProp)
{
	SCityProp*	psProp;
	size		uiNum;
	int32		x;
	int32		y;

	for (y = 0; y < pcMaker->mcLayout.GetDepth(); y++)
	{
		for (x = 0; x < pcMaker->mcLayout.GetWidth(); x++)
		{
			for (uiNum = pcMaker->mcGrid.GetProps(x, y, &psProp); uiNum > 0; uiNum--, psProp++)
			{
				if ((int32)psProp->uiProp == iProp)
				{
					printf("%d,%d,%d\n", (int)x, (int)y, (int)(pcMaker->mcGrid.GetPropPlace(x, y, psProp).z - pcMaker->mcGrid.GetGroundHeight(x, y)));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of the first room of each.
//
//////////////////////////////////////////////////////////////////////////
static void PrintHomes(CCityMaker* pcMaker, int32 iMost)
{
	SCityHome*	psHome;
	SCityRoom*	psRoom;
	size		ui;
	int32		iKind;
	int32		iFound;

	for (iKind = HK_None + 1; iKind < HK_Max; iKind++)
	{
		iFound = 0;
		for (ui = 0; (ui < pcMaker->mcRooms.NumHomes()) && (iFound < iMost); ui++)
		{
			psHome = pcMaker->mcRooms.GetHome(ui);
			if (psHome->uiKind == iKind)
			{
				psRoom = pcMaker->mcRooms.GetRoom(psHome->uiFirstRoom);
				printf("%s: %d,%d,%d\n", gaszHomeNames[iKind], (int)(psRoom->uiX + psRoom->uiWidth / 2), (int)(psRoom->uiY + psRoom->uiDepth / 2), (int)psRoom->uiStorey);
				iFound++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With everyone in it at the minute that's asked for.  Nobody lives among the kinds of building.
//
//////////////////////////////////////////////////////////////////////////
static bool WriteLivedIn(CCityMaker* pcMaker, CPictureStore* pcStore, SMakeCityOptions* psOptions)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	bool					bResult;

	pcPeople = NULL;
	if (!psOptions->bKinds)
	{
		pSimulation = OPMalloc<CCitySimulation>(pcMaker, psOptions->iMinute);
		pcPeople = pSimulation->GetBehaviour();
	}
	bResult = WriteCity(pcMaker, pcStore, pcPeople, psOptions->szOut);
	printf(bResult ? "%s is written, with %d people\n" : "%s: can't be written\n", psOptions->szOut, (pcPeople != NULL) ? (int)pcPeople->NumWhos() : 0);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool MakeCity(SMakeCityOptions* psOptions)
{
	CCityMaker		cMaker;
	CPictureStore	cStore;
	CPeoplePictures	cPeople;
	CChars			szReport;
	bool			bResult;

	cMaker.Init();
	if (psOptions->bKinds)
	{
		cMaker.MakeKinds(psOptions->uiSeed);
	}
	else
	{
		cMaker.Make(psOptions->uiSeed, CITY_CELLS_IN_KILOMETRE, CITY_CELLS_IN_KILOMETRE, psOptions->iRelief);
	}
	szReport.Init();
	ReportCity(&cMaker.mcGrid, &cMaker.mcPictures, &szReport);
	ReportHills(&cMaker, &szReport);
	cMaker.mcRooms.Report(&szReport);
	szReport.Append((uint64)cMaker.muiRoomsCutOff)->Append(" homes can't be got into\n");
	szReport.Append((uint64)cMaker.muiFurnishings)->Append(" things stand in the rooms\n");
	printf("%s", szReport.Text());
	szReport.Kill();

	bResult = true;
	cStore.Init(&cMaker.mcGrid, &cMaker.mcPictures, psOptions->szPictures);
	if (psOptions->szPictures != NULL)
	{
		printf("%d of %d pictures are finished\n%s", (int)cStore.NumFinished(), (int)cStore.NumToPaint(), cStore.GetProblems());
		cPeople.Init(psOptions->szPictures);
		printf("%s%s", cPeople.GetProblems(), cPeople.GetPaintingProblems());
		cPeople.Kill();
	}
	if (psOptions->uiPaint != 0)
	{
		bResult = cStore.WriteForPainting(psOptions->uiPaint) && WriteFacadeSheets(psOptions->szPictures);
		printf(bResult ? "%s has what's needed to paint more\n" : "%s: can't be written\n", psOptions->szPictures);
	}
	if (bResult && psOptions->bScreen)
	{
		bResult = PaintScreen(&cMaker, &cStore, psOptions);
	}
	if (bResult && psOptions->bView)
	{
		bResult = SaveView(&cMaker, &cStore, psOptions);
	}
	if (bResult)
	{
		PrintHomes(&cMaker, psOptions->iHomes);
	}
	if (bResult && (psOptions->iWhere >= 0))
	{
		PrintWhere(&cMaker, psOptions->iWhere);
	}
	if (bResult && psOptions->bRooms)
	{
		bResult = PrintRooms(&cMaker, psOptions);
	}
	if (bResult && (psOptions->szMap != NULL))
	{
		bResult = SavePNG(DrawCityMap(&cMaker.mcLayout, CMC_Use, MAKE_CITY_MAP_SCALE, LT_Transient), (char*)psOptions->szMap);
		printf(bResult ? "%s has the map\n" : "%s: can't be written\n", psOptions->szMap);
	}
	if (bResult && (psOptions->szOut != NULL))
	{
		bResult = WriteLivedIn(&cMaker, &cStore, psOptions);
	}
	cStore.Kill();
	cMaker.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	SMakeCityOptions	sOptions;
	bool				bResult;

	if (!ReadOptions(argc, argv, &sOptions))
	{
		printf(MAKE_CITY_USAGE);
		return 1;
	}

	gcLogger.Init((const char*)NULL);
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();
	ImageChannelDescriptorInit();

	bResult = MakeCity(&sOptions);

	ImageChannelDescriptorKill();
	ObjectsKill(false);
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	LeakDetection();
	gcLogger.Kill();
	return bResult ? 0 : 1;
}

