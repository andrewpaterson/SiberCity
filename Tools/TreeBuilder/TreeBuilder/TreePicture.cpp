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
#include <stdlib.h>
#include "StandardLib/Objects.h"
#include "TreePicture.h"


#define TREE_NUMBER_LENGTH	32


//////////////////////////////////////////////////////////////////////////
//
// With as few digits as say the same float32, which is all the generator makes of it.
//
//////////////////////////////////////////////////////////////////////////
static void AppendNumber(CChars* pszDest, float64 fValue)
{
	char	szNumber[TREE_NUMBER_LENGTH];
	int		iDigits;

	iDigits = 3;
	do
	{
		snprintf(szNumber, TREE_NUMBER_LENGTH, "%.*g", iDigits, fValue);
		iDigits++;
	}
	while ((iDigits <= 9) && ((float32)strtod(szNumber, NULL) != (float32)fValue));
	pszDest->Append(szNumber);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AppendTreeCommand(CChars* pszDest, STreePicture* psPicture)
{
	Ptr<CMeshGenerator>	pTree;
	STreeSettings		sOwn;
	int32				i;

	pTree = MakeTreeKindGenerator(GetTreeKind(psPicture->iKind));
	sOwn.Init(GetTreeKind(psPicture->iKind));
	pszDest->Append("TreeBuilder --kind ")->Append(GetTreeKind(psPicture->iKind)->szName)->Append(" --stage ")->Append(GetTreeStage(psPicture->iStage)->szName)->Append(" --turn ");
	if (psPicture->iTurn == TREE_ALL_TURNS)
	{
		pszDest->Append("all");
	}
	else
	{
		pszDest->Append(psPicture->iTurn + 1);
	}
	pszDest->Append(" --scale ")->Append(psPicture->sDrawing.iScale)->Append(" --rays ")->Append(psPicture->sDrawing.iRays);
	if (psPicture->sDrawing.iToScale != 0)
	{
		pszDest->Append(" --to-scale ")->Append(psPicture->sDrawing.iToScale);
	}
	for (i = 0; i < pTree->NumParameters(); i++)
	{
		if ((float32)psPicture->sSettings.afValues[i] != (float32)sOwn.afValues[i])
		{
			pszDest->Append(" ");
			AppendSettingOption(pszDest, pTree->GetParameter(i)->szName);
			pszDest->Append(" ");
			AppendNumber(pszDest, psPicture->sSettings.afValues[i]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AppendPictureName(CChars* pszDest, STreePicture* psPicture)
{
	pszDest->Append(GetTreeKind(psPicture->iKind)->szName)->Append(" ")->Append(GetTreeStage(psPicture->iStage)->szName);
	if (psPicture->iTurn != TREE_ALL_TURNS)
	{
		pszDest->Append(" ")->Append(psPicture->iTurn + 1);
	}
	pszDest->Append(".png");
}
