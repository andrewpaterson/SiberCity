/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TreeBuilder

Codaphela TreeBuilder is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TreeBuilder is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TreeBuilder.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __TREE_WINDOW_H__
#define __TREE_WINDOW_H__
#include "InputLib/Input.h"
#include "InputLib/NativeInput.h"
#include "SupportLib/FontColours.h"
#include "WindowLib/Button.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/NativeWindowFactory.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowInputSource.h"
#include "WindowLib/WindowTheme.h"
#include "../../../SiberCity/SiberCity/AreaCanvasDraw.h"
#include "TreeDrawer.h"
#include "TreePanel.h"


//The window that a tree's played with in: its picture, and beside it everything that it comes from (CTreePanel).
//
//The picture's drawn as things are changed (CTreeDrawer), on squares that show where it's clear.  What's saved is the same picture, without them.
//Under it is the command that draws it again.
class CTreeWindow : public CObject
{
CONSTRUCTABLE(CTreeWindow);
DESTRUCTABLE(CTreeWindow);
protected:
	CTreeDrawer				mcDrawer;	//This and the picture aren't objects.
	CColourPicture			mcPicture;
	STreeDrawn				msDrawn;
	STreePicture			msPicture;	//What was last asked for.
	SDialogLook				msLook;
	Ptr<CWindow>			mpWindow;
	Ptr<CFontColours>		mpFontColours;
	Ptr<CWindowTheme>		mpTheme;
	Ptr<CTreePanel>			mpPanel;
	Ptr<CCanvas>			mpCanvas;
	Ptr<CAreaCanvasDraw>	mpDraw;
	Ptr<CImage>				mpImage;	//The picture on its squares, with its colours in the window's order.
	Ptr<CLabel>				mpStatus;
	Ptr<CLabel>				mpCommand;
	Ptr<CButton>			mpReset;
	Ptr<CButton>			mpCopy;
	Ptr<CButton>			mpSave;
	Ptr<CInput>				mpInput;
	Ptr<CWindowInputSource>	mpInputSource;
	CComponentInput			mcComponentInput;
	CChars					mszFolder;	//The repository's, or empty.
	bool					mbValid;
	bool					mbInputs;	//The component input is set up.

public:
	void	Init(void);
	bool	Setup(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, STreeDrawing* psDrawing);
	void	Class(void) override;
	void	Free(void) override;

	bool	Run(void);
	void	Tick(void);

	void	PanelChanged(void);
	void	ResetClicked(void);
	void	CopyClicked(void);
	void	SaveClicked(void);
	void	SavePicture(void);

protected:
	bool			FindFolder(void);
	bool			MakeInput(CNativeInput* pcNativeInput);
	void			AddComponents(STreeDrawing* psDrawing);
	Ptr<CLabel>		MakeLabel(EThemeColour eColour);
	Ptr<CButton>	MakeButton(const char* szCaption, void(CTreeWindow::*fClicked)(void));
	void			ShowPicture(void);
	void			ShowStatus(void);
	void			SetPictureName(CChars* pszDest);
};


bool	RunTreeWindow(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, STreeDrawing* psDrawing);
bool	OpenTreeWindow(STreeDrawing* psDrawing);	//On the computer's own window system: TreeBuilder_Linux.cpp's and TreeBuilder_Windows.cpp's.


#endif // __TREE_WINDOW_H__
