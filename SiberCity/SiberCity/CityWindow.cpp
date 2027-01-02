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
#include "BaseLib/Timer.h"
#include "SiberCityLib/BuildingNames.h"
#include "SiberCityLib/CardText.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityNames.h"
#include "SiberCityLib/CityReport.h"
#include "SiberCityLib/CityWeather.h"
#include "SiberCityLib/PersonDescription.h"
#include "SiberCityLib/ViewFit.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageColourConverter.h"
#include "SupportLib/PNGWriter.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/ToolTips.h"
#include "AreaCanvasDraw.h"
#include "CityWindow.h"
#include "CityWindowTick.h"


#define CITY_WINDOW_PICTURES			"../../Pictures"
#define CITY_WINDOW_WIDTH				1280
#define CITY_WINDOW_HEIGHT				1040
#define CITY_WINDOW_LEAST				480		//Pixels that the window can be made, either way.
#define CITY_WINDOW_FONT				"Resources/InterVariable.ttf"
#define CITY_WINDOW_FONT_SIZE			13.0f
#define CITY_WINDOW_BOLD				600.0f	//The weight of it.
#define CITY_WINDOW_STEP				4		//Game cells a cursor key moves the area by.
#define CITY_WINDOW_PASS_MILLISECONDS	50		//How much of its first day goes by between one time that the bar's drawn and the next.
#define CITY_WINDOW_CITY_TICKS			1000	//Of the city's, that take about as long as making it does,
#define CITY_WINDOW_PEOPLE_TICKS		4000	//moving in,
#define CITY_WINDOW_PICTURE_TICKS		4500	//and getting its pictures out.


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
	meStart = CTS_None;
	meClose = CTC_None;
	miPassed = 0;
	miToPass = 0;
	mpsOptions = NULL;
	mpcSaved = NULL;
	memset(&msSaved, 0, sizeof(SSavedView));
	miSaved = 0;
	mbLoad = false;
	mbGoneOn = false;
	mbUnsaved = false;
	mcChoice.Init(mcScene.GetMovers());
	mcView.Init(SInt32Vec2(0, 0), 1);
	mcClock.Init();
	mcSights.Init();
	mcTour.Init((uint32)GetDebugTickCount());  //It goes elsewhere each time.
	msPressed.Init(0, 0);
	mcPressedView = mcView;
	mbWind = false;
	mbCells = false;
	mbDepths = false;
	mbWay = false;
	mbBoard = false;
	mbDebugDue = false;
	mbDebugPressed = false;
	mbValid = false;
	mbInputs = false;
	mbExit = false;
	miSnapshotTicks = -1;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The window, the city in it and its input, as the root holds the window.
