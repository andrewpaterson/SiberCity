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
#ifndef __CITY_WINDOW_H__
#define __CITY_WINDOW_H__
#include "InputLib/Input.h"
#include "InputLib/NativeInput.h"
#include "SiberCityLib/AreaChanges.h"
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityMap.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/PictureStore.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/FontColours.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/ImageCanvasDraw.h"
#include "WindowLib/Label.h"
#include "WindowLib/NativeWindowFactory.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowInputSource.h"
#include "WindowLib/WindowTheme.h"
#include "LevelsCanvasDraw.h"


#define CITY_WINDOW_MAP_WIDTH		576		//A game cell a pixel.
#define CITY_WINDOW_LEVELS_WIDTH	22
#define CITY_WINDOW_AREA_WIDTH		640
#define CITY_WINDOW_AREA_HEIGHT		480
#define CITY_WINDOW_SNAPSHOT_TICKS	10		//Before --snapshot's picture is saved, so everything has been drawn.


#define CITY_WINDOW_FASTEST			16		//Times the speed people walk at.
#define CITY_WINDOW_START_MINUTE	480		//Of the day: eight in the morning, with most people on their way to work.

#define CITY_WINDOW_ARGUMENT_SEED		"--seed"		//The city's seed.
#define CITY_WINDOW_ARGUMENT_PLACE		"--place"		//"x,y" or "x,y,levels": the area to begin with.
#define CITY_WINDOW_ARGUMENT_TIME		"--time"		//"hour:minute": when to begin.
#define CITY_WINDOW_ARGUMENT_PASS		"--pass"		//Minutes that go by from then before anything's seen.
#define CITY_WINDOW_ARGUMENT_WHO		"--who"			//The number of someone to follow.
#define CITY_WINDOW_ARGUMENT_BOARD		"--board"		//SFT65 or HCP65: whose colours to begin with.
#define CITY_WINDOW_ARGUMENT_MAP		"--map"			//The number of the map's colours to begin with (ECityMapColours).
#define CITY_WINDOW_ARGUMENT_SNAPSHOT	"--snapshot"	//A file the window is saved to as a PNG.
#define CITY_WINDOW_ARGUMENT_EXIT		"--exit"		//The window closes once the snapshot is saved.


