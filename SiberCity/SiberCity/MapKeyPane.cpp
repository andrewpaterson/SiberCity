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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/Label.h"
#include "WindowLib/Window.h"
#include "MapKeyPane.h"


#define MAP_KEY_COLUMNS		4
#define MAP_KEY_SQUARE		12		//Its width and height with its edge.
#define MAP_KEY_GAP			6		//Between it and what it's of.
#define MAP_KEY_WIDTH		144		//Of a column: four of them are as wide as the map.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapKeyPane::Init(Ptr<CWindow> pWindow, Ptr<CFont> pFont, ARGB32 sEdge)
{
	PreInit();

	CGridContainer::Init(pWindow);
	mpFont = pFont;
	msEdge = sEdge;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapKeyPane::Class(void)
{
	CGridContainer::Class();

	M_Pointer(mpFont);
	U_UInt32(msEdge);
}


//////////////////////////////////////////////////////////////////////////
//
// In the middle of the entry's first cell, over what's there.
//
//////////////////////////////////////////////////////////////////////////
void CMapKeyPane::AddSquare(Ptr<CGridContainer> pEntry, ARGB32 sColour, int32 iWidth)
{
	Ptr<CCanvas>	pSquare;

	pSquare = OTMalloc<CCanvas>(mpWindow, OTMalloc<CClearCanvasDraw>(sColour));
	pSquare->SetDesiredSize(iWidth, iWidth);
	pSquare->SetAlignment(CSH_Center, CSV_Center);
	pEntry->AddComponent(pSquare, 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMapKeyPane::SetColours(ECityMapColours eColours)
{
	CArrayTemplate<SCityMapKey>	asKeys;
	Ptr<CGridContainer>			pEntry;
	Ptr<CLabel>					pName;
	size						ui;

	RemoveAllComponents();
	asKeys.Init();
	GetCityMapKey(eColours, &asKeys);
	for (ui = 0; ui < asKeys.NumElements(); ui++)
	{
		pEntry = OTMalloc<CGridContainer>(mpWindow);
		AddSquare(pEntry, msEdge, MAP_KEY_SQUARE);
		AddSquare(pEntry, asKeys.Get(ui)->sColour, MAP_KEY_SQUARE - 2);
		pEntry->AddGap(1, 0, MAP_KEY_GAP, 0);
		pName = OTMalloc<CLabel>(mpWindow, mpFont, asKeys.Get(ui)->szName);
		pName->SetAlignment(CSH_Left, CSV_Center);
		pEntry->AddComponent(pName, 2, 0, 1, 1, 1, 0);
		AddComponent(pEntry, (int)(ui % MAP_KEY_COLUMNS), (int)(ui / MAP_KEY_COLUMNS), 1, 1, 1, 0);
	}
	for (ui = 0; ui < MAP_KEY_COLUMNS; ui++)
	{
		AddGap((int)ui, 0, MAP_KEY_WIDTH, 0);
	}
	asKeys.Kill();
}

