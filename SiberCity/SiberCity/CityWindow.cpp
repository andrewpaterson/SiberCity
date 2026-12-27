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
#include "BaseLib/FileUtil.h"
#include "BaseLib/IntegerHelper.h"
#include "SiberCityLib/CityMap.h"
#include "SiberCityLib/CityPlaces.h"
#include "SiberCityLib/CityReport.h"
#include "SiberCityLib/LevelGauge.h"
#include "SiberCityLib/PersonDescription.h"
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
#define CITY_WINDOW_KEYS_TEXT			"Drag the map, or the street with the middle button, or cursor keys: move.   Wheel, gauge, or Page Up, Page Down: levels.   F: follow who's under the pointer."
#define CITY_WINDOW_MORE_KEYS_TEXT		"G: go to something that's going on.   Z: size.   M: map's colours.   C: board's colours.   N: new city.   Space: stop time.   + and -: its speed."

#define CITY_WINDOW_NOBODY_TEXT			"Click on someone to see what they're doing and why."

#define CITY_WINDOW_WIDTH				1280
#define CITY_WINDOW_HEIGHT				1040
#define CITY_WINDOW_GAP					6		//Between the map and what's over and under it.
#define CITY_WINDOW_STEP				4		//Game cells a cursor key moves the area by.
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
	mbMade = false;
	msOptions.Init();
	mcView.Init(msOptions.sMiddle, msOptions.iLevels);
	msPressed.Init(0, 0);
	msPressedMiddle.Init(0, 0);
	msPressedOffset.Init(0, 0);
	miSpeed = 1;
	miBehind = 0;
	meMapColours = msOptions.eMapColours;
	mbMapDrawn = false;
	muiMapChanges = 0;
	mbBoard = false;
	meColours = msOptions.eColours;
	mbStopped = false;
	mbDragging = false;
	muiChosen = BEHAVIOUR_NONE;
	muiFollowed = BEHAVIOUR_NONE;
	mbValid = false;
	mbInputs = false;
	mbExit = false;
	miSnapshotTicks = -1;
	mcSights.Init();
	mcShown.Init();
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
	meColours = msOptions.eColours;
	meMapColours = msOptions.eMapColours;
	miSnapshotTicks = msOptions.szSnapshot.Empty() ? -1 : CITY_WINDOW_SNAPSHOT_TICKS;
	pBackground = OTMalloc<CClearCanvasDraw>(0);  //Coloured once there is a theme.
	mpWindow = OTMalloc<CWindow>("SiberCity", pcNativeFactory, OTMalloc<CCityWindowTick>(this), pBackground, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);
	mpWindow->SetContinuous(miSnapshotTicks >= 0);  //Otherwise nothing is drawn but when an area is chosen or its people move.
	mpWindow->SetPartialRedraw(true);  //And then only what changed is.

	//The font is white and coloured as it is drawn.
	pWhite = ReadTrueTypeFont("Resources/InterVariable.ttf", "Inter 13px", 13.0f, mpWindow->GetColourOrder());
	mbValid = pWhite.IsNotNull();
	if (mbValid)
	{
		mpFontColours = OTMalloc<CFontColours>(pWhite);
		mpTheme = CJewelTheme::CreateDarkTheme(mpWindow, mpFontColours);
		pBackground->SetColour(mpTheme->GetColour(TC_Panel));

		AddComponents();
		MakeCity();
		if (msOptions.iWho >= 0)
		{
			Choose((uint16)Lesser(msOptions.iWho, (int32)mpSimulation->GetBehaviour()->NumWhos() - 1));
			SetFollowed(muiChosen);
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

		mpWindow->SetWindowSize(CITY_WINDOW_WIDTH, CITY_WINDOW_HEIGHT);
		mpWindow->GetFocus()->SetFocus(mpMap);
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// On the left the map with its name, its key and whoever's chosen, then the gauge, and on the right the area.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AddComponents(void)
{
	Ptr<CGridContainer>		pMain;
	Ptr<CGridContainer>		pTitle;

	mpMapDraw = OTMalloc<CMapCanvasDraw>();
	mpMap = OTMalloc<CCanvas>(mpWindow, mpMapDraw);
	mpMap->SetDesiredSize(CITY_WINDOW_MAP_WIDTH, CITY_WINDOW_MAP_WIDTH);
	mpMap->SetCanGetFocus(true);
	mpMap->AddInputAction(CIC_ActivateComponent, this, &CCityWindow::MapPressed);
	mpMap->AddInputAction(CIC_ContDragSelect, this, &CCityWindow::MapDragged);
	mpMap->AddInputAction(CIC_ExecuteComponent, this, &CCityWindow::LetGo);
	mpMap->AddInputAction(CIC_StopDragSelect, this, &CCityWindow::DragStopped);
	mpMap->AddInputAction(IAF_Wheel, NULL, this, &CCityWindow::WheelTurned);

	mpMapName = OTMalloc<CLabel>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(TC_BrightText)), "");
	mpMapNote = OTMalloc<CLabel>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(TC_Icon)), "");
	pTitle = OTMalloc<CGridContainer>(mpWindow);
	mpMapNote->SetAlignment(CSH_Left, CSV_Center);
	pTitle->SetInsets(0, 0, CITY_WINDOW_GAP, 0);
	pTitle->AddComponent(mpMapName, 0, 0);
	pTitle->AddGap(1, 0, 16, 0);
	pTitle->AddComponent(mpMapNote, 2, 0, 1, 1, 1, 0);
	mpMapKey = OTMalloc<CMapKeyPane>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(TC_Text)), mpTheme->GetColour(TC_Icon));
	mpMapKey->SetInsets(CITY_WINDOW_GAP, 0, CITY_WINDOW_GAP, 0);

	mpLevelsDraw = OTMalloc<CLevelsCanvasDraw>(CITY_VIEW_ALL_LEVELS, mpTheme->GetColour(TC_Panel), mpTheme->GetColour(TC_Editor), mpTheme->GetColour(TC_DimText));
	mpLevels = OTMalloc<CCanvas>(mpWindow, mpLevelsDraw);
	mpLevels->SetDesiredSize(CITY_WINDOW_LEVELS_WIDTH, CITY_WINDOW_MAP_WIDTH);
	mpLevels->SetCanGetFocus(true);
	mpLevels->SetCursor(NC_SizeNorthSouth);
	mpLevels->AddInputAction(CIC_ActivateComponent, this, &CCityWindow::LevelsPressed);
	mpLevels->AddInputAction(CIC_ContDragSelect, this, &CCityWindow::LevelsDragged);
	mpLevels->AddInputAction(CIC_ExecuteComponent, this, &CCityWindow::LetGo);
	mpLevels->AddInputAction(CIC_StopDragSelect, this, &CCityWindow::DragStopped);
	mpLevels->AddInputAction(IAF_Wheel, NULL, this, &CCityWindow::WheelTurned);

	mpAreaDraw = OTMalloc<CAreaCanvasDraw>(mpTheme->GetColour(TC_Panel));
	mpAreaCanvas = OTMalloc<CCanvas>(mpWindow, mpAreaDraw);
	mpAreaCanvas->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpAreaCanvas->SetCanGetFocus(true);
	mpAreaCanvas->AddInputAction(CIC_ActivateComponent, this, &CCityWindow::AreaPressed);
	mpAreaCanvas->AddInputAction(CIC_StartDragScroll, this, &CCityWindow::AreaGrabbed);
	mpAreaCanvas->AddInputAction(CIC_ContDragScroll, this, &CCityWindow::AreaDragged);
	mpAreaCanvas->AddInputAction(CIC_StopDragScroll, this, &CCityWindow::AreaLetGo);
	mpAreaCanvas->AddInputAction(IAF_Wheel, NULL, this, &CCityWindow::WheelTurned);

	mpPerson = OTMalloc<CPersonPane>(mpWindow, mpTheme, mpFontColours);
	mpPerson->GetLinkEvent()->Add(this, &CCityWindow::LinkPressed);
	mpStatus = OTMalloc<CLabel>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(TC_Text)), "");
	mpStatus->SetAlignment(CSH_Left, CSV_Center);

	pMain = OTMalloc<CGridContainer>(mpWindow);
	pMain->SetInsets(8, 8, 8, 8);
	AddKeys(pMain);  //Whichever of them has the focus.
	pMain->AddComponent(pTitle, 0, 0, 2, 1);
	pMain->AddComponent(mpMap, 0, 1);  //What the map doesn't need is the area's.
	pMain->AddComponent(mpLevels, 1, 1);
	pMain->AddComponent(mpMapKey, 0, 2, 2, 1);
	pMain->AddComponent(mpPerson, 0, 3, 2, 1, 0, 1);
	pMain->AddComponent(mpAreaCanvas, 2, 0, 1, 4, 1, 1);
	pMain->AddComponent(mpStatus, 0, 4, 3, 1);
	pMain->AddComponent(MakeKeysLabel(CITY_WINDOW_KEYS_TEXT), 0, 5, 3, 1);
	pMain->AddComponent(MakeKeysLabel(CITY_WINDOW_MORE_KEYS_TEXT), 0, 6, 3, 1);
	mpWindow->SetContainer(pMain);
	ShowMapColours();
}


