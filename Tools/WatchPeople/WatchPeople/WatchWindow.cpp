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
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/TypeNames.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageColourConverter.h"
#include "SupportLib/PNGWriter.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/JewelTheme.h"
#include "WatchWindow.h"
#include "WatchWindowTick.h"


//From the project's directory, which it's run from.
#define WATCH_PICTURES			"../../../Pictures"
#define WATCH_FONT				"../../../SiberCity/SiberCity/Resources/InterVariable.ttf"
#define WATCH_INPUT_DIRECTORY	"../../../../CommonLibraries/Libraries/WinInputLib/xml"

#define WATCH_KEYS_TEXT			"Space: stop, and go on.   , and .: a tick back or forward.   - and =: slower, faster.   F: the floor moves, or they do.   Z: how near.   C: a floor of another colour than theirs.   R: from the beginning."
#define WATCH_MORE_KEYS_TEXT	"T: turn.   P: somebody at random, of the type if one's chosen.   N and B: the next person, or the one before.   A: age.   X: man or woman.   D: clothes.   [ and ]: how fast they walk."

#define WATCH_WINDOW_WIDTH		1628
#define WATCH_WINDOW_HEIGHT		900
#define WATCH_ACTS_WIDTH		320
#define WATCH_PIECES_WIDTH		340
#define WATCH_GAP				8
#define WATCH_MOST_BEHIND		250		//Milliseconds.  Further than this it doesn't try to catch up.


static const char* const	gaszSides[CS_Max] = { "north", "east", "south", "west" };
static const char* const	gaszAges[AG_Max] = { "child", "teen", "grown", "old" };
static const char* const	gaszDresses[PDR_Num] = { "street clothes", "work clothes", "office clothes", "police uniform", "medical uniform", "home clothes", "a towel", "a towel", "bed clothes", "prison overalls", "a warder's uniform", "a street medic's jacket", "mourning", "an enforcer's armour" };


