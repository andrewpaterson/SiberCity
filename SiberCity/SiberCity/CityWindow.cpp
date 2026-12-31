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
#include <math.h>
#include "BaseLib/FileUtil.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityMap.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CityReport.h"
#include "SiberCityLib/LevelGauge.h"
#include "SiberCityLib/PersonDescription.h"
#include "SiberCityLib/PersonReport.h"
#include "SiberCityLib/ViewFit.h"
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
#define CITY_WINDOW_KEYS_TEXT \
	"Click on someone: what they're doing and why.\n" \
	"Drag the map, or the street with the middle\n" \
	"button, or cursor keys: move.\n" \
	"Wheel, gauge, or Page Up, Page Down: storeys.\n" \
	"F: follow who's under the pointer.\n" \
	"G: go to something that's going on.\n" \
	"D: who has died, where and of what.\n" \
	"Z: near or far.\n" \
	"M: map's colours.\n" \
	"N: new city.\n" \
	"W: the wind.  Orange is stirred by traffic.\n" \
	"Space: stop time.   + and -: its speed.\n" \
	"H: show or hide this."

#define CITY_WINDOW_WIDTH				1280
#define CITY_WINDOW_HEIGHT				1040
#define CITY_WINDOW_LEAST				480		//Pixels that the window can be made, either way.
#define CITY_WINDOW_GAP					6		//Round what's in a pane, and between its parts.
#define CITY_WINDOW_CITY_WIDTH			300		//The panes' insides, until they're resized.
#define CITY_WINDOW_PERSON_WIDTH		480
#define CITY_WINDOW_BELONGINGS_WIDTH	480
#define CITY_WINDOW_PANE_HEIGHT			PERSON_PANE_HEIGHT	//Of the city's, the person's with what they know and own, and the map's, to begin with.
#define CITY_WINDOW_FONT				"Resources/InterVariable.ttf"
#define CITY_WINDOW_FONT_SIZE			13.0f
#define CITY_WINDOW_BOLD				600.0f	//The weight of it.
#define CITY_WINDOW_KEYS_WIDTH			340
#define CITY_WINDOW_KEYS_HEIGHT			500
#define CITY_WINDOW_DEATHS_WIDTH		300
#define CITY_WINDOW_STEP				4		//Game cells a cursor key moves the area by.
#define CITY_WINDOW_TICK_MILLISECONDS	(1000 / SIMULATION_TICKS_IN_SECOND)
#define CITY_WINDOW_FRAME_MILLISECONDS	16		//The city's drawn as often as this, with what moves between where it was and is.
#define CITY_WINDOW_MOST_BEHIND			250		//Milliseconds.  Further than this it doesn't try to catch up.
#define CITY_WINDOW_MOST_AT_ONCE		30		//Milliseconds the city goes on for before it's drawn, however far behind it is.


//Times the speed people walk at, that + and - go through.
static const int32 gaiCitySpeeds[] = {1, 2, 3, 4, 6, 8, 10, 14, 18};

#define CITY_NUM_SPEEDS		((int32)(sizeof(gaiCitySpeeds) / sizeof(gaiCitySpeeds[0])))


