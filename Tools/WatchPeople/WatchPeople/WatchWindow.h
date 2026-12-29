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
#ifndef __WATCH_WINDOW_H__
#define __WATCH_WINDOW_H__
#include "InputLib/Input.h"
#include "InputLib/NativeInput.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/FontColours.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/Label.h"
#include "WindowLib/NativeWindowFactory.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/TreeContainer.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowInputSource.h"
#include "WindowLib/WindowTheme.h"
#include "../../../SiberCity/SiberCity/AreaCanvasDraw.h"
#include "PersonPieces.h"
#include "PersonStage.h"
#include "PiecesPanel.h"
#include "StagePicture.h"


//What the window can be told to begin with.
#define WATCH_ARGUMENT_ACT		"--act"			//The name of what they do, or part of it.
#define WATCH_ARGUMENT_WHO		"--who"			//Someone's number, which their looks come from.
#define WATCH_ARGUMENT_AGE		"--age"			//EPersonAge.
#define WATCH_ARGUMENT_DRESS	"--dress"		//EPersonDress.
#define WATCH_ARGUMENT_WOMAN	"--woman"
#define WATCH_ARGUMENT_TYPE		"--type"		//EBodyType, to be put together from these,
#define WATCH_ARGUMENT_BUILD	"--build"		//EPersonBuild,
#define WATCH_ARGUMENT_HEAD		"--head"		//each the name of one of gasPersonPaintings,
#define WATCH_ARGUMENT_TOP		"--top"
#define WATCH_ARGUMENT_LEGS		"--legs"
#define WATCH_ARGUMENT_PACK		"--pack"		//or none.
#define WATCH_ARGUMENT_PICK		"--pick"		//How many times P is as good as pressed.
#define WATCH_ARGUMENT_SIDE		"--side"		//ECitySide.
#define WATCH_ARGUMENT_SIZE		"--size"		//0 to WATCH_SIZES - 1.
#define WATCH_ARGUMENT_STILL	"--still"		//The floor is, and they walk across it.
#define WATCH_ARGUMENT_COLOUR	"--colour"		//The floor's a colour that they aren't.
#define WATCH_ARGUMENT_TICK		"--tick"		//They stop at that one.
#define WATCH_ARGUMENT_SNAPSHOT	"--snapshot"	//A file the window is saved to as a PNG.
#define WATCH_ARGUMENT_EXIT		"--exit"		//The window closes once the snapshot is saved.

#define WATCH_SIZES				3
#define WATCH_SNAPSHOT_TICKS	10		//Before --snapshot's picture is saved, so everything has been drawn.
#define WATCH_SLOWEST			-4		//Halvings of the city's speed,
#define WATCH_FASTEST			2		//and doublings.


//Somebody seen close up as they do one thing after another that people in the city do, on a floor of lines that shows
//whether their feet stay where they're put.  What they do is chosen from the list, whose pieces they're put together from
//on the panel, and the rest by the keys the window says.
class CWatchWindow : public CObject
{
CONSTRUCTABLE(CWatchWindow);
DESTRUCTABLE(CWatchWindow);
protected:
	CPersonStage				mcStage;		//This and the picture aren't objects.
	CStagePicture				mcPicture;
	Ptr<CWindow>				mpWindow;
	Ptr<CFontColours>			mpFontColours;
	Ptr<CWindowTheme>			mpTheme;
	Ptr<CTreeContainer>			mpActs;
	Ptr<CPiecesPanel>			mpPieces;
	SPiecesChoice				msPieces;		//What the panel begins with.
	Ptr<CCanvas>				mpCanvas;
	Ptr<CAreaCanvasDraw>		mpDraw;
	Ptr<CImage>					mpImage;		//The picture with its colours in the window's order.
	Ptr<CLabel>					mpDoing;
	Ptr<CLabel>					mpWho;
	Ptr<CLabel>					mpNumbers;
	Ptr<CInput>					mpInput;
	Ptr<CWindowInputSource>		mpInputSource;
	CComponentInput				mcComponentInput;
	CRandom						mcRandom;		//Who P has next.
	size						muiAct;
	int32						miSize;
	int32						miSpeed;		//WATCH_SLOWEST to WATCH_FASTEST: 0 is the city's.
	int32						miBehind;		//Milliseconds the stage is behind the window.
	int32						miStopTick;		//--tick's, or -1.
	int32						miPicks;		//--pick's.
	bool						mbStopped;
	bool						mbListed;		//The list has been scrolled to what it begins with.
	bool						mbValid;
	bool						mbInputs;		//The component input is set up.
	bool						mbExit;			//The window stops at the next tick.
	bool						mbSnapshotExit;	//The window stops once the snapshot is saved.
	int32						miSnapshotTicks;	//-1 if no snapshot is to be saved.
	CChars						mszSnapshot;	//--snapshot's file, or empty.

public:
	void	Init(void);
	bool	Setup(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, int argc, char* argv[]);
	void	Class(void) override;
	void	Free(void) override;

	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;

	bool	Run(void);
	void	Tick(Ptr<CWindow> pWindow, int64 iMilliseconds);

	void	ActSelected(void);
	void	PieceChosen(void);
	void	KeyDown(SComponentInputEvent* psEvent);

protected:
	void	ReadArguments(int argc, char* argv[]);
	bool	ReadValue(const char* szArgument, const char* szValue);
	bool	ReadPiece(const char* szArgument, const char* szValue);
	void	AddComponents(void);
	void	AddActs(void);
	Ptr<CLabel>	MakeLabel(const char* szText, EThemeColour eColour);
	void	SetSize(int32 iSize);
	void	SetFloorMoves(bool bMoves);
	void	Show(void);
	void	ShowText(void);
	int32	GetTickMilliseconds(void);
	bool	Key(const char* szName);
	bool	PersonKey(const char* szName);
	void	Snapshot(Ptr<CWindow> pWindow);
};


void	InitWatchWindowGlobals(void);
void	KillWatchWindowGlobals(void);
bool	RunWatchWindow(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, int argc, char* argv[]);


#endif // __WATCH_WINDOW_H__

