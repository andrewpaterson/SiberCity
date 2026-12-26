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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "SiberCityLib/CityMap.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CityReport.h"
#include "SiberCityLib/LevelGauge.h"
#include "SiberCityLib/PersonReport.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageColourConverter.h"
#include "SupportLib/PNGWriter.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/JewelTheme.h"
#include "AreaCanvasDraw.h"
#include "CityWindow.h"
#include "CityWindowTick.h"


#define CITY_WINDOW_PICTURES			"../../Pictures"
#define CITY_WINDOW_KEYS_TEXT			"Drag the map or the street, or cursor keys: another area.   The gauge, or Page Up, Page Down: levels.   F: follow.   Z: size.   M: map's colours.   C: board's.   N: new city.   Space: stop.   + and -: speed."

#define CITY_WINDOW_NOBODY_TEXT			"Click on someone to see what they're doing and why.\n\n"

#define CITY_WINDOW_ALL_LEVELS			41		//The tallest building's storeys and its roof.
#define CITY_WINDOW_STEP				4		//Game cells a cursor key moves the area by.
#define CITY_WINDOW_MARK				14		//Half the width of the mark on the map.
#define CITY_WINDOW_NEAR				20		//Game cells from the middle that someone who can't be seen may be.
#define CITY_WINDOW_CLICK				4		//How far the pointer may move in one, in the window's pixels.
#define CITY_WINDOW_TICK_MILLISECONDS	(1000 / SIMULATION_TICKS_IN_SECOND)
#define CITY_WINDOW_MOST_BEHIND			250		//Milliseconds.  Further than this it doesn't try to catch up.


