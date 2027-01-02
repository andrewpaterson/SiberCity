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
#include "SiberCityLib/AreaScene.h"
#include "SiberCityLib/City.h"
#include "SiberCityLib/CityArea.h"
#include "SiberCityLib/CityChoice.h"
#include "SiberCityLib/CityClock.h"
#include "SiberCityLib/CitySights.h"
#include "SiberCityLib/CitySimulation.h"
#include "SiberCityLib/CityTour.h"
#include "SiberCityLib/CityView.h"
#include "SiberCityLib/PictureStore.h"
#include "SiberCityLib/SavedCity.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/FontColours.h"
#include "SupportLib/FontFamily.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/NativeWindowFactory.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowInputSource.h"
#include "WindowLib/WindowTheme.h"
#include "AreaCanvasDraw.h"
#include "CityPanes.h"
#include "CityWindowOptions.h"
#include "ClosingPane.h"
#include "MapPane.h"
#include "StartingPane.h"



#define CITY_WINDOW_LEAST_WIDTH		640		//Of the area that's seen, in its own pixels, where the window has room for it once.
#define CITY_WINDOW_LEAST_HEIGHT	480
#define CITY_WINDOW_BOARD_WIDTH		320		//The boards' screens.
#define CITY_WINDOW_BOARD_HEIGHT	240
#define CITY_WINDOW_SAVE_MILLISECONDS	(5 * 60 * 1000)	//From one time that a city's saved to the next, unless its time has been stopped since.
#define CITY_WINDOW_CLOSING_MILLISECONDS	15	//From one tick to the next while it's being saved as the window closes.
#define CITY_WINDOW_SNAPSHOT_TICKS	10		//Before --snapshot's picture is saved, so everything has been drawn.


//What's done next of a city that's being started, one of them in each tick of the window's so that it's drawn in between.
enum ECityStart
{
	CTS_None,		//There's a city, and its time goes on.
	CTS_Clear,
	CTS_City,
	CTS_People,
	CTS_Pass,		//Over many ticks: its first day, before it's seen.
	CTS_Pictures,
};


//What's done next of closing the window, the same way.
enum ECityClose
{
	CTC_None,		//It isn't closing.
	CTC_Show,		//That it's closing is to be drawn.
	CTC_Save,		//Once the save before is on the disk, if there's one under way.
	CTC_Write,		//It's being written.
	CTC_Saved,
};


