/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/Window.h"
#include "ClosingPane.h"
#include "StartingPane.h"


//////////////////////////////////////////////////////////////////////////
//
// All of it's in the middle, and as large as what was there while the city started.
//
//////////////////////////////////////////////////////////////////////////
void CClosingPane::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFontFamily)
{
	Ptr<CGridContainer>	pMiddle;
	Ptr<CLabel>			pClosing;
	STextStyle			sStyle;

	PreInit();

	CFillContainer::Init(pWindow);
	sStyle.Init(true, false, STARTING_PANE_CITY_SIZE, pTheme->GetColour(TC_Text));
	pClosing = OTMalloc<CLabel>(pWindow, pFontFamily->GetFont(&sStyle), "Closing");
	mpBar = OTMalloc<CBusyBar>(pWindow, pTheme->GetColour(TC_Separator), pTheme->GetColour(TC_Accent), STARTING_PANE_BAR_HEIGHT);
	mpBar->SetAlignment(CSH_Stretch, CSV_Center);
	mpBar->SetDesiredSize(STARTING_PANE_WIDTH, STARTING_PANE_BAR_HEIGHT);

	PostInit();

	pMiddle = OTMalloc<CGridContainer>(pWindow);
	pMiddle->SetAlignment(CSH_Center, CSV_Center);
	pMiddle->AddComponent(pClosing, 0, 0);
	pMiddle->AddGap(0, 1, 0, STARTING_PANE_GAP);
	pMiddle->AddComponent(mpBar, 0, 2);
	AddComponent(pMiddle);
	SetCanGetFocus(true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CClosingPane::Class(void)
{
	CFillContainer::Class();

	M_Pointer(mpBar);
}


//////////////////////////////////////////////////////////////////////////
//
// So many milliseconds later.
//
//////////////////////////////////////////////////////////////////////////
void CClosingPane::Advance(int64 iMilliseconds) { mpBar->Advance(iMilliseconds); }

