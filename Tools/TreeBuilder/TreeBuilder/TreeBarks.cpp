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
#include "ProceduralLib/TreeSpecies.h"
#include "TreeBarks.h"


#define TREE_BARK_SEED		7
#define TREE_CENTRE_SEED	5


static const SSolidShade	gsDeadBark = {92, 86, 78};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SSolidShade BlendShades(const SSolidShade* psFrom, const SSolidShade* psTo, float32 fShare)
{
	SSolidShade	sShade;

	sShade.uiRed = (uint8)(psFrom->uiRed + (psTo->uiRed - psFrom->uiRed) * fShare + 0.5f);
	sShade.uiGreen = (uint8)(psFrom->uiGreen + (psTo->uiGreen - psFrom->uiGreen) * fShare + 0.5f);
	sShade.uiBlue = (uint8)(psFrom->uiBlue + (psTo->uiBlue - psFrom->uiBlue) * fShare + 0.5f);
	return sShade;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> MakeTreeBark(const STreeKind* psKind, float32 fGrey)
{
	SSolidBark	sBark;

	sBark = GetTreeSpecies(GetTreeKindSpecies(psKind))->sStem;
	sBark.sPlate = BlendShades(&sBark.sPlate, &gsDeadBark, fGrey);
	sBark.sFurrow = BlendShades(&sBark.sFurrow, &gsDeadBark, fGrey * 0.5f);
	return MakeSolidBark(LT_Transient, &sBark, TREE_BARK_SEED);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> MakeTreeFlowerCentre(const STreeKind* psKind)
{
	const SPlantFlower*	psFlower;
	int32				i;

	psFlower = GetTreeSpecies(GetTreeKindSpecies(psKind))->psFlower;
	for (i = 0; psFlower == NULL; i++)
	{
		psFlower = GetTreeSpecies(i)->psFlower;
	}
	return MakeSolidBark(LT_Transient, &psFlower->sCentre, TREE_CENTRE_SEED);
}