//A city in a window: one area of it fills the window, drawn once when it's chosen, with the people who are walking there
//drawn over it each time they move (CAreaScene).  Only the parts of it that changed are shown again.  It's shown at the
//most whole times its size that leave CITY_WINDOW_LEAST_WIDTH by CITY_WINDOW_LEAST_HEIGHT of it to be seen (GetAreaFit), and
//is another size whenever the window is.
//
//Everything else is in panes over the area's corners (CCityPanes), which are dragged by their titles to other corners,
//or beside one another, and resized by their inner sides: the map at the bottom right; what there is to say of the city at
//the top left; whoever's chosen at the bottom left, while someone is, and what they know and own beside them, once that's
//opened; and what the map's colours are and what the keys do, at the top right, which H shows and hides.  Along the
//top all but the last are as high as one another, and so are those along the bottom.
//
//The map's pane shows about a third of it each way, round where the area is, and more if it's made larger.  A press on the map
//chooses the area, and dragging there takes it along.  Beside the map in its pane is a gauge of the city's levels, which is
//pressed or dragged to show more or fewer of them, as Page Up and Page Down and the mouse's wheel do, down to what's under the
//ground.  Dragging the area with
//the middle button moves the city under the pointer.  The cursor keys move the area, Z goes between that and showing as
//little of it as the boards' screens do, M goes between the map's colours, whose name is its pane's title, and N makes the
//next seed's city.  W shows the wind, and what the traffic stirs of it, as arrows (CWindArrows), and C the edges of its fine cells and which can be stood at (CCellLines).  B shows how near
//everything is in place of what it looks like (CDepthView), and the other two can be seen over that.  Space stops the city's time and starts it again, and + and - make it faster and slower.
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
//D shows what was last clicked on by its names, numbers, places and files (CDebugPane), to say what's wrong with it by: somebody, a wall, the ground or a thing, and
//what's drawn behind it.  It's as it was when it was clicked on, and a button there copies it.  Until something is, it's only of where the area is.
//--debug has it shown from the start.
//
//X shows who's died, where and of what (CDeathsPane), and each name's a link to where it was.
//
//G goes to something that's going on, and to something else each time it's pressed (CCitySights).  If it's trouble,
//whoever it's about is chosen and followed.
//
//S starts the screen saver and stops it again (CCityTour): every minute it goes to something that's going on, or now and then to
//just anywhere, with none of the panes shown and nobody outlined.  It goes on through whatever else is done meanwhile, and while the city's time is stopped.
//--screensaver has it on from when the first city's seen.
//
//A new city takes a while: it's made, people move into it and a day of it goes by, so that everybody's where they'd be.  The window has only a bar of how
//far that is until then (CStartingPane), and Escape has the city begin without the rest of its day.
//
//There's one saved city (CSavedCity), and nothing's pressed to save or load it: the window goes on with it, from where it was and as it was being looked at, unless it's told a
//seed.  It's saved every CITY_WINDOW_SAVE_MILLISECONDS and as the window closes, but not while its first day goes by, so the one that was saved
//before is there until then.  Where it can't be, the area's pane says so.  As it closes the window has only a bar that goes from side to side (CClosingPane) until
//the city's on the disk, and closing it again then has it gone at once, with the city saved after that.
//
//It's given its arguments (SCityWindowOptions) by the program, which keeps them and the saved city.  The finished pictures are read from Pictures in the
//repository.
class CCityWindow : public CObject
{
CONSTRUCTABLE(CCityWindow);
DESTRUCTABLE(CCityWindow);
protected:
	CCity						mcCity;		//This and the next few but the simulation aren't objects.
	CPictureStore				mcStore;
	Ptr<CCitySimulation>		mpSimulation;	//NULL until there's a city.
	CAreaScene					mcScene;		//What's drawn over the area.
	CCityChoice					mcChoice;		//Whom the report's of, and who's followed.
	CCityView					mcView;			//What the area's of.
	CCityClock					mcClock;
	CCitySights					mcSights;
	CCityTour					mcTour;
	Ptr<CWindow>				mpWindow;
	Ptr<CWindowTheme>			mpTheme;
	Ptr<CStartingPane>			mpStarting;
	Ptr<CClosingPane>			mpClosing;
	Ptr<CCityPanes>				mpPanes;
	Ptr<CMapPane>				mpMap;
	Ptr<CCanvas>				mpAreaCanvas;
	Ptr<CAreaCanvasDraw>		mpAreaDraw;
	Ptr<CCityArea>				mpArea;
	Ptr<CInput>					mpInput;
	Ptr<CWindowInputSource>		mpInputSource;
	CComponentInput				mcComponentInput;
	SCityWindowOptions*			mpsOptions;		//As the program was told, but its seed is that of the city there is.
	CSavedCity*					mpcSaved;		//The program's.  Not open if nothing's to be saved.
	SSavedView					msSaved;		//How the city that was loaded was looked at.
	int64						miSaved;		//When the city was last saved, or first seen.
	bool						mbLoad;			//The city that's started is the saved one.
	bool						mbGoneOn;		//Since it was saved.
	bool						mbUnsaved;		//It couldn't be saved, or there's nowhere to.
	SInt32Vec2					msPressed;		//Where in the area's canvas the drag began,
	CCityView					mcPressedView;	//and what the area was of then.
	bool						mbWind;			//The air's shown as arrows.
	bool						mbCells;		//The fine cells' edges are shown.
	bool						mbDepths;		//How near everything is is shown, and not what it looks like.
	bool						mbWay;			//The way that whoever's chosen has still to go is.
	bool						mbBoard;		//The area is about the size of the boards' screens.
	bool						mbMade;			//There's a city, and what draws it.
	ECityStart					meStart;
	ECityClose					meClose;
	int32						miPassed;		//Ticks of its first day that have gone by, of
	int32						miToPass;		//so many.
	bool						mbDebugDue;		//What's shown by its numbers is to be of who's chosen now, once the area's drawn.
	bool						mbDebugPressed;	//It's of what was pressed.
	bool						mbValid;
	bool						mbInputs;		//The component input is set up.
	bool						mbExit;			//The window stops at the next tick.
	int32						miSnapshotTicks;	//-1 if no snapshot is to be saved.

public:
	void	Init(void);
	bool	Setup(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, SCityWindowOptions* psOptions, CSavedCity* pcSaved, ESavedOpen eOpened);
	void	Class(void) override;
	void	Free(void) override;

	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;

