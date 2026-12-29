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
#include <string.h>
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "PiecesPanel.h"


#define PIECES_NAME_WIDTH	60
#define PIECES_ROW_GAP		6
#define PIECES_GAP			8


static const char* const	gaszBuilds[PB_Max] = { "Man", "Woman", "Child" };
static const char* const	gaszPieceAges[AG_Max] = { "child", "teen", "grown", "old" };
static const char* const	gaszPieceDresses[PDR_Num] = { "for the street", "for work", "for the office or school", "for the police", "for a hospital", "for home", "for washing", "in nothing", "for bed", "for a prisoner", "for a warder", "for a street medic", "for mourning", "for an enforcer" };


//////////////////////////////////////////////////////////////////////////
//
// PP_Max if it isn't a piece's.
//
//////////////////////////////////////////////////////////////////////////
EPaintingPart GetPieceOfRow(int32 iRow)
{
	switch (iRow)
	{
	case PIR_Head:	return PP_Head;
	case PIR_Top:	return PP_Top;
	case PIR_Legs:	return PP_Legs;
	case PIR_Pack:	return PP_Pack;
	default:		return PP_Max;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether anybody of a build has been painted as a type.
//
//////////////////////////////////////////////////////////////////////////
bool HasPieces(EBodyType eType, uint8 uiBuild)
{
	uint8	ui;

	for (ui = 0; ui < PERSON_PAINTINGS; ui++)
	{
		if (IsPieceOf(ui, eType, uiBuild, PP_Top))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontColours> pFont, CPersonPaintings* pcPaintings)
{
	Ptr<CScrollPane>	pScroll;
	int32				i;

	PreInit();

	CGridContainer::Init(pWindow);
	mpcPaintings = pcPaintings;
	mcChosen.Init();
	msChoice.Init();
	masPeople.Init();
	memset(&msChosen, 0, sizeof(SStagePerson));
	memset(maauiItems, 0, sizeof(maauiItems));
	mbFilling = false;

	for (i = 0; i < PIR_Max; i++)
	{
		AddRow(i, pTheme, pFont->GetFont(pTheme->GetColour(TC_Text)), (i == PIR_Type) ? "Type" : ((i == PIR_Build) ? "Build" : ""));
	}
	for (i = 0; i < BT_Max; i++)
	{
		mapCombos[PIR_Type]->AddItem(GetBodyTypeName((EBodyType)i));
	}
	mapCombos[PIR_Type]->GetSelectionEvent()->Add(this, &CPiecesPanel::TypeSelected);
	mapCombos[PIR_Build]->GetSelectionEvent()->Add(this, &CPiecesPanel::BuildSelected);
	for (i = PIR_Head; i < PIR_Max; i++)
	{
		mapCombos[i]->GetSelectionEvent()->Add(this, &CPiecesPanel::PieceSelected);
	}

	mpFound = OTMalloc<CLabel>(pWindow, pFont->GetFont(pTheme->GetColour(TC_BrightText)), "");
	mpFound->SetAlignment(CSH_Left, CSV_Center);
	mpPeople = OTMalloc<CTreeContainer>(pWindow, pTheme);
	mpPeople->GetSelectionEvent()->Add(this, &CPiecesPanel::PersonSelected);
	mpPeople->SetAlignment(CSH_Stretch, CSV_Top);
	pScroll = OTMalloc<CScrollPane>(pWindow, pTheme);
	pScroll->SetContent(mpPeople);
	pScroll->SetPolicy(SBO_Horizontal, SPP_Never);
	pScroll->SetAlignment(CSH_Stretch, CSV_Stretch);

	AddComponent(mapRows[PIR_Type], 0, PIR_Type, 1, 1, 1, 0);
	AddGap(0, PIR_Max, 0, PIECES_GAP);
	AddComponent(mpFound, 0, PIR_Max + 1, 1, 1, 1, 0);
	AddGap(0, PIR_Max + 2, 0, PIECES_GAP);
	AddComponent(pScroll, 0, PIR_Max + 3, 1, 1, 1, 1);
	ShowFound();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// A drop down and its name, which are only on the panel while Arrange has them there.
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::AddRow(int32 iRow, Ptr<CWindowTheme> pTheme, Ptr<CFont> pFont, const char* szName)
{
	mapNames[iRow] = OTMalloc<CLabel>(mpWindow, pFont, szName);
	mapNames[iRow]->SetDesiredSize(PIECES_NAME_WIDTH, -1);
	mapNames[iRow]->SetAlignment(CSH_Left, CSV_Center);
	mapCombos[iRow] = OTMalloc<CComboBox>(mpWindow, pTheme);
	mapCombos[iRow]->SetAlignment(CSH_Stretch, CSV_Center);
	mapRows[iRow] = OTMalloc<CGridContainer>(mpWindow);
	mapRows[iRow]->SetInsets(0, 0, PIECES_ROW_GAP, 0);
	mapRows[iRow]->SetAlignment(CSH_Stretch, CSV_Center);
	mapRows[iRow]->AddComponent(mapNames[iRow], 0, 0);
	mapRows[iRow]->AddComponent(mapCombos[iRow], 1, 0, 1, 1, 1, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::Class(void)
{
	int32	i;

	CGridContainer::Class();
	U_Pointer(mpcPaintings);
	for (i = 0; i < PIR_Max; i++)
	{
		M_Pointer(mapRows[i]);
		M_Pointer(mapNames[i]);
		M_Pointer(mapCombos[i]);
	}
	M_Pointer(mpFound);
	M_Pointer(mpPeople);
	U_Unknown(CComponentEvent<CPiecesPanel>, mcChosen);
	U_Unknown(SPiecesChoice, msChoice);
	U_Unknown(CArrayTemplate<SStagePerson>, masPeople);
	U_Unknown(SStagePerson, msChosen);
	for (i = 0; i < PIR_Max; i++)
	{
		U_Unknown(uint8[PERSON_PAINTINGS + 2], maauiItems[i]);
	}
	U_Bool(mbFilling);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::Free(void)
{
	masPeople.Kill();
	mcChosen.Kill();
	CGridContainer::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CComponentEvent<CPiecesPanel>* CPiecesPanel::GetChosenEvent(void) { return &mcChosen; }
const SStagePerson* CPiecesPanel::GetChosen(void) { return &msChosen; }
bool CPiecesPanel::IsChoosing(void) { return msChoice.eType != BT_Any; }


//////////////////////////////////////////////////////////////////////////
//
// A piece that isn't one of the type's is any.  The event's called.
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::Choose(const SPiecesChoice* psChoice)
{
	msChoice = *psChoice;
	mapCombos[PIR_Type]->Select(msChoice.eType);
	Arrange();
	FillPeople();
}


//////////////////////////////////////////////////////////////////////////
//
// For when they're somebody who isn't from the list.  The event isn't called.
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::ChooseAnyone(void)
{
	if (IsChoosing())
	{
		msChoice.Init();
		mapCombos[PIR_Type]->Select(BT_Any);
		Arrange();
		FillPeople();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's iBy further down the list.
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::Step(int32 iBy)
{
	int32	iNode;

	iNode = mpPeople->GetSelectedNode() + iBy;
	if ((iNode >= 0) && (iNode < mpPeople->NumNodes()))
	{
		mpPeople->SelectNode(iNode);
		mpPeople->ShowRow(mpPeople->GetSelected());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Any other one on the list.
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::Pick(CRandom* pcRandom)
{
	int32	iPeople;

	iPeople = mpPeople->NumNodes();
	if (iPeople > 1)
	{
		mpPeople->SelectNode((mpPeople->GetSelectedNode() + pcRandom->Next(1, iPeople - 1)) % iPeople);
		mpPeople->ShowRow(mpPeople->GetSelected());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Has only the drop downs that the type needs, with only what it can have in each.
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::Arrange(void)
{
	EPaintingPart	ePart;
	int32			i;

	for (i = PIR_Build; i < PIR_Max; i++)
	{
		RemoveComponent(mapRows[i]);
	}
	if (!IsChoosing())
	{
		return;
	}
	FillBuilds();
	AddComponent(mapRows[PIR_Build], 0, PIR_Build, 1, 1, 1, 0);
	for (i = PIR_Head; i < PIR_Max; i++)
	{
		ePart = GetPieceOfRow(i);
		FillPieces(i);
		if (GetPieceName(msChoice.eType, ePart) != NULL)
		{
			mapNames[i]->SetText(GetPieceName(msChoice.eType, ePart));
			AddComponent(mapRows[i], 0, i, 1, 1, 1, 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Only those that somebody's been painted as the type in.  The one that's chosen stays if it can.
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::FillBuilds(void)
{
	Ptr<CComboBox>	pCombo;
	int32			iSelect;
	int32			iItem;
	uint8			ui;

	pCombo = mapCombos[PIR_Build];
	pCombo->RemoveAllItems();
	iSelect = 0;
	for (ui = 0; ui < PB_Max; ui++)
	{
		if (HasPieces(msChoice.eType, ui))
		{
			iItem = (int32)pCombo->AddItem(gaszBuilds[ui]);
			maauiItems[PIR_Build][iItem] = ui;
			iSelect = (ui == msChoice.uiBuild) ? iItem : iSelect;
		}
	}
	pCombo->Select(iSelect);
	msChoice.uiBuild = maauiItems[PIR_Build][iSelect];
}


//////////////////////////////////////////////////////////////////////////
//
// Any, no pack, and everyone's that the type can have.  The one that's chosen stays if it can.
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::FillPieces(int32 iRow)
{
	Ptr<CComboBox>	pCombo;
	EPaintingPart	ePart;
	CChars			szItem;
	int32			iSelect;
	int32			iItem;
	uint8			ui;

	pCombo = mapCombos[iRow];
	ePart = GetPieceOfRow(iRow);
	pCombo->RemoveAllItems();
	iItem = (int32)pCombo->AddItem("Any");
	maauiItems[iRow][iItem] = PIECE_ANY;
	if ((ePart == PP_Pack) && (GetPieceName(msChoice.eType, ePart) != NULL))
	{
		iItem = (int32)pCombo->AddItem("None");
		maauiItems[iRow][iItem] = PAINTING_NONE;
	}
	for (ui = 0; ui < PERSON_PAINTINGS; ui++)
	{
		if (IsPieceOf(ui, msChoice.eType, msChoice.uiBuild, ePart))
		{
			szItem.Init();
			AppendPiece(&szItem, ui, msChoice.eType, ePart);
			iItem = (int32)pCombo->AddItem(szItem.Text());
			maauiItems[iRow][iItem] = ui;
			szItem.Kill();
		}
	}
	iSelect = 0;
	for (iItem = 0; iItem < (int32)pCombo->NumItems(); iItem++)
	{
		iSelect = (maauiItems[iRow][iItem] == msChoice.auiPieces[ePart]) ? iItem : iSelect;
	}
	pCombo->Select(iSelect);
	msChoice.auiPieces[ePart] = maauiItems[iRow][iSelect];
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone who's what's chosen, with the first of them selected, or else somebody made for it.
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::FillPeople(void)
{
	SStagePerson*	psPerson;
	CChars			sz;
	size			ui;

	mbFilling = true;
	mpPeople->RemoveAllNodes();
	masPeople.ReInit();
	if (IsChoosing())
	{
		FindPeopleOf(mpcPaintings, &msChoice, &masPeople);
	}
	sz.Init();
	for (ui = 0; ui < masPeople.NumElements(); ui++)
	{
		psPerson = masPeople.Get(ui);
		sz.Clear();
		sz.Append("Number ")->Append(psPerson->uiPerson)->Append(", ")->Append(gaszPieceAges[psPerson->eAge])->Append(", dressed ")->Append(gaszPieceDresses[psPerson->eDress]);
		mpPeople->AddNode(TREE_NO_NODE, sz.Text(), NULL, (int64)ui);
	}
	sz.Kill();
	mpPeople->UpdateRows();
	if (masPeople.NumElements() != 0)
	{
		mpPeople->SelectNode(0);
		mpPeople->ShowRow(0);
	}
	mbFilling = false;
	ShowFound();
}


//////////////////////////////////////////////////////////////////////////
//
// How many there are, and the first of them chosen.
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::ShowFound(void)
{
	CChars	sz;
	size	uiPeople;

	uiPeople = masPeople.NumElements();
	if (!IsChoosing())
	{
		mpFound->SetText("Choose a type to see who's drawn as it.");
		return;
	}
	if (uiPeople == 0)
	{
		if (!MakePersonOf(mpcPaintings, &msChoice, &msChosen))
		{
			mpFound->SetText("The city can't draw this.");
			return;
		}
	}
	else
	{
		msChosen = *masPeople.Get(0);
	}
	sz.Init();
	sz.Append((int32)uiPeople)->Append(" found in ")->Append(PIECES_NUMBERS)->Append(" numbers at each age")->Append((uiPeople == 0) ? ".  Made up:" : ":");
	mpFound->SetText(sz.Text());
	sz.Kill();
	mcChosen.Call(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::TypeSelected(void)
{
	msChoice.eType = (EBodyType)mapCombos[PIR_Type]->GetSelected();
	Arrange();
	FillPeople();
}


//////////////////////////////////////////////////////////////////////////
//
// No two builds have a piece the same.
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::BuildSelected(void)
{
	int32	i;

	msChoice.uiBuild = maauiItems[PIR_Build][mapCombos[PIR_Build]->GetSelected()];
	for (i = PIR_Head; i < PIR_Max; i++)
	{
		FillPieces(i);
	}
	FillPeople();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::PieceSelected(void)
{
	int32	i;

	for (i = PIR_Head; i < PIR_Max; i++)
	{
		msChoice.auiPieces[GetPieceOfRow(i)] = maauiItems[i][mapCombos[i]->GetSelected()];
	}
	FillPeople();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPiecesPanel::PersonSelected(void)
{
	int32	iNode;

	iNode = mpPeople->GetSelectedNode();
	if (!mbFilling && (iNode != TREE_NO_NODE))
	{
		msChosen = *masPeople.Get((size)mpPeople->GetNodeData(iNode));
		mcChosen.Call(this);
	}
}