//////////////////////////////////////////////////////////////////////////
//
// Each key has a function of its own.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AddKeys(Ptr<CGridContainer> pMain)
{
	pMain->AddInputAction(IAF_KeyDown, "Cursor Left", this, &CCityWindow::GoLeftKey);
	pMain->AddInputAction(IAF_KeyDown, "Cursor Right", this, &CCityWindow::GoRightKey);
	pMain->AddInputAction(IAF_KeyDown, "Cursor Up", this, &CCityWindow::GoUpKey);
	pMain->AddInputAction(IAF_KeyDown, "Cursor Down", this, &CCityWindow::GoDownKey);
	pMain->AddInputAction(IAF_KeyDown, "Page Up", this, &CCityWindow::MoreLevelsKey);
	pMain->AddInputAction(IAF_KeyDown, "Page Down", this, &CCityWindow::FewerLevelsKey);
	pMain->AddInputAction(IAF_KeyDown, "F", this, &CCityWindow::FollowKey);
	pMain->AddInputAction(IAF_KeyDown, "G", this, &CCityWindow::SightKey);
	pMain->AddInputAction(IAF_KeyDown, "Z", this, &CCityWindow::SizeKey);
	pMain->AddInputAction(IAF_KeyDown, "M", this, &CCityWindow::MapColoursKey);
	pMain->AddInputAction(IAF_KeyDown, "C", this, &CCityWindow::BoardColoursKey);
	pMain->AddInputAction(IAF_KeyDown, "N", this, &CCityWindow::NewCityKey);
	pMain->AddInputAction(IAF_KeyDown, "Space", this, &CCityWindow::StopKey);
	pMain->AddInputAction(IAF_KeyDown, "=", this, &CCityWindow::FasterKey);
	pMain->AddInputAction(IAF_KeyDown, "Numpad +", this, &CCityWindow::FasterKey);
	pMain->AddInputAction(IAF_KeyDown, "-", this, &CCityWindow::SlowerKey);
	pMain->AddInputAction(IAF_KeyDown, "Numpad -", this, &CCityWindow::SlowerKey);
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
	U_Data(CAreaChanges, mcChanges);
	U_Data(CCitySights, mcSights);
	M_Pointer(mpWindow);
	M_Pointer(mpFontColours);
	M_Pointer(mpTheme);
	M_Pointer(mpMapName);
	M_Pointer(mpMapNote);
	M_Pointer(mpMapKey);
	M_Pointer(mpMap);
	M_Pointer(mpMapDraw);
	M_Pointer(mpAreaCanvas);
	M_Pointer(mpAreaDraw);
	M_Pointer(mpLevels);
	M_Pointer(mpLevelsDraw);
	M_Pointer(mpArea);
	M_Pointer(mpShown);
	U_Data(CShownPicture, mcShown);
	M_Pointer(mpStatus);
	M_Pointer(mpPerson);
	M_Pointer(mpInput);
	M_Pointer(mpInputSource);
	U_Data(CComponentInput, mcComponentInput);
	U_Data(SCityWindowOptions, msOptions);
	U_Data(CCityView, mcView);
	U_Data(SInt32Vec2, msPressed);
	U_Data(SInt32Vec2, msPressedMiddle);
	U_Data(SInt32Vec2, msPressedOffset);
	U_Int32(miSpeed);
	U_Int32(miBehind);
	U_Enum(meMapColours);
	U_Bool(mbMapDrawn);
	U_UInt32(muiMapChanges);
	U_Bool(mbBoard);
	U_Enum(meColours);
	U_Bool(mbStopped);
	U_Bool(mbDragging);
	U_UInt16(muiChosen);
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
	mcMaker.Kill();
	msOptions.Kill();
	mszSight.Kill();
	mcSights.Kill();
	mcShown.Kill();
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
	if (mcView.IsMoved())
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
		if (mcView.IsMoved())
		{
			ShowArea();
		}
		else
		{
			ShowMovers();
		}
		if (GetCityMapChanges(meMapColours, mpSimulation->GetBehaviour()->GetLayers()) != muiMapChanges)
		{
			ShowMap();
		}
		if (mpSimulation->GetMinute() != iMinute)
		{
			ShowStatus();
			if (muiChosen != BEHAVIOUR_NONE)
			{
				ShowPerson();
			}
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
	ShowChanged();
	mpPerson->ShowPicture(&mcMovers, mpSimulation->GetBehaviour(), muiChosen);
}


//////////////////////////////////////////////////////////////////////////
//
// Has the window show again whatever isn't as it was the last time.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowChanged(void)
{
	CArrayTemplate<CInt32Rect>	acParts;
	size						ui;

	acParts.Init();
	mcShown.FindChanged(mpShown, &acParts);
	for (ui = 0; ui < acParts.NumElements(); ui++)
	{
		mpAreaDraw->InvalidatePart(mpAreaCanvas, acParts.Get(ui));
	}
	acParts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What draws the city there is, if there's one.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::KillCity(void)
{
	if (mbMade)
	{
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
void CCityWindow::MakeCity(void)
{
	int32	i;

	mpArea = NULL;
	mbMapDrawn = false;
	mpSimulation = NULL;
	KillCity();
	mcMaker.Make(msOptions.uiSeed);
	mcStore.Init(&mcMaker.mcGrid, &mcMaker.mcPictures, CITY_WINDOW_PICTURES);
	mpSimulation = OPMalloc<CCitySimulation>(&mcMaker, msOptions.iStartMinute);
	for (i = 0; i < msOptions.iPassMinutes * TICKS_IN_MINUTE; i++)
	{
		mpSimulation->Tick();
	}
	mcMovers.Init(&mcMaker.mcGrid, &mcStore, CITY_WINDOW_PICTURES);
	mcChanges.Init(&mcMaker.mcGrid, &mcStore, &mcMaker.mcRooms);
	mbMade = true;
	mcSights.Forget();
	Choose(BEHAVIOUR_NONE);
	SetFollowed(BEHAVIOUR_NONE);
	mcView.ShowStorey(-1);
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

	mcView.SetDrawn(&mcMaker.mcGrid);
	iDivide = mbBoard ? 2 : 1;
	if (mpArea.IsNull() || ((int32)mpArea->GetImage()->GetWidth() != CITY_WINDOW_AREA_WIDTH / iDivide))
	{
		mpArea = OTMalloc<CCityArea>(&mcMaker.mcGrid, &mcStore, CITY_WINDOW_AREA_WIDTH / iDivide, CITY_WINDOW_AREA_HEIGHT / iDivide, meColours);
	}
	mpArea->Show(mcView.GetMiddle(), mcView.GetLevels(), mcView.GetOffset());
	SetCanvasImage(mpAreaCanvas, mpAreaDraw, mpArea->GetImage());
	mpShown = mpAreaDraw->GetCel()->GetSourceImage();
	mpLevelsDraw->SetShown(mcView.GetLevels());
	mpLevels->Invalidate();
	mcMovers.Forget();
	mcChanges.Find(mpArea);
	mcShown.Forget();
	ShowMovers();
	if (!mbMapDrawn)
	{
		ShowMap();
	}
	mpMapDraw->SetMark(mpMap, mcView.GetMiddle());
	ShowStatus();
	ShowPerson();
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
	SetCanvasImage(mpMap, mpMapDraw, DrawCityMap(&mcMaker.mcLayout, meMapColours, 1, LT_Transient, pcLayers));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CLabel> CCityWindow::MakeKeysLabel(const char* szText)
{
	Ptr<CLabel>		pLabel;

	pLabel = OTMalloc<CLabel>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(TC_Icon)), szText);
	pLabel->SetAlignment(CSH_Left, CSV_Center);
	return pLabel;
}


//////////////////////////////////////////////////////////////////////////
//
// The map's name and what its colours are.  The map itself is drawn again with the area, if it isn't before.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowMapColours(void)
{
	mpMapName->SetText(gaszMapColourNames[meMapColours]);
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
	CChars			szStatus;
	SInt32Vec2		sMiddle;

	sMiddle = mcView.GetMiddle();
	pcPeople = mpSimulation->GetBehaviour();
	szStatus.Init("City ");
	szStatus.Append(msOptions.uiSeed)->Append("   at ")->Append(sMiddle.x)->Append(", ")->Append(sMiddle.y)->Append(": ");
	psCell = mcMaker.mcLayout.GetCell(sMiddle.x, sMiddle.y);
	if ((psCell != NULL) && (psCell->uiLot != CITY_NONE))
	{
		psLot = mcMaker.mcLayout.GetLots()->Get(psCell->uiLot);
		szStatus.Append(gaszLotUseNames[psLot->eUse])->Append(", ")->Append(psLot->iStoreys)->Append(" storeys");
	}
	else
	{
		szStatus.Append("street");
	}
	if (!mszSight.Empty())
	{
		szStatus.Append("   here: ")->Append(mszSight.Text());
	}
	szStatus.Append("   ")->Append(mcView.GetLevels())->Append(" levels shown   ");
	mpSimulation->AppendTime(&szStatus);
	szStatus.Append(mbStopped ? ", stopped" : "")->Append(", speed ")->Append(miSpeed)->Append(": ");
	szStatus.Append((uint64)pcPeople->NumWhos())->Append(" people, ")->Append((uint64)pcPeople->NumOut())->Append(" on their way, ")->Append((uint64)pcPeople->NumAtPosts())->Append(" at work or school, ")->Append((uint64)pcPeople->NumAsleep())->Append(" asleep   ");
	if (muiFollowed != BEHAVIOUR_NONE)
	{
		szStatus.Append("following ");
		AppendPersonName(&szStatus, pcPeople, muiFollowed);
		szStatus.Append("   ");
	}
	if (mszSight.Empty())  //There isn't room for both.
	{
		szStatus.Append((uint64)mcStore.NumFinished())->Append(" of ")->Append((uint64)mcStore.NumToPaint())->Append(" pictures finished");
	}
	if (mbBoard)
	{
		szStatus.Append("   ")->Append(CITY_WINDOW_AREA_WIDTH / 2)->Append(" by ")->Append(CITY_WINDOW_AREA_HEIGHT / 2);
	}
	mpStatus->SetText(szStatus.Text());
	szStatus.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The canvas may be larger than the map, which is at its top left.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::MapPressed(int x, int y)
{
	SetFollowed(BEHAVIOUR_NONE);
	StartDrag(mpMap, x, y);
	mcView.MoveTo(SInt32Vec2(x, y), SInt32Vec2(0, 0));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::MapDragged(int x, int y)
{
	if (mbDragging)
	{
		mcView.MoveTo(SInt32Vec2(x, y), SInt32Vec2(0, 0));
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
// Whoever's there is chosen, or nobody.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AreaPressed(int x, int y)
{
	SInt32Vec2	sPoint;

	if (mpAreaDraw->GetAreaPoint(mpAreaCanvas, x, y, &sPoint))
	{
		Choose(mcMovers.FindWhoAt(mpArea, sPoint));
		ShowMovers();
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
// Someone in the report, a home or a place of work.  Someone's chosen.  Nobody's followed any longer, unless it's whoever
// was.  The report changes at the next tick with the area, as what was pressed can't go while it's telling of it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::LinkPressed(CRichView* pcView, const char* szTarget)
{
	SReportLink		sLink;

	if (!CPersonPane::ReadLink(szTarget, &sLink) || (sLink.uiWho >= mpSimulation->GetBehaviour()->NumWhos()))
	{
		return;
	}
	if (sLink.uiLink == RL_Person)
	{
		Choose(sLink.uiWho);
		SetFollowed((muiFollowed == sLink.uiWho) ? muiFollowed : (uint16)BEHAVIOUR_NONE);
		GoToPerson(sLink.uiWho, true);
	}
	else
	{
		SetFollowed(BEHAVIOUR_NONE);
		mcView.GoToPlace(&mpSimulation, mpArea, GetReportLinkPlace(mpSimulation->GetBehaviour(), &sLink));
	}
	mcView.SetMoved();
}


//////////////////////////////////////////////////////////////////////////
//
// Whom the report's of, or BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Choose(uint16 uiWho)
{
	muiChosen = uiWho;
	mcMovers.SetMarked(uiWho);
}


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
	uiWho = (uiWho != BEHAVIOUR_NONE) ? uiWho : muiChosen;
	SetFollowed((uiWho != muiFollowed) ? uiWho : (uint16)BEHAVIOUR_NONE);
	Follow();
	ShowMovers();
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
			mcView.ShowStorey(sSight.iRaised / LEVELS_IN_STOREY);
			mcView.SetLevels(sSight.iRaised + 1);  //A platform may be half a storey up.
			mcView.GoToPoint(mpArea, sPoint);
		}
		else if (mcView.GetStorey() < 0)
		{
			mcView.ShowStorey(0);
		}
	}
	ShowMovers();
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
// What whoever's chosen is doing and why, and under it who they are and their home.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowPerson(void)
{
	CCityBehaviour*				pcPeople;
	CArrayTemplate<SReportLink>	asLinks;
	CChars						szPerson;

	asLinks.Init();
	if (muiChosen == BEHAVIOUR_NONE)
	{
		mpPerson->ShowReport(CITY_WINDOW_NOBODY_TEXT, &asLinks);
	}
	else
	{
		pcPeople = mpSimulation->GetBehaviour();
		szPerson.Init();
		DescribePerson(&szPerson, pcPeople, muiChosen, &asLinks);
		szPerson.Append((muiChosen == muiFollowed) ? "   (followed)\n" : "\n");
		AppendPersonReport(&szPerson, pcPeople, muiChosen, &asLinks);
		mpPerson->ShowReport(szPerson.Text(), &asLinks);
		szPerson.Kill();
	}
	asLinks.Kill();
	if (mpWindow->GetFocus()->GetFocussedComponent().IsNull())
	{
		mpWindow->GetFocus()->SetFocus(mpAreaCanvas);  //It went with the last report, and the keys need one.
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


//////////////////////////////////////////////////////////////////////////
//
// Between the area and what the HCP65's screen shows of it.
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
// Full colour is one of them, after the boards'.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::BoardColoursKey(SComponentInputEvent* psEvent)
{
	meColours = (EBoard)((meColours + 1) % (BD_Max + 1));
	mpArea = NULL;
	ShowArea();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::NewCityKey(SComponentInputEvent* psEvent)
{
	msOptions.uiSeed++;
	MakeCity();
}


//////////////////////////////////////////////////////////////////////////
//
// Stops the city's time or starts it again.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::StopKey(SComponentInputEvent* psEvent)
{
	mbStopped = !mbStopped;
	miBehind = 0;
	ShowStatus();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::FasterKey(SComponentInputEvent* psEvent) { SetSpeed(miSpeed * 4); }
void CCityWindow::SlowerKey(SComponentInputEvent* psEvent) { SetSpeed(miSpeed / 4); }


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
		cFileUtil.TouchDir(msOptions.szSnapshot.Text(), true);
		mbValid = SavePNG(pWindow->GetCanvas()->ReadPixels(), msOptions.szSnapshot.Text());  //Or the program says that it failed.
		mbExit = mbExit || msOptions.bExit;
	}
	miSnapshotTicks--;
}
