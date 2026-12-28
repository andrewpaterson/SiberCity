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


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreePanel::Init(Ptr<CWindow> pWindow, SDialogLook* psLook, STreeDrawing* psDrawing)
{
	static const char*	aszTurns[] = { "1", "2", "3", "4", "All, side by side" };
	int32				i;

	PreInit();
	mcChanged.Init();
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
	mpScale = AddNumber(psLook, "Scale", TREE_PANEL_MOST_SCALE, psDrawing->iScale);
	mpRays = AddNumber(psLook, "Rays", TREE_MOST_RAYS, psDrawing->iRays);

	mpTree = OTMalloc<CMeshTree>();
	mpForm->AddDivider("Growth");
	mpRows = OTMalloc<CModifierParameterRows>(mpForm, psLook->pcTheme);
	mpRows->Add(mpTree);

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
	M_Pointer(mpTree);
	M_Pointer(mpRows);
	U_Unknown(CComponentEvent<CTreePanel>, mcChanged);
}


void CTreePanel::Free(void) { mcChanged.Kill(); }
Ptr<CForm> CTreePanel::GetForm(void) const { return mpForm; }
CComponentEvent<CTreePanel>* CTreePanel::GetChangeEvent(void) { return &mcChanged; }
void CTreePanel::Changed(void) { mcChanged.Call(this); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CNumberField> CTreePanel::AddNumber(SDialogLook* psLook, const char* szName, int32 iMost, int32 iValue)
{
	Ptr<CNumberField>	pNumber;

	pNumber = OTMalloc<CNumberField>(mpForm->GetWindow(), psLook->pcTheme, szName, (float64)iValue);
	pNumber->SetWhole(true);
	pNumber->SetRange(1.0, iMost);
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
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreePanel::UseKind(void)
{
	STreeSettings	sSettings;

	sSettings.Init(GetTreeKind(mpKind->GetSelected()));
	sSettings.GiveTo(&mpTree);
	mpRows->ShowValues();
	Changed();
}
