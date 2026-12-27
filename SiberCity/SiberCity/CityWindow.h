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
#include "SiberCityLib/CitySights.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/PictureStore.h"
#include "SiberCityLib/ShownPicture.h"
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
#include "AreaCanvasDraw.h"
#include "LevelsCanvasDraw.h"
#include "MapCanvasDraw.h"
#include "MapKeyPane.h"
#include "PersonPane.h"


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
//who are walking there drawn over it each time they move (CAreaMovers).  Only the parts of it that changed are shown again.
//
//A press on the map chooses the area, and dragging there takes it along.  Dragging the area with the middle button moves
//the city under the pointer.  Between them is a gauge of the city's levels, which is pressed or dragged to show more or
//fewer of them, as Page Up and Page Down and the mouse's wheel do.  The cursor keys move the area, Z goes between the
//area and what the HCP65's screen shows of it, M goes between the map's colours, whose name is over it and whose meaning
//is under it, C goes from full colour to the SFT65's colours, the HCP65's and back, and N makes the next seed's city.
//Space stops the city's time and starts it again, and + and - make it faster and slower.  The area is shown at the most
//whole times its size that the window has room for.
//
//A click on someone chooses them: they're outlined, and under the map is a picture of them with what they're doing and
//why and who they are (CPersonPane).  Those they know there, their home and their work are links, which the area goes to.
//F follows whoever's under the pointer, or whoever's chosen if nobody is, which keeps them in the middle and shows the
//storey they're on whenever they go into a building or up in one, until the area's moved by hand or F is pressed again.
//They're outlined in another colour and don't become who's chosen, so one can be followed while another's read about.
//
//G goes to something that's going on, and to something else each time it's pressed (CCitySights).  If it's trouble,
//whoever it's about is chosen and followed.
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
	CCityMaker					mcMaker;		//This and the store, the movers, the changes, the sights and what's shown aren't objects.
	CPictureStore				mcStore;
	Ptr<CCitySimulation>		mpSimulation;	//NULL until there's a city.
	CAreaMovers					mcMovers;
	CAreaChanges					mcChanges;
	CCitySights					mcSights;
	Ptr<CWindow>				mpWindow;
	Ptr<CFontColours>			mpFontColours;
	Ptr<CWindowTheme>			mpTheme;
	Ptr<CLabel>					mpMapName;
	Ptr<CLabel>					mpMapNote;		//What the brightness of its colours is.
	Ptr<CMapKeyPane>			mpMapKey;
	Ptr<CCanvas>				mpMap;
	Ptr<CMapCanvasDraw>			mpMapDraw;
	Ptr<CCanvas>				mpAreaCanvas;
	Ptr<CAreaCanvasDraw>		mpAreaDraw;
	Ptr<CCanvas>				mpLevels;
	Ptr<CLevelsCanvasDraw>		mpLevelsDraw;
	Ptr<CCityArea>				mpArea;
	Ptr<CImage>					mpShown;		//The area with its colours in the window's order, and its people on it,
	CShownPicture				mcShown;		//and as it was when it was last shown.
	Ptr<CLabel>					mpStatus;
	Ptr<CPersonPane>			mpPerson;		//Whoever's chosen.
	Ptr<CInput>					mpInput;
	Ptr<CWindowInputSource>		mpInputSource;
	CComponentInput				mcComponentInput;
	SInt32Vec2					msMiddle;
	SInt32Vec2					msOffset;		//Of the area's middle from that cell's, in the area's pixels.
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
	bool						mbMapDrawn;		//The map's of this city and in these colours,
	uint32						muiMapChanges;	//and what GetCityMapChanges gave when it was drawn.
	bool						mbBoard;		//The area is the size of the HCP65's screen.
	EBoard						meColours;		//In whose colours the area is, or BD_Max for full colour.
	bool						mbStopped;		//The city's time is.
	bool						mbDragging;		//The map or the levels.
	bool						mbMoved;		//And the area isn't drawn there yet.
	uint16						muiChosen;		//Whom the report's of, or BEHAVIOUR_NONE.
	uint16						muiFollowed;	//Whoever the area stays with, or BEHAVIOUR_NONE.
	CChars						mszSight;		//What G last went to, until the area's moved by hand, or empty.
	int32						miStorey;		//The one that's shown for someone or somewhere indoors, or -1.
	int32						miLevelsOutside;	//How many are shown once it isn't.
	bool						mbMade;			//There's a city, and what draws it.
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
	void	AreaGrabbed(int x, int y);
	void	AreaDragged(int x, int y);
	void	AreaLetGo(int x, int y);
	void	WheelTurned(SComponentInputEvent* psEvent);
	void	LinkPressed(CRichView* pcView, const char* szTarget);
	void	LetGo(int x, int y);
	void	DragStopped(int x, int y);
	void	GoLeftKey(SComponentInputEvent* psEvent);
	void	GoRightKey(SComponentInputEvent* psEvent);
	void	GoUpKey(SComponentInputEvent* psEvent);
	void	GoDownKey(SComponentInputEvent* psEvent);
	void	MoreLevelsKey(SComponentInputEvent* psEvent);
	void	FewerLevelsKey(SComponentInputEvent* psEvent);
	void	FollowKey(SComponentInputEvent* psEvent);
	void	SightKey(SComponentInputEvent* psEvent);
	void	SizeKey(SComponentInputEvent* psEvent);
	void	MapColoursKey(SComponentInputEvent* psEvent);
	void	BoardColoursKey(SComponentInputEvent* psEvent);
	void	NewCityKey(SComponentInputEvent* psEvent);
	void	StopKey(SComponentInputEvent* psEvent);
	void	FasterKey(SComponentInputEvent* psEvent);
	void	SlowerKey(SComponentInputEvent* psEvent);