//A city in a window: on the left its map, and on the right one area of it, drawn once when it's chosen, with the people
//who are walking there drawn over it each time they move (CAreaMovers).
//
//A press on the map chooses the area, and dragging there takes it along.  Dragging the area moves the city under the
//pointer.  Between them is a gauge of the city's levels, which is pressed or dragged to show more or fewer of them, as
//Page Up and Page Down do.  The cursor keys move the area, Z goes between the area and what the HCP65's screen shows of
//it, M goes between the map's colours (districts, and what the lots are for), C goes from full colour to the SFT65's
//colours, the HCP65's and back, and N makes the next seed's city.  Space stops the city's time and starts it again, and
//+ and - make it faster and slower.  The area is shown at the most whole times its size that the window has room for.
//
//A click on someone chooses them: they're outlined, and what they're doing and why is said under the city's line, with
//who they are under that.  F follows them, which keeps them in the middle and shows the storey they're on whenever they
//go into a building or up in one, until the area's moved by hand or F is pressed again.
//
//Its arguments: --seed, the city's seed; --place, "x,y" or "x,y,levels", the area to begin with; --time, "hour:minute",
//when to begin; --pass, minutes that go by from then before anything's seen; --who, someone's number, to follow;
//--board, SFT65 or HCP65, whose colours to begin with; --map, the number of the map's colours (ECityMapColours);
//--snapshot <file> saves the window as a PNG there, and --exit then closes it, which is how it's looked at on the
//reference screen (SiberCityRef).  The finished pictures are read from Pictures in the repository.
class CCityWindow : public CObject
{
CONSTRUCTABLE(CCityWindow);
DESTRUCTABLE(CCityWindow);
protected:
	CCityMaker					mcMaker;		//This and the store, the movers and the changes aren't objects.
	CPictureStore				mcStore;
	Ptr<CCitySimulation>		mpSimulation;	//NULL until there's a city.
	CAreaMovers					mcMovers;
	CAreaChanges					mcChanges;
	Ptr<CWindow>				mpWindow;
	Ptr<CFontColours>			mpFontColours;
	Ptr<CWindowTheme>			mpTheme;
	Ptr<CCanvas>				mpMap;
	Ptr<CImageCanvasDraw>		mpMapDraw;
	Ptr<CCanvas>				mpAreaCanvas;
	Ptr<CImageCanvasDraw>		mpAreaDraw;
	Ptr<CCanvas>				mpLevels;
	Ptr<CLevelsCanvasDraw>		mpLevelsDraw;
	Ptr<CCityArea>				mpArea;
	Ptr<CImage>					mpShown;		//The area with its colours in the window's order, and its people on it.
	Ptr<CLabel>					mpStatus;
	Ptr<CLabel>					mpPerson;		//Three lines about whoever's chosen.
	Ptr<CInput>					mpInput;
	Ptr<CWindowInputSource>		mpInputSource;
	CComponentInput				mcComponentInput;
	SInt32Vec2					msMiddle;
	SInt32Vec2					msOffset;		//Of the area's middle from that cell's, in the area's pixels.
	SInt32Vec2					msMarked;		//Where the map's mark is, or -1 if it's to be drawn again.
	SInt32Vec2					msPressed;		//Where in the area's canvas the drag began,
	SInt32Vec2					msPressedMiddle;	//and what was in the middle then.
	SInt32Vec2					msPressedOffset;
	int32						miLevels;
	int32						miStartMinute;	//Of the day.
	int32						miPassMinutes;
	int32						miSpeed;		//Times the speed people walk at.
	int32						miBehind;		//Milliseconds the city's time is behind the window's.
	uint32						muiSeed;
	ECityMapColours				meMapColours;
	int32						miMapHour;		//When the map was last drawn.
	bool						mbBoard;		//The area is the size of the HCP65's screen.
	EBoard						meColours;		//In whose colours the area is, or BD_Max for full colour.
	bool						mbStopped;		//The city's time is.
	bool						mbDragging;		//The map, the levels or the area.
	bool						mbPulled;		//Far enough that it isn't a click.
	bool						mbMoved;		//By a drag, and the area isn't drawn there yet.
	bool						mbFollowing;	//Whoever's chosen.
	uint16						muiChosen;		//Someone, or BEHAVIOUR_NONE.
	int32						miStorey;		//The one they were last seen on indoors, or -1 out of doors.
	int32						miLevelsOutside;	//How many are shown when they go back out.
	bool						mbValid;
	bool						mbInputs;		//The component input is set up.
	bool						mbExit;			//The window stops at the next tick.
	bool						mbSnapshotExit;	//The window stops once the snapshot is saved.
	int32						miSnapshotTicks;	//-1 if no snapshot is to be saved.
	int32						miStartWho;		//--who's, or -1.
	CChars						mszSnapshot;	//--snapshot's file, or empty.

public:
	void	Init(void);
	bool	Setup(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, int argc, char* argv[]);
	void	Class(void) override;
	void	Free(void) override;

	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;

	bool	Run(void);
	void	Tick(Ptr<CWindow> pWindow, int64 iMilliseconds);

	void	MapPressed(int x, int y);
	void	MapDragged(int x, int y);
	void	LevelsPressed(int x, int y);
	void	LevelsDragged(int x, int y);
	void	AreaPressed(int x, int y);
	void	AreaDragged(int x, int y);
	void	AreaLetGo(int x, int y);
	void	LetGo(int x, int y);
	void	DragStopped(int x, int y);
	void	KeyDown(SComponentInputEvent* psEvent);

protected:
	void	ReadArguments(int argc, char* argv[]);
	void	ReadPlace(const char* szPlace);
	void	ReadTime(const char* szTime);
	void	MakeCity(void);
	void	ShowArea(void);
	void	StartDrag(Ptr<CCanvas> pCanvas, int32 x, int32 y);
	void	MoveTo(SInt32Vec2 sMiddle, SInt32Vec2 sOffset);
	void	SetLevels(int32 iLevels);
	void	Simulate(int64 iMilliseconds);
	void	ShowMovers(void);
	void	Choose(uint16 uiWho);
	void	SetFollowing(bool bFollowing);
	void	Follow(void);
	bool	GetAreaPoint(int32 x, int32 y, SInt32Vec2* psPoint);
	void	ShowPerson(void);
	void	SetSpeed(int32 iSpeed);
	void	SetCanvasImage(Ptr<CCanvas> pCanvas, Ptr<CImageCanvasDraw> pDraw, Ptr<CImage> pImage);
	void	MarkMap(void);
	void	ShowStatus(void);
	bool	Key(const char* szName);
	bool	TimeKey(const char* szName);
	void	Snapshot(Ptr<CWindow> pWindow);
};


void	InitCityWindowGlobals(void);
void	KillCityWindowGlobals(void);
bool	RunCityWindow(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, int argc, char* argv[]);


#endif // __CITY_WINDOW_H__

