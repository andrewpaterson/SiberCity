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
#include "SiberCityLib/PersonDescription.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Window.h"
#include "CityPanes.h"
#include "MapPane.h"


#define CITY_PANES_KEYS_TEXT \
	"Click on someone: what they're doing and why.\n" \
	"Drag the map, or the street with the middle\n" \
	"button, or cursor keys: move.\n" \
	"Middle button on the map: see more of it.\n" \
	"Wheel, gauge, or Page Up, Page Down: storeys,\n" \
	"and below the ground's, under the ground.\n" \
	"F: follow who's under the pointer.\n" \
	"G: go to something that's going on.\n" \
	"S: screen saver, somewhere else each minute.\n" \
	"D: numbers and files of what was clicked on.\n" \
	"X: who has died, where and of what.\n" \
	"Z: near or far.\n" \
	"M: map's colours.\n" \
	"N: new city.\n" \
	"W: the wind.  Orange is stirred by traffic.\n" \
	"C: the cells.  Green can be stood at, red is\n" \
	"solid, yellow's a door, grey has no room.\n" \
	"B: how near it is.  Blue is far, red is near,\n" \
	"and each cell goes from dark to light.\n" \
	"P: the way that who was clicked on will go.\n" \
	"Green is on foot, yellow indoors, blue by bus\n" \
	"or train, pink driving.  Dots are hidden.\n" \
	"Space: stop time.   + and -: its speed.\n" \
	"H: show or hide this."

#define CITY_PANES_GAP					6		//Round what's in a pane, and between its parts.
#define CITY_PANES_MAP_WIDTH			(CITY_CELLS_ACROSS / 3 + MAP_PANE_LEVELS_WIDTH)	//The panes' insides, until they're resized: a third of the map and its gauge,
#define CITY_PANES_CITY_WIDTH			300		//and the others.
#define CITY_PANES_PERSON_WIDTH		540
#define CITY_PANES_BELONGINGS_WIDTH	480
#define CITY_PANES_HEIGHT			PERSON_PANE_HEIGHT	//Of the city's, the person's with what they know and own, and the map's, to begin with.
#define CITY_PANES_KEYS_WIDTH			340
#define CITY_PANES_KEYS_HEIGHT			655
#define CITY_PANES_DEATHS_WIDTH		300
#define CITY_PANES_DEBUG_WIDTH		460
#define CITY_PANES_DEBUG_HEIGHT		560


