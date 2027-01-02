/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include "SiberCityLib/LevelGauge.h"
#include "SiberCityLib/ViewFit.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageColourConverter.h"
#include "WindowLib/Window.h"
#include "MapPane.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, CCityView* pcView, CCityChoice* pcChoice, ECityMapColours eColours)
{
	PreInit();

	CGridContainer::Init(pWindow);
	mpcView = pcView;
	mpcChoice = pcChoice;
	mpcCity = NULL;
	mpcLayers = NULL;
	msPressed.Init(0, 0);
	msDown.Init(0, 0);
	msPulled.Init(0, 0);
	mbDragged = false;
	meColours = eColours;
	mbDrawn = false;
	muiChanges = 0;
	mbDragging = false;

	PostInit();

	AddMap(pTheme);
	AddLevels(pTheme);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::Class(void)
{
	CGridContainer::Class();

	M_Pointer(mpMap);
	M_Pointer(mpMapDraw);
	M_Pointer(mpLevels);
	M_Pointer(mpLevelsDraw);
	U_Pointer(mpcView);
	U_Pointer(mpcChoice);
	U_Pointer(mpcCity);
	U_Pointer(mpcLayers);
	U_Data(SInt32Vec2, msPressed);
	U_Data(SInt32Vec2, msPulled);
	U_Data(SInt32Vec2, msDown);
	U_Bool(mbDragged);
	U_Enum(meColours);
	U_Bool(mbDrawn);
	U_UInt32(muiChanges);
	U_Bool(mbDragging);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::AddMap(Ptr<CWindowTheme> pTheme)
{
	mpMapDraw = OTMalloc<CMapCanvasDraw>(pTheme->GetColour(TC_DockIsland));
	mpMap = OTMalloc<CCanvas>(mpWindow, mpMapDraw);
	mpMap->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpMap->SetCanGetFocus(true);
	mpMap->AddInputAction(CIC_ActivateComponent, this, &CMapPane::MapPressed);
	mpMap->AddInputAction(CIC_ContDragSelect, this, &CMapPane::MapDragged);
	mpMap->AddInputAction(CIC_ExecuteComponent, this, &CMapPane::LetGo);
	mpMap->AddInputAction(CIC_StopDragSelect, this, &CMapPane::DragStopped);
	mpMap->AddInputAction(CIC_StartDragScroll, this, &CMapPane::MapGrabbed);
	mpMap->AddInputAction(CIC_ContDragScroll, this, &CMapPane::MapPulled);
	mpMap->AddInputAction(CIC_StopDragScroll, this, &CMapPane::MapReleased);
	mpMap->AddInputAction(IAF_Wheel, NULL, this, &CMapPane::WheelTurned);
	AddComponent(mpMap, 0, 0, 1, 1, 1, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::AddLevels(Ptr<CWindowTheme> pTheme)
{
	mpLevelsDraw = OTMalloc<CLevelsCanvasDraw>(CITY_VIEW_LOWEST_LEVEL, CITY_VIEW_ALL_LEVELS, pTheme->GetColour(TC_DockIsland), pTheme->GetColour(TC_Panel), pTheme->GetColour(TC_DimText));
	mpLevels = OTMalloc<CCanvas>(mpWindow, mpLevelsDraw);
	mpLevels->SetDesiredSize(MAP_PANE_LEVELS_WIDTH, -1);
	mpLevels->SetAlignment(CSH_Left, CSV_Stretch);
	mpLevels->SetCanGetFocus(true);
	mpLevels->SetCursor(NC_SizeNorthSouth);
	mpLevels->AddInputAction(CIC_ActivateComponent, this, &CMapPane::LevelsPressed);
	mpLevels->AddInputAction(CIC_ContDragSelect, this, &CMapPane::LevelsDragged);
	mpLevels->AddInputAction(CIC_ExecuteComponent, this, &CMapPane::LetGo);
	mpLevels->AddInputAction(CIC_StopDragSelect, this, &CMapPane::DragStopped);
	mpLevels->AddInputAction(IAF_Wheel, NULL, this, &CMapPane::WheelTurned);
	AddComponent(mpLevels, 1, 0, 1, 1, 0, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::Forget(void)
{
	mbDrawn = false;
	mpcCity = NULL;
	mpcLayers = NULL;
	mpMapDraw->Forget();
}
void CMapPane::SetColours(ECityMapColours eColours)
{
	meColours = eColours;
	mbDrawn = false;
}
ECityMapColours CMapPane::GetColours(void) { return meColours; }
bool CMapPane::IsDrawn(void) { return mbDrawn; }


//////////////////////////////////////////////////////////////////////////
//
// What's under the pointer, a pixel of the map to a game cell.
//
//////////////////////////////////////////////////////////////////////////
bool CMapPane::GetToolTip(CChars* pszDest)
{
	SInt32Vec2	sPointer;
	SInt32Vec2	sCell;

	if ((mpcCity == NULL) || mpWindow->GetFocus().IsNull() || !mpWindow->GetFocus()->IsMouseOver(&mpMap))
	{
		return CGridContainer::GetToolTip(pszDest);
	}
	sPointer = mpWindow->GetFocus()->GetPointer();
	sCell = mpMapDraw->GetScroll();
	sCell.x += sPointer.x - mpMap->GetPosition().x;
	sCell.y += sPointer.y - mpMap->GetPosition().y;
	AppendCityMapTip(pszDest, mpcCity, sCell, meColours, mpcLayers);
	return !pszDest->Empty();
}


//////////////////////////////////////////////////////////////////////////
//
// Draws the map, without its mark, which isn't done again until what it's of has changed.  A canvas draws only images with their colours in the window's
// order.
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::Show(CCity* pcCity, CCityLayers* pcLayers)
{
	Ptr<CImage>	pImage;

	muiChanges = GetCityMapChanges(meColours, pcLayers);
	mbDrawn = true;
	mpcCity = pcCity;
	mpcLayers = pcLayers;
	pImage = DrawCityMap(pcCity->GetLayout(), meColours, 1, LT_Transient, pcLayers);
	mpMapDraw->SetCel(OTMalloc<CImageCel>(CImageColourConverter::ConvertColour(LT_Transient, pImage, mpWindow->GetColourOrder())));
	mpMap->Invalidate();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::ShowChanges(CCity* pcCity, CCityLayers* pcLayers)
{
	if (GetCityMapChanges(meColours, pcLayers) != muiChanges)
	{
		Show(pcCity, pcLayers);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Over the map, a pixel to a game cell.
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::ShowWay(CWayPoints* pcPoints)
{
	CArrayTemplate<SMapWay>	asWay;

	asWay.Init();
	if (pcPoints != NULL)
	{
		FindMapWay(&asWay, pcPoints);
	}
	mpMapDraw->SetWay(mpMap, &asWay);
	asWay.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::ShowView(SInt32Vec2 sArea)
{
	if (mpcView->GetLevels() != mpLevelsDraw->GetShown())
	{
		mpLevelsDraw->SetShown(mpcView->GetLevels());
		mpLevels->Invalidate();
	}
	if (mbDrawn)
	{
		mpMapDraw->SetMark(mpMap, mpcView->GetMiddle(), GetAreaReach(sArea), !mpcChoice->IsFollowing());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::MapPressed(int x, int y)
{
	mpcChoice->Follow(BEHAVIOUR_NONE);
	StartDrag(mpMap, x, y);
	mpMapDraw->SetHeld(true);
	msPressed = mpMapDraw->GetScroll();
	msDown.Init(x, y);
	mbDragged = false;
	GoTo(x, y);
}


//////////////////////////////////////////////////////////////////////////
//
// Once the pointer's gone far enough from where it was pressed to have been meant to, and past the canvas's edges too.
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::MapDragged(int x, int y)
{
	mbDragged = mbDragged || (abs(x - msDown.x) >= MAP_PANE_DRAG_FROM) || (abs(y - msDown.y) >= MAP_PANE_DRAG_FROM);
	if (mbDragging && mbDragged)
	{
		GoTo(x, y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// To what was at a pixel of the canvas when the press was made.
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::GoTo(int32 x, int32 y) { mpcView->MoveTo(SInt32Vec2(msPressed.x + x, msPressed.y + y), SInt32Vec2(0, 0)); }


//////////////////////////////////////////////////////////////////////////
//
// The middle button's gone down.  What's under the pointer stays under it, so more of the map's seen with the view where it is.
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::MapGrabbed(int x, int y)
{
	msPulled = mpMapDraw->GetScroll();
	msPulled.Init(msPulled.x + x, msPulled.y + y);
	mpMap->SetCursor(NC_Move);
}
void CMapPane::MapPulled(int x, int y) { mpMapDraw->Pull(mpMap, SInt32Vec2(msPulled.x - x, msPulled.y - y)); }
void CMapPane::MapReleased(int x, int y) { mpMap->SetCursor(NC_Arrow); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::LevelsPressed(int x, int y)
{
	StartDrag(mpLevels, x, y);
	mpcView->ChooseLevels(GetGaugeLevelsAt(y, CITY_VIEW_LOWEST_LEVEL, CITY_VIEW_ALL_LEVELS, mpLevels->GetActualSize().y), mpcChoice->IsFollowing());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::LevelsDragged(int x, int y)
{
	if (mbDragging)
	{
		mpcView->ChooseLevels(GetGaugeLevelsAt(y, CITY_VIEW_LOWEST_LEVEL, CITY_VIEW_ALL_LEVELS, mpLevels->GetActualSize().y), mpcChoice->IsFollowing());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The button's come up.
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::LetGo(int x, int y)
{
	if (mbDragging)
	{
		mpWindow->GetFocus()->StopDrag(FD_Select);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Let go, or another window is the active one.
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::DragStopped(int x, int y)
{
	mbDragging = false;
	mpMapDraw->SetHeld(false);
}


//////////////////////////////////////////////////////////////////////////
//
// The drag is given to the canvas wherever the pointer goes.
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::StartDrag(Ptr<CCanvas> pCanvas, int32 x, int32 y)
{
	mpWindow->GetFocus()->SetFocus(pCanvas);
	mpWindow->GetFocus()->StartDrag(FD_Select, x, y);  //Which stops any drag there was, so only then is it dragging.
	mbDragging = true;
}


//////////////////////////////////////////////////////////////////////////
//
// Up for more levels, over the map or the gauge, or over the area.
//
//////////////////////////////////////////////////////////////////////////
void CMapPane::WheelTurned(SComponentInputEvent* psEvent)
{
	mpcView->ChooseLevels(mpcView->GetLevels() - psEvent->iDown, mpcChoice->IsFollowing());
}