	bool	Run(void);
	void	Tick(Ptr<CWindow> pWindow, int64 iMilliseconds);
	bool	ApproveClose(void);

	void	AreaPressed(int x, int y);
	void	AreaGrabbed(int x, int y);
	void	AreaDragged(int x, int y);
	void	AreaLetGo(int x, int y);
	void	LinkPressed(CComponent* pcFrom, const SReportLink* psLink);
	void	TabPressed(CTabComponent* pcTab);
	void	FollowPressed(CButton* pcButton);
	void	BelongingsPressed(CButton* pcButton);
	void	PersonClosed(CCornerPane* pcPane);
	void	BelongingsClosed(CCornerPane* pcPane);
	void	DeathsClosed(CCornerPane* pcPane);
	void	DebugClosed(CCornerPane* pcPane);
	void	DebugCopyPressed(CButton* pcButton);
	void	GoLeftKey(SComponentInputEvent* psEvent);
	void	GoRightKey(SComponentInputEvent* psEvent);
	void	GoUpKey(SComponentInputEvent* psEvent);
	void	GoDownKey(SComponentInputEvent* psEvent);
	void	MoreLevelsKey(SComponentInputEvent* psEvent);
	void	FewerLevelsKey(SComponentInputEvent* psEvent);
	void	FollowKey(SComponentInputEvent* psEvent);
	void	SightKey(SComponentInputEvent* psEvent);
	void	ScreenSaverKey(SComponentInputEvent* psEvent);
	void	DeathsKey(SComponentInputEvent* psEvent);
	void	DebugKey(SComponentInputEvent* psEvent);
	void	KeysKey(SComponentInputEvent* psEvent);
	void	SizeKey(SComponentInputEvent* psEvent);
	void	MapColoursKey(SComponentInputEvent* psEvent);
	void	NewCityKey(SComponentInputEvent* psEvent);
	void	BeginNowKey(SComponentInputEvent* psEvent);
	void	WindKey(SComponentInputEvent* psEvent);
	void	CellsKey(SComponentInputEvent* psEvent);
	void	DepthsKey(SComponentInputEvent* psEvent);
	void	WayKey(SComponentInputEvent* psEvent);
	void	StopKey(SComponentInputEvent* psEvent);
	void	FasterKey(SComponentInputEvent* psEvent);
	void	SlowerKey(SComponentInputEvent* psEvent);

protected:
	void	AddComponents(Ptr<CFontColours> pFontColours, Ptr<CFontFamily> pFontFamily);
	void	AddArea(void);
	void	AddKeys(void);
	void	GetFit(SInt32Vec2* psArea, int32* piTimes);
	bool	IsAreaFitting(void);
	void	StartCity(void);
	void	GoOnStarting(void);
	void	GoOnClosing(int64 iMilliseconds);
	void	ClearCity(void);
	void	LoadCity(void);
	void	MovePeopleIn(void);
	void	LookAsSaved(void);
	void	SaveCity(bool bWait);
	void	ShowOpened(ESavedOpen eOpened);
	void	PassFirstDay(void);
	void	GetPictures(void);
	void	SetScreenSaver(bool bOn);
	void	ShowStarting(void);
	void	SetContainer(Ptr<CContainer> pContainer);
	void	KillCity(void);
	void	ShowArea(void);
	void	Simulate(int64 iMilliseconds);
	void	DrawArea(bool bFind);
	void	FindMovers(void);
	void	ChooseArea(void);
	void	Glide(void);
	void	Follow(void);
	void	GoToPerson(uint16 uiWho, bool bAlways);
	void	FollowPointed(void);
	void	FollowOrStop(uint16 uiWho);
	bool	GoToSight(void);
	void	GoToAnywhere(void);
	void	GoOnTour(void);
	uint16	FindPointed(void);
	void	ShowChoice(void);
	void	ShowDebug(const SInt32Vec2* psPoint);
	void	ChangeSpeed(int32 iBy);
	void	ShowTime(void);
	void	ShowStatus(void);
	void	GoAlong(int32 x, int32 y);
	void	Snapshot(Ptr<CWindow> pWindow);
};


#endif // __CITY_WINDOW_H__