// Run fails if anything here did.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWindow::Setup(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, SCityWindowOptions* psOptions, CSavedCity* pcSaved, ESavedOpen eOpened)
{
	Ptr<CFont>				pWhite;
	Ptr<CClearCanvasDraw>	pBackground;
	Ptr<CFontFamily>		pFontFamily;	//The same font in other sizes, and bold.
	Ptr<CFontColours>		pFontColours;

	mpsOptions = psOptions;
	mpcSaved = pcSaved;
	mcView.Init(mpsOptions->sMiddle, mpsOptions->iLevels);
	miSnapshotTicks = mpsOptions->szSnapshot.Empty() ? -1 : CITY_WINDOW_SNAPSHOT_TICKS;
	mcClock.SetSteady(miSnapshotTicks >= 0);
	pBackground = OTMalloc<CClearCanvasDraw>(0);  //Coloured once there is a theme.
	mpWindow = OTMalloc<CWindow>("SiberCity", pcNativeFactory, OTMalloc<CCityWindowTick>(this), pBackground, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);
	mpWindow->SetContinuous(miSnapshotTicks >= 0);  //Otherwise nothing is drawn but when an area is chosen or its people move.
	mpWindow->SetPartialRedraw(true);  //And then only what changed is.

	//The font is white and coloured as it is drawn.
	pWhite = ReadTrueTypeFont(CITY_WINDOW_FONT, "Inter 13px", CITY_WINDOW_FONT_SIZE, mpWindow->GetColourOrder());
	pFontFamily = OTMalloc<CFontFamily>("Inter", TRUE_TYPE_FONT_ASCII, CITY_WINDOW_FONT_SIZE, mpWindow->GetColourOrder());
	mbValid = pWhite.IsNotNull() && pFontFamily->SetFace(FS_Regular, CITY_WINDOW_FONT) && pFontFamily->SetFace(FS_Bold, CITY_WINDOW_FONT, CITY_WINDOW_BOLD);
	if (mbValid)
	{
		pFontColours = OTMalloc<CFontColours>(pWhite);
		mpTheme = CJewelTheme::CreateDarkTheme(mpWindow, pFontColours);
		pBackground->SetColour(mpTheme->GetColour(TC_Panel));

		mpWindow->SetToolTips(OTMalloc<CToolTips>(mpWindow, mpTheme));
		AddComponents(pFontColours, pFontFamily);
		ShowOpened(eOpened);
		mbLoad = mpcSaved->IsOpen() && !mpsOptions->bSeed && mpcSaved->IsAny();
		StartCity();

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
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// The area fills the window, and the rest is in panes over it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AddComponents(Ptr<CFontColours> pFontColours, Ptr<CFontFamily> pFontFamily)
{
	mpMap = OTMalloc<CMapPane>(mpWindow, mpTheme, &mcView, &mcChoice, mpsOptions->eMapColours);
	AddArea();
	mpPanes = OTMalloc<CCityPanes>(mpWindow, mpTheme, pFontColours, pFontFamily, mpAreaCanvas, mpMap);
	mpPanes->GetPerson()->GetGoToEvent()->Add(this, &CCityWindow::LinkPressed);
	mpPanes->GetPerson()->GetTabs()->GetClickEvent()->Add(this, &CCityWindow::TabPressed);
	mpPanes->GetPerson()->GetFollowButton()->GetClickEvent()->Add(this, &CCityWindow::FollowPressed);
	mpPanes->GetPerson()->GetBelongingsButton()->GetClickEvent()->Add(this, &CCityWindow::BelongingsPressed);
	mpPanes->GetPersonPane()->GetClosedEvent()->Add(this, &CCityWindow::PersonClosed);
	mpPanes->GetBelongings()->GetGoToEvent()->Add(this, &CCityWindow::LinkPressed);
	mpPanes->GetBelongingsPane()->GetClosedEvent()->Add(this, &CCityWindow::BelongingsClosed);
	mpPanes->GetDeaths()->GetGoToEvent()->Add(this, &CCityWindow::LinkPressed);
	mpPanes->GetDeathsPane()->GetClosedEvent()->Add(this, &CCityWindow::DeathsClosed);
	mpPanes->GetDebugPane()->GetClosedEvent()->Add(this, &CCityWindow::DebugClosed);
	mpPanes->GetDebug()->GetCopyButton()->GetClickEvent()->Add(this, &CCityWindow::DebugCopyPressed);
	mbWay = mpsOptions->bPath;
	if (mpsOptions->bDebug)
	{
		mpPanes->ShowOrHideDebug();
	}
	AddKeys();  //Whichever of them has the focus.
	mpStarting = OTMalloc<CStartingPane>(mpWindow, mpTheme, pFontColours, pFontFamily);
	mpStarting->AddInputAction(IAF_KeyDown, "Escape", this, &CCityWindow::BeginNowKey);
	mpClosing = OTMalloc<CClosingPane>(mpWindow, mpTheme, pFontFamily);
	SetContainer(mpStarting);
	mpPanes->ShowMapColours(mpMap->GetColours());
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
	mpAreaCanvas->AddInputAction(IAF_Wheel, NULL, &mpMap, &CMapPane::WheelTurned);
}


//////////////////////////////////////////////////////////////////////////
//
// Each key has a function of its own.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AddKeys(void)
{
	Ptr<CCornerContainer>	pCorners;

	pCorners = mpPanes->GetCorners();
	pCorners->SetCanGetFocus(true);  //It has the keys once a pane that can't have them has been clicked on, or nothing would.
	pCorners->AddInputAction(IAF_KeyDown, "Cursor Left", this, &CCityWindow::GoLeftKey);
	pCorners->AddInputAction(IAF_KeyDown, "Cursor Right", this, &CCityWindow::GoRightKey);
	pCorners->AddInputAction(IAF_KeyDown, "Cursor Up", this, &CCityWindow::GoUpKey);
	pCorners->AddInputAction(IAF_KeyDown, "Cursor Down", this, &CCityWindow::GoDownKey);
	pCorners->AddInputAction(IAF_KeyDown, "Page Up", this, &CCityWindow::MoreLevelsKey);
	pCorners->AddInputAction(IAF_KeyDown, "Page Down", this, &CCityWindow::FewerLevelsKey);
	pCorners->AddInputAction(IAF_KeyDown, "F", this, &CCityWindow::FollowKey);
	pCorners->AddInputAction(IAF_KeyDown, "G", this, &CCityWindow::SightKey);
	pCorners->AddInputAction(IAF_KeyDown, "S", this, &CCityWindow::ScreenSaverKey);
	pCorners->AddInputAction(IAF_KeyDown, "D", this, &CCityWindow::DebugKey);
	pCorners->AddInputAction(IAF_KeyDown, "X", this, &CCityWindow::DeathsKey);
	pCorners->AddInputAction(IAF_KeyDown, "H", this, &CCityWindow::KeysKey);
	pCorners->AddInputAction(IAF_KeyDown, "Z", this, &CCityWindow::SizeKey);
	pCorners->AddInputAction(IAF_KeyDown, "M", this, &CCityWindow::MapColoursKey);
	pCorners->AddInputAction(IAF_KeyDown, "N", this, &CCityWindow::NewCityKey);
	pCorners->AddInputAction(IAF_KeyDown, "W", this, &CCityWindow::WindKey);
	pCorners->AddInputAction(IAF_KeyDown, "C", this, &CCityWindow::CellsKey);
	pCorners->AddInputAction(IAF_KeyDown, "B", this, &CCityWindow::DepthsKey);
	pCorners->AddInputAction(IAF_KeyDown, "P", this, &CCityWindow::WayKey);
	pCorners->AddInputAction(IAF_KeyDown, "Space", this, &CCityWindow::StopKey);
	pCorners->AddInputAction(IAF_KeyDown, "=", this, &CCityWindow::FasterKey);
	pCorners->AddInputAction(IAF_KeyDown, "Numpad +", this, &CCityWindow::FasterKey);
	pCorners->AddInputAction(IAF_KeyDown, "-", this, &CCityWindow::SlowerKey);
	pCorners->AddInputAction(IAF_KeyDown, "Numpad -", this, &CCityWindow::SlowerKey);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Class(void)
{
	U_Data(CCity, mcCity);
	U_Data(CPictureStore, mcStore);
	M_Pointer(mpSimulation);
	U_Unknown(CAreaScene, mcScene);
	U_Unknown(CCityChoice, mcChoice);
	U_Data(CCityView, mcView);
	U_Data(CCityClock, mcClock);
	U_Data(CCitySights, mcSights);
	U_Data(CCityTour, mcTour);
	M_Pointer(mpWindow);
	M_Pointer(mpTheme);
	M_Pointer(mpStarting);
	M_Pointer(mpClosing);
	M_Pointer(mpPanes);
	M_Pointer(mpMap);
	M_Pointer(mpAreaCanvas);
	M_Pointer(mpAreaDraw);
	M_Pointer(mpArea);
	M_Pointer(mpInput);
	M_Pointer(mpInputSource);
	U_Data(CComponentInput, mcComponentInput);
	U_Pointer(mpsOptions);
	U_Pointer(mpcSaved);
	U_Data(SSavedView, msSaved);
	U_Int64(miSaved);
	U_Bool(mbLoad);
	U_Bool(mbGoneOn);
	U_Bool(mbUnsaved);
	U_Data(SInt32Vec2, msPressed);
	U_Data(CCityView, mcPressedView);
	U_Bool(mbWind);
	U_Bool(mbCells);
	U_Bool(mbDepths);
	U_Bool(mbWay);
	U_Bool(mbBoard);
	U_Bool(mbMade);
	U_Bool(mbDebugDue);
	U_Bool(mbDebugPressed);
	U_Enum(meStart);
	U_Enum(meClose);
	U_Int32(miPassed);
	U_Int32(miToPass);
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
	mcChoice.Kill();
	mcTour.Kill();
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
// component input out of the window.  The city's saved here if the window
// went before it was.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWindow::Run(void)
{
	if (mbValid)
	{
		mpWindow->SetCloseApprover(this, &CCityWindow::ApproveClose);
		mpWindow->Show();
		mpWindow->ClearCloseApprover();
		mpWindow->TakeOffScreen();		//Freeing the city takes a while.
		if (meClose != CTC_Saved)
		{
			SaveCity(true);
		}
	}
	if (mbInputs)
	{
		mpWindow->SetComponentInput(NULL);
		mpWindow->SetToolTips(NULL);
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
	if (meClose != CTC_None)
	{
		GoOnClosing(iMilliseconds);
		pWindow->RequestTick(CITY_WINDOW_CLOSING_MILLISECONDS);
		return;
	}
	if (meStart != CTS_None)
	{
		GoOnStarting();
		pWindow->RequestTick(0);
		return;
	}
	if (mpArea.IsNull())
	{
		ShowArea();  //A new city's, which the screen saver goes from.
	}
	if (mcTour.TakeDue(GetDebugTickCount()))
	{
		GoOnTour();
	}
	if (mcTour.IsOn())
	{
		pWindow->RequestTick((uint32)mcTour.GetWait(GetDebugTickCount()));
	}
	if (mcView.IsMoved() || !IsAreaFitting())
	{
		ShowArea();
	}
	if (!mcClock.IsStopped())
	{
		Simulate(iMilliseconds);
		pWindow->RequestTick((uint32)mcClock.GetWait(!mpWindow->IsHidden()));
	}
	if (mbDebugDue)
	{
		ShowDebug(NULL);
	}
	if (mbGoneOn && (GetDebugTickCount() - miSaved >= CITY_WINDOW_SAVE_MILLISECONDS))
	{
		SaveCity(false);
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
// The city's time goes on by the window's, and if anything happened the people are drawn where they are now.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Simulate(int64 iMilliseconds)
{
	CCityBehaviour*	pcPeople;
	SInt32Vec3		sPlace;
	SInt32Vec2		sMiddle;
	int32			iMinute;
	bool			bFind;

	pcPeople = mpSimulation->GetBehaviour();
	iMinute = mpSimulation->GetMinute();
	sMiddle = mcView.GetMiddle();
	bFind = mcClock.Pass(&mpSimulation, iMilliseconds);
	mbGoneOn = mbGoneOn || bFind;
	if (bFind)
	{
		if (mcChoice.IsFollowing())
		{
			mcView.ShowStoreyOf(&mpSimulation, mcChoice.GetFollowed(), mcChoice.IsAtSight(), &sPlace);
		}
		if (pcPeople->GetHomeThings()->TakeChanges(mpArea->GetMiddle(), mpArea->GetReach()) || mcView.IsMoved())
		{
			ChooseArea();
		}
		mpMap->ShowChanges(&mcCity, pcPeople->GetLayers());
	}
	if (bFind || mcClock.IsDrawingDue())
	{
		DrawArea(bFind);
	}
	if ((mpSimulation->GetMinute() != iMinute) || (mcView.GetMiddle().x != sMiddle.x) || (mcView.GetMiddle().y != sMiddle.y))
	{
		ShowStatus();
	}
	if (mpSimulation->GetMinute() != iMinute)
	{
		if (mcChoice.IsAny())
		{
			ShowChoice();
		}
		mpPanes->ShowDeaths(pcPeople);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What moves is found where it is now, and whoever's chosen is pictured in their pane.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::FindMovers(void)
{
	mcScene.FindMovers(mpArea, &mpSimulation, mcClock.GetAnimated());
	mpPanes->GetPerson()->ShowPicture(mcScene.GetMovers(), mpArea, &mpSimulation, mcChoice.GetWho());
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's followed is kept in the middle, where they're drawn.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Glide(void)
{
	SInt32Vec3	sPlace;

	if (!mcChoice.IsFollowing())
	{
		return;
	}
	if (mcScene.GetMovers()->GetBlended(mcChoice.GetFollowed(), mcClock.GetPart(), &sPlace))
	{
		mcView.GoToPoint(mpArea, sPlace);
	}
	else
	{
		GoToPerson(mcChoice.GetFollowed(), false);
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
	if (!mcScene.GetMovers()->IsFoundFor(mpArea))
	{
		FindMovers();
	}
	mcScene.SetWay(mbWay, mcChoice.GetWho(), mcChoice.GetVehicle(), mcChoice.GetDriver());
	mcScene.Draw(mpArea, &mpSimulation, mcClock.GetAnimated(), mcClock.GetPart(), mbWind, mbCells, mbDepths);
	mpMap->ShowWay(mcScene.GetWay());
	mcClock.SetDrawn();
	mpAreaCanvas->Invalidate();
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
		mcScene.Kill();
		mcStore.Kill();
		mbMade = false;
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
	meStart = CTS_Clear;
	mpWindow->RequestTick(0);
}


//////////////////////////////////////////////////////////////////////////
//
// The next part of starting a city.  What comes after it is what's shown, as that takes most of the time until it's drawn again.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::GoOnStarting(void)
{
	switch (meStart)
	{
	case CTS_Clear:
		ClearCity();
		meStart = CTS_City;
		break;

	case CTS_City:
		if (mbLoad)
		{
			RemakeCity(&mcCity, mpSimulation->GetRecipe(), mpsOptions->iThreads);
		}
		else
		{
			MakeCity(&mcCity, mpsOptions->uiSeed, CITY_CELLS_ACROSS, CITY_CELLS_ACROSS, CITY_RELIEF, mpsOptions->iThreads);
		}
		meStart = CTS_People;
		break;

	case CTS_People:
		MovePeopleIn();
		break;

	case CTS_Pass:
		PassFirstDay();
		break;

	default:
		GetPictures();
		meStart = CTS_None;
		break;
	}
	if (meStart != CTS_None)
	{
		ShowStarting();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// There's no city, and nothing's left of the one there was.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ClearCity(void)
{
	mpArea = NULL;
	mpAreaDraw->SetThreads(NULL);
	mpMap->Forget();
	if (mpcSaved->IsOpen() && mpSimulation.IsNotNull())
	{
		mpcSaved->Forget(mpSimulation);
	}
	mpSimulation = NULL;
	KillCity();
	miPassed = 0;
	LoadCity();
	miToPass = mbLoad ? 0 : mpsOptions->GetPassMinutes() * TICKS_IN_MINUTE;
	mpStarting->SetCity(mpsOptions->uiSeed);
	SetContainer(mpStarting);
	mpWindow->GetFocus()->SetFocus(mpStarting);
}


//////////////////////////////////////////////////////////////////////////
//
// The one that was saved, if it's to be gone on with.  It needs its city before anything's done with it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::LoadCity(void)
{
	if (!mbLoad)
	{
		return;
	}
	mpSimulation = mpcSaved->Load(&msSaved);
	mbLoad = mpSimulation.IsNotNull();
	if (mbLoad)
	{
		mpsOptions->uiSeed = mpSimulation->GetRecipe()->uiSeed;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Into a new city, or they go on from where they were in the saved one.  If the program makes that one otherwise than it did then they can't: it's put aside
// and the seed's city begins again.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::MovePeopleIn(void)
{
	if (!mbLoad)
	{
		mpSimulation = OPMalloc<CCitySimulation>(&mcCity, mpsOptions->iStartMinute, SIMULATION_PEOPLE_MOST, TRAFFIC_VEHICLES_MOST, mpsOptions->iThreads);
		meStart = CTS_Pass;
	}
	else if (mpSimulation->GoOn(&mcCity, mpsOptions->iThreads))
	{
		meStart = CTS_Pictures;
	}
	else
	{
		mpcSaved->CopyAside();
		ShowOpened(SO_Refused);
		mbLoad = false;
		meStart = CTS_Clear;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A little of it at a time.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::PassFirstDay(void)
{
	int64	iUntil;

	iUntil = GetDebugTickCount() + CITY_WINDOW_PASS_MILLISECONDS;
	while ((miPassed < miToPass) && (GetDebugTickCount() < iUntil))
	{
		mpSimulation->Tick();
		miPassed++;
	}
	if (miPassed >= miToPass)
	{
		meStart = CTS_Pictures;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the city's drawn with.  It's seen from then on.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::GetPictures(void)
{
	uint16	uiWho;

	mcStore.Init(mcCity.GetGrid(), mcCity.GetPictures(), CITY_WINDOW_PICTURES);
	mcScene.Init(&mcCity, mpSimulation->GetBehaviour(), &mcStore, CITY_WINDOW_PICTURES);
	mcScene.GetMovers()->GetSeen()->SetOutlined(!mcTour.IsOn());
	mbMade = true;
	mcSights.Forget();
	uiWho = BEHAVIOUR_NONE;
	if (mpsOptions->iWho >= 0)
	{
		uiWho = (uint16)Lesser(mpsOptions->iWho, (int32)mpSimulation->GetBehaviour()->NumWhos() - 1);
		mpsOptions->iWho = -1;		//They're the first city's.
	}
	mcChoice.Choose(uiWho);
	mcChoice.Follow(uiWho);
	mbDebugDue = true;
	mcView.ShowStorey(CITY_VIEW_NO_STOREY);
	mcView.ComeBack();
	mcView.SetMoved();
	if (mbLoad)
	{
		LookAsSaved();
		mbLoad = false;			//Nor is the next one.
	}
	mpStarting->SetNote("");
	miSaved = GetDebugTickCount();
	mbGoneOn = false;
	SetContainer(mpPanes->GetCorners());
	mpWindow->GetFocus()->SetFocus(mpAreaCanvas);
	if (mpsOptions->bScreenSaver)
	{
		SetScreenSaver(true);
		mpsOptions->bScreenSaver = false;  //Only the first city's too: whoever's stopped it wants it left so.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The view's as it was when the city was saved, but for what the program was told.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::LookAsSaved(void)
{
	if (!mpsOptions->bPlace)
	{
		mcView.SetSaved(&msSaved);
	}
	if (!mpsOptions->bMapColours)
	{
		mpMap->SetColours((ECityMapColours)Greater(0, Lesser(msSaved.iMapColours, CMC_Max - 1)));
		mpPanes->ShowMapColours(mpMap->GetColours());
	}
	if (!mcChoice.IsFollowing() && !mpsOptions->bPlace && (msSaved.iFollowed >= 0) && (msSaved.iFollowed < (int32)mpSimulation->GetBehaviour()->NumWhos()))
	{
		mcChoice.Follow((uint16)msSaved.iFollowed);
	}
	mcClock.ChooseSpeed(msSaved.iSpeed);
	mbBoard = (msSaved.iBoard != 0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the close button closes the window now.  If there's a city to save it's told not to, and the window goes by itself once that's on the disk.  Whoever
// presses it again won't wait for that.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWindow::ApproveClose(void)
{
	if (!mpcSaved->IsOpen() || (meStart != CTS_None) || mpSimulation.IsNull() || (meClose != CTC_None))
	{
		return true;
	}
	meClose = CTC_Show;
	SetContainer(mpClosing);
	mpWindow->GetFocus()->SetFocus(mpClosing);
	mpWindow->RequestTick(0);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The next part of closing the window.  The Codabase writes the city on a thread of its own, so the bar moves meanwhile.  If that fails Run tries once more.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::GoOnClosing(int64 iMilliseconds)
{
	mpClosing->Advance(iMilliseconds);
	if (meClose == CTC_Show)
	{
		meClose = CTC_Save;
	}
	else if (mpcSaved->GetProgress() != CP_UnderWay)
	{
		if (meClose == CTC_Save)
		{
			SaveCity(false);
			meClose = CTC_Write;
		}
		else
		{
			meClose = (!mbUnsaved && (mpcSaved->GetProgress() == CP_None)) ? CTC_Saved : CTC_Write;
			mpWindow->Stop();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The one saved city is this one from now on, as it is between two ticks.  With bWait it's on the disk once it's done, and otherwise a little later.  None is saved
// that hasn't been seen yet.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::SaveCity(bool bWait)
{
	SSavedView	sView;

	if (!mpcSaved->IsOpen() || (meStart != CTS_None) || mpSimulation.IsNull())
	{
		return;
	}
	mcView.GetSaved(&sView);
	sView.iSpeed = mcClock.GetChosenSpeed();
	sView.iFollowed = mcChoice.IsFollowing() ? mcChoice.GetFollowed() : -1;
	sView.iMapColours = mpMap->GetColours();
	sView.iBoard = mbBoard ? 1 : 0;
	mbUnsaved = !mpcSaved->Save(mpSimulation, &sView, bWait);
	miSaved = GetDebugTickCount();
	mbGoneOn = false;
}


//////////////////////////////////////////////////////////////////////////
//
// Why there's a new city and not the saved one, or why it won't be saved, until the city's seen.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowOpened(ESavedOpen eOpened)
{
	mbUnsaved = (eOpened != SO_Opened) && !mpcSaved->IsOpen();
	if (eOpened == SO_InUse)
	{
		mpStarting->SetNote("SiberCity is running already, so this city won't be saved.");
	}
	else if (mbUnsaved)
	{
		mpStarting->SetNote("There's nowhere that this city can be saved.");
	}
	else if (eOpened == SO_Refused)
	{
		mpStarting->SetNote("The saved city was damaged, or another version saved it.\nIt has been put aside, and this is a new one.");
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowStarting(void)
{
	CChars	szDoing;
	int64	iDone;

	szDoing.Init();
	iDone = 0;
	switch (meStart)
	{
	case CTS_City:
		szDoing.Append("Building the streets and what's in them");
		break;

	case CTS_People:
		szDoing.Append(mbLoad ? "People go on from where they were" : "People are moving in");
		iDone = CITY_WINDOW_CITY_TICKS;
		break;

	case CTS_Pass:
		szDoing.Append("Its first day goes by: ");
		AppendMinuteOfDay(&szDoing, mpSimulation->GetMinute());
		iDone = CITY_WINDOW_CITY_TICKS + CITY_WINDOW_PEOPLE_TICKS + miPassed;
		break;

	default:
		szDoing.Append("Getting its pictures out");
		iDone = CITY_WINDOW_CITY_TICKS + CITY_WINDOW_PEOPLE_TICKS + miToPass;
		break;
	}
	mpStarting->Show(szDoing.Text(), (meStart == CTS_Pass) ? "Escape: begin now, without the rest of it" : "", iDone, CITY_WINDOW_CITY_TICKS + CITY_WINDOW_PEOPLE_TICKS + miToPass + CITY_WINDOW_PICTURE_TICKS);
	szDoing.Kill();
	mpWindow->PaintNow();
}


//////////////////////////////////////////////////////////////////////////
//
// The panes or what's shown until there's a city.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::SetContainer(Ptr<CContainer> pContainer)
{
	if (mpWindow->GetCanvas()->GetContainer() != pContainer)
	{
		mpWindow->GetCanvas()->ClearContainer();
		mpWindow->SetContainer(pContainer);
	}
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
	mcView.KeepOver(mpArea);
	mpAreaDraw->SetTimes(iTimes);
	mpAreaDraw->SetThreads(mpSimulation->GetThreads());
	mpArea->SetOpened(mcView.GetOpened());
	mpArea->Choose(mcView.GetMiddle(), mcView.GetLevels(), mcView.GetOffset(), mcView.GetGround(), mcView.GetMiddleStorey());
	mpAreaDraw->SetCel(OTMalloc<CImageCel>(CImageColourConverter::ConvertColour(LT_Transient, mpArea->GetImage(), mpWindow->GetColourOrder())));
	mpAreaCanvas->Invalidate();
	mpMap->ShowView(sArea);
	mcScene.Find(mpArea, &mcCity, mpSimulation->GetThreads());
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
	if (!mpMap->IsDrawn())
	{
		mpMap->Show(&mcCity, mpSimulation->GetBehaviour()->GetLayers());
		mpMap->ShowView(SInt32Vec2(mpArea->GetWidth(), mpArea->GetHeight()));
	}
	ShowStatus();
	ShowChoice();
	mpPanes->ShowDeaths(mpSimulation->GetBehaviour());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowTime(void)
{
	CChars	szTime;
	CChars	szDay;

	szTime.Init();
	AppendMinuteOfDay(&szTime, mpSimulation->GetMinute());
	szDay.Init("Day ");
	szDay.Append(mpSimulation->GetDay())->Append(mcClock.IsStopped() ? ", stopped" : "")->Append(", speed ")->Append(mcClock.GetSpeed());
	mpPanes->ShowTime(szTime.Text(), szDay.Text());
	szDay.Kill();
	szTime.Kill();
}
void CCityWindow::ShowStatus(void)
{
	SLayoutCell*	psCell;
	SLayoutLot*		psLot;
	CCityBehaviour*	pcPeople;
	CChars			szTitle;
	CChars			szStatus;
	CChars			szLevels;
	SInt32Vec2		sMiddle;

	szTitle.Init();
	AppendCityName(&szTitle, mcCity.GetSeed());
	szTitle.Append(", city ")->Append(mcCity.GetSeed());
	ShowTime();

	pcPeople = mpSimulation->GetBehaviour();
	szStatus.Init();
	AppendWeather(&szStatus, mpSimulation->GetMinute(), GetWindOfDay(pcPeople->GetSeed(), pcPeople->GetDay(), pcPeople->GetMinuteOfDay()), mcClock.GetAnimated());
	szStatus.Append("\n");
	sMiddle = mcView.GetMiddle();
	szStatus.Append("At ")->Append(sMiddle.x)->Append(", ")->Append(sMiddle.y)->Append(": ");
	psCell = mcCity.GetLayout()->GetCell(sMiddle.x, sMiddle.y);
	if ((psCell != NULL) && (psCell->uiLot != CITY_NONE))
	{
		psLot = mcCity.GetLayout()->GetLots()->Get(psCell->uiLot);
		if (HasBuildingName((uint8)psLot->eUse, psLot->iStoreys))
		{
			AppendBuildingName(&szStatus, mcCity.GetSeed(), psCell->uiLot, (uint8)psLot->eUse, psLot->iStoreys);
		}
		else
		{
			szStatus.Append(gaszLotUseNames[psLot->eUse]);
		}
		if (psLot->iStoreys > 0)
		{
			szStatus.Append(", ")->Append(psLot->iStoreys)->Append((psLot->iStoreys == 1) ? " storey" : " storeys");
		}
	}
	else
	{
		szStatus.Append("street");
	}
	szStatus.Append("\n");
	szLevels.Init();
	AppendLevelsShown(&szLevels, mcView.GetLevels());
	AppendCapital(&szStatus, szLevels.Text());
	szLevels.Kill();
	szStatus.Append(" shown\n");
	szStatus.Append((uint64)pcPeople->NumWhos())->Append(" people, ")->Append((uint64)pcPeople->NumOut())->Append(" on their way,\n");
	szStatus.Append((uint64)pcPeople->NumAtPosts())->Append(" at work or school, ")->Append((uint64)pcPeople->NumAsleep())->Append(" asleep\n");
	if (mcChoice.IsAtSight())
	{
		szStatus.Append("Here: ")->Append(mcChoice.GetSight())->Append("\n");
	}
	else if (mbUnsaved)
	{
		szStatus.Append("The city can't be saved\n");
	}
	else  //There isn't room for more than one of these.
	{
		szStatus.Append((uint64)mcStore.GetPainting()->NumFinished())->Append(" of ")->Append((uint64)mcStore.GetPainting()->NumToPaint())->Append(" pictures finished\n");
	}
	if (mcChoice.IsFollowing())
	{
		szStatus.Append("Following ");
		AppendPersonName(&szStatus, pcPeople, mcChoice.GetFollowed());
		szStatus.Append("\n");
	}
	szStatus.Append("H: keys");
	mpPanes->ShowStatus(szTitle.Text(), szStatus.Text());
	szStatus.Kill();
	szTitle.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's there is chosen, or else what is, or nothing.  The storey that they're on is looked down into, from where the view is.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AreaPressed(int x, int y)
{
	SInt32Vec3	sPlace;
	SInt32Vec2	sPoint;

	if (mpAreaDraw->GetAreaPoint(mpAreaCanvas, x, y, &sPoint))
	{
		mcChoice.ChooseAt(mpArea, mpSimulation->GetBehaviour(), sPoint);
		ShowDebug(&sPoint);
		if (mcChoice.GetWho() != BEHAVIOUR_NONE)
		{
			mcView.ShowStoreyOf(&mpSimulation, mcChoice.GetWho(), false, &sPlace);
		}
		DrawArea(true);
		ShowChoice();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The middle button's gone down.  The drag is given to the canvas wherever the pointer goes, and the pointer shows it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::AreaGrabbed(int x, int y)
{
	mcChoice.Follow(BEHAVIOUR_NONE);
	msPressed.Init(x, y);
	mcPressedView = mcView;
	mpAreaCanvas->SetCursor(NC_Move);
	ShowChoice();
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

	if (!mpAreaDraw->GetAreaPoint(mpAreaCanvas, msPressed.x, msPressed.y, &sFrom) || !mpAreaDraw->GetAreaPoint(mpAreaCanvas, x, y, &sTo))
	{
		return;
	}
	mcView.MoveFrom(mpArea, &mcPressedView, SInt32Vec2(sFrom.x - sTo.x, sFrom.y - sTo.y));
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
// Someone in one of the panes, a home, a place of work or a vehicle.  Someone's chosen, and so is a vehicle.  Nobody's
// followed any longer, unless it's whoever was.  The panes change at the next tick with the area, as what was pressed can't go
// while it's telling of it.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::LinkPressed(CComponent* pcFrom, const SReportLink* psLink)
{
	if (psLink->uiLink == RL_Person)
	{
		mcChoice.Choose(psLink->uiWho);
		mcChoice.Follow((mcChoice.GetFollowed() == psLink->uiWho) ? psLink->uiWho : (uint16)BEHAVIOUR_NONE);
		GoToPerson(psLink->uiWho, true);
	}
	else
	{
		if (psLink->uiLink == RL_Vehicle)
		{
			mcChoice.ChooseVehicle(psLink->uiWho);
		}
		mcChoice.Follow(BEHAVIOUR_NONE);
		mcView.GoToPlace(&mpSimulation, mpArea, GetReportLinkPlace(mpSimulation->GetBehaviour(), psLink));
		if (psLink->uiLink == RL_Vehicle)
		{
			mcView.ShowStorey(0);  //With no building in the way of it.
		}
	}
	mbDebugDue = (psLink->uiLink == RL_Person) || (psLink->uiLink == RL_Vehicle);
	mcView.SetMoved();
}


//////////////////////////////////////////////////////////////////////////
//
// Its cross was pressed.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::PersonClosed(CCornerPane* pcPane)
{
	mcChoice.Choose(BEHAVIOUR_NONE);
	DrawArea(true);
	ShowChoice();
	mpWindow->GetFocus()->SetFocus(mpAreaCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
// Its cross was pressed: it isn't shown for whoever's chosen next either.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::BelongingsClosed(CCornerPane* pcPane)
{
	mpPanes->ShowOrHideBelongings();
	ShowChoice();
	mpWindow->GetFocus()->SetFocus(mpAreaCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::DeathsClosed(CCornerPane* pcPane) { mpWindow->GetFocus()->SetFocus(mpAreaCanvas); }
void CCityWindow::DebugClosed(CCornerPane* pcPane) { mpWindow->GetFocus()->SetFocus(mpAreaCanvas); }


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
	FollowOrStop(mcChoice.GetWho());
	mpWindow->GetFocus()->SetFocus(mpAreaCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::BelongingsPressed(CButton* pcButton)
{
	mpPanes->ShowOrHideBelongings();
	ShowChoice();
	mpWindow->GetFocus()->SetFocus(mpAreaCanvas);
}
void CCityWindow::DebugCopyPressed(CButton* pcButton)
{
	mpPanes->GetDebug()->Copy();
	mpWindow->GetFocus()->SetFocus(mpAreaCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's followed is brought to the middle.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::Follow(void)
{
	if (mcChoice.IsFollowing())
	{
		GoToPerson(mcChoice.GetFollowed(), false);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What G went to is seen in the street too, with no building in the way.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::GoToPerson(uint16 uiWho, bool bAlways) { mcView.GoToPerson(&mpSimulation, mpArea, uiWho, bAlways, mcChoice.IsAtSight()); }


//////////////////////////////////////////////////////////////////////////
//
// Whoever's under the pointer is followed, or whoever's chosen if nobody is.  If they already are, nobody is any longer.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::FollowPointed(void)
{
	uint16	uiWho;

	uiWho = FindPointed();
	FollowOrStop((uiWho != BEHAVIOUR_NONE) ? uiWho : mcChoice.GetWho());
}


//////////////////////////////////////////////////////////////////////////
//
// They're followed, or nobody is if they were already.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::FollowOrStop(uint16 uiWho)
{
	mcChoice.Follow((uiWho != mcChoice.GetFollowed()) ? uiWho : (uint16)BEHAVIOUR_NONE);
	if (mcChoice.IsFollowing())
	{
		mcView.ComeUp();
	}
	Follow();
	DrawArea(true);
	ShowStatus();
	ShowChoice();
}


//////////////////////////////////////////////////////////////////////////
//
// To something that's going on, and another each time.  Whoever it's about is chosen, so that what they're up to can be
// read, and followed, as they seldom stay where they are.  A gathering's only gone to.  In the street the buildings are cut
// off at the ground, or at a platform or the motorway for what's on it, as they'd be in the way.  False if nothing's going on.
//
//////////////////////////////////////////////////////////////////////////
bool CCityWindow::GoToSight(void)
{
	SCitySight	sSight;

	if (!mcSights.Next(mpSimulation->GetBehaviour(), &sSight))
	{
		return false;
	}
	if (sSight.uiKind < SG_Gathering)
	{
		mcChoice.Choose(sSight.uiWho);
		mcChoice.Follow(sSight.uiWho);
		mcChoice.SetSight(&sSight);
		GoToPerson(sSight.uiWho, true);
		mbDebugDue = true;
	}
	else
	{
		mcChoice.Follow(BEHAVIOUR_NONE);
		mcChoice.SetSight(&sSight);
		mcView.GoToPlace(&mpSimulation, mpArea, sSight.sPlace);
		if (sSight.bOpen)
		{
			mcView.ShowStorey(sSight.iRaised / LEVELS_IN_STOREY, mcCity.GetGrid()->GetGroundHeight(sSight.sPoint.x / TRAFFIC_CELL, sSight.sPoint.y / TRAFFIC_CELL));
			mcView.SetLevels(sSight.iRaised + 1);  //A platform may be half a storey up.
			mcView.GoToPoint(mpArea, sSight.sPoint);
		}
		else if (mcView.GetStorey() == CITY_VIEW_NO_STOREY)
		{
			mcView.ShowStorey(0);
		}
	}
	DrawArea(true);
	ShowStatus();
	ShowChoice();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Just anywhere, whether there's anything to see or not.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::GoToAnywhere(void)
{
	mcChoice.Follow(BEHAVIOUR_NONE);
	mcView.GoToPlace(&mpSimulation, mpArea, mcTour.PickPlace(&mcCity));
	DrawArea(true);
	ShowStatus();
	ShowChoice();
}


//////////////////////////////////////////////////////////////////////////
//
// Where the screen saver goes next.  Nobody's chosen any longer, unless it's whoever it goes to.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::GoOnTour(void)
{
	mcChoice.Choose(BEHAVIOUR_NONE);
	if (!mcTour.PickSight() || !GoToSight())
	{
		GoToAnywhere();
	}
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
	return mpAreaDraw->GetAreaPoint(mpAreaCanvas, sPointer.x - sCanvas.x, sPointer.y - sCanvas.y, &sPoint) ? mcScene.GetMovers()->GetSeen()->FindWhoAt(mpArea, sPoint) : (uint16)BEHAVIOUR_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever's chosen, as it is now.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowChoice(void)
{
	mpPanes->ShowChoice(&mcChoice, mpSimulation->GetBehaviour());
	if (mpWindow->GetFocus()->GetFocussedComponent().IsNull())
	{
		mpWindow->GetFocus()->SetFocus(mpAreaCanvas);  //It went with what was last shown, and the keys need one.
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Who or what's chosen, and what's drawn at the pixel of the area that was pressed.  psPoint is NULL if none was.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ShowDebug(const SInt32Vec2* psPoint)
{
	SDebugAsked	sAsked;

	sAsked.pcArea = &mpArea;
	sAsked.pcSimulation = &mpSimulation;
	sAsked.pcMovers = mcScene.GetMovers();
	sAsked.bPressed = psPoint != NULL;
	sAsked.sPoint = (psPoint != NULL) ? *psPoint : SInt32Vec2(0, 0);
	sAsked.uiWho = mcChoice.GetWho();
	sAsked.uiVehicle = mcChoice.GetVehicle();
	sAsked.uiDriver = mcChoice.GetDriver();
	mpPanes->ShowDebug(&sAsked);
	mbDebugPressed = sAsked.bPressed;
	mbDebugDue = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The area's middle moves by so many game cells, and stays there whoever was followed.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::GoAlong(int32 x, int32 y)
{
	mcChoice.Follow(BEHAVIOUR_NONE);
	mcView.MoveBy(mpArea, x, y);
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
	mcView.ChooseLevels(mcView.GetLevels() + 1, mcChoice.IsFollowing());
	ShowArea();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::FewerLevelsKey(SComponentInputEvent* psEvent)
{
	mcView.ChooseLevels(mcView.GetLevels() - 1, mcChoice.IsFollowing());
	ShowArea();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::FollowKey(SComponentInputEvent* psEvent) { FollowPointed(); }
void CCityWindow::SightKey(SComponentInputEvent* psEvent) { GoToSight(); }
void CCityWindow::KeysKey(SComponentInputEvent* psEvent) { mpPanes->ShowOrHideKeys(); }


//////////////////////////////////////////////////////////////////////////
//
// It goes somewhere at the next tick, with no panes over it and nobody outlined.  Once it's stopped, where it last went stays shown.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::SetScreenSaver(bool bOn)
{
	if (bOn)
	{
		mcTour.Start(GetDebugTickCount());
		mpWindow->RequestTick(0);
	}
	else
	{
		mcTour.Stop();
	}
	mpPanes->SetHidden(bOn);
	mcScene.GetMovers()->GetSeen()->SetOutlined(!bOn);
	mpWindow->GetFocus()->SetFocus(mpAreaCanvas);
	ShowStatus();
	ShowChoice();
	mpPanes->ShowDeaths(mpSimulation->GetBehaviour());
	if (mpArea.IsNotNull())  //A new city's first is drawn at the next tick.
	{
		DrawArea(true);
	}
}
void CCityWindow::ScreenSaverKey(SComponentInputEvent* psEvent) { SetScreenSaver(!mcTour.IsOn()); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::DeathsKey(SComponentInputEvent* psEvent)
{
	mpPanes->ShowOrHideDeaths();
	mpPanes->ShowDeaths(mpSimulation->GetBehaviour());
	mpWindow->GetFocus()->SetFocus(mpAreaCanvas);
}


//////////////////////////////////////////////////////////////////////////
//
// It's of what was last pressed, or if nothing was of where the area is now.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::DebugKey(SComponentInputEvent* psEvent)
{
	mpPanes->ShowOrHideDebug();
	if (!mbDebugPressed)
	{
		ShowDebug(NULL);
	}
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
	mpMap->SetColours((ECityMapColours)((mpMap->GetColours() + 1) % CMC_Max));
	mpPanes->ShowMapColours(mpMap->GetColours());
	mpMap->Show(&mcCity, mpSimulation->GetBehaviour()->GetLayers());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::NewCityKey(SComponentInputEvent* psEvent)
{
	mpsOptions->uiSeed++;
	StartCity();
}
void CCityWindow::BeginNowKey(SComponentInputEvent* psEvent) { miToPass = (meStart == CTS_Pass) ? Lesser(miToPass, miPassed) : miToPass; }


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
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::CellsKey(SComponentInputEvent* psEvent)
{
	mbCells = !mbCells;
	DrawArea(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::DepthsKey(SComponentInputEvent* psEvent)
{
	mbDepths = !mbDepths;
	DrawArea(true);
}


//////////////////////////////////////////////////////////////////////////
//
// Where whoever's chosen is going, and how.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::WayKey(SComponentInputEvent* psEvent)
{
	mbWay = !mbWay;
	DrawArea(true);
}


//////////////////////////////////////////////////////////////////////////
//
// Stops the city's time or starts it again.
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::StopKey(SComponentInputEvent* psEvent)
{
	mcClock.StopOrGo();		//What moves stays where it's drawn.
	ShowStatus();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::FasterKey(SComponentInputEvent* psEvent) { ChangeSpeed(1); }
void CCityWindow::SlowerKey(SComponentInputEvent* psEvent) { ChangeSpeed(-1); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityWindow::ChangeSpeed(int32 iBy)
{
	mcClock.ChangeSpeed(iBy);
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

	if ((miSnapshotTicks == CITY_WINDOW_SNAPSHOT_TICKS / 2) && (mpsOptions->sPress.x >= 0))
	{
		AreaPressed(mpsOptions->sPress.x, mpsOptions->sPress.y);
	}
	if (miSnapshotTicks == 0)
	{
		cFileUtil.TouchDir(mpsOptions->szSnapshot.Text(), true);
		mbValid = SavePNG(pWindow->GetCanvas()->ReadPixels(), mpsOptions->szSnapshot.Text());  //Or the program says that it failed.
		mbExit = mbExit || mpsOptions->bExit;
	}
	miSnapshotTicks--;
	mcClock.SetSteady(miSnapshotTicks >= 0);
}

