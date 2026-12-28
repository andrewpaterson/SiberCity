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


//Which of ProceduralLib's generators makes a kind.
enum ETreeKindGenerator
{
	TKG_Tree,		//CMeshTree, and its species is one of TreeSpecies's.
	TKG_Plant,		//CMeshPlant, for a palm, a grass and the like, and it's one of PlantKinds's.
	TKG_Max,
};


//What colour a kind's leaves and petals are, and when it's dying.
struct STreeColours
{
	SSolidLeaf	sLeaf;
	SSolidShade	sSick;
	SSolidLeaf	sPetal;		//The cherry's, for one that only has blossom if it's told to.
	SSolidShade	sFaded;
};


//A kind of tree, bush or grass: which of ProceduralLib's species it is, which is its shape, its bark, its habitat and mostly its colours, how old it is and the
//room it has.  The city's own have their leaves' colours from PaintCity.
struct STreeKind
{
	const char*			szName;
	const char*			szSpecies;
	ETreeKindGenerator	eGenerator;
	int32				iAge;		//0 for a plant that isn't grown.
	int32				iSeed;		//One that's a good example of it.
	float32				fHigh;		//In fine cells, and how far out it goes from its middle, as PaintCity's gasTreeKinds has them.
	float32				fWide;
	const STreeColours*	psColours;	//NULL for its species's.

	int32	GetSetting(int32 iTree, int32 iPlant) const;	//Which of the two is its generator's.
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
int32					NumCityTreeKinds(void);	//The first of them are the city's.  The others are ProceduralLib's species.
const STreeKind*		GetTreeKind(int32 iKind);
int32					FindTreeKind(const char* szName);	//-1 if there's none of that name.
int32					GetTreeKindSpecies(const STreeKind* psKind);	//Its number, among its generator's presets.
const SPlantSpecies*	GetTreeKindPlant(const STreeKind* psKind);
Ptr<CMeshGenerator>		MakeTreeKindGenerator(const STreeKind* psKind);	//With its own settings yet to be given.
void					GetTreeKindColours(const STreeKind* psKind, STreeColours* psDest);

int32					NumTreeStages(void);
const STreeStage*		GetTreeStage(int32 iStage);
int32					FindTreeStage(const char* szName);	//-1 if there's none of that name.


#endif // __TREE_KINDS_H__
