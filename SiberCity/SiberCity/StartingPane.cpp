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
#include "BaseLib/StringHelper.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "StartingPane.h"


#define STARTING_PANE_CITY_SIZE		40.0f
#define STARTING_PANE_WIDTH			420		//Of the bar, and what's over it and under it.
#define STARTING_PANE_BAR_HEIGHT	6
#define STARTING_PANE_GAP			10


//////////////////////////////////////////////////////////////////////////
//
// All of it's in the middle.
//
//////////////////////////////////////////////////////////////////////////
void CStartingPane::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontColours> pFontColours, Ptr<CFontFamily> pFontFamily)
{
	Ptr<CGridContainer>	pMiddle;
	STextStyle			sStyle;

	PreInit();

	CFillContainer::Init(pWindow);
	sStyle.Init(true, false, STARTING_PANE_CITY_SIZE, pTheme->GetColour(TC_Text));
	mpCity = OTMalloc<CLabel>(pWindow, pFontFamily->GetFont(&sStyle), "");
	mpDoing = OTMalloc<CLabel>(pWindow, pFontColours->GetFont(pTheme->GetColour(TC_Text)), "");
	mpBar = OTMalloc<CProgressBar>(pWindow, pTheme->GetColour(TC_Separator), pTheme->GetColour(TC_Accent), STARTING_PANE_BAR_HEIGHT);
	mpBar->SetAlignment(CSH_Stretch, CSV_Center);
	mpBar->SetDesiredSize(STARTING_PANE_WIDTH, STARTING_PANE_BAR_HEIGHT);
	mpKeys = OTMalloc<CLabel>(pWindow, pFontColours->GetFont(pTheme->GetColour(TC_Icon)), "");

	mpNote = OTMalloc<CLabel>(pWindow, pFontColours->GetFont(pTheme->GetColour(TC_Text)), "");
	mpNote->SetMultiLine(true);

	PostInit();

	pMiddle = OTMalloc<CGridContainer>(pWindow);
	pMiddle->SetAlignment(CSH_Center, CSV_Center);
	pMiddle->AddComponent(mpCity, 0, 0);
	pMiddle->AddGap(0, 1, 0, STARTING_PANE_GAP);
	pMiddle->AddComponent(mpDoing, 0, 2);
	pMiddle->AddGap(0, 3, 0, STARTING_PANE_GAP);
	pMiddle->AddComponent(mpBar, 0, 4);
	pMiddle->AddGap(0, 5, 0, STARTING_PANE_GAP);
	pMiddle->AddComponent(mpKeys, 0, 6);
	pMiddle->AddGap(0, 7, 0, STARTING_PANE_GAP);
	pMiddle->AddComponent(mpNote, 0, 8);
	AddComponent(pMiddle);
	SetCanGetFocus(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStartingPane::Class(void)
{
	CFillContainer::Class();

	M_Pointer(mpCity);
	M_Pointer(mpDoing);
	M_Pointer(mpBar);
	M_Pointer(mpKeys);
	M_Pointer(mpNote);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStartingPane::SetCity(uint32 uiSeed)
{
	CChars	szCity;

	szCity.Init("City ");
	szCity.Append(uiSeed);
	SetTextOf(mpCity, szCity.Text());
	szCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What's being done and which keys there are, over and under a bar that's filled iDone parts of iTotal.
//
//////////////////////////////////////////////////////////////////////////
void CStartingPane::SetNote(const char* szNote) { SetTextOf(mpNote, szNote); }
void CStartingPane::Show(const char* szDoing, const char* szKeys, int64 iDone, int64 iTotal)
{
	SetTextOf(mpDoing, szDoing);
	SetTextOf(mpKeys, szKeys);
	mpBar->SetProgress(iDone, iTotal);
}


//////////////////////////////////////////////////////////////////////////
//
// The same again isn't laid out again.
//
//////////////////////////////////////////////////////////////////////////
void CStartingPane::SetTextOf(Ptr<CLabel> pLabel, const char* szText)
{
	if (StringCompare(pLabel->GetText(), szText) != 0)
	{
		pLabel->SetText(szText);
	}
}

