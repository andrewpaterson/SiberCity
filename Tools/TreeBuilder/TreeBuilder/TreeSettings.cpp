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
#include <stdlib.h>
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/MeshPlant.h"
#include "ProceduralLib/MeshTree.h"
#include "TreeSettings.h"


#define TREE_MOST_FACES		1000000.0	//Of leaves, and of blossom: a stage is to have a share of all of them, not of what a smaller limit left.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STreeSettings::Init(const STreeKind* psKind)
{
	Ptr<CMeshGenerator>	pTree;

	pTree = MakeTreeKindGenerator(psKind);
	pTree->UsePreset(GetTreeKindSpecies(psKind));
	if (psKind->eGenerator == PGN_Tree)
	{
		pTree->SetParameterValue(MTS_Age, psKind->iAge);
	}
	pTree->SetParameterValue(psKind->GetSetting(MTS_Seed, MPS_Seed), psKind->iSeed);
	pTree->SetParameterValue(psKind->GetSetting(MTS_LeafFaces, MPS_LeafFaces), TREE_MOST_FACES);
	pTree->SetParameterValue(psKind->GetSetting(MTS_FlowerFaces, MPS_FlowerFaces), TREE_MOST_FACES);
	ReadFrom(&pTree);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STreeSettings::ReadFrom(CMeshGenerator* pcTree)
{
	int32	i;

	memset(afValues, 0, sizeof(afValues));
	for (i = 0; i < pcTree->NumParameters(); i++)
	{
		afValues[i] = pcTree->GetParameterValue(i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STreeSettings::GiveTo(CMeshGenerator* pcTree) const
{
	int32	i;

	for (i = 0; i < pcTree->NumParameters(); i++)
	{
		pcTree->SetParameterValue(i, afValues[i]);
	}
}


bool STreeSettings::Equals(const STreeSettings* psOther) const { return memcmp(afValues, psOther->afValues, sizeof(afValues)) == 0; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AppendSettingOption(CChars* pszDest, const char* szSetting)
{
	char	c;

	pszDest->Append("--");
	for (; *szSetting != 0; szSetting++)
	{
		c = ((*szSetting >= 'A') && (*szSetting <= 'Z')) ? (char)(*szSetting - 'A' + 'a') : *szSetting;
		pszDest->Append((c == ' ') ? '-' : c);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 FindSettingOption(CMeshGenerator* pcTree, const char* szOption)
{
	CChars	szName;
	bool	bFound;
	int32	i;

	for (i = 0; i < pcTree->NumParameters(); i++)
	{
		szName.Init();
		AppendSettingOption(&szName, pcTree->GetParameter(i)->szName);
		bFound = StringCompare(szName.Text(), szOption) == 0;
		szName.Kill();
		if (bFound)
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
// The generator takes any number, so its range is kept to here.
//
//////////////////////////////////////////////////////////////////////////
bool ReadSettingOption(CMeshGenerator* pcTree, int32 iSetting, const char* szValue, float64* pfValue)
{
	const SMeshModifierParameter*	psParameter;
	char*							szEnd;

	psParameter = pcTree->GetParameter(iSetting);
	*pfValue = strtod(szValue, &szEnd);
	if ((szEnd == szValue) || (*szEnd != 0) || !(*pfValue >= psParameter->fMinimum) || !(*pfValue <= psParameter->fMaximum))
	{
		return false;
	}
	return (psParameter->eKind != MMPK_Whole) || (*pfValue == (float64)(int32)*pfValue);
}