protected:
	void	ReadArguments(int argc, char* argv[]);
	void	ReadPlace(const char* szPlace);
	void	ReadTime(const char* szTime);
	void	AddComponents(void);
	void	AddKeys(Ptr<CGridContainer> pMain);
	Ptr<CLabel>	MakeKeysLabel(const char* szText);
	void	MakeCity(void);
	void	ShowArea(void);
	void	StartDrag(Ptr<CCanvas> pCanvas, int32 x, int32 y);
	void	MoveTo(SInt32Vec2 sMiddle, SInt32Vec2 sOffset);
	void	SetLevels(int32 iLevels);
	void	ChooseLevels(int32 iLevels);
	void	ShowStorey(int32 iStorey);
	void	Simulate(int64 iMilliseconds);
	void	ShowMovers(void);
	void	ShowChanged(void);
	void	Choose(uint16 uiWho);
	void	SetFollowed(uint16 uiWho);
	void	Follow(void);
	void	FollowPointed(void);
	void	GoToSight(void);
	uint16	FindPointed(void);
	void	GoToPerson(uint16 uiWho, bool bAlways);
	void	GoToPlace(SPlace sPlace);
	void	GoToPoint(SInt32Vec3 sPoint);
	bool	GetAreaPoint(int32 x, int32 y, SInt32Vec2* psPoint);
	void	ShowPerson(void);
	void	SetSpeed(int32 iSpeed);
	void	SetCanvasImage(Ptr<CCanvas> pCanvas, Ptr<CImageCanvasDraw> pDraw, Ptr<CImage> pImage);
	void	ShowMap(void);
	void	ShowMapColours(void);
	void	ShowStatus(void);
	void	GoAlong(int32 x, int32 y);
	void	Snapshot(Ptr<CWindow> pWindow);
};


void	InitCityWindowGlobals(void);
void	KillCityWindowGlobals(void);
bool	RunCityWindow(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, int argc, char* argv[]);


#endif // __CITY_WINDOW_H__

