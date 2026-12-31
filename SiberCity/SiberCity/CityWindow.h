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
#include "SiberCityLib/AreaDoors.h"
#include "SiberCityLib/AreaFans.h"
#include "SiberCityLib/AreaSways.h"
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/AreaMarks.h"
#include "SiberCityLib/AreaPanes.h"
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/City.h"
#include "SiberCityLib/CityMap.h"
#include "SiberCityLib/CitySights.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/CitySmoke.h"
#include "SiberCityLib/CityView.h"
#include "SiberCityLib/PictureStore.h"
#include "SiberCityLib/ChosenThing.h"
#include "SiberCityLib/WindArrows.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/FontColours.h"
#include "SupportLib/FontFamily.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/CornerContainer.h"
#include "WindowLib/CornerPane.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/ImageCanvasDraw.h"
#include "WindowLib/Label.h"
#include "WindowLib/NativeWindowFactory.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowInputSource.h"
#include "WindowLib/WindowTheme.h"
#include "AreaCanvasDraw.h"
#include "BelongingsPane.h"
#include "DeathsPane.h"
#include "CityWindowOptions.h"
#include "LevelsCanvasDraw.h"
#include "MapCanvasDraw.h"
#include "MapKeyPane.h"
#include "PersonPane.h"


#define CITY_WINDOW_MAP_SHOWN		(CITY_CELLS_IN_KILOMETRE / 3)	//Pixels, and game cells, of the map's width until its pane's resized.
#define CITY_WINDOW_LEVELS_WIDTH	16
#define CITY_WINDOW_LEAST_WIDTH		640		//Of the area that's seen, in its own pixels, where the window has room for it once.
#define CITY_WINDOW_LEAST_HEIGHT	480
#define CITY_WINDOW_BOARD_WIDTH		320		//The boards' screens.
#define CITY_WINDOW_BOARD_HEIGHT	240
#define CITY_WINDOW_SNAPSHOT_TICKS	10		//Before --snapshot's picture is saved, so everything has been drawn.


