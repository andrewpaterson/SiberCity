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
#ifndef __CITY_PANES_H__
#define __CITY_PANES_H__
#include "SiberCityLib/CityChoice.h"
#include "SiberCityLib/CityMap.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/FontColours.h"
#include "SupportLib/FontFamily.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/CornerContainer.h"
#include "WindowLib/CornerPane.h"
#include "WindowLib/Label.h"
#include "WindowLib/WindowTheme.h"
#include "BelongingsPane.h"
#include "ClockCanvasDraw.h"
#include "DeathsPane.h"
#include "DebugPane.h"
#include "MapKeyPane.h"
#include "PersonPane.h"


//The panes over the corners of a city's area: its map, what there is to say of it, whoever's chosen, what they know and own, who's died, what was pressed
//by its numbers and files, and what the map's colours are and what the keys do.  The last five aren't shown to begin with.  Whoever has this says what's in them and is told what's pressed.
//
//Along the top all but the keys' and the numbers' are as high as one another, and so are those along the bottom.
class CCityPanes : public CObject
{
CONSTRUCTABLE(CCityPanes);
DESTRUCTABLE(CCityPanes);
protected:
	Ptr<CWindow>			mpWindow;
	Ptr<CWindowTheme>		mpTheme;
	Ptr<CFontColours>		mpFontColours;
	Ptr<CCornerContainer>	mpCorners;		//All of the window: the area with the panes over it.
	Ptr<CCornerPane>		mpMapPane;
	Ptr<CCornerPane>		mpCityPane;
	Ptr<CCornerPane>		mpPersonPane;
	Ptr<CCornerPane>		mpBelongingsPane;
	Ptr<CCornerPane>		mpDeathsPane;
	Ptr<CCornerPane>		mpDebugPane;
	Ptr<CCornerPane>		mpKeysPane;
	Ptr<CClockCanvasDraw>	mpClock;		//Large, to be read at a glance,
	Ptr<CCanvas>			mpTime;			//where it's drawn,
	Ptr<CLabel>				mpDay;			//with the day under it.
	Ptr<CLabel>				mpStatus;
	Ptr<CPersonPane>		mpPerson;		//Whoever's chosen,
	Ptr<CBelongingsPane>	mpBelongings;	//and what they know and own.
	Ptr<CDeathsPane>		mpDeaths;
	Ptr<CDebugPane>			mpDebug;
	Ptr<CLabel>				mpMapNote;		//What the brightness of its colours is.
	Ptr<CMapKeyPane>		mpMapKey;
	bool					mbBelongings;	//What whoever's chosen knows and owns is shown too.
	bool					mbHidden;		//None of them is shown, whatever's chosen,
	bool					mbDeaths;		//and these three were until then.
	bool					mbDebug;
	bool					mbKeys;

public:
	void					Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontColours> pFontColours, Ptr<CFontFamily> pFontFamily, Ptr<CComponent> pArea, Ptr<CComponent> pMap);
	void					Class(void) override;
	void					Free(void) override;

	bool					Save(CObjectWriter* pcFile) override;
	bool					Load(CObjectReader* pcFile) override;

	void					ShowMapColours(ECityMapColours eColours);
	void					ShowTime(const char* szTime, const char* szDay);
	void					ShowStatus(const char* szTitle, const char* szStatus);
	void					ShowChoice(CCityChoice* pcChoice, CCityBehaviour* pcPeople);
	void					ShowDeaths(CCityBehaviour* pcPeople);
	void					ShowDebug(const SDebugAsked* psAsked);

	void					SetHidden(bool bHidden);		//ShowChoice and ShowDeaths then bring back what they're of.
	void					ShowOrHideBelongings(void);
	void					ShowOrHideDeaths(void);
	void					ShowOrHideDebug(void);
	void					ShowOrHideKeys(void);

	Ptr<CCornerContainer>	GetCorners(void);
	Ptr<CCornerPane>		GetPersonPane(void);
	Ptr<CCornerPane>		GetBelongingsPane(void);
	Ptr<CCornerPane>		GetDeathsPane(void);
	Ptr<CCornerPane>		GetDebugPane(void);
	Ptr<CPersonPane>		GetPerson(void);
	Ptr<CBelongingsPane>	GetBelongings(void);
	Ptr<CDeathsPane>		GetDeaths(void);
	Ptr<CDebugPane>			GetDebug(void);

protected:
	Ptr<CCornerPane>		AddPane(const char* szTitle, Ptr<CComponent> pContent, bool bClose, EPaneCorner eCorner);
	Ptr<CLabel>				MakeLabel(EThemeColour eColour, const char* szText);
	void					AddCity(void);
	void					AddPeople(Ptr<CFontFamily> pFontFamily);
	void					AddKeys(void);
	void					ShowBelongings(uint16 uiWho, CCityBehaviour* pcPeople);
};


#endif // __CITY_PANES_H__
