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
#ifndef __TREE_PANEL_H__
#define __TREE_PANEL_H__
#include "StandardLib/Array.h"
#include "SceneViewLib/ModifierParameterRows.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/ComponentEvent.h"
#include "WindowLib/Form.h"
#include "WindowLib/Label.h"
#include "WindowLib/NumberField.h"
#include "TreePicture.h"


#define TREE_PANEL_HABITAT		4	//Its Latin name, where it's from, the climate and the ground.
#define TREE_PANEL_MOST_SCALE	8	//More than that of all of the turns is too much to look at.


//What picture of a tree there's to be: its kind, its stage and how it's seen, and under them every setting that ProceduralLib grows it from.  Its
//change event is called when any of it's changed.
//
//Choosing a kind puts all of the settings back to that kind's own.
class CTreePanel : public CObject
{
CONSTRUCTABLE(CTreePanel);
DESTRUCTABLE(CTreePanel);
protected:
	Ptr<CForm>						mpForm;
	Ptr<CComboBox>					mpKind;
	Ptr<CComboBox>					mpStage;
	Ptr<CComboBox>					mpTurn;
	Ptr<CNumberField>				mpScale;
	Ptr<CNumberField>				mpRays;
	Ptr<CNumberField>				mpToScale;
	Ptr<CForm>						mpGrowth;	//Its settings, which another generator has others of.
	CArray<CLabel>					mapHabitat;	//TREE_PANEL_HABITAT of them.
	Ptr<CMeshGenerator>				mpTree;		//What the settings are kept in.  It's never grown.
	ETreeKindGenerator				meGenerator;	//Which it is.
	Ptr<CModifierParameterRows>		mpRows;
	CComponentEvent<CTreePanel>		mcChanged;

public:
	void							Init(Ptr<CWindow> pWindow, SDialogLook* psLook, STreeDrawing* psDrawing);
	void							Class(void) override;
	void							Free(void) override;

	Ptr<CForm>						GetForm(void) const;
	Ptr<CForm>						GetGrowthForm(void) const;	//To be put under it.
	void							GetPicture(STreePicture* psDest);
	void							UseKind(void);		//All of its settings are its kind's own again.
	CComponentEvent<CTreePanel>*	GetChangeEvent(void);

	void							Changed(void);

protected:
	void							ShowHabitat(void);
	Ptr<CNumberField>				AddNumber(SDialogLook* psLook, const char* szName, int32 iLeast, int32 iMost, int32 iValue);
};


#endif // __TREE_PANEL_H__