//A city in a window: one area of it fills the window, drawn once when it's chosen, with the people who are walking there
//drawn over it each time they move (CAreaMovers).  Only the parts of it that changed are shown again.  It's shown at the
//most whole times its size that leave CITY_WINDOW_LEAST_WIDTH by CITY_WINDOW_LEAST_HEIGHT of it to be seen (GetAreaFit), and
//is another size whenever the window is.
//
//Everything else is in panes over the area's corners (CCornerContainer), which are dragged by their titles to other corners,
//or beside one another, and resized by their inner sides: the map at the bottom right; what there is to say of the city at
//the top left; whoever's chosen at the bottom left, while someone is, and what they know and own beside them, once that's
//opened; and what the map's colours are and what the keys do, at the top right, which H shows and hides.  Along the
//top all but the last are as high as one another, and so are those along the bottom.
//
//The map's pane shows about a third of it each way, round where the area is, and more if it's made larger.  A press on the map
//chooses the area, and dragging there takes it along.  Beside the map in its pane is a gauge of the city's levels, which is
//pressed or dragged to show more or fewer of them, as Page Up and Page Down and the mouse's wheel do.  Dragging the area with
//the middle button moves the city under the pointer.  The cursor keys move the area, Z goes between that and showing as
//little of it as the boards' screens do, M goes between the map's colours, whose name is its pane's title, and N makes the
//next seed's city.  W shows the wind, and what the traffic stirs of it, as arrows (CWindArrows).  Space stops the city's time and starts it again, and + and - make it faster and slower.
//
//A click on someone chooses them: they're outlined, and their pane has a picture of them with what they're doing and why and
//who they are (CPersonPane).  A button there opens a pane of whom and which doors they know and what they own
//(CBelongingsPane), which stays open for whoever's chosen next until it's closed.  Whoever's named in either, homes, work and
//vehicles are links, which the area goes to.  A click on a parked vehicle, or its link, has the pane say what it's doing and
//whose it is.  Closing the pane chooses nobody.
//F follows whoever's under the pointer, or whoever's chosen if nobody is, which keeps them in the middle and shows the
//storey they're on whenever they go into a building or up in one, until the area's moved by hand or F is pressed again.
//They're outlined in another colour and don't become who's chosen, so one can be followed while another's read about.
//
//D shows who's died, where and of what (CDeathsPane), and each name's a link to where it was.
//
//G goes to something that's going on, and to something else each time it's pressed (CCitySights).  If it's trouble,
//whoever it's about is chosen and followed.
//
//It doesn't open without understanding its arguments (SCityWindowOptions).  The finished pictures are read from Pictures in the
//repository.
class CCityWindow : public CObject
{
CONSTRUCTABLE(CCityWindow);
DESTRUCTABLE(CCityWindow);
protected:
	CCity						mcCity;		//This and the store, the movers, the changes, the doors, the marks, the sights, the air, the smoke and the arrows aren't objects.
	CPictureStore				mcStore;
	Ptr<CCitySimulation>		mpSimulation;	//NULL until there's a city.
	CAreaMovers					mcMovers;
	CAreaChanges					mcChanges;
	CAreaDoors						mcDoors;
	CAreaFans						mcFans;
	CAreaSways						mcSways;
	CAreaMarks						mcMarks;
	CAreaPanes						mcPanes;
	CCitySights					mcSights;
	CCityAir					mcAir;
	CSmokeSources				mcSmokeSources;
	CCitySmoke					mcSmoke;
	CWindArrows					mcArrows;
	Ptr<CWindow>				mpWindow;
	Ptr<CFontColours>			mpFontColours;
	Ptr<CFontFamily>			mpFontFamily;	//The same font in other sizes, and bold.
	Ptr<CWindowTheme>			mpTheme;
	Ptr<CCornerContainer>		mpCorners;		//All of the window: the area with the panes over it.
	Ptr<CCornerPane>			mpMapPane;
	Ptr<CCornerPane>			mpCityPane;
	Ptr<CCornerPane>			mpPersonPane;
	Ptr<CCornerPane>			mpBelongingsPane;
	Ptr<CCornerPane>			mpDeathsPane;
	Ptr<CCornerPane>			mpKeysPane;
	Ptr<CLabel>					mpMapNote;		//What the brightness of its colours is.
	Ptr<CMapKeyPane>			mpMapKey;
	Ptr<CCanvas>				mpMap;
	Ptr<CMapCanvasDraw>			mpMapDraw;
	Ptr<CCanvas>				mpAreaCanvas;
	Ptr<CAreaCanvasDraw>		mpAreaDraw;
	Ptr<CCanvas>				mpLevels;
	Ptr<CLevelsCanvasDraw>		mpLevelsDraw;
	Ptr<CCityArea>				mpArea;
	Ptr<CLabel>					mpStatus;
	Ptr<CPersonPane>			mpPerson;		//Whoever's chosen,
	Ptr<CBelongingsPane>		mpBelongings;	//and what they know and own.
	Ptr<CDeathsPane>			mpDeaths;
	Ptr<CInput>					mpInput;
	Ptr<CWindowInputSource>		mpInputSource;
	CComponentInput				mcComponentInput;
	SCityWindowOptions			msOptions;		//As it was told, but its seed is that of the city there is.
	CCityView					mcView;			//What the area's of.
	SInt32Vec2					msPressed;		//Where in the area's canvas the drag began,
	SInt32Vec2					msPressedMiddle;	//and what was in the middle then.
	SInt32Vec2					msPressedOffset;
	SInt32Vec2					msPressedScroll;	//The map's when a drag began there.
	int32						miSpeed;		//Which of gaiCitySpeeds.
	int32						miDone;			//Of the city's ticks that go by in the window's next, how many have.
	int32						miBehind;		//Milliseconds the city's time is behind the window's.
	int64						miAnimated;		//Milliseconds that signs, screens, smoke and beacons have gone on by: the window's time, whatever the city's speed.
	int64						miDrawn;		//What that was when the area was last drawn.
	ECityMapColours				meMapColours;
	bool						mbMapDrawn;		//The map's of this city and in these colours,
	uint32						muiMapChanges;	//and what GetCityMapChanges gave when it was drawn.
	bool						mbWind;			//The air's shown as arrows.
	bool						mbArrows;		//There are some of this city's.
	bool						mbBoard;		//The area is about the size of the boards' screens.
	bool						mbStopped;		//The city's time is.
	bool						mbDragging;		//The map or the levels.
	uint16						muiChosen;		//Whom the report's of, or BEHAVIOUR_NONE,
	uint16						muiVehicle;		//or which vehicle, or BEHAVIOUR_NONE,
	uint16						muiDriver;		//or the outsider who drives which, or BEHAVIOUR_NONE.
	SChosenThing				msThing;		//Or what else.
	bool						mbBelongings;	//What whoever's chosen knows and owns is shown too.
	uint16						muiFollowed;	//Whoever the area stays with, or BEHAVIOUR_NONE.
	CChars						mszSight;		//What G last went to, until the area's moved by hand, or empty.
	bool						mbMade;			//There's a city, and what draws it.
	bool						mbValid;
	bool						mbInputs;		//The component input is set up.
	bool						mbExit;			//The window stops at the next tick.
	int32						miSnapshotTicks;	//-1 if no snapshot is to be saved.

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
	void	LinkPressed(CComponent* pcFrom, const SReportLink* psLink);
	void	TabPressed(CTabComponent* pcTab);
	void	FollowPressed(CButton* pcButton);
	void	BelongingsPressed(CButton* pcButton);
	void	PersonClosed(CCornerPane* pcPane);
	void	BelongingsClosed(CCornerPane* pcPane);
	void	DeathsClosed(CCornerPane* pcPane);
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
	void	DeathsKey(SComponentInputEvent* psEvent);
	void	KeysKey(SComponentInputEvent* psEvent);
	void	SizeKey(SComponentInputEvent* psEvent);
	void	MapColoursKey(SComponentInputEvent* psEvent);
	void	NewCityKey(SComponentInputEvent* psEvent);
	void	WindKey(SComponentInputEvent* psEvent);
	void	StopKey(SComponentInputEvent* psEvent);
	void	FasterKey(SComponentInputEvent* psEvent);
	void	SlowerKey(SComponentInputEvent* psEvent);

protected:
	void	AddComponents(void);
	void	AddMap(void);
	void	AddLevels(void);
	void	AddArea(void);
	void	AddPanes(void);
	void	AddKeys(void);
	Ptr<CCornerPane>	AddPane(const char* szTitle, Ptr<CComponent> pContent, bool bClose, EPaneCorner eCorner);
	Ptr<CLabel>	MakeLabel(EThemeColour eColour, const char* szText);
	void	GetFit(SInt32Vec2* psArea, int32* piTimes);
	bool	IsAreaFitting(void);
	void	StartCity(void);
	void	KillCity(void);
	void	ShowArea(void);
	void	StartDrag(Ptr<CCanvas> pCanvas, int32 x, int32 y);
	void	Simulate(int64 iMilliseconds);
	void	DrawArea(bool bFind);
	void	FindMovers(void);
	void	ChooseArea(void);
	void	Glide(void);
	float32	GetTickPart(void);
	int32	GetTickWait(void);
	void	Choose(uint16 uiWho);
	void	ChooseVehicle(SInt32Vec2 sPoint);
	void	ChooseDriver(uint16 uiVehicle);
	bool	IsAnyChosen(void);
	void	SetFollowed(uint16 uiWho);
	void	Follow(void);
	void	GoToPerson(uint16 uiWho, bool bAlways);
	void	FollowPointed(void);
	void	FollowOrStop(uint16 uiWho);
	void	GoToSight(void);
	uint16	FindPointed(void);
	void	ShowPerson(void);
	void	ShowBelongings(void);
	void	ShowDeaths(void);
	void	SetSpeed(int32 iSpeed);
	void	SetCanvasImage(Ptr<CCanvas> pCanvas, Ptr<CImageCanvasDraw> pDraw, Ptr<CImage> pImage);
	void	ShowMap(void);
	void	ShowMapColours(void);
	void	ShowStatus(void);
	void	GoAlong(int32 x, int32 y);
	void	Snapshot(Ptr<CWindow> pWindow);
};



#endif // __CITY_WINDOW_H__