//////////////////////////////////////////////////////////////////////////
//
// Before it is set up.
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::Init(void)
{
	PreInit();

	mcStage.Init();
	mcPicture.Init(WATCH_PICTURES);
	msPieces.Init();
	mcRandom.Init((uint32)time(NULL));
	muiAct = 0;
	miSize = 1;
	miSpeed = 0;
	miBehind = 0;
	miStopTick = -1;
	miPicks = 0;
	mbStopped = false;
	mbListed = false;
	mbValid = false;
	mbInputs = false;
	mbExit = false;
	mbSnapshotExit = false;
	miSnapshotTicks = -1;
	mszSnapshot.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The defines say what they are.  One there isn't, or that has no value after it, does nothing.
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::ReadArguments(int argc, char* argv[])
{
	SStagePerson	sPerson;
	int				i;

	for (i = 1; i < argc; i++)
	{
		if (strcmp(argv[i], WATCH_ARGUMENT_EXIT) == 0)
		{
			mbSnapshotExit = true;
		}
		else if (strcmp(argv[i], WATCH_ARGUMENT_STILL) == 0)
		{
			mcPicture.SetFloorMoves(false);
		}
		else if (strcmp(argv[i], WATCH_ARGUMENT_COLOUR) == 0)
		{
			mcPicture.SetStandsOut(true);
		}
		else if (strcmp(argv[i], WATCH_ARGUMENT_WOMAN) == 0)
		{
			sPerson = *mcStage.GetPerson();
			sPerson.bWoman = true;
			mcStage.SetPerson(&sPerson);
		}
		else if ((i + 1 < argc) && ReadValue(argv[i], argv[i + 1]))
		{
			i++;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False if there's no such argument with a value.
//
//////////////////////////////////////////////////////////////////////////
bool CWatchWindow::ReadValue(const char* szArgument, const char* szValue)
{
	SStagePerson	sPerson;

	sPerson = *mcStage.GetPerson();
	if (strcmp(szArgument, WATCH_ARGUMENT_ACT) == 0)
	{
		muiAct = FindStageAct(szValue) % NumStageActs();
	}
	else if (strcmp(szArgument, WATCH_ARGUMENT_WHO) == 0)
	{
		sPerson.uiPerson = (uint32)Greater(0, atoi(szValue));
	}
	else if (strcmp(szArgument, WATCH_ARGUMENT_AGE) == 0)
	{
		sPerson.eAge = (EPersonAge)Greater(0, Lesser(atoi(szValue), AG_Max - 1));
	}
	else if (strcmp(szArgument, WATCH_ARGUMENT_DRESS) == 0)
	{
		sPerson.eDress = (EPersonDress)Greater(0, Lesser(atoi(szValue), PDR_Num - 1));
	}
	else if (strcmp(szArgument, WATCH_ARGUMENT_SIDE) == 0)
	{
		mcStage.SetSide((uint8)(atoi(szValue) & (CS_Max - 1)));
	}
	else if (strcmp(szArgument, WATCH_ARGUMENT_SIZE) == 0)
	{
		miSize = Greater(0, Lesser(atoi(szValue), WATCH_SIZES - 1));
	}
	else if (strcmp(szArgument, WATCH_ARGUMENT_TICK) == 0)
	{
		miStopTick = Greater(0, atoi(szValue));
	}
	else if (strcmp(szArgument, WATCH_ARGUMENT_PICK) == 0)
	{
		miPicks = Greater(0, atoi(szValue));
	}
	else if (strcmp(szArgument, WATCH_ARGUMENT_SNAPSHOT) == 0)
	{
		mszSnapshot.Set(szValue);
		miSnapshotTicks = WATCH_SNAPSHOT_TICKS;
	}
	else
	{
		return ReadPiece(szArgument, szValue);
	}
	mcStage.SetPerson(&sPerson);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, for what they're put together from.
//
//////////////////////////////////////////////////////////////////////////
bool CWatchWindow::ReadPiece(const char* szArgument, const char* szValue)
{
	if (strcmp(szArgument, WATCH_ARGUMENT_TYPE) == 0)
	{
		msPieces.eType = (EBodyType)Greater(0, Lesser(atoi(szValue), BT_Max - 1));
	}
	else if (strcmp(szArgument, WATCH_ARGUMENT_BUILD) == 0)
	{
		msPieces.uiBuild = (uint8)Greater(0, Lesser(atoi(szValue), PB_Max - 1));
	}
	else if (strcmp(szArgument, WATCH_ARGUMENT_HEAD) == 0)
	{
		msPieces.auiPieces[PP_Head] = FindPiece(szValue);
	}
	else if (strcmp(szArgument, WATCH_ARGUMENT_TOP) == 0)
	{
		msPieces.auiPieces[PP_Top] = FindPiece(szValue);
	}
	else if (strcmp(szArgument, WATCH_ARGUMENT_LEGS) == 0)
	{
		msPieces.auiPieces[PP_Legs] = FindPiece(szValue);
	}
	else if (strcmp(szArgument, WATCH_ARGUMENT_PACK) == 0)
	{
		msPieces.auiPieces[PP_Pack] = FindPiece(szValue);
	}
	else
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The window, the list and the input, as the root holds the window.  Run fails if anything here did.
//
//////////////////////////////////////////////////////////////////////////
bool CWatchWindow::Setup(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, int argc, char* argv[])
{
	Ptr<CFont>				pWhite;
	Ptr<CClearCanvasDraw>	pBackground;

	ReadArguments(argc, argv);
	pBackground = OTMalloc<CClearCanvasDraw>(0);  //Coloured once there is a theme.
	mpWindow = OTMalloc<CWindow>("Watch people", pcNativeFactory, OTMalloc<CWatchWindowTick>(this), pBackground, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);
	mpWindow->SetContinuous(miSnapshotTicks >= 0);
	mpWindow->SetPartialRedraw(true);

	//The font is white and coloured as it is drawn.
	pWhite = ReadTrueTypeFont(WATCH_FONT, "Inter 13px", 13.0f, mpWindow->GetColourOrder());
	mbValid = pWhite.IsNotNull();
	if (mbValid)
	{
		mpFontColours = OTMalloc<CFontColours>(pWhite);
		mpTheme = CJewelTheme::CreateDarkTheme(mpWindow, mpFontColours);
		pBackground->SetColour(mpTheme->GetColour(TC_Panel));
		AddComponents();
		SetSize(miSize);
		AddActs();
		if (msPieces.eType != BT_Any)
		{
			mpPieces->Choose(&msPieces);
		}
		for (; miPicks > 0; miPicks--)
		{
			PersonKey("P");
		}
		while ((int32)mcStage.GetTick() < miStopTick)
		{
			mcStage.Tick();
			mbStopped = true;
		}
		mbStopped = mbStopped || (miStopTick == 0);
		Show();

		mpInput = OTMalloc<CInput>((CNativeInput*)NULL);
		mbValid = mpInput->Read((char*)WATCH_INPUT_DIRECTORY);
		//noinspection DuplicatedCode: each app makes its own input, with the devices it takes.
		mpInput->AddNativeInput(pcNativeInput);
		mpInputSource = OTMalloc<CWindowInputSource>(mpInput);
		mcComponentInput.Init(&mpInputSource, &mpWindow);
		mbInputs = true;
		mcComponentInput.AddKeyboards();
		mcComponentInput.AddMice();
		mpWindow->SetComponentInput(&mcComponentInput);

		mpWindow->SetWindowSize(WATCH_WINDOW_WIDTH, WATCH_WINDOW_HEIGHT);
		mpWindow->GetFocus()->SetFocus(mpActs);
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// What they can do is on the left and whose pieces they have is on the right.  They're between them, with what's to be said
// of them underneath.
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::AddComponents(void)
{
	Ptr<CGridContainer>		pMain;
	Ptr<CScrollPane>		pScroll;

	mpActs = OTMalloc<CTreeContainer>(mpWindow, mpTheme);
	mpActs->GetSelectionEvent()->Add(this, &CWatchWindow::ActSelected);
	pScroll = OTMalloc<CScrollPane>(mpWindow, mpTheme);
	pScroll->SetContent(mpActs);
	pScroll->SetPolicy(SBO_Horizontal, SPP_Never);
	pScroll->SetDesiredSize(WATCH_ACTS_WIDTH, 0);
	pScroll->SetAlignment(CSH_Stretch, CSV_Stretch);

	mpDraw = OTMalloc<CAreaCanvasDraw>(mpTheme->GetColour(TC_Panel));
	mpCanvas = OTMalloc<CCanvas>(mpWindow, mpDraw);
	mpCanvas->SetAlignment(CSH_Stretch, CSV_Stretch);

	mpPieces = OTMalloc<CPiecesPanel>(mpWindow, mpTheme, mpFontColours, mcPicture.GetPaintings());
	mpPieces->GetChosenEvent()->Add(this, &CWatchWindow::PieceChosen);
	mpPieces->SetDesiredSize(WATCH_PIECES_WIDTH, -1);
	mpPieces->SetAlignment(CSH_Stretch, CSV_Stretch);

	mpDoing = MakeLabel("", TC_BrightText);
	mpWho = MakeLabel("", TC_Text);
	mpNumbers = MakeLabel("", TC_Text);

	pMain = OTMalloc<CGridContainer>(mpWindow);
	pMain->SetInsets(WATCH_GAP, WATCH_GAP, WATCH_GAP, WATCH_GAP);
	pMain->AddInputAction(IAF_AnyKeyDown, NULL, this, &CWatchWindow::KeyDown);  //Whichever of them has the focus.
	pMain->SetCanGetFocus(true);  //A click on the picture or the words would leave nothing with it, and the keys going nowhere.
	pMain->AddComponent(pScroll, 0, 0, 1, 1, 0, 1);
	pMain->AddGap(1, 0, WATCH_GAP, 0);
	pMain->AddComponent(mpCanvas, 2, 0, 1, 1, 1, 1);
	pMain->AddGap(3, 0, WATCH_GAP, 0);
	pMain->AddComponent(mpPieces, 4, 0, 1, 1, 0, 1);
	pMain->AddComponent(mpDoing, 0, 1, 5, 1);
	pMain->AddComponent(mpWho, 0, 2, 5, 1);
	pMain->AddComponent(mpNumbers, 0, 3, 5, 1);
	pMain->AddComponent(MakeLabel(WATCH_KEYS_TEXT, TC_Icon), 0, 4, 5, 1);
	pMain->AddComponent(MakeLabel(WATCH_MORE_KEYS_TEXT, TC_Icon), 0, 5, 5, 1);
	mpWindow->SetContainer(pMain);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CLabel> CWatchWindow::MakeLabel(const char* szText, EThemeColour eColour)
{
	Ptr<CLabel>		pLabel;

	pLabel = OTMalloc<CLabel>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(eColour)), szText);
	pLabel->SetAlignment(CSH_Left, CSV_Center);
	return pLabel;
}


//////////////////////////////////////////////////////////////////////////
//
// Under their headings, with the one to begin with selected.
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::AddActs(void)
{
	CChars		szName;
	int32		iGroup;
	int32		iNode;
	int32		iFirst;
	uint8		uiGroup;
	size		uiAct;
	size		ui;

	uiAct = muiAct;
	iFirst = TREE_NO_NODE;
	for (uiGroup = 0; uiGroup < SG_Max; uiGroup++)
	{
		iGroup = mpActs->AddNode(TREE_NO_NODE, GetStageGroupName(uiGroup), NULL, -1);
		for (ui = 0; ui < NumStageActs(); ui++)
		{
			if (GetStageAct(ui).uiGroup == uiGroup)
			{
				szName.Init();
				AppendActName(&szName, ui);
				iNode = mpActs->AddNode(iGroup, szName.Text(), NULL, (int64)ui);
				iFirst = (ui == uiAct) ? iNode : iFirst;
				szName.Kill();
			}
		}
		mpActs->SetExpanded(iGroup, true);
	}
	mcStage.SetAct(uiAct);
	mpActs->SelectNode(iFirst);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::Class(void)
{
	U_Data(CPersonStage, mcStage);
	U_Data(CStagePicture, mcPicture);
	M_Pointer(mpWindow);
	M_Pointer(mpFontColours);
	M_Pointer(mpTheme);
	M_Pointer(mpActs);
	M_Pointer(mpPieces);
	U_Data(SPiecesChoice, msPieces);
	M_Pointer(mpCanvas);
	M_Pointer(mpDraw);
	M_Pointer(mpImage);
	M_Pointer(mpDoing);
	M_Pointer(mpWho);
	M_Pointer(mpNumbers);
	M_Pointer(mpInput);
	M_Pointer(mpInputSource);
	U_Data(CComponentInput, mcComponentInput);
	U_Unknown(CRandom, mcRandom);
	U_Size(muiAct);
	U_Int32(miSize);
	U_Int32(miSpeed);
	U_Int32(miBehind);
	U_Int32(miStopTick);
	U_Int32(miPicks);
	U_Bool(mbStopped);
	U_Bool(mbListed);
	U_Bool(mbValid);
	U_Bool(mbInputs);
	U_Bool(mbExit);
	U_Bool(mbSnapshotExit);
	U_Int32(miSnapshotTicks);
	U_String(mszSnapshot);
}


//////////////////////////////////////////////////////////////////////////
//
// Only this object's own members: the window and the input may already
// be freed.
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::Free(void)
{
	if (mbInputs)
	{
		mcComponentInput.Kill();
	}
	mcPicture.Kill();
	mcStage.Kill();
	mcRandom.Kill();
	mszSnapshot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWatchWindow::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CWatchWindow::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Runs the window until it is closed (if Setup worked), then takes the
// component input out of the window.
//
//////////////////////////////////////////////////////////////////////////
bool CWatchWindow::Run(void)
{
	if (mbValid)
	{
		mpWindow->Show();
	}
	if (mbInputs)
	{
		mpWindow->SetComponentInput(NULL);
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::Tick(Ptr<CWindow> pWindow, int64 iMilliseconds)
{
	int32	iTick;
	int32	iMost;

	if (!mbListed)
	{
		mpActs->ShowRow(mpActs->GetSelected());		//Nothing had its place until the window was shown.
		mbListed = true;
	}
	if (!mbStopped)
	{
		iTick = GetTickMilliseconds();
		iMost = Greater(WATCH_MOST_BEHIND, iTick);
		miBehind = (iMilliseconds > iMost - miBehind) ? iMost : miBehind + (int32)iMilliseconds;
		if (miBehind >= iTick)
		{
			for (; miBehind >= iTick; miBehind -= iTick)
			{
				mcStage.Tick();
			}
			Show();
		}
		pWindow->RequestTick((uint32)Greater(1, iTick - miBehind));
	}
	if (miSnapshotTicks >= 0)
	{
		Snapshot(pWindow);
	}
	if (mbExit)
	{
		pWindow->Stop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How long one of the city's ticks takes here.
//
//////////////////////////////////////////////////////////////////////////
int32 CWatchWindow::GetTickMilliseconds(void)
{
	return (miSpeed >= 0) ? (1000 / SIMULATION_TICKS_IN_SECOND) >> miSpeed : (1000 / SIMULATION_TICKS_IN_SECOND) << -miSpeed;
}


//////////////////////////////////////////////////////////////////////////
//
// The smaller the picture, the more times its size it's shown at.
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::SetSize(int32 iSize)
{
	static const int32	aaiSizes[WATCH_SIZES][2] = { { 300, 256 }, { 224, 192 }, { 150, 128 } };

	miSize = iSize;
	mcPicture.SetSize(aaiSizes[iSize][0], aaiSizes[iSize][1]);
	mpImage = CImageColourConverter::ConvertColour(LT_Transient, mcPicture.MakeImage(), mpWindow->GetColourOrder());
	mpDraw->SetCel(OTMalloc<CImageCel>(mpImage));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::SetFloorMoves(bool bMoves)
{
	mcPicture.SetFloorMoves(bMoves);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::Show(void)
{
	mcPicture.Draw(&mcStage);
	mcPicture.CopyTo(mpImage);
	mpCanvas->Invalidate();
	ShowText();
}


//////////////////////////////////////////////////////////////////////////
//
// What they're doing, who they are, and the numbers that their steps come from.
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::ShowText(void)
{
	SStagePerson*	psPerson;
	SPersonShown*	psShown;
	CChars			sz;
	uint32			uiUnits;

	psPerson = mcStage.GetPerson();
	psShown = mcStage.GetShown();
	sz.Init();
	AppendActName(&sz, muiAct);
	sz.Append(mcStage.GetAct()->uiKind == AK_Task ? ", " : "");
	mcStage.AppendStep(&sz);
	mpDoing->SetText(sz.Text());

	sz.Clear();
	sz.Append("Number ")->Append(psPerson->uiPerson)->Append(", ")->Append(gaszAges[psPerson->eAge])->Append((psPerson->eAge == AG_Child) ? "" : (psPerson->bWoman ? " woman" : " man"));
	sz.Append(", in ")->Append((psPerson->bGiven && (mcStage.GetDressed() == psPerson->eDress)) ? "what's been chosen for them" : (((mcStage.GetDressed() == PDR_Bare) && (psPerson->eDress == PDR_Bare)) ? "nothing" : gaszDresses[mcStage.GetDressed()]))->Append(", going ")->Append(gaszSides[mcStage.GetSide()])->Append(", at ")->Append(psPerson->iPace)->Append(" of a fine cell's 64 a tick.   ");
	AppendPieces(&sz, mcPicture.GetPaintings(), psShown->psWear);
	mpWho->SetText(sz.Text());

	sz.Clear();
	uiUnits = GetFrameUnits(psShown->ePose);
	if (((psShown->ePose >= PO_Walking) && (psShown->ePose <= PO_RunningForward)) || (psShown->ePose == PO_WalkingBowed))
	{
		sz.Append("Frame ")->Append((int32)(psShown->uiWalked / uiUnits % PERSON_FRAMES) + 1)->Append(" of ")->Append(PERSON_FRAMES);
		sz.Append(", ")->Append((int32)(psShown->uiWalked % uiUnits))->Append(" of its ")->Append(uiUnits)->Append(" walked.   ");
	}
	sz.Append("Tick ")->Append(mcStage.GetTick())->Append((miSpeed < 0) ? ", at 1/" : ", at ")->Append((int32)(1 << abs(miSpeed)))->Append((miSpeed < 0) ? " of the city's speed" : " times the city's speed");
	sz.Append(mbStopped ? ", stopped" : "")->Append(".   ")->Append(mcPicture.IsFloorMoving() ? "The floor moves." : "The floor's still.")->Append("   ")->Append(mcPicture.GetProblems());
	mpNumbers->SetText(sz.Text());
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A heading isn't something to do.
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::ActSelected(void)
{
	int32	iNode;
	int64	iAct;

	iNode = mpActs->GetSelectedNode();
	iAct = (iNode == TREE_NO_NODE) ? -1 : mpActs->GetNodeData(iNode);
	if ((iAct < 0) || ((size)iAct == muiAct))
	{
		return;
	}
	muiAct = (size)iAct;
	mcStage.SetAct(muiAct);
	mcPicture.Restart();
	Show();
}


//////////////////////////////////////////////////////////////////////////
//
// They go on with what they were doing.
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::PieceChosen(void)
{
	SStagePerson	sPerson;

	sPerson = *mpPieces->GetChosen();
	sPerson.iPace = mcStage.GetPerson()->iPace;
	mcStage.SetPerson(&sPerson);
	Show();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::KeyDown(SComponentInputEvent* psEvent)
{
	psEvent->bPass = (psEvent->szName == NULL) || !(Key(psEvent->szName) || PersonKey(psEvent->szName));
	if (!psEvent->bPass)
	{
		Show();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False if it does nothing to how they're seen.
//
//////////////////////////////////////////////////////////////////////////
bool CWatchWindow::Key(const char* szName)
{
	if (StringCompare(szName, "Space") == 0)
	{
		mbStopped = !mbStopped;
		miBehind = 0;
	}
	else if (StringCompare(szName, ".") == 0)
	{
		mbStopped = true;
		mcStage.Tick();
	}
	else if (StringCompare(szName, ",") == 0)
	{
		mbStopped = true;
		mcStage.TickBack();
	}
	else if ((StringCompare(szName, "=") == 0) || (StringCompare(szName, "Numpad +") == 0))
	{
		miSpeed = Lesser(miSpeed + 1, WATCH_FASTEST);
	}
	else if ((StringCompare(szName, "-") == 0) || (StringCompare(szName, "Numpad -") == 0))
	{
		miSpeed = Greater(miSpeed - 1, WATCH_SLOWEST);
	}
	else if (StringCompare(szName, "F") == 0)
	{
		SetFloorMoves(!mcPicture.IsFloorMoving());
	}
	else if (StringCompare(szName, "C") == 0)
	{
		mcPicture.SetStandsOut(!mcPicture.IsStandingOut());
	}
	else if (StringCompare(szName, "Z") == 0)
	{
		SetSize((miSize + 1) % WATCH_SIZES);
	}
	else if (StringCompare(szName, "R") == 0)
	{
		mcStage.Restart();
		mcPicture.Restart();
	}
	else if (StringCompare(szName, "T") == 0)
	{
		mcStage.SetSide((uint8)((mcStage.GetSide() + 1) & (CS_Max - 1)));
	}
	else
	{
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// False if it does nothing to who they are.  The next person's the next on the panel's list, if there's one, and whoever's
// changed in another way isn't from it.
//
//////////////////////////////////////////////////////////////////////////
bool CWatchWindow::PersonKey(const char* szName)
{
	SStagePerson	sPerson;

	sPerson = *mcStage.GetPerson();
	if (mpPieces->IsChoosing() && ((StringCompare(szName, "N") == 0) || (StringCompare(szName, "B") == 0)))
	{
		mpPieces->Step((StringCompare(szName, "N") == 0) ? 1 : -1);
		return true;
	}
	if (mpPieces->IsChoosing() && (StringCompare(szName, "P") == 0))
	{
		mpPieces->Pick(&mcRandom);
		return true;
	}
	if (StringCompare(szName, "P") == 0)
	{
		PickAnyone(&mcRandom, &sPerson);
	}
	else if (StringCompare(szName, "N") == 0)
	{
		sPerson.uiPerson++;
		sPerson.bGiven = false;
	}
	else if (StringCompare(szName, "B") == 0)
	{
		sPerson.uiPerson -= (sPerson.uiPerson == 0) ? 0 : 1;
		sPerson.bGiven = false;
	}
	else if (StringCompare(szName, "A") == 0)
	{
		sPerson.eAge = (EPersonAge)((sPerson.eAge + 1) % AG_Max);
		sPerson.bGiven = false;
		mpPieces->ChooseAnyone();
	}
	else if (StringCompare(szName, "X") == 0)
	{
		sPerson.bWoman = !sPerson.bWoman;
		sPerson.bGiven = false;
		mpPieces->ChooseAnyone();
	}
	else if (StringCompare(szName, "D") == 0)
	{
		sPerson.eDress = (EPersonDress)((sPerson.eDress + 1) % PDR_Num);
		sPerson.eDress = (sPerson.eDress == PDR_Bare) ? PDR_Bed : sPerson.eDress;
		sPerson.bGiven = false;
		mpPieces->ChooseAnyone();
	}
	else if (StringCompare(szName, "[") == 0)
	{
		sPerson.iPace = Greater(sPerson.iPace - 1, PACE_SLOWEST);
	}
	else if (StringCompare(szName, "]") == 0)
	{
		sPerson.iPace = Lesser(sPerson.iPace + 1, PACE_FASTEST);
	}
	else
	{
		return false;
	}
	if (!mpPieces->IsChoosing() && (sPerson.eDress == PDR_Bare))
	{
		sPerson.eDress = PDR_Street;		//Only the panel has them with nothing on.
	}
	mcStage.SetPerson(&sPerson);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CWatchWindow::Snapshot(Ptr<CWindow> pWindow)
{
	CFileUtil		cFileUtil;

	if (miSnapshotTicks == 0)
	{
		cFileUtil.TouchDir(mszSnapshot.Text(), true);
		SavePNG(pWindow->GetCanvas()->ReadPixels(), mszSnapshot.Text());
		mbExit = mbExit || mbSnapshotExit;
	}
	miSnapshotTicks--;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void InitWatchWindowGlobals(void)
{
	gcLogger.Init();
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillWatchWindowGlobals(void)
{
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	gcLogger.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The root holds the window while it runs on the host's window factory
// and input.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: SiberCity's window's: each app is rooted while it runs, and they share no base.
bool RunWatchWindow(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, int argc, char* argv[])
{
	Ptr<CWatchWindow>	pWindow;
	bool				bResult;

	//Validating every object each time one changes is too slow for the text's glyphs.  They are validated once at the end.
	gcObjects.DisableValidation();

	pWindow = OTMalloc<CWatchWindow>();
	ORoot()->Add(pWindow);
	bResult = pWindow->Setup(pcNativeFactory, pcNativeInput, argc, argv);
	bResult = bResult && pWindow->Run();
	ORoot()->Remove(pWindow);
	pWindow = NULL;

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	return bResult;
}

