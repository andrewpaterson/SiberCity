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
#include "SiberCityLib/AreaDoors.h"
#include "SiberCityLib/AreaSways.h"
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/AreaMarks.h"
#include "SiberCityLib/AreaPanes.h"
#include "SiberCityLib/CityFileWriter.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityMap.h"
#include "SiberCityLib/CityReport.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/CitySmoke.h"
#include "SiberCityLib/PeoplePictures.h"
#include "SiberCityLib/PictureScreen.h"
#include "SiberCityLib/PictureStore.h"
#include "SiberCityLib/ProgramOptions.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageChannel.h"
#include "SupportLib/PNGWriter.h"


//Makes a city from the seed (1 if it isn't given) and says how big it is.  Kinds are every kind of building side by side,
//and not a city.  With a folder of pictures, the finished ones
//are read from its folder Finished and anything wrong with them is said; with --paint, the guides, sheets and masks of
//the first so many pictures still to make are written into it, with Pictures.txt, the list of them all, and the sheets of
//the buildings' walls.  With --out the
//city is written as the file the boards run it from (CityFormat.h), with everyone who lives in it as they are at --minute.
//
//--place is where the city is, a province or a city of PlantPlaces.h: its trees are those found there that there are
//pictures of, as common as they are there.  Without it every kind is as likely as any other.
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


enum EMakeCityOption
{
	MCO_Make,
	MCO_Seed,
	MCO_Relief,
	MCO_Place,
	MCO_Pictures,
	MCO_Paint,
	MCO_Screen,
	MCO_Cut,
	MCO_Out,
	MCO_View,
	MCO_To,
	MCO_Frames,
	MCO_Minute,
	MCO_Map,
	MCO_Rooms,
	MCO_Homes,
	MCO_Levels,
	MCO_Where,
	MCO_Max,
};


static const SProgramOption	gasOptions[MCO_Max] =
{
	{"--make", "city|kinds"},
	{"--seed", "<seed>"},
	{"--relief", "<fine cells>"},
	{"--place", "<Gauteng, Johannesburg>"},
	{"--pictures", "<folder>"},
	{"--paint", "<most>"},
	{"--screen", "<x,y>"},
	{"--cut", "<file>"},
	{"--out", "<file>"},
	{"--view", "<x,y,width,height>"},
	{"--to", "<the view's files>"},
	{"--frames", "<how many>"},
	{"--minute", "<of the day>"},
	{"--map", "<file>"},
	{"--rooms", "<x,y,storey>"},
	{"--homes", "<of each kind>"},
	{"--levels", "<how many>"},
	{"--where", "<a prop's number>"},
};


