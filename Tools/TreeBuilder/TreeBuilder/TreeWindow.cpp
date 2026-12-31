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
#include <stdio.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectsLock.h"
#include "SupportLib/ImageAccessor.h"
#include "SupportLib/ImageColourConverter.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/Clipboard.h"
#include "WindowLib/FileChooser.h"
#include "WindowLib/FillContainer.h"
#include "WindowLib/JewelImageGenerator.h"
#include "WindowLib/JewelTheme.h"
#include "WindowLib/ScrollPane.h"
#include "TreeWindow.h"
#include "TreeWindowTick.h"


//From the repository's folder.
#define TREE_WINDOW_FONT		"SiberCity/SiberCity/Resources/InterVariable.ttf"
#define TREE_WINDOW_INPUT		"../CommonLibraries/Libraries/WinInputLib/xml"
#define TREE_WINDOW_PICTURES	"Pictures/Trees"

#define TREE_WINDOW_WIDTH		1140
#define TREE_WINDOW_HEIGHT		960
#define TREE_WINDOW_PANEL		340
#define TREE_WINDOW_GAP			8
#define TREE_WINDOW_LOOK		30		//Milliseconds between one look at what's been drawn and the next.
#define TREE_WINDOW_FOLDERS		6		//How far up from where it's run the repository's folder is looked for.
#define TREE_SQUARE				12		//Pixels across one of the squares under the picture.
#define TREE_SQUARE_DARK		0xff8c8c8c
#define TREE_SQUARE_LIGHT		0xff9e9e9e