//////////////////////////////////////////////////////////////////////////
//
// The area fills the window, and the rest is over it.
//
//////////////////////////////////////////////////////////////////////////
void CCityPanes::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontColours> pFontColours, Ptr<CFontFamily> pFontFamily, Ptr<CComponent> pArea, Ptr<CComponent> pMap)
{
	PreInit();

	mpWindow = pWindow;
	mpTheme = pTheme;
	mpFontColours = pFontColours;
	mpCorners = OTMalloc<CCornerContainer>(pWindow, pTheme, pArea);
	mbBelongings = false;
	mbHidden = false;
	mbDeaths = false;
	mbDebug = false;
	mbKeys = false;

	mpMapPane = AddPane("", pMap, false, CRN_BottomRight);
	mpMapPane->SetContentSize(CITY_PANES_MAP_WIDTH, CITY_PANES_HEIGHT);
	mpMapPane->SetSharesHeight(true);

	AddCity();
	AddPeople(pFontFamily);
	AddKeys();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPanes::Class(void)
{
	M_Pointer(mpWindow);
	M_Pointer(mpTheme);
	M_Pointer(mpFontColours);
	M_Pointer(mpCorners);
	M_Pointer(mpMapPane);
	M_Pointer(mpCityPane);
	M_Pointer(mpPersonPane);
	M_Pointer(mpBelongingsPane);
	M_Pointer(mpDeathsPane);
	M_Pointer(mpDebugPane);
	M_Pointer(mpKeysPane);
	M_Pointer(mpClock);
	M_Pointer(mpTime);
	M_Pointer(mpDay);
	M_Pointer(mpStatus);
	M_Pointer(mpPerson);
	M_Pointer(mpBelongings);
	M_Pointer(mpDeaths);
	M_Pointer(mpDebug);
	M_Pointer(mpMapNote);
	M_Pointer(mpMapKey);
	U_Bool(mbBelongings);
	U_Bool(mbHidden);
	U_Bool(mbDeaths);
	U_Bool(mbDebug);
	U_Bool(mbKeys);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CCityPanes::Free(void) {}
bool CCityPanes::Save(CObjectWriter* pcFile) { return false; }
bool CCityPanes::Load(CObjectReader* pcFile) { return false; }


//////////////////////////////////////////////////////////////////////////
//
// What time it is, and what else there is to say of the city.
//
//////////////////////////////////////////////////////////////////////////
void CCityPanes::AddCity(void)
{
	Ptr<CGridContainer>	pCity;

	mpClock = OTMalloc<CClockCanvasDraw>(mpTheme->GetColour(TC_DockIsland));
	mpTime = OTMalloc<CCanvas>(mpWindow, mpClock);
	mpTime->SetDesiredSize(mpClock->GetTimeSize().x, mpClock->GetTimeSize().y);
	mpTime->SetAlignment(CSH_Left, CSV_Top);
	mpDay = MakeLabel(TC_Icon, "");
	mpStatus = MakeLabel(TC_Text, "");
	pCity = OTMalloc<CGridContainer>(mpWindow);
	pCity->SetInsets(CITY_PANES_GAP, CITY_PANES_GAP, CITY_PANES_GAP, CITY_PANES_GAP);
	pCity->AddComponent(mpTime, 0, 0);
	pCity->AddGap(0, 1, 0, CITY_PANES_GAP);
	pCity->AddComponent(mpDay, 0, 2);
	pCity->AddComponent(mpStatus, 0, 3, 1, 1, 1, 1);
	mpCityPane = AddPane("", pCity, false, CRN_TopLeft);
	mpCityPane->SetContentSize(CITY_PANES_CITY_WIDTH, CITY_PANES_HEIGHT);
	mpCityPane->SetSharesHeight(true);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's chosen, what they know and own, who's died, and what was pressed by its numbers.
//
//////////////////////////////////////////////////////////////////////////
void CCityPanes::AddPeople(Ptr<CFontFamily> pFontFamily)
{
	mpPerson = OTMalloc<CPersonPane>(mpWindow, mpTheme, pFontFamily);
	mpPersonPane = AddPane("", mpPerson, true, CRN_BottomLeft);
	mpPersonPane->SetContentSize(CITY_PANES_PERSON_WIDTH, CITY_PANES_HEIGHT);
	mpPersonPane->SetSharesHeight(true);
	mpPersonPane->SetShown(false);

	mpBelongings = OTMalloc<CBelongingsPane>(mpWindow, mpTheme, pFontFamily);
	mpBelongingsPane = AddPane("Knows & owns", mpBelongings, true, CRN_BottomLeft);
	mpBelongingsPane->SetContentSize(CITY_PANES_BELONGINGS_WIDTH, CITY_PANES_HEIGHT);
	mpBelongingsPane->SetSharesHeight(true);
	mpBelongingsPane->SetShown(false);

	mpDeaths = OTMalloc<CDeathsPane>(mpWindow, mpTheme, pFontFamily);
	mpDeathsPane = AddPane("Who has died", mpDeaths, true, CRN_TopRight);
	mpDeathsPane->SetContentSize(CITY_PANES_DEATHS_WIDTH, CITY_PANES_HEIGHT);
	mpDeathsPane->SetSharesHeight(true);
	mpDeathsPane->SetShown(false);

	mpDebug = OTMalloc<CDebugPane>(mpWindow, mpTheme, pFontFamily);
	mpDebugPane = AddPane("Debug", mpDebug, true, CRN_TopRight);
	mpDebugPane->SetContentSize(CITY_PANES_DEBUG_WIDTH, CITY_PANES_DEBUG_HEIGHT);
	mpDebugPane->SetShown(false);
}


//////////////////////////////////////////////////////////////////////////
//
// What the map's colours are, and what the keys do.
//
//////////////////////////////////////////////////////////////////////////
void CCityPanes::AddKeys(void)
{
	Ptr<CGridContainer>	pKeys;

	mpMapNote = MakeLabel(TC_Icon, "");
	mpMapKey = OTMalloc<CMapKeyPane>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(TC_Text)), mpTheme->GetColour(TC_Icon));
	mpMapKey->SetInsets(CITY_PANES_GAP, 0, CITY_PANES_GAP * 2, 0);
	pKeys = OTMalloc<CGridContainer>(mpWindow);
	pKeys->SetInsets(CITY_PANES_GAP, CITY_PANES_GAP, CITY_PANES_GAP, CITY_PANES_GAP);
	pKeys->AddComponent(mpMapNote, 0, 0);
	pKeys->AddComponent(mpMapKey, 0, 1, 1, 1, 1, 0);
	pKeys->AddComponent(MakeLabel(TC_Text, CITY_PANES_KEYS_TEXT), 0, 2, 1, 1, 0, 1);
	mpKeysPane = AddPane("Map's colours and keys", pKeys, true, CRN_TopRight);
	mpKeysPane->SetContentSize(CITY_PANES_KEYS_WIDTH, CITY_PANES_KEYS_HEIGHT);
	mpKeysPane->SetShown(false);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCornerPane> CCityPanes::AddPane(const char* szTitle, Ptr<CComponent> pContent, bool bClose, EPaneCorner eCorner)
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
Ptr<CLabel> CCityPanes::MakeLabel(EThemeColour eColour, const char* szText)
{
	Ptr<CLabel>		pLabel;

	pLabel = OTMalloc<CLabel>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(eColour)), szText);
	pLabel->SetMultiLine(true);
	pLabel->SetAlignment(CSH_Left, CSV_Top);
	return pLabel;
}


