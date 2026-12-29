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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "TreePanel.h"


#define TREE_PANEL_HABITAT_WIDTH	270	//What a line of it may take, in pixels.


static const char* gaszTreePanelHabitat[TREE_PANEL_HABITAT] = { "Name", "From", "Climate", "Ground" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreePanel::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, STreeDrawing* psDrawing)
{
	static const char*	aszTurns[] = { "1", "2", "3", "4", "All, side by side" };
	Ptr<CLabel>			pLine;
	int32				i;

	PreInit();
	mcChanged.Init();
	mapHabitat.Init();
	mpTree = NULL;
	mpForm = OTMalloc<CForm>(pWindow, psLook);
	mpForm->SetAlignment(CSH_Stretch, CSV_Top);
	mpKind = mpForm->AddComboBox("Species", NULL, 0, -1);
	for (i = 0; i < NumTreeKinds(); i++)
	{
		mpKind->AddItem(GetTreeKind(i)->szSpecies);
	}
	mpStage = mpForm->AddComboBox("Stage", NULL, 0, -1);
	for (i = 0; i < NumTreeStages(); i++)
	{
		mpStage->AddItem(GetTreeStage(i)->szName);
	}
	mpTurn = mpForm->AddComboBox("Turn", aszTurns, TREE_ALL_TURNS + 1, 0);
	mpKind->Select(0);
	mpStage->Select(0);
	mpScale = AddNumber(psLook, "Scale", 1, TREE_PANEL_MOST_SCALE, psDrawing->iScale);
	mpRays = AddNumber(psLook, "Rays", 1, TREE_MOST_RAYS, psDrawing->iRays);
	mpToScale = AddNumber(psLook, "To scale, %", 0, TREE_MOST_TO_SCALE, psDrawing->iToScale);

	for (i = 0; i < TREE_PANEL_HABITAT; i++)
	{
		pLine = OTMalloc<CLabel>(pWindow, (i == 0) ? psLook->pcTheme->GetFont() : psLook->pcDimFont, "");
		pLine->SetMultiLine(true);
		pLine->SetAlignment(CSH_Left, CSV_Center);
		mapHabitat.Add(pLine);
		mpForm->AddRow(gaszTreePanelHabitat[i], pLine);
	}
	mpGrowth = OTMalloc<CForm>(pWindow, psLook);
	mpGrowth->SetAlignment(CSH_Stretch, CSV_Top);
	mpRows = OTMalloc<CModifierParameterRows>(mpGrowth, psLook->pcTheme);

	mpKind->GetSelectionEvent()->Add(this, &CTreePanel::UseKind);
	mpStage->GetSelectionEvent()->Add(this, &CTreePanel::Changed);
	mpTurn->GetSelectionEvent()->Add(this, &CTreePanel::Changed);
	mpRows->GetChangeEvent()->Add(this, &CTreePanel::Changed);
	UseKind();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreePanel::Class(void)
{
	Transient();
	M_Pointer(mpForm);
	M_Pointer(mpKind);
	M_Pointer(mpStage);
	M_Pointer(mpTurn);
	M_Pointer(mpScale);
	M_Pointer(mpRays);
	M_Pointer(mpToScale);
	M_Pointer(mpGrowth);
	M_Embedded(mapHabitat);
	M_Pointer(mpTree);
	U_Enum(meGenerator);
	M_Pointer(mpRows);
	U_Unknown(CComponentEvent<CTreePanel>, mcChanged);
}


void CTreePanel::Free(void) { mcChanged.Kill(); }
Ptr<CForm> CTreePanel::GetForm(void) const { return mpForm; }
Ptr<CForm> CTreePanel::GetGrowthForm(void) const { return mpGrowth; }
CComponentEvent<CTreePanel>* CTreePanel::GetChangeEvent(void) { return &mcChanged; }
void CTreePanel::Changed(void) { mcChanged.Call(this); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CNumberField> CTreePanel::AddNumber(SDialogLook* psLook, const char* szName, int32 iLeast, int32 iMost, int32 iValue)
{
	Ptr<CNumberField>	pNumber;

	pNumber = OTMalloc<CNumberField>(mpForm->GetWindow(), psLook->pcTheme, szName, (float64)iValue);
	pNumber->SetWhole(true);
	pNumber->SetRange(iLeast, iMost);
	pNumber->SetAlignment(CSH_Stretch, CSV_Center);
	pNumber->GetChangeEvent()->Add(this, &CTreePanel::Changed);
	mpForm->AddRow(NULL, pNumber);
	return pNumber;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreePanel::GetPicture(STreePicture* psDest)
{
	psDest->iKind = mpKind->GetSelected();
	psDest->iStage = mpStage->GetSelected();
	psDest->sSettings.ReadFrom(&mpTree);
	psDest->iTurn = mpTurn->GetSelected();
	psDest->sDrawing.iScale = (int32)mpScale->GetValue();
	psDest->sDrawing.iRays = (int32)mpRays->GetValue();
	psDest->sDrawing.iToScale = (int32)mpToScale->GetValue();
}


//////////////////////////////////////////////////////////////////////////
//
// Breaks a text at its spaces into lines that fit the panel.
//
//////////////////////////////////////////////////////////////////////////
static void BreakLines(char* szText, Ptr<CFont> pFont)
{
	char*	szLine;
	char*	szSpace;
	char*	szEnd;

	szLine = szText;
	szSpace = NULL;
	for (szEnd = szText; *szEnd != 0; szEnd++)
	{
		if ((szSpace != NULL) && ((szEnd[1] == ' ') || (szEnd[1] == 0)) && (pFont->CalculateWidth(szLine, szEnd + 1 - szLine) > TREE_PANEL_HABITAT_WIDTH))
		{
			*szSpace = '\n';
			szLine = szSpace + 1;
			szSpace = NULL;
		}
		if (*szEnd == ' ')
		{
			szSpace = szEnd;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreePanel::ShowHabitat(void)
{
	const SPlantSpecies*	psSpecies;
	const char*				aszLines[TREE_PANEL_HABITAT];
	CChars					szBroken;
	int32					i;

	psSpecies = GetTreeKindPlant(GetTreeKind(mpKind->GetSelected()));
	aszLines[0] = psSpecies->szLatin;
	aszLines[1] = psSpecies->psHabitat->szFrom;
	aszLines[2] = psSpecies->psHabitat->szClimate;
	aszLines[3] = psSpecies->psHabitat->szGround;
	for (i = 0; i < TREE_PANEL_HABITAT; i++)
	{
		szBroken.Init(aszLines[i]);
		BreakLines(szBroken.Text(), mapHabitat.Get(i)->GetFont());
		mapHabitat.Get(i)->SetText(szBroken.Text());
		szBroken.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Another generator has other settings, so the rows are made again.
//
//////////////////////////////////////////////////////////////////////////
void CTreePanel::UseKind(void)
{
	const STreeKind*	psKind;
	STreeSettings		sSettings;

	psKind = GetTreeKind(mpKind->GetSelected());
	if (mpTree.IsNull() || (meGenerator != psKind->eGenerator))
	{
		meGenerator = psKind->eGenerator;
		mpTree = MakeTreeKindGenerator(psKind);
		mpRows->Forget();
		mpGrowth->RemoveAllRows();
		mpGrowth->AddDivider("Growth");
		mpRows->Add(mpTree);
	}
	ShowHabitat();
	sSettings.Init(psKind);
	sSettings.GiveTo(&mpTree);
	mpRows->ShowValues();
	Changed();
}