struct SMakeCityOptions
{
	bool		bKinds;
	uint32		uiSeed;
	int32		iRelief;
	int32		iPlace;		//CITY_NO_PLACE for none.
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
// False if what comes after it isn't what it wants.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadOption(SMakeCityOptions* psOptions, int32 iOption, const char* szValue)
{
	int32	iPaint;
	int		x;
	int		y;
	int		iWidth;
	int		iHeight;
	int		iStorey;

	switch (iOption)
	{
	case MCO_Make:
		psOptions->bKinds = StringCompare(szValue, "kinds") == 0;
		return psOptions->bKinds || (StringCompare(szValue, "city") == 0);

	case MCO_Seed:
		return ReadOptionSeed(szValue, &psOptions->uiSeed);

	case MCO_Relief:
		return ReadOptionNumber(szValue, 0, CITY_HEIGHTS_MOST, &psOptions->iRelief);

	case MCO_Place:
		psOptions->iPlace = FindPlantPlace(szValue);
		return CanChoosePlace(psOptions->iPlace);

	case MCO_Pictures:
		psOptions->szPictures = szValue;
		return true;

	case MCO_Paint:
		if (!ReadOptionNumber(szValue, 0, INT32_MAX, &iPaint))
		{
			return false;
		}
		psOptions->uiPaint = (size)iPaint;
		return true;

	case MCO_Screen:
		psOptions->bScreen = sscanf(szValue, "%d,%d", &x, &y) == 2;
		if (psOptions->bScreen)
		{
			psOptions->sScreen.Init(x, y);
		}
		return psOptions->bScreen;

	case MCO_Cut:
		psOptions->szCut = szValue;
		return true;

	case MCO_Out:
		psOptions->szOut = szValue;
		return true;

	case MCO_View:
		psOptions->bView = (sscanf(szValue, "%d,%d,%d,%d", &x, &y, &iWidth, &iHeight) == 4) && (iWidth > 0) && (iHeight > 0);
		if (psOptions->bView)
		{
			psOptions->sView.Init(x, y);
			psOptions->sViewSize.Init(iWidth, iHeight);
		}
		return psOptions->bView;

	case MCO_To:
		psOptions->szViewTo = szValue;
		return true;

	case MCO_Frames:
		return ReadOptionNumber(szValue, 0, INT32_MAX, &psOptions->iFrames);

	case MCO_Minute:
		return ReadOptionNumber(szValue, 0, MINUTES_IN_DAY - 1, &psOptions->iMinute);

	case MCO_Map:
		psOptions->szMap = szValue;
		return true;

	case MCO_Rooms:
		psOptions->bRooms = sscanf(szValue, "%d,%d,%d", &x, &y, &iStorey) == 3;
		if (psOptions->bRooms)
		{
			psOptions->sRooms.Init(x, y);
			psOptions->iStorey = iStorey;
		}
		return psOptions->bRooms;

	case MCO_Homes:
		return ReadOptionNumber(szValue, 0, INT32_MAX, &psOptions->iHomes);

	case MCO_Levels:
		return ReadOptionNumber(szValue, 0, CITY_LEVELS_MAX, &psOptions->iLevels);

	case MCO_Where:
		return ReadOptionNumber(szValue, 0, INT32_MAX, &psOptions->iWhere);
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool ReadOptions(int argc, char* argv[], SMakeCityOptions* psOptions)
{
	const char*	szValue;
	int32		iOption;
	int			i;

	psOptions->bKinds = false;
	psOptions->uiSeed = 1;
	psOptions->iRelief = CITY_RELIEF;
	psOptions->iPlace = CITY_NO_PLACE;
	psOptions->szPictures = NULL;
	psOptions->uiPaint = 0;
	psOptions->bScreen = false;
	psOptions->szCut = NULL;
	psOptions->szOut = NULL;
	psOptions->bView = false;
	psOptions->szViewTo = NULL;
	psOptions->iFrames = 0;
	psOptions->iMinute = SIMULATION_START_MINUTE;
	psOptions->iLevels = CITY_LEVELS_MAX;
	psOptions->iWhere = -1;
	psOptions->szMap = NULL;
	psOptions->bRooms = false;
	psOptions->iHomes = 0;
	i = 1;
	while (i < argc)
	{
		iOption = ReadProgramOption(gasOptions, MCO_Max, argc, argv, &i, &szValue);
		if (!ReadOption(psOptions, iOption, szValue))
		{
			return false;
		}
	}
	if (((psOptions->szCut != NULL) && !psOptions->bScreen) || (psOptions->bView != (psOptions->szViewTo != NULL)))
	{
		return false;
	}
	return ((psOptions->uiPaint == 0) && !psOptions->bScreen) || (psOptions->szPictures != NULL);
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
static bool PaintScreen(CCity* pcCity, CPictureStore* pcStore, SMakeCityOptions* psOptions)
{
	CPictureScreen	cScreen;
	bool			bResult;

	if (!pcCity->GetGrid()->IsInside(psOptions->sScreen.x, psOptions->sScreen.y))
	{
		printf("%d,%d isn't in the city\n", (int)psOptions->sScreen.x, (int)psOptions->sScreen.y);
		return false;
	}

	cScreen.Init(pcCity->GetGrid(), pcStore, psOptions->sScreen, PAINTED_SCREEN_SIZE, PAINTED_SCREEN_SIZE);
	bResult = (psOptions->szCut != NULL) ? CutScreen(&cScreen, psOptions) : WriteScreen(&cScreen, psOptions);
	cScreen.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool SaveView(CCity* pcCity, CPictureStore* pcStore, SMakeCityOptions* psOptions)
{
	Ptr<CCitySimulation>	pSimulation;
	CAreaMovers				cMovers;
	CAreaChanges			cChanges;
	CAreaDoors				cDoors;
	CAreaSways				cSways;
	CAreaMarks				cMarks;
	CAreaPanes				cPanes;
	CCityAir				cAir;
	CSmokeSources			cSmokeSources;
	CCitySmoke				cSmoke;
	Ptr<CCityArea>			pArea;
	char					szFileName[1024];
	int64					iMilliseconds;
	int32					iFrame;
	int32					iTick;
	bool					bResult;

	pSimulation = OPMalloc<CCitySimulation>(pcCity, psOptions->iMinute);
	cMovers.Init(pcCity->GetGrid(), pcStore, psOptions->szPictures);
	cChanges.Init(pcCity->GetGrid(), pcStore, pcCity->GetRooms());
	cDoors.Init(pcStore);
	cSways.Init(pcCity->GetGrid(), pcStore, psOptions->szPictures);
	cMarks.Init(pcCity->GetGrid(), psOptions->szPictures);
	cPanes.Init(pcStore, pcCity->GetRooms());
	cAir.Init(pcCity->GetGrid(), false);
	cSmokeSources.Init(pcCity->GetGrid());
	cSmoke.Init(&cSmokeSources);
	pArea = OTMalloc<CCityArea>(pcCity->GetGrid(), pcStore, psOptions->sViewSize.x, psOptions->sViewSize.y);
	bResult = true;
	pArea->Choose(psOptions->sView, psOptions->iLevels, SInt32Vec2(0, 0), CITY_AREA_OWN_GROUND);
	cChanges.Find(pArea);
	cDoors.Find(pArea);
	cSways.Find(pArea, NULL);
	cPanes.Find(pArea, NULL);
	iFrame = 0;
	iMilliseconds = 0;
	do
	{
		cChanges.Choose(pArea, &pSimulation, pSimulation->GetTicks());
		cDoors.Choose(pArea, &pSimulation, pSimulation->GetTicks());
		cAir.MoveTo(iMilliseconds, pArea->GetMiddle(), pSimulation->GetTraffic());
		cSways.Choose(pArea, &cAir, iMilliseconds, NULL);
		cMovers.Find(pArea, &pSimulation, pSimulation->GetTicks(), &cAir, iMilliseconds);
		cMarks.Find(pArea, &pSimulation, &cMovers);
		cPanes.Choose(&pSimulation, pSimulation->GetTicks(), &cMarks, &cMarks);
		cSmoke.Find(&pArea, &cAir, iMilliseconds, &cPanes, cMovers.GetFlames());
		pArea->Draw(&cSmoke);
		snprintf(szFileName, sizeof(szFileName), (psOptions->iFrames > 0) ? "%s-%04d.png" : "%s.png", psOptions->szViewTo, (int)iFrame);
		bResult = bResult && SavePNG(pArea->GetImage(), szFileName);
		for (iTick = 0; iTick < MAKE_CITY_VIEW_TICKS; iTick++)
		{
			pSimulation->Tick();
			iMilliseconds += 1000 / SIMULATION_TICKS_IN_SECOND;
		}
		iFrame++;
	}
	while (bResult && (iFrame < psOptions->iFrames));
	printf(bResult ? "%s has the view\n" : "%s: can't be written\n", psOptions->szViewTo);
	pArea = NULL;
	cSmoke.Kill();
	cSmokeSources.Kill();
	cAir.Kill();
	cPanes.Kill();
	cMarks.Kill();
	cSways.Kill();
	cDoors.Kill();
	cChanges.Kill();
	cMovers.Kill();
	pSimulation = NULL;
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool PrintRooms(CCity* pcCity, SMakeCityOptions* psOptions)
{
	CChars	szPlan;

	if (pcCity->GetRooms()->GetCell(psOptions->sRooms.x, psOptions->sRooms.y, psOptions->iStorey) == NULL)
	{
		printf("%d,%d has no rooms on storey %d\n", (int)psOptions->sRooms.x, (int)psOptions->sRooms.y, (int)psOptions->iStorey);
		return false;
	}
	szPlan.Init();
	pcCity->GetRooms()->DrawPlan(&szPlan, pcCity->GetLayout()->GetCell(psOptions->sRooms.x, psOptions->sRooms.y)->uiLot, psOptions->iStorey);
	printf("%s", szPlan.Text());
	szPlan.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void PrintWhere(CCity* pcCity, int32 iProp)
{
	SCityProp*	psProp;
	size		uiNum;
	int32		x;
	int32		y;

	for (y = 0; y < pcCity->GetLayout()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetLayout()->GetWidth(); x++)
		{
			for (uiNum = pcCity->GetGrid()->GetProps(x, y, &psProp); uiNum > 0; uiNum--, psProp++)
			{
				if ((int32)psProp->uiProp == iProp)
				{
					printf("%d,%d,%d\n", (int)x, (int)y, (int)(pcCity->GetGrid()->GetPropPlace(x, y, psProp).z - pcCity->GetGrid()->GetGroundHeight(x, y)));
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
static void PrintHomes(CCity* pcCity, int32 iMost)
{
	SCityHome*	psHome;
	SCityRoom*	psRoom;
	size		ui;
	int32		iKind;
	int32		iFound;

	for (iKind = HK_None + 1; iKind < HK_Max; iKind++)
	{
		iFound = 0;
		for (ui = 0; (ui < pcCity->GetRooms()->NumHomes()) && (iFound < iMost); ui++)
		{
			psHome = pcCity->GetRooms()->GetHome(ui);
			if (psHome->uiKind == iKind)
			{
				psRoom = pcCity->GetRooms()->GetRoom(psHome->uiFirstRoom);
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
static bool WriteLivedIn(CCity* pcCity, SMakeCityOptions* psOptions)
{
	Ptr<CCitySimulation>	pSimulation;
	CCityBehaviour*			pcPeople;
	bool					bResult;

	pcPeople = NULL;
	if (!psOptions->bKinds)
	{
		pSimulation = OPMalloc<CCitySimulation>(pcCity, psOptions->iMinute);
		pcPeople = pSimulation->GetBehaviour();
	}
	bResult = WriteCity(pcCity, pcPeople, psOptions->szOut);
	printf(bResult ? "%s is written, with %d people\n" : "%s: can't be written\n", psOptions->szOut, (pcPeople != NULL) ? (int)pcPeople->NumWhos() : 0);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool RunMakeCity(SMakeCityOptions* psOptions)
{
	CCity			cCity;
	CPictureStore	cStore;
	CPeoplePictures	cPeople;
	CChars			szReport;
	bool			bResult;

	cCity.Init();
	if (psOptions->bKinds)
	{
		MakeCityOfKinds(&cCity, psOptions->uiSeed);
	}
	else
	{
		MakeCity(&cCity, psOptions->uiSeed, CITY_CELLS_IN_KILOMETRE, CITY_CELLS_IN_KILOMETRE, psOptions->iRelief, 1, psOptions->iPlace);
	}
	szReport.Init();
	ReportCity(cCity.GetGrid(), cCity.GetPictures(), &szReport);
	ReportHills(&cCity, &szReport);
	cCity.GetRooms()->Report(&szReport);
	szReport.Append((uint64)cCity.GetMade()->uiRoomsCutOff)->Append(" homes can't be got into\n");
	szReport.Append((uint64)cCity.GetMade()->uiFurnishings)->Append(" things stand in the rooms\n");
	printf("%s", szReport.Text());
	szReport.Kill();

	bResult = true;
	cStore.Init(cCity.GetGrid(), cCity.GetPictures(), psOptions->szPictures);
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
		bResult = PaintScreen(&cCity, &cStore, psOptions);
	}
	if (bResult && psOptions->bView)
	{
		bResult = SaveView(&cCity, &cStore, psOptions);
	}
	if (bResult)
	{
		PrintHomes(&cCity, psOptions->iHomes);
	}
	if (bResult && (psOptions->iWhere >= 0))
	{
		PrintWhere(&cCity, psOptions->iWhere);
	}
	if (bResult && psOptions->bRooms)
	{
		bResult = PrintRooms(&cCity, psOptions);
	}
	if (bResult && (psOptions->szMap != NULL))
	{
		bResult = SavePNG(DrawCityMap(cCity.GetLayout(), CMC_Use, MAKE_CITY_MAP_SCALE, LT_Transient), (char*)psOptions->szMap);
		printf(bResult ? "%s has the map\n" : "%s: can't be written\n", psOptions->szMap);
	}
	if (bResult && (psOptions->szOut != NULL))
	{
		bResult = WriteLivedIn(&cCity, psOptions);
	}
	cStore.Kill();
	cCity.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: each tool starts the libraries that it uses, and ends them the other way round.
int __cdecl main(int argc, char* argv[])
{
	SMakeCityOptions	sOptions;
	bool				bResult;

	if (!ReadOptions(argc, argv, &sOptions))
	{
		PrintUsage("MakeCity", gasOptions, MCO_Max);
		return 1;
	}

	gcLogger.Init((const char*)NULL);
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();
	ImageChannelDescriptorInit();

	bResult = RunMakeCity(&sOptions);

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