//////////////////////////////////////////////////////////////////////////
//
// The map's name and what its colours are.
//
//////////////////////////////////////////////////////////////////////////
void CCityPanes::ShowMapColours(ECityMapColours eColours)
{
	mpMapPane->SetTitle(gaszMapColourNames[eColours]);
	mpMapNote->SetText(GetCityMapNote(eColours));
	mpMapKey->SetColours(eColours);
}
void CCityPanes::ShowTime(const char* szTime, const char* szDay)
{
	if (mpClock->SetTime(szTime))
	{
		mpTime->Invalidate();
	}
	mpDay->SetText(szDay);
}
void CCityPanes::ShowStatus(const char* szTitle, const char* szStatus)
{
	mpCityPane->SetTitle(szTitle);
	mpStatus->SetText(szStatus);
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's chosen, or whichever vehicle or thing, as they are now, and what they know and own if that's to be shown.
//
//////////////////////////////////////////////////////////////////////////
void CCityPanes::ShowChoice(CCityChoice* pcChoice, CCityBehaviour* pcPeople)
{
	CPersonCard		cPerson;
	CSubjectCard	cSubject;
	CChars			szName;
	uint16			uiWho;

	if (mbHidden)
	{
		return;
	}
	uiWho = pcChoice->GetWho();
	mpPersonPane->SetShown(pcChoice->IsAny());
	if (uiWho != BEHAVIOUR_NONE)
	{
		szName.Init();
		AppendPersonName(&szName, pcPeople, uiWho);
		mpPersonPane->SetTitle(szName.Text());
		szName.Kill();
		cPerson.Init();
		cPerson.Make(pcPeople, uiWho);
		mpPerson->ShowPerson(&cPerson, pcPeople, uiWho == pcChoice->GetFollowed(), mbBelongings);
		cPerson.Kill();
	}
	else if (pcChoice->IsAny())
	{
		cSubject.Init();
		pcChoice->MakeCard(&cSubject, pcPeople);
		mpPersonPane->SetTitle(cSubject.szName.Text());
		mpPerson->ShowSubject(&cSubject);
		cSubject.Kill();
	}
	ShowBelongings(uiWho, pcPeople);
}


//////////////////////////////////////////////////////////////////////////
//
// Not of nobody, or of a vehicle or a thing.
//
//////////////////////////////////////////////////////////////////////////
void CCityPanes::ShowBelongings(uint16 uiWho, CCityBehaviour* pcPeople)
{
	CBelongingsCard	cCard;

	mpBelongingsPane->SetShown(mbBelongings && (uiWho != BEHAVIOUR_NONE));
	if (mpBelongingsPane->IsShown())
	{
		cCard.Init();
		cCard.Make(pcPeople, uiWho);
		mpBelongings->Show(&cCard, pcPeople);
		cCard.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's looked for while it isn't shown.
//
//////////////////////////////////////////////////////////////////////////
void CCityPanes::ShowDeaths(CCityBehaviour* pcPeople)
{
	CDeathsCard	cCard;

	if (mpDeathsPane->IsShown())
	{
		cCard.Init();
		cCard.Make(pcPeople);
		mpDeaths->Show(&cCard, pcPeople);
		cCard.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether or not it's shown, as it's of what was pressed then.
//
//////////////////////////////////////////////////////////////////////////
void CCityPanes::ShowDebug(const SDebugAsked* psAsked)
{
	CDebugCard	cCard;

	cCard.Init();
	cCard.Make(psAsked);
	mpDebug->Show(&cCard, psAsked->bPressed || (psAsked->uiWho != BEHAVIOUR_NONE) || (psAsked->uiVehicle != BEHAVIOUR_NONE) || (psAsked->uiDriver != BEHAVIOUR_NONE));
	cCard.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// All of them, or those there were again.
//
//////////////////////////////////////////////////////////////////////////
void CCityPanes::SetHidden(bool bHidden)
{
	if (bHidden == mbHidden)
	{
		return;
	}
	if (bHidden)
	{
		mbDeaths = mpDeathsPane->IsShown();
		mbDebug = mpDebugPane->IsShown();
		mbKeys = mpKeysPane->IsShown();
		mpPersonPane->SetShown(false);
		mpBelongingsPane->SetShown(false);
	}
	mbHidden = bHidden;
	mpMapPane->SetShown(!bHidden);
	mpCityPane->SetShown(!bHidden);
	mpDeathsPane->SetShown(!bHidden && mbDeaths);
	mpDebugPane->SetShown(!bHidden && mbDebug);
	mpKeysPane->SetShown(!bHidden && mbKeys);
}


//////////////////////////////////////////////////////////////////////////
//
// What they know and own stays shown for whoever's chosen next too, until it's hidden.  While none of them is shown, none is brought out.
//
//////////////////////////////////////////////////////////////////////////
void CCityPanes::ShowOrHideBelongings(void) { mbBelongings = !mbBelongings; }
void CCityPanes::ShowOrHideDeaths(void) { mpDeathsPane->SetShown(!mbHidden && !mpDeathsPane->IsShown()); }
void CCityPanes::ShowOrHideDebug(void) { mpDebugPane->SetShown(!mbHidden && !mpDebugPane->IsShown()); }
void CCityPanes::ShowOrHideKeys(void) { mpKeysPane->SetShown(!mbHidden && !mpKeysPane->IsShown()); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CCornerContainer> CCityPanes::GetCorners(void) { return mpCorners; }
Ptr<CCornerPane> CCityPanes::GetPersonPane(void) { return mpPersonPane; }
Ptr<CCornerPane> CCityPanes::GetBelongingsPane(void) { return mpBelongingsPane; }
Ptr<CCornerPane> CCityPanes::GetDeathsPane(void) { return mpDeathsPane; }
Ptr<CCornerPane> CCityPanes::GetDebugPane(void) { return mpDebugPane; }
Ptr<CPersonPane> CCityPanes::GetPerson(void) { return mpPerson; }
Ptr<CBelongingsPane> CCityPanes::GetBelongings(void) { return mpBelongings; }
Ptr<CDeathsPane> CCityPanes::GetDeaths(void) { return mpDeaths; }
Ptr<CDebugPane> CCityPanes::GetDebug(void) { return mpDebug; }