//////////////////////////////////////////////////////////////////////////
//
// Before it is set up.
//
//////////////////////////////////////////////////////////////////////////
void CTreeWindow::Init(void)
{
	PreInit();
	mcDrawer.Init();
	mcPicture.Init();
	memset(&msDrawn, 0, sizeof(msDrawn));
	memset(&msPicture, 0, sizeof(msPicture));
	memset(&msLook, 0, sizeof(msLook));
	mszFolder.Init();
	mbValid = false;
	mbInputs = false;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The window and what's in it, as the root holds it.  Run fails if anything here did.
//
//////////////////////////////////////////////////////////////////////////
bool CTreeWindow::Setup(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, STreeDrawing* psDrawing)
{
	Ptr<CFont>				pWhite;
	Ptr<CClearCanvasDraw>	pBackground;
	CChars					szFont;

	if (!FindFolder())
	{
		printf("TreeBuilder's window has to be run from the SiberCity repository, or a folder in it: %s isn't there.\n", TREE_WINDOW_FONT);
		return false;
	}
	pBackground = OTMalloc<CClearCanvasDraw>(0);  //Coloured once there is a theme.
	mpWindow = OTMalloc<CWindow>("TreeBuilder", pcNativeFactory, OTMalloc<CTreeWindowTick>(this), pBackground, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);
	mpWindow->SetPartialRedraw(true);

	szFont.Init(mszFolder.Text());
	szFont.Append(TREE_WINDOW_FONT);
	pWhite = ReadTrueTypeFont(szFont.Text(), "Inter 13px", 13.0f, mpWindow->GetColourOrder());	//It's coloured as it's drawn.
	szFont.Kill();
	if (pWhite.IsNull())
	{
		return false;
	}
	mpFontColours = OTMalloc<CFontColours>(pWhite);
	mpTheme = CJewelTheme::CreateDarkTheme(mpWindow, mpFontColours);
	msLook.Init(&mpTheme, &mpFontColours->GetFont(mpTheme->GetColour(TC_Icon)));
	pBackground->SetColour(mpTheme->GetColour(TC_Panel));
	AddComponents(psDrawing);
	mbValid = MakeInput(pcNativeInput);
	mpWindow->SetWindowSize(TREE_WINDOW_WIDTH, TREE_WINDOW_HEIGHT);
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// The repository's folder is this one or one that it's in.
//
//////////////////////////////////////////////////////////////////////////
bool CTreeWindow::FindFolder(void)
{
	CFileUtil	cFileUtil;
	CChars		szFont;
	bool		bFound;
	int32		i;

	mszFolder.Clear();
	bFound = false;
	for (i = 0; !bFound && (i < TREE_WINDOW_FOLDERS); i++)
	{
		mszFolder.Append((i == 0) ? "" : "../");
		szFont.Init(mszFolder.Text());
		szFont.Append(TREE_WINDOW_FONT);
		bFound = cFileUtil.Exists(szFont.Text());
		szFont.Kill();
	}
	return bFound;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTreeWindow::MakeInput(CNativeInput* pcNativeInput)
{
	CChars	szDirectory;
	bool	bResult;

	mpInput = OTMalloc<CInput>((CNativeInput*)NULL);
	szDirectory.Init(mszFolder.Text());
	szDirectory.Append(TREE_WINDOW_INPUT);
	bResult = mpInput->Read(szDirectory.Text());
	szDirectory.Kill();
	//noinspection DuplicatedCode: each app makes its own input, with the devices it takes.
	mpInput->AddNativeInput(pcNativeInput);
	mpInputSource = OTMalloc<CWindowInputSource>(mpInput);
	mcComponentInput.Init(&mpInputSource, &mpWindow);
	mbInputs = true;
	mcComponentInput.AddKeyboards();
	mcComponentInput.AddMice();
	mpWindow->SetComponentInput(&mcComponentInput);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CLabel> CTreeWindow::MakeLabel(EThemeColour eColour)
{
	Ptr<CLabel>	pLabel;

	pLabel = OTMalloc<CLabel>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(eColour)), " ");
	pLabel->SetAlignment(CSH_Stretch, CSV_Center);
	pLabel->SetShortens(true);
	return pLabel;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CButton> CTreeWindow::MakeButton(const char* szCaption, void(CTreeWindow::*fClicked)(void))
{
	Ptr<CButton>	pButton;

	pButton = OTMalloc<CButton>(mpWindow, mpTheme, szCaption);
	pButton->SetAlignment(CSH_Stretch, CSV_Center);
	pButton->GetClickEvent()->Add(this, fClicked);
	return pButton;
}


//////////////////////////////////////////////////////////////////////////
//
// The picture's on the left with what's to be said about it under it, and the panel's on the right with the buttons under it.
//
//////////////////////////////////////////////////////////////////////////
void CTreeWindow::AddComponents(STreeDrawing* psDrawing)
{
	Ptr<CGridContainer>	pMain;
	Ptr<CGridContainer>	pButtons;
	Ptr<CGridContainer>	pSettings;
	Ptr<CScrollPane>	pScroll;

	mpDraw = OTMalloc<CAreaCanvasDraw>(mpTheme->GetColour(TC_Editor));
	mpCanvas = OTMalloc<CCanvas>(mpWindow, mpDraw);
	mpCanvas->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpStatus = MakeLabel(TC_Text);
	mpCommand = MakeLabel(TC_Icon);

	mpPanel = OTMalloc<CTreePanel>(mpWindow, &msLook, psDrawing);
	mpPanel->GetChangeEvent()->Add(this, &CTreeWindow::PanelChanged);
	pSettings = OTMalloc<CGridContainer>(mpWindow);
	pSettings->SetSizedByContent(true);	//What it scrolls over.
	pSettings->SetAlignment(CSH_Stretch, CSV_Stretch);
	pSettings->AddComponent(mpPanel->GetForm(), 0, 0, 1, 1, 1, 0);
	pSettings->AddComponent(mpPanel->GetGrowthForm(), 0, 1, 1, 1, 1, 0);
	pSettings->AddComponent(OTMalloc<CFillContainer>(mpWindow), 0, 2, 1, 1, 0, 1);	//What room there is left is under the rows.
	pScroll = OTMalloc<CScrollPane>(mpWindow, mpTheme);
	pScroll->SetContent(pSettings);
	pScroll->SetPolicy(SBO_Horizontal, SPP_Never);
	pScroll->SetBesideBar(true);
	pScroll->SetDesiredSize(TREE_WINDOW_PANEL, 0);
	pScroll->SetAlignment(CSH_Stretch, CSV_Stretch);

	mpReset = MakeButton("Reset", &CTreeWindow::ResetClicked);
	mpReset->SetToolTip("Put every setting back to the species's own");
	mpCopy = MakeButton("Copy command", &CTreeWindow::CopyClicked);
	mpCopy->SetToolTip("Copy the command that draws this picture");
	mpSave = MakeButton("Save picture...", &CTreeWindow::SaveClicked);
	mpSave->SetEnabled(false);
	pButtons = OTMalloc<CGridContainer>(mpWindow);
	pButtons->SetAlignment(CSH_Stretch, CSV_Center);
	pButtons->AddComponent(mpReset, 0, 0, 1, 1, 1, 0);
	pButtons->AddGap(1, 0, TREE_WINDOW_GAP, 0);
	pButtons->AddComponent(mpCopy, 2, 0, 1, 1, 1, 0);
	pButtons->AddGap(3, 0, TREE_WINDOW_GAP, 0);
	pButtons->AddComponent(mpSave, 4, 0, 1, 1, 1, 0);

	pMain = OTMalloc<CGridContainer>(mpWindow);
	pMain->SetInsets(TREE_WINDOW_GAP, TREE_WINDOW_GAP, TREE_WINDOW_GAP, TREE_WINDOW_GAP);
	pMain->AddComponent(mpCanvas, 0, 0, 1, 1, 1, 1);
	pMain->AddGap(1, 0, TREE_WINDOW_GAP, 0);
	pMain->AddComponent(pScroll, 2, 0, 1, 1, 0, 1);
	pMain->AddGap(0, 1, 0, TREE_WINDOW_GAP);
	pMain->AddComponent(mpStatus, 0, 2);
	pMain->AddComponent(pButtons, 2, 2, 1, 2);
	pMain->AddComponent(mpCommand, 0, 3);
	mpWindow->SetContainer(pMain);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeWindow::Class(void)
{
	Transient();
	U_Unknown(CTreeDrawer, mcDrawer);
	U_Unknown(CColourPicture, mcPicture);
	U_Unknown(STreeDrawn, msDrawn);
	U_Unknown(STreePicture, msPicture);
	U_Unknown(SDialogLook, msLook);
	M_Pointer(mpWindow);
	M_Pointer(mpFontColours);
	M_Pointer(mpTheme);
	M_Pointer(mpPanel);
	M_Pointer(mpCanvas);
	M_Pointer(mpDraw);
	M_Pointer(mpImage);
	M_Pointer(mpStatus);
	M_Pointer(mpCommand);
	M_Pointer(mpReset);
	M_Pointer(mpCopy);
	M_Pointer(mpSave);
	M_Pointer(mpInput);
	M_Pointer(mpInputSource);
	U_Unknown(CComponentInput, mcComponentInput);
	U_String(mszFolder);
	U_Bool(mbValid);
	U_Bool(mbInputs);
}


//////////////////////////////////////////////////////////////////////////
//
// Only this object's own members: the window and the input may already be freed.
//
//////////////////////////////////////////////////////////////////////////
void CTreeWindow::Free(void)
{
	if (mbInputs)
	{
		mcComponentInput.Kill();
	}
	mszFolder.Kill();
	mcPicture.Kill();
	mcDrawer.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Runs the window until it is closed (if Setup worked).
//
//////////////////////////////////////////////////////////////////////////
bool CTreeWindow::Run(void)
{
	if (mbValid)
	{
		ObjectsLocking(true);
		mbValid = mcDrawer.Start();
		if (mbValid)
		{
			PanelChanged();
			mpWindow->Show();
			mcDrawer.Stop();
		}
		ObjectsLocking(false);
	}
	if (mbInputs)
	{
		mpWindow->CancelPosted(this);
		mpWindow->SetComponentInput(NULL);
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it's still busy is found first: the last of a picture may be given as it's looked at.
//
//////////////////////////////////////////////////////////////////////////
void CTreeWindow::Tick(void)
{
	bool	bBusy;

	bBusy = mcDrawer.IsBusy();
	if (mcDrawer.TakeDrawn(&mcPicture, &msDrawn))
	{
		ShowPicture();
		ShowStatus();
	}
	if (bBusy)
	{
		mpWindow->RequestTick(TREE_WINDOW_LOOK);
	}
	else if (!mpSave->IsEnabled() && (msDrawn.iRays > 0))
	{
		mpSave->SetEnabled(true);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeWindow::PanelChanged(void)
{
	CChars	szCommand;

	mpPanel->GetPicture(&msPicture);
	mcDrawer.Ask(&msPicture);
	mpSave->SetEnabled(false);
	szCommand.Init();
	AppendTreeCommand(&szCommand, &msPicture);
	mpCommand->SetText(szCommand.Text());
	szCommand.Kill();
	mpWindow->RequestTick(0);
}


//////////////////////////////////////////////////////////////////////////
//
// On squares of two greys, which show where it's clear and how nearly.
//
//////////////////////////////////////////////////////////////////////////
void CTreeWindow::ShowPicture(void)
{
	CImageAccessor*	pcColour;
	ARGB32*			puiRow;
	ARGB32			uiUnder;
	uint8			auiColour[4];
	int32			iOpaque;
	int32			i;
	int32			x;
	int32			y;

	if (mpImage.IsNull() || ((int32)mpImage->GetWidth() != mcPicture.GetWidth()) || ((int32)mpImage->GetHeight() != mcPicture.GetHeight()))
	{
		mpImage = CImageColourConverter::ConvertColour(LT_Transient, mcPicture.MakeImage(LT_Transient), mpWindow->GetColourOrder());
		mpDraw->SetCel(OTMalloc<CImageCel>(mpImage));
	}
	pcColour = CImageAccessorCreator::Create(&mpImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	auiColour[3] = 255;
	for (y = 0; y < mcPicture.GetHeight(); y++)
	{
		puiRow = mcPicture.GetRow(y);
		for (x = 0; x < mcPicture.GetWidth(); x++)
		{
			uiUnder = (((x / TREE_SQUARE) + (y / TREE_SQUARE)) % 2 == 0) ? TREE_SQUARE_DARK : TREE_SQUARE_LIGHT;
			iOpaque = (int32)(puiRow[x] >> 24);
			for (i = 0; i < 3; i++)
			{
				auiColour[i] = (uint8)((((puiRow[x] >> (i * 8)) & 0xff) * iOpaque + ((uiUnder >> (i * 8)) & 0xff) * (255 - iOpaque)) / 255);
			}
			pcColour->Set(x, y, auiColour);
		}
	}
	pcColour->Kill();
	mpImage->Changed();
	mpCanvas->Invalidate();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeWindow::ShowStatus(void)
{
	const STreeKind*	psKind;
	char				szStatus[256];

	psKind = GetTreeKind(msPicture.iKind);
	if (msDrawn.bCoarse)
	{
		mpStatus->SetText("A rough one, while the whole tree's grown...");
		return;
	}
	snprintf(szStatus, sizeof(szStatus), "%d of %d rays.   %d faces.   %.1f fine cells high of %.1f, and %.1f wide of %.1f.", msDrawn.iRays, msPicture.sDrawing.iRays, msDrawn.iFaces, msDrawn.fHigh, psKind->fHigh,
		msDrawn.fWide, psKind->fWide);
	mpStatus->SetText(szStatus);
}


void CTreeWindow::ResetClicked(void) { mpPanel->UseKind(); }
void CTreeWindow::SaveClicked(void) { mpWindow->Post(this, &CTreeWindow::SavePicture); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeWindow::CopyClicked(void)
{
	CChars	szCommand;

	szCommand.Init();
	AppendTreeCommand(&szCommand, &msPicture);
	mpWindow->GetClipboard()->SetText(szCommand.Text());
	szCommand.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where it's saved unless they say.
//
//////////////////////////////////////////////////////////////////////////
void CTreeWindow::SetPictureName(CChars* pszDest)
{
	CFileUtil	cFileUtil;

	pszDest->Init(mszFolder.Text());
	pszDest->Append(TREE_WINDOW_PICTURES);
	cFileUtil.TouchDir(pszDest->Text());
	pszDest->Append("/");
	AppendPictureName(pszDest, &msPicture);
	cFileUtil.FullPath(pszDest);
}


//////////////////////////////////////////////////////////////////////////
//
// The button's only for a picture that's finished.
//
//////////////////////////////////////////////////////////////////////////
void CTreeWindow::SavePicture(void)
{
	static SFileChooserType	asTypes[] = { { "PNG Images (*.png)", "png" } };
	Ptr<CFileChooser>		pChooser;
	CColourFormatHelper		cFormat;
	CChars					szName;

	SetPictureName(&szName);
	mpWindow->GetColourFormat(&cFormat);
	pChooser = OTMalloc<CFileChooser>(mpWindow, &msLook, "Save Picture", true, szName.Text(), asTypes, (size)1, CJewelImageGenerator::CreateFolder(mpTheme->GetColour(TC_Icon), &cFormat),
		CJewelImageGenerator::CreateFile(mpTheme->GetColour(TC_Icon), &cFormat));
	if (pChooser->Show())
	{
		szName.Set(mcPicture.Save(pChooser->GetChosen()) ? "Saved " : "Couldn't write ");
		szName.Append(pChooser->GetChosen());
		mpStatus->SetText(szName.Text());
	}
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The root holds the window while it runs on the host's window factory and input.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: SiberCity's window's: each app is rooted while it runs, and they share no base.
bool RunTreeWindow(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, STreeDrawing* psDrawing)
{
	Ptr<CTreeWindow>	pWindow;
	bool				bResult;

	//Validating every object each time one changes is too slow for the text's glyphs.  They are validated once at the end.
	gcObjects.DisableValidation();

	pWindow = OTMalloc<CTreeWindow>();
	ORoot()->Add(pWindow);
	bResult = pWindow->Setup(pcNativeFactory, pcNativeInput, psDrawing);
	bResult = bResult && pWindow->Run();
	ORoot()->Remove(pWindow);
	pWindow = NULL;

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	return bResult;
}