//////////////////////////////////////////////////////////////////////////
//
// Before it is set up.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Init(void)
{
	PreInit();

	mcCity.Init();
	mbMade = false;
	msOptions.Init();
	mcView.Init(msOptions.sMiddle, msOptions.iLevels);
	msPressed.Init(0, 0);
	msPressedMiddle.Init(0, 0);
	msPressedOffset.Init(0, 0);
	msPressedScroll.Init(0, 0);
	miSpeed = 0;
	miDone = 0;
	miBehind = 0;
	miDrawn = 0;
	miAnimated = 0;
	meMapColours = msOptions.eMapColours;
	mbMapDrawn = false;
	muiMapChanges = 0;
	mbWind = false;
	mbArrows = false;
	mbBoard = false;
	mbStopped = false;
	mbDragging = false;
	muiChosen = BEHAVIOUR_NONE;
	muiVehicle = BEHAVIOUR_NONE;
	muiDriver = BEHAVIOUR_NONE;
	msThing.Init();
	mbBelongings = false;
	muiFollowed = BEHAVIOUR_NONE;
	mbValid = false;
	mbInputs = false;
	mbExit = false;
	miSnapshotTicks = -1;
	mcSights.Init();
	mszSight.Init();

	PostInit();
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

	if (!ReadCityWindowOptions(argc, argv, &msOptions))
	{
		return false;
	}
	mcView.Init(msOptions.sMiddle, msOptions.iLevels);
	meMapColours = msOptions.eMapColours;
	miSnapshotTicks = msOptions.szSnapshot.Empty() ? -1 : CITY_WINDOW_SNAPSHOT_TICKS;
	pBackground = OTMalloc<CClearCanvasDraw>(0);  //Coloured once there is a theme.
	mpWindow = OTMalloc<CWindow>("SiberCity", pcNativeFactory, OTMalloc<CCityWindowTick>(this), pBackground, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);
	mpWindow->SetContinuous(miSnapshotTicks >= 0);  //Otherwise nothing is drawn but when an area is chosen or its people move.
	mpWindow->SetPartialRedraw(true);  //And then only what changed is.

	//The font is white and coloured as it is drawn.
	pWhite = ReadTrueTypeFont(CITY_WINDOW_FONT, "Inter 13px", CITY_WINDOW_FONT_SIZE, mpWindow->GetColourOrder());
	mpFontFamily = OTMalloc<CFontFamily>("Inter", TRUE_TYPE_FONT_ASCII, CITY_WINDOW_FONT_SIZE, mpWindow->GetColourOrder());
	mbValid = pWhite.IsNotNull() && mpFontFamily->SetFace(FS_Regular, CITY_WINDOW_FONT) && mpFontFamily->SetFace(FS_Bold, CITY_WINDOW_FONT, CITY_WINDOW_BOLD);
	if (mbValid)
	{
		mpFontColours = OTMalloc<CFontColours>(pWhite);
		mpTheme = CJewelTheme::CreateDarkTheme(mpWindow, mpFontColours);
		pBackground->SetColour(mpTheme->GetColour(TC_Panel));

		AddComponents();
		StartCity();
		if (msOptions.iWho >= 0)
		{
			Choose((uint16)Lesser(msOptions.iWho, (int32)mpSimulation->GetBehaviour()->NumWhos() - 1));
			SetFollowed(muiChosen);
			ShowPerson();
		}

		mpInput = OTMalloc<CInput>((CNativeInput*)NULL);
		mbValid = mpInput->Read((char*)szInputDirectory);
		//noinspection DuplicatedCode: each app makes its own input, with the devices it takes.
		mpInput->AddNativeInput(pcNativeInput);
		mpInputSource = OTMalloc<CWindowInputSource>(mpInput);
		mcComponentInput.Init(&mpInputSource, &mpWindow);
		mbInputs = true;
		mcComponentInput.AddKeyboards();
		mcComponentInput.AddMice();
		mpWindow->SetComponentInput(&mcComponentInput);

		mpWindow->SetMinimumWindowSize(CITY_WINDOW_LEAST, CITY_WINDOW_LEAST);
		mpWindow->SetWindowSize(CITY_WINDOW_WIDTH, CITY_WINDOW_HEIGHT);
		mpWindow->GetFocus()->SetFocus(mpAreaCanvas);
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// The area fills the window, and the rest is in panes over it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AddComponents(void)
{
	AddMap();
	AddLevels();
	AddArea();
	mpCorners = OTMalloc<CCornerContainer>(mpWindow, mpTheme, mpAreaCanvas);
	AddPanes();
	AddKeys();  //Whichever of them has the focus.
	mpWindow->SetContainer(mpCorners);
	ShowMapColours();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AddMap(void)
{
	mpMapDraw = OTMalloc<CMapCanvasDraw>(mpTheme->GetColour(TC_DockIsland));
	mpMap = OTMalloc<CCanvas>(mpWindow, mpMapDraw);
	mpMap->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpMap->SetCanGetFocus(true);
	mpMap->AddInputAction(CIC_ActivateComponent, this, &CCityWindow::MapPressed);
	mpMap->AddInputAction(CIC_ContDragSelect, this, &CCityWindow::MapDragged);
	mpMap->AddInputAction(CIC_ExecuteComponent, this, &CCityWindow::LetGo);
	mpMap->AddInputAction(CIC_StopDragSelect, this, &CCityWindow::DragStopped);
	mpMap->AddInputAction(IAF_Wheel, NULL, this, &CCityWindow::WheelTurned);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AddLevels(void)
{
	mpLevelsDraw = OTMalloc<CLevelsCanvasDraw>(CITY_VIEW_ALL_LEVELS, mpTheme->GetColour(TC_DockIsland), mpTheme->GetColour(TC_Panel), mpTheme->GetColour(TC_DimText));
	mpLevels = OTMalloc<CCanvas>(mpWindow, mpLevelsDraw);
	mpLevels->SetDesiredSize(CITY_WINDOW_LEVELS_WIDTH, -1);
	mpLevels->SetAlignment(CSH_Left, CSV_Stretch);
	mpLevels->SetCanGetFocus(true);
	mpLevels->SetCursor(NC_SizeNorthSouth);
	mpLevels->AddInputAction(CIC_ActivateComponent, this, &CCityWindow::LevelsPressed);
	mpLevels->AddInputAction(CIC_ContDragSelect, this, &CCityWindow::LevelsDragged);
	mpLevels->AddInputAction(CIC_ExecuteComponent, this, &CCityWindow::LetGo);
	mpLevels->AddInputAction(CIC_StopDragSelect, this, &CCityWindow::DragStopped);
	mpLevels->AddInputAction(IAF_Wheel, NULL, this, &CCityWindow::WheelTurned);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AddArea(void)
{
	mpAreaDraw = OTMalloc<CAreaCanvasDraw>(mpTheme->GetColour(TC_Panel));
	mpAreaCanvas = OTMalloc<CCanvas>(mpWindow, mpAreaDraw);
	mpAreaCanvas->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpAreaCanvas->SetDrawnInWindow(true);
	mpAreaCanvas->SetCanGetFocus(true);
	mpAreaCanvas->AddInputAction(CIC_ActivateComponent, this, &CCityWindow::AreaPressed);
	mpAreaCanvas->AddInputAction(CIC_StartDragScroll, this, &CCityWindow::AreaGrabbed);
	mpAreaCanvas->AddInputAction(CIC_ContDragScroll, this, &CCityWindow::AreaDragged);
	mpAreaCanvas->AddInputAction(CIC_StopDragScroll, this, &CCityWindow::AreaLetGo);
	mpAreaCanvas->AddInputAction(IAF_Wheel, NULL, this, &CCityWindow::WheelTurned);
}


//////////////////////////////////////////////////////////////////////////
//
// The map with the gauge beside it, what there is to say of the city, whoever's chosen, what they know and own, and the
// map's key with the keys.  The last three aren't shown to begin with.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AddPanes(void)
{
	Ptr<CGridContainer>		pMap;
	Ptr<CGridContainer>		pCity;
	Ptr<CGridContainer>		pKeys;

	pMap = OTMalloc<CGridContainer>(mpWindow);
	pMap->AddComponent(mpMap, 0, 0, 1, 1, 1, 1);
	pMap->AddComponent(mpLevels, 1, 0, 1, 1, 0, 1);
	mpMapPane = AddPane("", pMap, false, CRN_BottomRight);
	mpMapPane->SetContentSize(CITY_WINDOW_MAP_SHOWN + CITY_WINDOW_LEVELS_WIDTH, CITY_WINDOW_PANE_HEIGHT);
	mpMapPane->SetSharesHeight(true);

	mpStatus = MakeLabel(TC_Text, "");
	pCity = OTMalloc<CGridContainer>(mpWindow);
	pCity->SetInsets(CITY_WINDOW_GAP, CITY_WINDOW_GAP, CITY_WINDOW_GAP, CITY_WINDOW_GAP);
	pCity->AddComponent(mpStatus, 0, 0, 1, 1, 1, 1);
	mpCityPane = AddPane("", pCity, false, CRN_TopLeft);
	mpCityPane->SetContentSize(CITY_WINDOW_CITY_WIDTH, CITY_WINDOW_PANE_HEIGHT);
	mpCityPane->SetSharesHeight(true);

	mpPerson = OTMalloc<CPersonPane>(mpWindow, mpTheme, mpFontFamily);
	mpPerson->GetGoToEvent()->Add(this, &CCityWindow::LinkPressed);
	mpPerson->GetTabs()->GetClickEvent()->Add(this, &CCityWindow::TabPressed);
	mpPerson->GetFollowButton()->GetClickEvent()->Add(this, &CCityWindow::FollowPressed);
	mpPerson->GetBelongingsButton()->GetClickEvent()->Add(this, &CCityWindow::BelongingsPressed);
	mpPersonPane = AddPane("", mpPerson, true, CRN_BottomLeft);
	mpPersonPane->SetContentSize(CITY_WINDOW_PERSON_WIDTH, CITY_WINDOW_PANE_HEIGHT);
	mpPersonPane->SetSharesHeight(true);
	mpPersonPane->GetClosedEvent()->Add(this, &CCityWindow::PersonClosed);
	mpPersonPane->SetShown(false);

	mpBelongings = OTMalloc<CBelongingsPane>(mpWindow, mpTheme, mpFontFamily);
	mpBelongings->GetGoToEvent()->Add(this, &CCityWindow::LinkPressed);
	mpBelongingsPane = AddPane("Knows & owns", mpBelongings, true, CRN_BottomLeft);
	mpBelongingsPane->SetContentSize(CITY_WINDOW_BELONGINGS_WIDTH, CITY_WINDOW_PANE_HEIGHT);
	mpBelongingsPane->SetSharesHeight(true);
	mpBelongingsPane->GetClosedEvent()->Add(this, &CCityWindow::BelongingsClosed);
	mpBelongingsPane->SetShown(false);

	mpDeaths = OTMalloc<CDeathsPane>(mpWindow, mpTheme, mpFontFamily);
	mpDeaths->GetGoToEvent()->Add(this, &CCityWindow::LinkPressed);
	mpDeathsPane = AddPane("Who has died", mpDeaths, true, CRN_TopRight);
	mpDeathsPane->SetContentSize(CITY_WINDOW_DEATHS_WIDTH, CITY_WINDOW_PANE_HEIGHT);
	mpDeathsPane->SetSharesHeight(true);
	mpDeathsPane->GetClosedEvent()->Add(this, &CCityWindow::DeathsClosed);
	mpDeathsPane->SetShown(false);

	mpMapNote = MakeLabel(TC_Icon, "");
	mpMapKey = OTMalloc<CMapKeyPane>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(TC_Text)), mpTheme->GetColour(TC_Icon));
	mpMapKey->SetInsets(CITY_WINDOW_GAP, 0, CITY_WINDOW_GAP * 2, 0);
	pKeys = OTMalloc<CGridContainer>(mpWindow);
	pKeys->SetInsets(CITY_WINDOW_GAP, CITY_WINDOW_GAP, CITY_WINDOW_GAP, CITY_WINDOW_GAP);
	pKeys->AddComponent(mpMapNote, 0, 0);
	pKeys->AddComponent(mpMapKey, 0, 1, 1, 1, 1, 0);
	pKeys->AddComponent(MakeLabel(TC_Text, CITY_WINDOW_KEYS_TEXT), 0, 2, 1, 1, 0, 1);
	mpKeysPane = AddPane("Map's colours and keys", pKeys, true, CRN_TopRight);
	mpKeysPane->SetContentSize(CITY_WINDOW_KEYS_WIDTH, CITY_WINDOW_KEYS_HEIGHT);
	mpKeysPane->SetShown(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCornerPane> CCityWindow::AddPane(const char* szTitle, Ptr<CComponent> pContent, bool bClose, EPaneCorner eCorner)
{
	Ptr<CCornerPane>	pPane;

	pPane = OTMalloc<CCornerPane>(mpWindow, mpTheme, szTitle, pContent, bClose);
	mpCorners->AddPane(pPane, eCorner);
	return pPane;
}


//////////////////////////////////////////////////////////////////////////
//
// Of any number of lines.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CLabel> CCityWindow::MakeLabel(EThemeColour eColour, const char* szText)
{
	Ptr<CLabel>		pLabel;

	pLabel = OTMalloc<CLabel>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(eColour)), szText);
	pLabel->SetMultiLine(true);
	pLabel->SetAlignment(CSH_Left, CSV_Top);
	return pLabel;
}


//////////////////////////////////////////////////////////////////////////
//
// Each key has a function of its own.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AddKeys(void)
{
	mpCorners->AddInputAction(IAF_KeyDown, "Cursor Left", this, &CCityWindow::GoLeftKey);
	mpCorners->AddInputAction(IAF_KeyDown, "Cursor Right", this, &CCityWindow::GoRightKey);
	mpCorners->AddInputAction(IAF_KeyDown, "Cursor Up", this, &CCityWindow::GoUpKey);
	mpCorners->AddInputAction(IAF_KeyDown, "Cursor Down", this, &CCityWindow::GoDownKey);
	mpCorners->AddInputAction(IAF_KeyDown, "Page Up", this, &CCityWindow::MoreLevelsKey);
	mpCorners->AddInputAction(IAF_KeyDown, "Page Down", this, &CCityWindow::FewerLevelsKey);
	mpCorners->AddInputAction(IAF_KeyDown, "F", this, &CCityWindow::FollowKey);
	mpCorners->AddInputAction(IAF_KeyDown, "G", this, &CCityWindow::SightKey);
	mpCorners->AddInputAction(IAF_KeyDown, "D", this, &CCityWindow::DeathsKey);
	mpCorners->AddInputAction(IAF_KeyDown, "H", this, &CCityWindow::KeysKey);
	mpCorners->AddInputAction(IAF_KeyDown, "Z", this, &CCityWindow::SizeKey);
	mpCorners->AddInputAction(IAF_KeyDown, "M", this, &CCityWindow::MapColoursKey);
	mpCorners->AddInputAction(IAF_KeyDown, "N", this, &CCityWindow::NewCityKey);
	mpCorners->AddInputAction(IAF_KeyDown, "W", this, &CCityWindow::WindKey);
	mpCorners->AddInputAction(IAF_KeyDown, "Space", this, &CCityWindow::StopKey);
	mpCorners->AddInputAction(IAF_KeyDown, "=", this, &CCityWindow::FasterKey);
	mpCorners->AddInputAction(IAF_KeyDown, "Numpad +", this, &CCityWindow::FasterKey);
	mpCorners->AddInputAction(IAF_KeyDown, "-", this, &CCityWindow::SlowerKey);
	mpCorners->AddInputAction(IAF_KeyDown, "Numpad -", this, &CCityWindow::SlowerKey);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Class(void)
{
	U_Data(CCity, mcCity);
	U_Data(CPictureStore, mcStore);
	M_Pointer(mpSimulation);
	U_Unknown(CAreaMovers, mcMovers);
	U_Data(CAreaChanges, mcChanges);
	U_Data(CAreaDoors, mcDoors);
	U_Data(CAreaFans, mcFans);
	U_Data(CAreaSways, mcSways);
	U_Unknown(CAreaMarks, mcMarks);
	U_Unknown(CAreaPanes, mcPanes);
	U_Data(CCitySights, mcSights);
	U_Unknown(CCityAir, mcAir);
	U_Unknown(CSmokeSources, mcSmokeSources);
	U_Unknown(CCitySmoke, mcSmoke);
	U_Unknown(CWindArrows, mcArrows);
	M_Pointer(mpWindow);
	M_Pointer(mpFontColours);
	M_Pointer(mpFontFamily);
	M_Pointer(mpTheme);
	M_Pointer(mpCorners);
	M_Pointer(mpMapPane);
	M_Pointer(mpCityPane);
	M_Pointer(mpPersonPane);
	M_Pointer(mpBelongingsPane);
	M_Pointer(mpDeathsPane);
	M_Pointer(mpKeysPane);
	M_Pointer(mpMapNote);
	M_Pointer(mpMapKey);
	M_Pointer(mpMap);
	M_Pointer(mpMapDraw);
	M_Pointer(mpAreaCanvas);
	M_Pointer(mpAreaDraw);
	M_Pointer(mpLevels);
	M_Pointer(mpLevelsDraw);
	M_Pointer(mpArea);
	M_Pointer(mpStatus);
	M_Pointer(mpPerson);
	M_Pointer(mpBelongings);
	M_Pointer(mpDeaths);
	M_Pointer(mpInput);
	M_Pointer(mpInputSource);
	U_Data(CComponentInput, mcComponentInput);
	U_Data(SCityWindowOptions, msOptions);
	U_Data(CCityView, mcView);
	U_Data(SInt32Vec2, msPressed);
	U_Data(SInt32Vec2, msPressedMiddle);
	U_Data(SInt32Vec2, msPressedOffset);
	U_Data(SInt32Vec2, msPressedScroll);
	U_Int32(miSpeed);
	U_Int32(miDone);
	U_Int32(miBehind);
	U_Int64(miDrawn);
	U_Int64(miAnimated);
	U_Enum(meMapColours);
	U_Bool(mbMapDrawn);
	U_UInt32(muiMapChanges);
	U_Bool(mbWind);
	U_Bool(mbArrows);
	U_Bool(mbBoard);
	U_Bool(mbStopped);
	U_Bool(mbDragging);
	U_UInt16(muiChosen);
	U_UInt16(muiVehicle);
	U_UInt16(muiDriver);
	U_Data(SChosenThing, msThing);
	U_Bool(mbBelongings);
	U_UInt16(muiFollowed);
	U_String(mszSight);
	U_Bool(mbMade);
	U_Bool(mbValid);
	U_Bool(mbInputs);
	U_Bool(mbExit);
	U_Int32(miSnapshotTicks);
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
	KillCity();
	mcCity.Kill();
	msOptions.Kill();
	mszSight.Kill();
	mcSights.Kill();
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
// only drawn where it is now, and at the size that the window is.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Tick(Ptr<CWindow> pWindow, int64 iMilliseconds)
{
	if (mcView.IsMoved() || !IsAreaFitting())
	{
		ShowArea();
	}
	if (!mbStopped)
	{
		//A snapshot is of the same moment however long it takes.
		Simulate((miSnapshotTicks >= 0) ? CITY_WINDOW_TICK_MILLISECONDS : iMilliseconds);
		pWindow->RequestTick((uint32)GetTickWait());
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
// people are drawn where they are now.  Where it can't keep up the city goes
// slower than it was asked to, but is drawn as often.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Simulate(int64 iMilliseconds)
{
	SInt32Vec3	sPlace;
	SInt32Vec2	sMiddle;
	int64		iFrom;
	int32		iMinute;
	bool		bFind;

	iMinute = mpSimulation->GetMinute();
	sMiddle = mcView.GetMiddle();
	miAnimated += iMilliseconds;
	miBehind = (iMilliseconds > CITY_WINDOW_MOST_BEHIND - miBehind) ? CITY_WINDOW_MOST_BEHIND : miBehind + (int32)iMilliseconds;
	miDone = Lesser(miDone, gaiCitySpeeds[miSpeed] - 1);
	iFrom = GetDebugTickCount();
	bFind = false;
	while ((miDone < miBehind * gaiCitySpeeds[miSpeed] / CITY_WINDOW_TICK_MILLISECONDS) && ((miSnapshotTicks >= 0) || (GetDebugTickCount() - iFrom < CITY_WINDOW_MOST_AT_ONCE)))
	{
		mpSimulation->Tick();
		miDone++;
		if (miDone >= gaiCitySpeeds[miSpeed])
		{
			miDone = 0;
			miBehind -= CITY_WINDOW_TICK_MILLISECONDS;
			bFind = true;
		}
	}
	if (bFind)
	{
		if (muiFollowed != BEHAVIOUR_NONE)
		{
			mcView.ShowStoreyOf(&mpSimulation, muiFollowed, !mszSight.Empty(), &sPlace);
		}
		if (mpSimulation->GetBehaviour()->GetHomeThings()->TakeChanges(mpArea->GetMiddle(), mpArea->GetReach()) || mcView.IsMoved())
		{
			ChooseArea();
		}
		if (GetCityMapChanges(meMapColours, mpSimulation->GetBehaviour()->GetLayers()) != muiMapChanges)
		{
			ShowMap();
		}
	}
	if (bFind || (miAnimated - miDrawn >= CITY_WINDOW_FRAME_MILLISECONDS))
	{
		DrawArea(bFind);
	}
	if ((mpSimulation->GetMinute() != iMinute) || (mcView.GetMiddle().x != sMiddle.x) || (mcView.GetMiddle().y != sMiddle.y))
	{
		ShowStatus();
	}
	if (mpSimulation->GetMinute() != iMinute)
	{
		if (IsAnyChosen())
		{
			ShowPerson();
		}
		ShowDeaths();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far on it is from the tick that was found before the last one to that one.  A snapshot is of the last.
//
//////////////////////////////////////////////////////////////////////////
float32 CCityWindow::GetTickPart(void)
{
	return (miSnapshotTicks >= 0) ? 1.0f : fminf(1.0f, (float32)miBehind / (float32)CITY_WINDOW_TICK_MILLISECONDS);
}


//////////////////////////////////////////////////////////////////////////
//
// Milliseconds until the city goes on or it's to be drawn again.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityWindow::GetTickWait(void)
{
	int32	iWait;

	iWait = CITY_WINDOW_TICK_MILLISECONDS - miBehind;
	if (!mpWindow->IsHidden())
	{
		iWait = Lesser(iWait, CITY_WINDOW_FRAME_MILLISECONDS - (int32)(miAnimated - miDrawn));
	}
	return Greater(1, iWait);
}


//////////////////////////////////////////////////////////////////////////
//
// What moves is found where it is now.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::FindMovers(void)
{
	int32	iAnimation;

	iAnimation = (int32)(miAnimated / CITY_WINDOW_TICK_MILLISECONDS);
	mcChanges.Choose(mpArea, &mpSimulation, iAnimation);
	mcDoors.Choose(mpArea, &mpSimulation, mpSimulation->GetTicks());
	mcAir.MoveTo(miAnimated, mpArea->GetMiddle(), mpSimulation->GetTraffic());
	mcMovers.Find(mpArea, &mpSimulation, iAnimation, &mcAir, miAnimated);
	mpPerson->ShowPicture(&mcMovers, mpArea, &mpSimulation, muiChosen);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's followed is kept in the middle, where they're drawn.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Glide(void)
{
	SInt32Vec3	sPlace;

	if (muiFollowed == BEHAVIOUR_NONE)
	{
		return;
	}
	if (mcMovers.GetBlended(muiFollowed, GetTickPart(), &sPlace))
	{
		mcView.GoToPoint(mpArea, sPlace);
	}
	else
	{
		GoToPerson(muiFollowed, false);
	}
	if (mcView.IsMoved())
	{
		ChooseArea();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The area, with what moves where it is between two ticks.  bFind if the city has gone on, or who's chosen has changed.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::DrawArea(bool bFind)
{
	if (mpWindow->IsHidden())
	{
		return;
	}
	if (bFind)
	{
		FindMovers();
	}
	Glide();
	if (!mcMovers.IsFoundFor(mpArea))
	{
		FindMovers();
	}
	mcChanges.Choose(mpArea, &mpSimulation, (int32)(miAnimated / CITY_WINDOW_TICK_MILLISECONDS));
	mcDoors.Choose(mpArea, &mpSimulation, mpSimulation->GetTicks());
	mcFans.Choose(mpArea, mpSimulation->GetBehaviour()->GetFans(), mpSimulation->GetBehaviour()->GetTicks());
	mcAir.MoveTo(miAnimated, mpArea->GetMiddle(), mpSimulation->GetTraffic());
	mcSways.Choose(mpArea, &mcAir, miAnimated, mpSimulation->GetThreads());
	mcMovers.Blend(mpArea, GetTickPart());
	mcMarks.Find(mpArea, &mpSimulation, &mcMovers);
	mcPanes.Choose(&mpSimulation, (int32)(miAnimated / CITY_WINDOW_TICK_MILLISECONDS), &mcMarks, &mcMarks);
	mcSmoke.Find(&mpArea, &mcAir, miAnimated, &mcPanes, mcMovers.GetFlames());
	if (mbWind)
	{
		if (!mbArrows)
		{
			mcArrows.Init(mcCity.GetGrid(), &mcAir);
			mbArrows = true;
		}
		mcArrows.Find(&mpArea, miAnimated, &mcSmoke);
		mpArea->Draw(&mcArrows);
	}
	else
	{
		mpArea->Draw(&mcSmoke);
	}
	miDrawn = miAnimated;
	mpAreaCanvas->Invalidate();
}


//////////////////////////////////////////////////////////////////////////
//
// What draws the city there is, if there's one.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::KillCity(void)
{
	if (mbArrows)
	{
		mcArrows.Kill();
		mbArrows = false;
	}
	if (mbMade)
	{
		mcSmoke.Kill();
		mcSmokeSources.Kill();
		mcAir.Kill();
		mcPanes.Kill();
		mcMarks.Kill();
		mcSways.Kill();
		mcFans.Kill();
		mcDoors.Kill();
		mcChanges.Kill();
		mcMovers.Kill();
		mcStore.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The seed's city in place of the one there was, and the same place in it
// shown.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::StartCity(void)
{
	int32	i;

	mpArea = NULL;
	mpAreaDraw->SetThreads(NULL);
	mbMapDrawn = false;
	mpSimulation = NULL;
	KillCity();
	MakeCity(&mcCity, msOptions.uiSeed, CITY_CELLS_IN_KILOMETRE, CITY_CELLS_IN_KILOMETRE, CITY_RELIEF, msOptions.iThreads);
	mcStore.Init(mcCity.GetGrid(), mcCity.GetPictures(), CITY_WINDOW_PICTURES);
	mpSimulation = OPMalloc<CCitySimulation>(&mcCity, msOptions.iStartMinute, SIMULATION_PEOPLE_MOST, TRAFFIC_VEHICLES_MOST, msOptions.iThreads);
	for (i = 0; i < msOptions.iPassMinutes * TICKS_IN_MINUTE; i++)
	{
		mpSimulation->Tick();
	}
	mcMovers.Init(mcCity.GetGrid(), &mcStore, CITY_WINDOW_PICTURES);
	mcChanges.Init(mcCity.GetGrid(), &mcStore, mcCity.GetRooms());
	mcDoors.Init(&mcStore);
	mcFans.Init(&mcStore);
	mcSways.Init(mcCity.GetGrid(), &mcStore, CITY_WINDOW_PICTURES);
	mcMarks.Init(mcCity.GetGrid(), CITY_WINDOW_PICTURES);
	mcPanes.Init(&mcStore, mcCity.GetRooms());
	mcAir.Init(mcCity.GetGrid());
	mcSmokeSources.Init(mcCity.GetGrid());
	mcSmokeSources.AddRooms(mpSimulation->GetBehaviour());
	mcSmoke.Init(&mcSmokeSources);
	mbMade = true;
	mcSights.Forget();
	Choose(BEHAVIOUR_NONE);
	SetFollowed(BEHAVIOUR_NONE);
	mcView.ShowStorey(-1);
	mcView.ComeBack();
	ShowArea();
}


//////////////////////////////////////////////////////////////////////////
//
// The area that fills the window as it is, or as it will be if it hasn't been laid out yet.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::GetFit(SInt32Vec2* psArea, int32* piTimes)
{
	SInt32Vec2	sSpace;
	SInt32Vec2	sLeast;

	sSpace = mpAreaCanvas->GetActualSize();
	if ((sSpace.x <= 0) || (sSpace.y <= 0))
	{
		sSpace.Init(CITY_WINDOW_WIDTH, CITY_WINDOW_HEIGHT);
	}
	sLeast.Init(mbBoard ? CITY_WINDOW_BOARD_WIDTH : CITY_WINDOW_LEAST_WIDTH, mbBoard ? CITY_WINDOW_BOARD_HEIGHT : CITY_WINDOW_LEAST_HEIGHT);
	GetAreaFit(sSpace, sLeast, psArea, piTimes);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's an area and it's the size it should be.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWindow::IsAreaFitting(void)
{
	SInt32Vec2	sArea;
	int32		iTimes;

	GetFit(&sArea, &iTimes);
	return mpArea.IsNotNull() && (mpArea->GetWidth() == sArea.x) && (mpArea->GetHeight() == sArea.y);
}


//////////////////////////////////////////////////////////////////////////
//
// The area is where the view is, and isn't drawn yet.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ChooseArea(void)
{
	SInt32Vec2	sArea;
	int32		iTimes;

	mcView.SetDrawn(mcCity.GetGrid());
	GetFit(&sArea, &iTimes);
	if (!IsAreaFitting())
	{
		mpArea = OTMalloc<CCityArea>(mcCity.GetGrid(), &mcStore, sArea.x, sArea.y, mpSimulation->GetThreads(), mpWindow->GetColourOrder());
		mpArea->SetSteps(mcCity.GetRecords(), mcCity.GetRooms());
	}
	mpAreaDraw->SetTimes(iTimes);
	mpAreaDraw->SetThreads(mpSimulation->GetThreads());
	mpArea->Choose(mcView.GetMiddle(), mcView.GetLevels(), mcView.GetOffset(), mcView.GetGround());
	SetCanvasImage(mpAreaCanvas, mpAreaDraw, mpArea->GetImage());
	if (mcView.GetLevels() != mpLevelsDraw->GetShown())
	{
		mpLevelsDraw->SetShown(mcView.GetLevels());
		mpLevels->Invalidate();
	}
	mcChanges.Find(mpArea);
	mcDoors.Find(mpArea);
	mcFans.Find(mpArea, mcCity.GetFans());
	mcSways.Find(mpArea, mpSimulation->GetThreads());
	mcPanes.Find(mpArea, mpSimulation->GetThreads());
	if (mbMapDrawn)
	{
		mpMapDraw->SetMark(mpMap, mcView.GetMiddle(), GetAreaReach(sArea));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Finds what's in the area chosen, draws it, and says where it is.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowArea(void)
{
	ChooseArea();
	DrawArea(false);
	if (!mbMapDrawn)
	{
		ShowMap();
		mpMapDraw->SetMark(mpMap, mcView.GetMiddle(), GetAreaReach(SInt32Vec2(mpArea->GetWidth(), mpArea->GetHeight())));
	}
	ShowStatus();
	ShowPerson();
	ShowDeaths();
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
// Draws the map, without its mark, which isn't done again until what it's of has changed.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowMap(void)
{
	CCityLayers*	pcLayers;

	pcLayers = mpSimulation->GetBehaviour()->GetLayers();
	muiMapChanges = GetCityMapChanges(meMapColours, pcLayers);
	mbMapDrawn = true;
	SetCanvasImage(mpMap, mpMapDraw, DrawCityMap(mcCity.GetLayout(), meMapColours, 1, LT_Transient, pcLayers));
}


//////////////////////////////////////////////////////////////////////////
//
// The map's name and what its colours are.  The map itself is drawn again with the area, if it isn't before.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowMapColours(void)
{
	mpMapPane->SetTitle(gaszMapColourNames[meMapColours]);
	mpMapNote->SetText(GetCityMapNote(meMapColours));
	mpMapKey->SetColours(meMapColours);
	mbMapDrawn = false;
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
	CChars			szTitle;
	CChars			szStatus;
	SInt32Vec2		sMiddle;

	szTitle.Init("City ");
	szTitle.Append(msOptions.uiSeed);
	mpCityPane->SetTitle(szTitle.Text());
	szTitle.Kill();

	pcPeople = mpSimulation->GetBehaviour();
	szStatus.Init();
	mpSimulation->AppendTime(&szStatus);
	szStatus.Append(mbStopped ? ", stopped" : "")->Append(", speed ")->Append(gaiCitySpeeds[miSpeed])->Append("\n");
	sMiddle = mcView.GetMiddle();
	szStatus.Append("At ")->Append(sMiddle.x)->Append(", ")->Append(sMiddle.y)->Append(": ");
	psCell = mcCity.GetLayout()->GetCell(sMiddle.x, sMiddle.y);
	if ((psCell != NULL) && (psCell->uiLot != CITY_NONE))
	{
		psLot = mcCity.GetLayout()->GetLots()->Get(psCell->uiLot);
		szStatus.Append(gaszLotUseNames[psLot->eUse])->Append(", ")->Append(psLot->iStoreys)->Append(" storeys");
	}
	else
	{
		szStatus.Append("street");
	}
	szStatus.Append("\n")->Append(mcView.GetLevels())->Append((mcView.GetLevels() == 1) ? " level shown\n" : " levels shown\n");
	szStatus.Append((uint64)pcPeople->NumWhos())->Append(" people, ")->Append((uint64)pcPeople->NumOut())->Append(" on their way,\n");
	szStatus.Append((uint64)pcPeople->NumAtPosts())->Append(" at work or school, ")->Append((uint64)pcPeople->NumAsleep())->Append(" asleep\n");
	if (!mszSight.Empty())
	{
		szStatus.Append("Here: ")->Append(mszSight.Text())->Append("\n");
	}
	else  //There isn't room for both.
	{
		szStatus.Append((uint64)mcStore.NumFinished())->Append(" of ")->Append((uint64)mcStore.NumToPaint())->Append(" pictures finished\n");
	}
	if (muiFollowed != BEHAVIOUR_NONE)
	{
		szStatus.Append("Following ");
		AppendPersonName(&szStatus, pcPeople, muiFollowed);
		szStatus.Append("\n");
	}
	szStatus.Append("H: keys");
	mpStatus->SetText(szStatus.Text());
	szStatus.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where the map is now is kept, as it may go along while it's dragged over.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::MapPressed(int x, int y)
{
	SetFollowed(BEHAVIOUR_NONE);
	StartDrag(mpMap, x, y);
	mpMapDraw->SetHeld(mpMap, true);
	msPressedScroll = mpMapDraw->GetScroll();
	MapDragged(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// Past the canvas's edges too, to what of the map isn't shown.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::MapDragged(int x, int y)
{
	if (mbDragging)
	{
		mcView.MoveTo(SInt32Vec2(msPressedScroll.x + x, msPressedScroll.y + y), SInt32Vec2(0, 0));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::LevelsPressed(int x, int y)
{
	StartDrag(mpLevels, x, y);
	mcView.ChooseLevels(GetGaugeLevelsAt(y, CITY_VIEW_ALL_LEVELS, mpLevels->GetActualSize().y), muiFollowed != BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::LevelsDragged(int x, int y)
{
	if (mbDragging)
	{
		mcView.ChooseLevels(GetGaugeLevelsAt(y, CITY_VIEW_ALL_LEVELS, mpLevels->GetActualSize().y), muiFollowed != BEHAVIOUR_NONE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's there is chosen, or else what is, or nothing.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AreaPressed(int x, int y)
{
	SInt32Vec2	sPoint;

	if (mpAreaDraw->GetAreaPoint(mpAreaCanvas, x, y, &sPoint))
	{
		Choose(mcMovers.FindWhoAt(mpArea, sPoint));
		if (!IsAnyChosen())
		{
			ChooseDriver(mcMovers.FindDriverAt(mpArea, sPoint));
		}
		if (!IsAnyChosen())
		{
			ChooseVehicle(sPoint);
		}
		if (!IsAnyChosen())
		{
			FindThingAt(&mpArea, mpSimulation->GetBehaviour(), sPoint, &msThing);
		}
		DrawArea(true);
		ShowPerson();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The middle button's gone down.  The drag is given to the canvas wherever the pointer goes, and the pointer shows it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AreaGrabbed(int x, int y)
{
	SetFollowed(BEHAVIOUR_NONE);
	msPressed.Init(x, y);
	msPressedMiddle = mcView.GetMiddle();
	msPressedOffset = mcView.GetOffset();
	mpAreaCanvas->SetCursor(NC_Move);
	ShowPerson();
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

	if (!mpAreaDraw->GetAreaPoint(mpAreaCanvas, msPressed.x, msPressed.y, &sFrom) || !mpAreaDraw->GetAreaPoint(mpAreaCanvas, x, y, &sTo))
	{
		return;
	}
	sMiddle = msPressedMiddle;
	sOffset = msPressedOffset;
	mpArea->Move(&sMiddle, &sOffset, SInt32Vec2(sFrom.x - sTo.x, sFrom.y - sTo.y));
	mcView.MoveTo(sMiddle, sOffset);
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
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AreaLetGo(int x, int y)
{
	mpAreaCanvas->SetCursor(NC_Arrow);
}


//////////////////////////////////////////////////////////////////////////
//
// Up for more levels, over the map, the gauge or the area.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::WheelTurned(SComponentInputEvent* psEvent)
{
	mcView.ChooseLevels(mcView.GetLevels() - psEvent->iDown, muiFollowed != BEHAVIOUR_NONE);
}


//////////////////////////////////////////////////////////////////////////
//
// Someone in one of the panes, a home, a place of work or a vehicle.  Someone's chosen, and so is a vehicle.  Nobody's
// followed any longer, unless it's whoever was.  The panes change at the next tick with the area, as what was pressed can't go
// while it's telling of it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::LinkPressed(CComponent* pcFrom, const SReportLink* psLink)
{
	if (psLink->uiLink == RL_Person)
	{
		Choose(psLink->uiWho);
		SetFollowed((muiFollowed == psLink->uiWho) ? muiFollowed : (uint16)BEHAVIOUR_NONE);
		GoToPerson(psLink->uiWho, true);
	}
	else
	{
		if (psLink->uiLink == RL_Vehicle)
		{
			Choose(BEHAVIOUR_NONE);
			muiVehicle = psLink->uiWho;
		}
		SetFollowed(BEHAVIOUR_NONE);
		mcView.GoToPlace(&mpSimulation, mpArea, GetReportLinkPlace(mpSimulation->GetBehaviour(), psLink));
		if (psLink->uiLink == RL_Vehicle)
		{
			mcView.ShowStorey(0);  //With no building in the way of it.
		}
	}
	mcView.SetMoved();
}


//////////////////////////////////////////////////////////////////////////
//
// Its cross was pressed.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::PersonClosed(CCornerPane* pcPane)
{
	Choose(BEHAVIOUR_NONE);
	DrawArea(true);
	ShowPerson();
	mpWindow->GetFocus()->SetFocus(mpAreaCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
// Its cross was pressed: it isn't shown for whoever's chosen next either.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::BelongingsClosed(CCornerPane* pcPane)
{
	mbBelongings = false;
	ShowPerson();
	mpWindow->GetFocus()->SetFocus(mpAreaCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::DeathsClosed(CCornerPane* pcPane) { mpWindow->GetFocus()->SetFocus(mpAreaCanvas); }


//////////////////////////////////////////////////////////////////////////
//
// The keys are the city's again, as they are once either of the buttons has been pressed.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::TabPressed(CTabComponent* pcTab) { mpWindow->GetFocus()->SetFocus(mpAreaCanvas); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::FollowPressed(CButton* pcButton)
{
	FollowOrStop(muiChosen);
	mpWindow->GetFocus()->SetFocus(mpAreaCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::BelongingsPressed(CButton* pcButton)
{
	mbBelongings = !mbBelongings;
	ShowPerson();
	mpWindow->GetFocus()->SetFocus(mpAreaCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
// Whom the report's of, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Choose(uint16 uiWho)
{
	muiChosen = uiWho;
	muiVehicle = BEHAVIOUR_NONE;
	ChooseDriver(BEHAVIOUR_NONE);
	msThing.Init();
	mcMovers.SetMarked(uiWho);
}


//////////////////////////////////////////////////////////////////////////
//
// The outsider who drives a vehicle that nobody in the city does.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ChooseDriver(uint16 uiVehicle)
{
	muiDriver = uiVehicle;
	mcMovers.SetMarkedDriver(uiVehicle);
}


//////////////////////////////////////////////////////////////////////////
//
// The parked one that's seen at a place in the area, if there is one.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ChooseVehicle(SInt32Vec2 sPoint) { muiVehicle = mcMovers.FindVehicleAt(mpArea, sPoint); }
bool CCityWindow::IsAnyChosen(void) { return (muiChosen != BEHAVIOUR_NONE) || (muiVehicle != BEHAVIOUR_NONE) || (muiDriver != BEHAVIOUR_NONE) || msThing.bAny; }


//////////////////////////////////////////////////////////////////////////
//
// Whom the area stays with, or BEHAVIOUR_NONE.  Whatever G went to isn't what's looked at any more.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::SetFollowed(uint16 uiWho)
{
	muiFollowed = uiWho;
	mcMovers.SetFollowed(uiWho);
	mszSight.Set("");
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's followed is brought to the middle.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Follow(void)
{
	if (muiFollowed != BEHAVIOUR_NONE)
	{
		GoToPerson(muiFollowed, false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What G went to is seen in the street too, with no building in the way.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::GoToPerson(uint16 uiWho, bool bAlways) { mcView.GoToPerson(&mpSimulation, mpArea, uiWho, bAlways, !mszSight.Empty()); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever's under the pointer is followed, or whoever's chosen if nobody is.  If they already are, nobody is any longer.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::FollowPointed(void)
{
	uint16	uiWho;

	uiWho = FindPointed();
	FollowOrStop((uiWho != BEHAVIOUR_NONE) ? uiWho : muiChosen);
}


//////////////////////////////////////////////////////////////////////////
//
// They're followed, or nobody is if they were already.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::FollowOrStop(uint16 uiWho)
{
	SetFollowed((uiWho != muiFollowed) ? uiWho : (uint16)BEHAVIOUR_NONE);
	Follow();
	DrawArea(true);
	ShowStatus();
	ShowPerson();
}


//////////////////////////////////////////////////////////////////////////
//
// To something that's going on, and another each time.  Whoever it's about is chosen, so that what they're up to can be
// read, and followed, as they seldom stay where they are.  A gathering's only gone to.  In the street the buildings are cut
// off at the ground, or at a platform for those on it, as they'd be in the way.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::GoToSight(void)
{
	SCitySight	sSight;
	SInt32Vec3	sPoint;

	if (!mcSights.Next(mpSimulation->GetBehaviour(), &sSight))
	{
		return;
	}
	if (sSight.uiKind < SG_Gathering)
	{
		Choose(sSight.uiWho);
		SetFollowed(sSight.uiWho);
		AppendCitySight(&mszSight, &sSight);
		GoToPerson(sSight.uiWho, true);
	}
	else
	{
		SetFollowed(BEHAVIOUR_NONE);
		AppendCitySight(&mszSight, &sSight);
		mcView.GoToPlace(&mpSimulation, mpArea, sSight.sPlace);
		if ((sSight.uiKind == SG_Platform) || (sSight.uiKind == SG_BusQueue))
		{
			sPoint = mpSimulation->GetBehaviour()->GetWalkers()->Get(sSight.uiWho)->sPlace;
			mcView.ShowStorey(sSight.iRaised / LEVELS_IN_STOREY, mcCity.GetGrid()->GetGroundHeight(sPoint.x / WALK_UNITS / PATTERN_SIZE, sPoint.y / WALK_UNITS / PATTERN_SIZE));
			mcView.SetLevels(sSight.iRaised + 1);  //A platform may be half a storey up.
			mcView.GoToPoint(mpArea, sPoint);
		}
		else if (mcView.GetStorey() < 0)
		{
			mcView.ShowStorey(0);
		}
	}
	DrawArea(true);
	ShowStatus();
	ShowPerson();
}


//////////////////////////////////////////////////////////////////////////
//
// Who's under the pointer in the area, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityWindow::FindPointed(void)
{
	SInt32Vec2	sPointer;
	SInt32Vec2	sCanvas;
	SInt32Vec2	sPoint;

	if (!mpWindow->GetFocus()->IsMouseOver(&mpAreaCanvas))
	{
		return BEHAVIOUR_NONE;
	}
	sPointer = mpWindow->GetFocus()->GetPointer();
	sCanvas = mpAreaCanvas->GetPosition();
	return mpAreaDraw->GetAreaPoint(mpAreaCanvas, sPointer.x - sCanvas.x, sPointer.y - sCanvas.y, &sPoint) ? mcMovers.FindWhoAt(mpArea, sPoint) : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's chosen, or whichever vehicle or thing, as they are now, and what they know and own if that's to be shown.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowPerson(void)
{
	CCityBehaviour*	pcPeople;
	CPersonCard		cPerson;
	CVehicleCard	cVehicle;
	COutsiderCard	cOutsider;
	CThingCard		cThing;
	CChars			szName;

	pcPeople = mpSimulation->GetBehaviour();
	mpPersonPane->SetShown(IsAnyChosen());
	if (muiChosen != BEHAVIOUR_NONE)
	{
		szName.Init();
		AppendPersonName(&szName, pcPeople, muiChosen);
		mpPersonPane->SetTitle(szName.Text());
		szName.Kill();
		cPerson.Init();
		cPerson.Make(pcPeople, muiChosen);
		mpPerson->ShowPerson(&cPerson, pcPeople, muiChosen == muiFollowed, mbBelongings);
		cPerson.Kill();
	}
	else if (muiVehicle != BEHAVIOUR_NONE)
	{
		cVehicle.Init();
		cVehicle.Make(pcPeople, muiVehicle);
		mpPersonPane->SetTitle(cVehicle.szName.Text());
		mpPerson->ShowVehicle(&cVehicle);
		cVehicle.Kill();
	}
	else if (muiDriver != BEHAVIOUR_NONE)
	{
		cOutsider.Init();
		cOutsider.Make(pcPeople, muiDriver);
		mpPersonPane->SetTitle(cOutsider.szName.Text());
		mpPerson->ShowOutsider(&cOutsider);
		cOutsider.Kill();
	}
	else if (msThing.bAny)
	{
		cThing.Init();
		cThing.Make(pcPeople, &msThing);
		mpPersonPane->SetTitle(cThing.szName.Text());
		mpPerson->ShowThing(&cThing);
		cThing.Kill();
	}
	ShowBelongings();
	if (mpWindow->GetFocus()->GetFocussedComponent().IsNull())
	{
		mpWindow->GetFocus()->SetFocus(mpAreaCanvas);  //It went with what was last shown, and the keys need one.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Not of nobody, or of a vehicle or a thing.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowBelongings(void)
{
	CBelongingsCard	cCard;

	mpBelongingsPane->SetShown(mbBelongings && (muiChosen != BEHAVIOUR_NONE));
	if (mpBelongingsPane->IsShown())
	{
		cCard.Init();
		cCard.Make(mpSimulation->GetBehaviour(), muiChosen);
		mpBelongings->Show(&cCard, mpSimulation->GetBehaviour());
		cCard.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's looked for while it isn't shown.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowDeaths(void)
{
	CDeathsCard	cCard;

	if (mpDeathsPane->IsShown())
	{
		cCard.Init();
		cCard.Make(mpSimulation->GetBehaviour());
		mpDeaths->Show(&cCard, mpSimulation->GetBehaviour());
		cCard.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Let go, or another window is the active one.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::DragStopped(int x, int y)
{
	mbDragging = false;
	mpMapDraw->SetHeld(mpMap, false);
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
// The area's middle moves by so many game cells, and stays there whoever was followed.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::GoAlong(int32 x, int32 y)
{
	SetFollowed(BEHAVIOUR_NONE);
	mcView.MoveBy(x, y);
	ShowArea();
}


//////////////////////////////////////////////////////////////////////////
//
// The cursor keys go the ways they point on the screen, which are along the city's diagonals.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::GoLeftKey(SComponentInputEvent* psEvent) { GoAlong(-CITY_WINDOW_STEP / 2, CITY_WINDOW_STEP / 2); }
void CCityWindow::GoRightKey(SComponentInputEvent* psEvent) { GoAlong(CITY_WINDOW_STEP / 2, -CITY_WINDOW_STEP / 2); }
void CCityWindow::GoUpKey(SComponentInputEvent* psEvent) { GoAlong(-CITY_WINDOW_STEP, -CITY_WINDOW_STEP); }
void CCityWindow::GoDownKey(SComponentInputEvent* psEvent) { GoAlong(CITY_WINDOW_STEP, CITY_WINDOW_STEP); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::MoreLevelsKey(SComponentInputEvent* psEvent)
{
	mcView.ChooseLevels(mcView.GetLevels() + 1, muiFollowed != BEHAVIOUR_NONE);
	ShowArea();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::FewerLevelsKey(SComponentInputEvent* psEvent)
{
	mcView.ChooseLevels(mcView.GetLevels() - 1, muiFollowed != BEHAVIOUR_NONE);
	ShowArea();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::FollowKey(SComponentInputEvent* psEvent) { FollowPointed(); }
void CCityWindow::SightKey(SComponentInputEvent* psEvent) { GoToSight(); }
void CCityWindow::KeysKey(SComponentInputEvent* psEvent) { mpKeysPane->SetShown(!mpKeysPane->IsShown()); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::DeathsKey(SComponentInputEvent* psEvent)
{
	mpDeathsPane->SetShown(!mpDeathsPane->IsShown());
	ShowDeaths();
	mpWindow->GetFocus()->SetFocus(mpAreaCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
// Between that and showing as little of the city as the boards' screens do.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::SizeKey(SComponentInputEvent* psEvent)
{
	mbBoard = !mbBoard;
	ShowArea();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::MapColoursKey(SComponentInputEvent* psEvent)
{
	meMapColours = (ECityMapColours)((meMapColours + 1) % CMC_Max);
	ShowMapColours();
	ShowMap();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::NewCityKey(SComponentInputEvent* psEvent)
{
	msOptions.uiSeed++;
	StartCity();
}


//////////////////////////////////////////////////////////////////////////
//
// It's shown at once, though the city's time may be stopped.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::WindKey(SComponentInputEvent* psEvent)
{
	mbWind = !mbWind;
	DrawArea(true);
}


//////////////////////////////////////////////////////////////////////////
//
// Stops the city's time or starts it again.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::StopKey(SComponentInputEvent* psEvent)
{
	mbStopped = !mbStopped;		//What moves stays where it's drawn.
	ShowStatus();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::FasterKey(SComponentInputEvent* psEvent) { SetSpeed(miSpeed + 1); }
void CCityWindow::SlowerKey(SComponentInputEvent* psEvent) { SetSpeed(miSpeed - 1); }


//////////////////////////////////////////////////////////////////////////
//
// Which of gaiCitySpeeds, or the nearest there is.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::SetSpeed(int32 iSpeed)
{
	miSpeed = Greater(0, Lesser(iSpeed, CITY_NUM_SPEEDS - 1));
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

	if ((miSnapshotTicks == CITY_WINDOW_SNAPSHOT_TICKS / 2) && (msOptions.sPress.x >= 0))
	{
		AreaPressed(msOptions.sPress.x, msOptions.sPress.y);
	}
	if (miSnapshotTicks == 0)
	{
		cFileUtil.TouchDir(msOptions.szSnapshot.Text(), true);
		mbValid = SavePNG(pWindow->GetCanvas()->ReadPixels(), msOptions.szSnapshot.Text());  //Or the program says that it failed.
		mbExit = mbExit || msOptions.bExit;
	}
	miSnapshotTicks--;
}
