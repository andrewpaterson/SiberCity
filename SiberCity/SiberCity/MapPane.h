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
#ifndef __MAP_PANE_H__
#define __MAP_PANE_H__
#include "SiberCityLib/City.h"
#include "SiberCityLib/CityChoice.h"
#include "SiberCityLib/CityMap.h"
#include "SiberCityLib/CityView.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/WindowTheme.h"
#include "LevelsCanvasDraw.h"
#include "MapCanvasDraw.h"


#define MAP_PANE_LEVELS_WIDTH	16
#define MAP_PANE_DRAG_FROM		3		//Pixels that the pointer's to go before a press on the map is a drag, as a hand isn't quite still.


//The city's map with a gauge of its levels beside it.  A press on the map takes the view there, and nobody's followed any longer, and dragging takes it
//along.  Dragging it with the middle button pulls the map along under the pointer, and the view stays where it is.  The pointer resting on it says what's there.  The gauge is pressed or dragged to show more or fewer levels, as the mouse's wheel does over either.
class CMapPane : public CGridContainer
{
CONSTRUCTABLE(CMapPane);
DESTRUCTABLE(CMapPane);
protected:
	Ptr<CCanvas>			mpMap;
	Ptr<CMapCanvasDraw>		mpMapDraw;
	Ptr<CCanvas>			mpLevels;
	Ptr<CLevelsCanvasDraw>	mpLevelsDraw;
	CCityView*				mpcView;		//These two are the window's, that has this.
	CCityChoice*			mpcChoice;
	CCity*					mpcCity;		//What the map's of, or NULL while there's none.
	CCityLayers*			mpcLayers;
	SInt32Vec2				msPressed;		//Where the map was scrolled to when a drag began there, as it may go along while it's dragged over.
	SInt32Vec2				msPulled;		//The cell of the map that the middle button went down on.
	SInt32Vec2				msDown;			//Where in the canvas the press was,
	bool					mbDragged;		//and whether the pointer's gone from there.
	ECityMapColours			meColours;
	bool					mbDrawn;		//It's of this city and in these colours,
	uint32					muiChanges;		//and what GetCityMapChanges gave when it was drawn.
	bool					mbDragging;		//The map or the levels.

public:
	void			Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, CCityView* pcView, CCityChoice* pcChoice, ECityMapColours eColours);
	void			Class(void) override;

	void			Forget(void);		//It's drawn anew when it's next shown.
	void			SetColours(ECityMapColours eColours);
	void			Show(CCity* pcCity, CCityLayers* pcLayers);
	void			ShowChanges(CCity* pcCity, CCityLayers* pcLayers);
	void			ShowWay(CWayPoints* pcPoints);		//NULL for none.
	void			ShowView(SInt32Vec2 sArea);		//Round what an area of so many pixels shows, and how many levels it does.

	ECityMapColours	GetColours(void);
	bool			IsDrawn(void);
	bool			GetToolTip(CChars* pszDest) override;

	void			MapPressed(int x, int y);
	void			MapDragged(int x, int y);
	void			MapGrabbed(int x, int y);
	void			MapPulled(int x, int y);
	void			MapReleased(int x, int y);
	void			LevelsPressed(int x, int y);
	void			LevelsDragged(int x, int y);
	void			LetGo(int x, int y);
	void			DragStopped(int x, int y);
	void			WheelTurned(SComponentInputEvent* psEvent);

protected:
	void			AddMap(Ptr<CWindowTheme> pTheme);
	void			AddLevels(Ptr<CWindowTheme> pTheme);
	void			GoTo(int32 x, int32 y);
	void			StartDrag(Ptr<CCanvas> pCanvas, int32 x, int32 y);
};


#endif // __MAP_PANE_H__
