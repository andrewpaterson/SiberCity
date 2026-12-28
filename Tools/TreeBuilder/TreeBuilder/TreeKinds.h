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
#ifndef __TREE_KINDS_H__
#define __TREE_KINDS_H__
#include "ProceduralLib/PlantSpecies.h"


//A kind of the city's trees: which of ProceduralLib's species it is (CMeshTree's presets), which is its shape and its bark, and what's the city's about it:
//how old it is, the room it has, and its leaves' colours.
struct STreeKind
{
	const char*			szName;
	const char*			szSpecies;
	int32				iAge;
	int32				iSeed;		//One that's a good example of it.
	float32				fHigh;		//In fine cells, and how far out it goes from its middle, as PaintCity's gasTreeKinds has them.
	float32				fWide;
	SSolidLeaf			sLeaf;
	SSolidShade			sSick;		//Its leaves when it's dying.
	SSolidLeaf			sPetal;		//The cherry's, for one that only has blossom if it's told to.
	SSolidShade			sFaded;		//Its petals when it's dying.
};


//How a tree's doing, as PaintCity's ETreeStage: the same one losing its leaves, so that a dying oak is still an oak.
struct STreeStage
{
	const char*	szName;
	float32		fSick;		//How far its leaves have turned,
	float32		fGrey;		//and its bark.
	float32		fKeep;		//The share of its leaves it still has.
	float32		fBroken;	//The chance that each of its branches has broken off.
};


int32					NumTreeKinds(void);
int32					NumCityTreeKinds(void);	//The first of them are the city's.  The others are the rest of ProceduralLib's species.
const STreeKind*		GetTreeKind(int32 iKind);
int32					FindTreeKind(const char* szName);	//-1 if there's none of that name.
int32					GetTreeKindSpecies(const STreeKind* psKind);	//Its number, as GetTreeSpecies has it.

int32					NumTreeStages(void);
const STreeStage*		GetTreeStage(int32 iStage);
int32					FindTreeStage(const char* szName);	//-1 if there's none of that name.


#endif // __TREE_KINDS_H__