//////////////////////////////////////////////////////////////////////////
//
// Before it is set up.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Init(void)
{
	PreInit();

	mcMaker.Init();
	mcStore.Init(&mcMaker.mcGrid, &mcMaker.mcPictures, NULL);
	mcMovers.Init(&mcMaker.mcGrid, &mcStore, NULL);
	mcChanges.Init(&mcMaker.mcGrid, &mcStore, &mcMaker.mcRooms);
	msMiddle.Init(CITY_WINDOW_MAP_WIDTH / 2, CITY_WINDOW_MAP_WIDTH / 2);
	msOffset.Init(0, 0);
	msMarked.Init(-1, -1);
	msPressed.Init(0, 0);
	msPressedMiddle.Init(0, 0);
	msPressedOffset.Init(0, 0);
	miLevels = CITY_WINDOW_ALL_LEVELS;
	miStartMinute = CITY_WINDOW_START_MINUTE;
	miPassMinutes = 0;
	miSpeed = 1;
	miBehind = 0;
	muiSeed = 1;
	meMapColours = CMC_District;
	miMapHour = -1;
	mbBoard = false;
	meColours = BD_Max;
	mbStopped = false;
	mbDragging = false;
	mbPulled = false;
	mbMoved = false;
	mbFollowing = false;
	muiChosen = BEHAVIOUR_NONE;
	miStorey = -1;
	miLevelsOutside = CITY_WINDOW_ALL_LEVELS;
	mbValid = false;
	mbInputs = false;
	mbExit = false;
	mbSnapshotExit = false;
	miSnapshotTicks = -1;
	miStartWho = -1;
	mszSnapshot.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The class's comment says what they are.  One it doesn't have, or that
// has no value after it, does nothing.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ReadArguments(int argc, char* argv[])
{
	const char*	szValue;
	int			i;

	for (i = 1; i < argc; i++)
	{
		if (strcmp(argv[i], CITY_WINDOW_ARGUMENT_EXIT) == 0)
		{
			mbSnapshotExit = true;
		}
		else if (i + 1 < argc)
		{
			szValue = argv[i + 1];
			if (strcmp(argv[i], CITY_WINDOW_ARGUMENT_SEED) == 0)
			{
				muiSeed = (uint32)strtoul(szValue, NULL, 10);
			}
			else if (strcmp(argv[i], CITY_WINDOW_ARGUMENT_PLACE) == 0)
			{
				ReadPlace(szValue);
			}
			else if (strcmp(argv[i], CITY_WINDOW_ARGUMENT_TIME) == 0)
			{
				ReadTime(szValue);
			}
			else if (strcmp(argv[i], CITY_WINDOW_ARGUMENT_PASS) == 0)
			{
				miPassMinutes = Greater(0, Lesser(atoi(szValue), SIMULATION_MINUTES_IN_DAY));
			}
			else if (strcmp(argv[i], CITY_WINDOW_ARGUMENT_WHO) == 0)
			{
				miStartWho = atoi(szValue);
			}
			else if (strcmp(argv[i], CITY_WINDOW_ARGUMENT_BOARD) == 0)
			{
				meColours = (strcmp(szValue, "SFT65") == 0) ? BD_SFT65 : ((strcmp(szValue, "HCP65") == 0) ? BD_HCP65 : BD_Max);
			}
			else if (strcmp(argv[i], CITY_WINDOW_ARGUMENT_MAP) == 0)
			{
				meMapColours = (ECityMapColours)Greater(0, Lesser(atoi(szValue), CMC_Max - 1));
			}
			else if (strcmp(argv[i], CITY_WINDOW_ARGUMENT_SNAPSHOT) == 0)
			{
				mszSnapshot.Set(szValue);
				miSnapshotTicks = CITY_WINDOW_SNAPSHOT_TICKS;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ReadPlace(const char* szPlace)
{
	int		x;
	int		y;
	int		iLevels;
	int		iRead;

	iRead = sscanf(szPlace, "%d,%d,%d", &x, &y, &iLevels);
	if (iRead >= 2)
	{
		msMiddle.Init(x, y);
	}
	if (iRead == 3)
	{
		miLevels = iLevels;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ReadTime(const char* szTime)
{
	int		iHour;
	int		iMinute;

	if (sscanf(szTime, "%d:%d", &iHour, &iMinute) == 2)
	{
		miStartMinute = Greater(0, Lesser(iHour * 60 + iMinute, SIMULATION_MINUTES_IN_DAY - 1));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The window, the city in it and its input, as the root holds the window.
// Run fails if anything here did.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWindow::Setup(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, int argc, char* argv[])
{
	Ptr<CFont>				pWhite;
	Ptr<CClearCanvasDraw>	pBackground;
	Ptr<CGridContainer>		pMain;

	ReadArguments(argc, argv);
	pBackground = OTMalloc<CClearCanvasDraw>(0);  //Coloured once there is a theme.
	mpWindow = OTMalloc<CWindow>("SiberCity", pcNativeFactory, OTMalloc<CCityWindowTick>(this), pBackground, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);
	mpWindow->SetContinuous(miSnapshotTicks >= 0);  //Otherwise nothing is drawn but when an area is chosen or its people move.

	//The font is white and coloured as it is drawn.
	pWhite = ReadTrueTypeFont("Resources/InterVariable.ttf", "Inter 13px", 13.0f, mpWindow->GetColourOrder());
	mbValid = pWhite.IsNotNull();
	if (mbValid)
	{
		mpFontColours = OTMalloc<CFontColours>(pWhite);
		mpTheme = CJewelTheme::CreateDarkTheme(mpWindow, mpFontColours);
		pBackground->SetColour(mpTheme->GetColour(TC_Panel));

		mpMapDraw = OTMalloc<CImageCanvasDraw>((CImageCel*)NULL);
		mpMap = OTMalloc<CCanvas>(mpWindow, mpMapDraw);
		mpMap->SetDesiredSize(CITY_WINDOW_MAP_WIDTH, CITY_WINDOW_MAP_WIDTH);
		mpMap->SetCanGetFocus(true);
		mpMap->AddInputAction(CIC_ActivateComponent, this, &CCityWindow::MapPressed);
		mpMap->AddInputAction(CIC_ContDragSelect, this, &CCityWindow::MapDragged);
		mpMap->AddInputAction(CIC_ExecuteComponent, this, &CCityWindow::LetGo);
		mpMap->AddInputAction(CIC_StopDragSelect, this, &CCityWindow::DragStopped);
		mpMap->AddInputAction(IAF_AnyKeyDown, NULL, this, &CCityWindow::KeyDown);

		mpLevelsDraw = OTMalloc<CLevelsCanvasDraw>(CITY_WINDOW_ALL_LEVELS, mpTheme->GetColour(TC_Panel), mpTheme->GetColour(TC_Editor), mpTheme->GetColour(TC_DimText));
		mpLevels = OTMalloc<CCanvas>(mpWindow, mpLevelsDraw);
		mpLevels->SetDesiredSize(CITY_WINDOW_LEVELS_WIDTH, CITY_WINDOW_MAP_WIDTH);
		mpLevels->SetCanGetFocus(true);
		mpLevels->SetCursor(NC_SizeNorthSouth);
		mpLevels->AddInputAction(CIC_ActivateComponent, this, &CCityWindow::LevelsPressed);
		mpLevels->AddInputAction(CIC_ContDragSelect, this, &CCityWindow::LevelsDragged);
		mpLevels->AddInputAction(CIC_ExecuteComponent, this, &CCityWindow::LetGo);
		mpLevels->AddInputAction(CIC_StopDragSelect, this, &CCityWindow::DragStopped);
		mpLevels->AddInputAction(IAF_AnyKeyDown, NULL, this, &CCityWindow::KeyDown);

		mpAreaDraw = OTMalloc<CAreaCanvasDraw>(mpTheme->GetColour(TC_Panel));
		mpAreaCanvas = OTMalloc<CCanvas>(mpWindow, mpAreaDraw);
		mpAreaCanvas->SetAlignment(CSH_Stretch, CSV_Stretch);
		mpAreaCanvas->SetCanGetFocus(true);
		mpAreaCanvas->SetCursor(NC_Move);
		mpAreaCanvas->AddInputAction(CIC_ActivateComponent, this, &CCityWindow::AreaPressed);
		mpAreaCanvas->AddInputAction(CIC_ContDragSelect, this, &CCityWindow::AreaDragged);
		mpAreaCanvas->AddInputAction(CIC_ExecuteComponent, this, &CCityWindow::AreaLetGo);
		mpAreaCanvas->AddInputAction(CIC_StopDragSelect, this, &CCityWindow::DragStopped);
		mpAreaCanvas->AddInputAction(IAF_AnyKeyDown, NULL, this, &CCityWindow::KeyDown);
		mpStatus = OTMalloc<CLabel>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(TC_Text)), "");
		mpPerson = OTMalloc<CLabel>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(TC_Text)), CITY_WINDOW_NOBODY_TEXT);
		mpPerson->SetMultiLine(true);
		mpPerson->SetAlignment(CSH_Left, CSV_Center);

		pMain = OTMalloc<CGridContainer>(mpWindow);
		pMain->SetInsets(8, 8, 8, 8);
		pMain->AddComponent(mpMap, 0, 0, 1, 1, 0, 1);  //What the map doesn't need is the area's.
		pMain->AddComponent(mpLevels, 1, 0, 1, 1, 0, 1);
		pMain->AddComponent(mpAreaCanvas, 2, 0, 1, 1, 1, 1);
		pMain->AddComponent(mpStatus, 0, 1, 3, 1, 0, 0);
		pMain->AddComponent(mpPerson, 0, 2, 3, 1, 0, 0);
		pMain->AddComponent(OTMalloc<CLabel>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(TC_Icon)), CITY_WINDOW_KEYS_TEXT), 0, 3, 3, 1, 0, 0);
		mpWindow->SetContainer(pMain);
		MakeCity();
		if (miStartWho >= 0)
		{
			Choose((uint16)Lesser(miStartWho, (int32)mpSimulation->GetBehaviour()->NumWhos() - 1));
			SetFollowing(true);
			ShowPerson();
		}

		mpInput = OTMalloc<CInput>((CNativeInput*)NULL);
		mbValid = mpInput->Read((char*)szInputDirectory);
		mpInput->AddNativeInput(pcNativeInput);
		mpInputSource = OTMalloc<CWindowInputSource>(mpInput);
		mcComponentInput.Init(&mpInputSource, &mpWindow);
		mbInputs = true;
		mcComponentInput.AddKeyboards();
		mcComponentInput.AddMice();
		mpWindow->SetComponentInput(&mcComponentInput);

		mpWindow->SetWindowSize(1280, 700);
		mpWindow->GetFocus()->SetFocus(mpMap);
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Class(void)
{
	U_Data(CCityMaker, mcMaker);
	U_Data(CPictureStore, mcStore);
	M_Pointer(mpSimulation);
	U_Data(CAreaMovers, mcMovers);
	M_Pointer(mpWindow);
	M_Pointer(mpFontColours);
	M_Pointer(mpTheme);
	M_Pointer(mpMap);
	M_Pointer(mpMapDraw);
	M_Pointer(mpAreaCanvas);
	M_Pointer(mpAreaDraw);
	M_Pointer(mpLevels);
	M_Pointer(mpLevelsDraw);
	M_Pointer(mpArea);
	M_Pointer(mpShown);
	M_Pointer(mpStatus);
	M_Pointer(mpPerson);
	M_Pointer(mpInput);
	M_Pointer(mpInputSource);
	U_Data(CComponentInput, mcComponentInput);
	U_Data(SInt32Vec2, msMiddle);
	U_Data(SInt32Vec2, msOffset);
	U_Data(SInt32Vec2, msMarked);
	U_Data(SInt32Vec2, msPressed);
	U_Data(SInt32Vec2, msPressedMiddle);
	U_Data(SInt32Vec2, msPressedOffset);
	U_Int32(miLevels);
	U_Int32(miStartMinute);
	U_Int32(miPassMinutes);
	U_Int32(miSpeed);
	U_Int32(miBehind);
	U_UInt32(muiSeed);
	U_Enum(meMapColours);
	U_Int32(miMapHour);
	U_Bool(mbBoard);
	U_Enum(meColours);
	U_Bool(mbStopped);
	U_Bool(mbDragging);
	U_Bool(mbPulled);
	U_Bool(mbMoved);
	U_Bool(mbFollowing);
	U_UInt16(muiChosen);
	U_Int32(miStorey);
	U_Int32(miLevelsOutside);
	U_Bool(mbValid);
	U_Bool(mbInputs);
	U_Bool(mbExit);
	U_Bool(mbSnapshotExit);
	U_Int32(miSnapshotTicks);
	U_Int32(miStartWho);
	U_String(mszSnapshot);
}


//////////////////////////////////////////////////////////////////////////
//
// Only this object's own members: the window and the input may already
// be freed.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Free(void)
{
	if (mbInputs)
	{
		mcComponentInput.Kill();
	}
	mcChanges.Kill();
	mcMovers.Kill();
	mcStore.Kill();
	mcMaker.Kill();
	mszSnapshot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWindow::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityWindow::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Runs the window until it is closed (if Setup worked), then takes the
// component input out of the window.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWindow::Run(void)
{
	if (mbValid)
	{
		mpWindow->Show();
	}
	if (mbInputs)
	{
		mpWindow->SetComponentInput(NULL);
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// The pointer may have moved many times since the last tick, but the area is
// only drawn where it is now.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Tick(Ptr<CWindow> pWindow, int64 iMilliseconds)
{
	if (mbMoved)
	{
		ShowArea();
	}
	if (!mbStopped)
	{
		//A snapshot is of the same moment however long it takes.
		Simulate((miSnapshotTicks >= 0) ? CITY_WINDOW_TICK_MILLISECONDS : iMilliseconds);
		pWindow->RequestTick((uint32)Greater(1, CITY_WINDOW_TICK_MILLISECONDS - miBehind));
	}
	if (miSnapshotTicks >= 0)
	{
		Snapshot(pWindow);
	}
	if (mbExit)
	{
		pWindow->Stop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The city's time goes on by the window's, and if anything happened the
// people are drawn where they are now.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Simulate(int64 iMilliseconds)
{
	int32	iMinute;
	int32	i;

	iMinute = mpSimulation->GetMinute();
	miBehind = (iMilliseconds > CITY_WINDOW_MOST_BEHIND - miBehind) ? CITY_WINDOW_MOST_BEHIND : miBehind + (int32)iMilliseconds;
	if (miBehind >= CITY_WINDOW_TICK_MILLISECONDS)
	{
		for (; miBehind >= CITY_WINDOW_TICK_MILLISECONDS; miBehind -= CITY_WINDOW_TICK_MILLISECONDS)
		{
			for (i = 0; i < miSpeed; i++)
			{
				mpSimulation->Tick();
			}
		}
		Follow();
		if (mbMoved)
		{
			ShowArea();
		}
		else
		{
			ShowMovers();
		}
		if (mpSimulation->GetMinute() != iMinute)
		{
			if ((meMapColours >= CMC_Traffic) && (mpSimulation->GetMinute() / 60 != miMapHour))
			{
				MarkMap();
			}
			ShowStatus();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The area itself isn't drawn again.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowMovers(void)
{
	mcMovers.Erase(mpShown);
	mcChanges.Draw(mpShown, &mpSimulation, mpSimulation->GetTicks());
	mcMovers.Draw(mpShown, mpArea, &mpSimulation);
	mpShown->Changed();
	mpAreaCanvas->Invalidate();
}


//////////////////////////////////////////////////////////////////////////
//
// The seed's city in place of the one there was, and the same place in it
// shown.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::MakeCity(void)
{
	int32	i;

	mpArea = NULL;
	msMarked.Init(-1, -1);
	mcChanges.Kill();
	mcMovers.Kill();
	mpSimulation = NULL;
	mcStore.Kill();
	mcMaker.Make(muiSeed);
	mcStore.Init(&mcMaker.mcGrid, &mcMaker.mcPictures, CITY_WINDOW_PICTURES);
	mpSimulation = OPMalloc<CCitySimulation>(&mcMaker, miStartMinute);
	for (i = 0; i < miPassMinutes * SIMULATION_TICKS_IN_MINUTE; i++)
	{
		mpSimulation->Tick();
	}
	mcMovers.Init(&mcMaker.mcGrid, &mcStore, CITY_WINDOW_PICTURES);
	mcChanges.Init(&mcMaker.mcGrid, &mcStore, &mcMaker.mcRooms);
	Choose(BEHAVIOUR_NONE);
	ShowArea();
}


//////////////////////////////////////////////////////////////////////////
//
// Draws the area chosen, the one time it's drawn, and says where it is.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowArea(void)
{
	int32	iDivide;

	msMiddle.Init(Greater(0, Lesser(msMiddle.x, mcMaker.mcGrid.GetWidth() - 1)), Greater(0, Lesser(msMiddle.y, mcMaker.mcGrid.GetDepth() - 1)));
	miLevels = Greater(1, Lesser(miLevels, CITY_WINDOW_ALL_LEVELS));
	iDivide = mbBoard ? 2 : 1;
	if (mpArea.IsNull() || ((int32)mpArea->GetImage()->GetWidth() != CITY_WINDOW_AREA_WIDTH / iDivide))
	{
		mpArea = OTMalloc<CCityArea>(&mcMaker.mcGrid, &mcStore, CITY_WINDOW_AREA_WIDTH / iDivide, CITY_WINDOW_AREA_HEIGHT / iDivide, meColours);
	}
	mpArea->Show(msMiddle, miLevels, msOffset);
	mbMoved = false;
	SetCanvasImage(mpAreaCanvas, mpAreaDraw, mpArea->GetImage());
	mpShown = mpAreaDraw->GetCel()->GetSourceImage();
	mpLevelsDraw->SetShown(miLevels);
	mpLevels->Invalidate();
	mcMovers.Forget();
	mcChanges.Find(mpArea);
	ShowMovers();
	if ((msMarked.x != msMiddle.x) || (msMarked.y != msMiddle.y))
	{
		MarkMap();
		msMarked = msMiddle;
	}
	ShowStatus();
}


//////////////////////////////////////////////////////////////////////////
//
// A canvas draws only images with their colours in the window's order.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::SetCanvasImage(Ptr<CCanvas> pCanvas, Ptr<CImageCanvasDraw> pDraw, Ptr<CImage> pImage)
{
	pDraw->SetCel(OTMalloc<CImageCel>(CImageColourConverter::ConvertColour(LT_Transient, pImage, mpWindow->GetColourOrder())));
	pCanvas->Invalidate();
}


//////////////////////////////////////////////////////////////////////////
//
// The map with a white diamond, the shape a screen's ground is on it,
// round where the area is.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::MarkMap(void)
{
	Ptr<CImage>	pMarked;
	ARGB32*		psPixels;
	int32		iWidth;
	int32		iHeight;
	int32		x;
	int32		y;

	pMarked = DrawCityMap(&mcMaker.mcLayout, meMapColours, 1, LT_Transient, mpSimulation->GetBehaviour()->GetLayers());
	miMapHour = mpSimulation->GetMinute() / 60;
	psPixels = (ARGB32*)pMarked->GetData();
	iWidth = (int32)pMarked->GetWidth();
	iHeight = (int32)pMarked->GetHeight();
	for (y = Greater(0, msMiddle.y - CITY_WINDOW_MARK); y <= Lesser(iHeight - 1, msMiddle.y + CITY_WINDOW_MARK); y++)
	{
		for (x = Greater(0, msMiddle.x - CITY_WINDOW_MARK); x <= Lesser(iWidth - 1, msMiddle.x + CITY_WINDOW_MARK); x++)
		{
			if (abs(x - msMiddle.x) + abs(y - msMiddle.y) == CITY_WINDOW_MARK)
			{
				psPixels[y * iWidth + x] = Set32BitColour((uint32)255, (uint32)255, (uint32)255, (uint32)255);
			}
		}
	}
	pMarked->Changed();
	SetCanvasImage(mpMap, mpMapDraw, pMarked);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowStatus(void)
{
	SLayoutCell*	psCell;
	SLayoutLot*		psLot;
	CCityBehaviour*	pcPeople;
	CChars			szStatus;

	pcPeople = mpSimulation->GetBehaviour();
	szStatus.Init("City ");
	szStatus.Append(muiSeed)->Append("   at ")->Append(msMiddle.x)->Append(", ")->Append(msMiddle.y)->Append(": ");
	psCell = mcMaker.mcLayout.GetCell(msMiddle.x, msMiddle.y);
	if ((psCell != NULL) && (psCell->uiLot != CITY_NONE))
	{
		psLot = mcMaker.mcLayout.GetLots()->Get(psCell->uiLot);
		szStatus.Append(gaszLotUseNames[psLot->eUse])->Append(", ")->Append(psLot->iStoreys)->Append(" storeys");
	}
	else
	{
		szStatus.Append("street");
	}
	szStatus.Append("   ")->Append(miLevels)->Append(" levels shown   map of ")->Append(gaszMapColourNames[meMapColours])->Append("   ");
	mpSimulation->AppendTime(&szStatus);
	szStatus.Append(mbStopped ? ", stopped" : "")->Append(", speed ")->Append(miSpeed)->Append(": ");
	szStatus.Append((uint64)pcPeople->NumWhos())->Append(" people, ")->Append((uint64)pcPeople->NumOut())->Append(" on their way, ")->Append((uint64)pcPeople->NumAtPosts())->Append(" at work or school, ")->Append((uint64)pcPeople->NumAsleep())->Append(" asleep   ");
	szStatus.Append((uint64)mcStore.NumFinished())->Append(" of ")->Append((uint64)mcStore.NumToPaint())->Append(" pictures finished");
	if (mbBoard)
	{
		szStatus.Append("   320 by 240");
	}
	mpStatus->SetText(szStatus.Text());
	szStatus.Kill();
	ShowPerson();
}


//////////////////////////////////////////////////////////////////////////
//
// The canvas may be larger than the map, which is at its top left.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::MapPressed(int x, int y)
{
	SetFollowing(false);
	StartDrag(mpMap, x, y);
	MoveTo(SInt32Vec2(x, y), SInt32Vec2(0, 0));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::MapDragged(int x, int y)
{
	if (mbDragging)
	{
		MoveTo(SInt32Vec2(x, y), SInt32Vec2(0, 0));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::LevelsPressed(int x, int y)
{
	StartDrag(mpLevels, x, y);
	SetLevels(GetGaugeLevelsAt(y, CITY_WINDOW_ALL_LEVELS, mpLevels->GetActualSize().y));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::LevelsDragged(int x, int y)
{
	if (mbDragging)
	{
		SetLevels(GetGaugeLevelsAt(y, CITY_WINDOW_ALL_LEVELS, mpLevels->GetActualSize().y));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AreaPressed(int x, int y)
{
	StartDrag(mpAreaCanvas, x, y);
	msPressed.Init(x, y);
	msPressedMiddle = msMiddle;
	msPressedOffset = msOffset;
	mbPulled = false;
}


//////////////////////////////////////////////////////////////////////////
//
// What was pressed stays under the pointer.  It's always worked out from
// where the drag began, so that nothing is lost to rounding, nor at the
// city's edge.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AreaDragged(int x, int y)
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	SInt32Vec2	sMiddle;
	SInt32Vec2	sOffset;

	mbPulled = mbPulled || (abs(x - msPressed.x) > CITY_WINDOW_CLICK) || (abs(y - msPressed.y) > CITY_WINDOW_CLICK);
	if (!mbDragging || !mbPulled || !GetAreaPoint(msPressed.x, msPressed.y, &sFrom) || !GetAreaPoint(x, y, &sTo))
	{
		return;
	}
	SetFollowing(false);
	sMiddle = msPressedMiddle;
	sOffset = msPressedOffset;
	mpArea->Move(&sMiddle, &sOffset, SInt32Vec2(sFrom.x - sTo.x, sFrom.y - sTo.y));
	MoveTo(sMiddle, sOffset);
}


//////////////////////////////////////////////////////////////////////////
//
// The button's come up.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::LetGo(int x, int y)
{
	if (mbDragging)
	{
		mpWindow->GetFocus()->StopDrag(FD_Select);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// It was a click if the area was never pulled.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AreaLetGo(int x, int y)
{
	SInt32Vec2	sPoint;

	if (mbDragging && !mbPulled && GetAreaPoint(x, y, &sPoint))
	{
		Choose(mcMovers.FindWhoAt(mpArea, sPoint));
		ShowMovers();
		ShowPerson();
	}
	LetGo(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the area's pixels is at a point on its canvas, though the area may not reach that far.  False if there isn't
// room for the area.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWindow::GetAreaPoint(int32 x, int32 y, SInt32Vec2* psPoint)
{
	SInt32Vec2	sArea;
	SInt32Vec2	sSpace;
	SInt32Vec2	sDrawn;

	sArea.Init((int32)mpArea->GetImage()->GetWidth(), (int32)mpArea->GetImage()->GetHeight());
	sSpace = mpAreaCanvas->GetActualSize();
	sDrawn = CAreaCanvasDraw::GetDrawnSize(sArea, sSpace);
	if ((sDrawn.x <= 0) || (sDrawn.y <= 0))
	{
		return false;
	}
	psPoint->Init((x - (sSpace.x - sDrawn.x) / 2) * sArea.x / sDrawn.x, (y - (sSpace.y - sDrawn.y) / 2) * sArea.y / sDrawn.y);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Someone, or BEHAVIOUR_NONE.  Whoever was being followed isn't any longer, if it's somebody else.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Choose(uint16 uiWho)
{
	if (uiWho != muiChosen)
	{
		SetFollowing(false);
	}
	muiChosen = uiWho;
	mcMovers.SetMarked(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::SetFollowing(bool bFollowing)
{
	bFollowing = bFollowing && (muiChosen != BEHAVIOUR_NONE);
	if (bFollowing && !mbFollowing)
	{
		miStorey = -1;
		miLevelsOutside = miLevels;
	}
	mbFollowing = bFollowing;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's followed is brought to the middle.  How many levels are shown changes only as they go in, up, down or out,
// so it can be changed by hand between those.  While they can't be seen, in a lift or in a building that isn't gone into,
// the area's where they are and shows as many levels as it did.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Follow(void)
{
	CCityBehaviour*	pcPeople;
	SPersonShown	sPerson;
	SInt32Vec2		sPlace;
	SInt32Vec2		sMiddle;
	SInt32Vec2		sOffset;
	int32			iStorey;

	if (!mbFollowing)
	{
		return;
	}
	pcPeople = mpSimulation->GetBehaviour();
	if (!pcPeople->GetShown(muiChosen, &sPerson))
	{
		sMiddle = GetPlaceCell(pcPeople->GetWalkers()->IsWalking(muiChosen) ? pcPeople->GetWalkers()->GetPlace(muiChosen) : pcPeople->GetPlace(muiChosen));
		if ((abs(sMiddle.x - msMiddle.x) > CITY_WINDOW_NEAR) || (abs(sMiddle.y - msMiddle.y) > CITY_WINDOW_NEAR))
		{
			MoveTo(sMiddle, SInt32Vec2(0, 0));
		}
		return;
	}
	sPlace.Init(sPerson.sPlace.x / WALK_UNITS, sPerson.sPlace.y / WALK_UNITS);
	iStorey = (mpSimulation->GetWays()->GetRoomAt(MakeCityPlace(sPlace, sPerson.iStorey)) != CITY_NONE) ? sPerson.iStorey : -1;
	if (iStorey != miStorey)
	{
		miLevelsOutside = (miStorey < 0) ? miLevels : miLevelsOutside;
		SetLevels((iStorey < 0) ? miLevelsOutside : iStorey * LEVELS_IN_STOREY + 1);
		miStorey = iStorey;
	}
	sPlace = GetMoverPlace(mpArea, sPerson.sPlace);
	sPlace.Init(sPlace.x - (int32)mpArea->GetImage()->GetWidth() / 2, sPlace.y - (int32)mpArea->GetImage()->GetHeight() / 2);
	sMiddle = msMiddle;
	sOffset = msOffset;
	mpArea->Move(&sMiddle, &sOffset, sPlace);
	MoveTo(sMiddle, sOffset);
}


//////////////////////////////////////////////////////////////////////////
//
// What whoever's chosen is doing and why, and under it who they are and their home.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowPerson(void)
{
	CCityBehaviour*	pcPeople;
	CChars			szPerson;

	if (muiChosen == BEHAVIOUR_NONE)
	{
		mpPerson->SetText(CITY_WINDOW_NOBODY_TEXT);
		return;
	}
	pcPeople = mpSimulation->GetBehaviour();
	szPerson.Init();
	pcPeople->Describe(&szPerson, muiChosen);
	szPerson.Append(mbFollowing ? "   (followed)\n" : "\n");
	AppendPersonReport(&szPerson, pcPeople, pcPeople->GetParts(), muiChosen);
	mpPerson->SetText(szPerson.Text());
	szPerson.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Let go, or another window is the active one.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::DragStopped(int x, int y)
{
	mbDragging = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The drag is given to the canvas wherever the pointer goes.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::StartDrag(Ptr<CCanvas> pCanvas, int32 x, int32 y)
{
	mpWindow->GetFocus()->SetFocus(pCanvas);
	mpWindow->GetFocus()->StartDrag(FD_Select, x, y);  //Which stops any drag there was, so only then is it dragging.
	mbDragging = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The area is drawn there at the next tick, if it isn't there already.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::MoveTo(SInt32Vec2 sMiddle, SInt32Vec2 sOffset)
{
	if ((sMiddle.x != msMiddle.x) || (sMiddle.y != msMiddle.y) || (sOffset.x != msOffset.x) || (sOffset.y != msOffset.y))
	{
		msMiddle = sMiddle;
		msOffset = sOffset;
		mbMoved = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The area is drawn with them at the next tick.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::SetLevels(int32 iLevels)
{
	if (iLevels != miLevels)
	{
		miLevels = iLevels;
		mbMoved = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::KeyDown(SComponentInputEvent* psEvent)
{
	psEvent->bPass = (psEvent->szName == NULL) || !Key(psEvent->szName);
}


//////////////////////////////////////////////////////////////////////////
//
// The cursor keys go the ways they point on the screen, which are along
// the city's diagonals.  False if it isn't one of the window's keys.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWindow::Key(const char* szName)
{
	mbFollowing = mbFollowing && (strncmp(szName, "Cursor", 6) != 0);
	if (StringCompare(szName, "Cursor Left") == 0)
	{
		msMiddle.Init(msMiddle.x - CITY_WINDOW_STEP / 2, msMiddle.y + CITY_WINDOW_STEP / 2);
	}
	else if (StringCompare(szName, "Cursor Right") == 0)
	{
		msMiddle.Init(msMiddle.x + CITY_WINDOW_STEP / 2, msMiddle.y - CITY_WINDOW_STEP / 2);
	}
	else if (StringCompare(szName, "Cursor Up") == 0)
	{
		msMiddle.Init(msMiddle.x - CITY_WINDOW_STEP, msMiddle.y - CITY_WINDOW_STEP);
	}
	else if (StringCompare(szName, "Cursor Down") == 0)
	{
		msMiddle.Init(msMiddle.x + CITY_WINDOW_STEP, msMiddle.y + CITY_WINDOW_STEP);
	}
	else if (StringCompare(szName, "Page Up") == 0)
	{
		miLevels++;
	}
	else if (StringCompare(szName, "Page Down") == 0)
	{
		miLevels--;
	}
	else if (StringCompare(szName, "Z") == 0)
	{
		mbBoard = !mbBoard;
	}
	else if (StringCompare(szName, "M") == 0)
	{
		meMapColours = (ECityMapColours)((meMapColours + 1) % CMC_Max);
		msMarked.Init(-1, -1);
	}
	else if (StringCompare(szName, "C") == 0)
	{
		meColours = (EBoard)((meColours + 1) % (BD_Max + 1));
		mpArea = NULL;
	}
	else if (StringCompare(szName, "F") == 0)
	{
		SetFollowing(!mbFollowing);
		ShowPerson();
		return true;
	}
	else if (StringCompare(szName, "N") == 0)
	{
		muiSeed++;
		MakeCity();
		return true;
	}
	else
	{
		return TimeKey(szName);
	}
	ShowArea();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The keys for the city's time, which leave the area as it is.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWindow::TimeKey(const char* szName)
{
	if (StringCompare(szName, "Space") == 0)
	{
		mbStopped = !mbStopped;
		miBehind = 0;
		SetSpeed(miSpeed);
	}
	else if ((StringCompare(szName, "=") == 0) || (StringCompare(szName, "Numpad +") == 0))
	{
		SetSpeed(miSpeed * 4);
	}
	else if ((StringCompare(szName, "-") == 0) || (StringCompare(szName, "Numpad -") == 0))
	{
		SetSpeed(miSpeed / 4);
	}
	else
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::SetSpeed(int32 iSpeed)
{
	miSpeed = Greater(1, Lesser(iSpeed, CITY_WINDOW_FASTEST));
	ShowStatus();
}


//////////////////////////////////////////////////////////////////////////
//
// Counts the ticks down, then saves the window as --snapshot's file.
// With --exit the window then closes.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Snapshot(Ptr<CWindow> pWindow)
{
	CFileUtil		cFileUtil;

	if (miSnapshotTicks == 0)
	{
		cFileUtil.TouchDir(mszSnapshot.Text(), true);
		SavePNG(pWindow->GetCanvas()->ReadPixels(), mszSnapshot.Text());
		mbExit = mbExit || mbSnapshotExit;
	}
	miSnapshotTicks--;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void InitCityWindowGlobals(void)
{
	gcLogger.Init();
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillCityWindowGlobals(void)
{
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	gcLogger.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The root holds the window while it runs on the host's window factory
// and input.  szInputDirectory has WinInputLib's XML device descriptions.
//
//////////////////////////////////////////////////////////////////////////
bool RunCityWindow(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, int argc, char* argv[])
{
	Ptr<CCityWindow>	pWindow;
	bool				bResult;

	//Validating every object each time one changes is too slow for the text's glyphs.  They are validated once at the end.
	gcObjects.DisableValidation();

	pWindow = OTMalloc<CCityWindow>();
	ORoot()->Add(pWindow);
	bResult = pWindow->Setup(pcNativeFactory, pcNativeInput, szInputDirectory, argc, argv);
	bResult = bResult && pWindow->Run();
	ORoot()->Remove(pWindow);
	pWindow = NULL;

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	return bResult;
}

