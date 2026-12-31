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
#include "BaseLib/StringHelper.h"
#include "StandardLib/Objects.h"
#include "ProceduralLib/MeshPlant.h"
#include "ProceduralLib/MeshTree.h"
#include "ProceduralLib/PlantKinds.h"
#include "ProceduralLib/TreeSpecies.h"
#include "TreeBarks.h"
#include "TreeKinds.h"


#define CITY_TREE_KINDS		15
#define TREE_KIND_TURNED	0.7f	//How far a dying species' leaves are turned to straw.
#define CHERRY_PETAL	{{226, 142, 176}, {188, 92, 132}, 0.2f}, {134, 92, 84}


//The leaves' colours are those of PaintCity's gasTreeKinds.
static const STreeColours	gasCityColours[CITY_TREE_KINDS] =
{
	{{{62, 104, 74}, {120, 146, 106}, 0.3f}, {132, 104, 58}, CHERRY_PETAL},
	{{{66, 112, 86}, {126, 150, 116}, 0.35f}, {140, 122, 62}, CHERRY_PETAL},
	{{{88, 122, 78}, {142, 162, 114}, 0.25f}, {136, 118, 66}, CHERRY_PETAL},
	{{{40, 84, 74}, {74, 70, 50}, 0.15f}, {122, 78, 52}, CHERRY_PETAL},
	{{{104, 138, 82}, {158, 176, 118}, 0.3f}, {158, 132, 62}, CHERRY_PETAL},
	{{{54, 88, 62}, {116, 138, 92}, 0.35f}, {120, 84, 50}, CHERRY_PETAL},
	{{{206, 166, 66}, {226, 196, 112}, 0.3f}, {142, 108, 52}, CHERRY_PETAL},
	{{{104, 126, 62}, {150, 150, 96}, 0.4f}, {134, 92, 84}, CHERRY_PETAL},
	{{{92, 132, 64}, {150, 170, 100}, 0.2f}, {138, 116, 84}, {{138, 108, 196}, {110, 80, 170}, 0.3f}, {138, 116, 84}},
	{{{92, 134, 52}, {150, 172, 96}, 0.35f}, {138, 116, 84}, CHERRY_PETAL},
	{{{112, 142, 66}, {160, 176, 106}, 0.2f}, {138, 116, 84}, CHERRY_PETAL},
	{{{72, 112, 58}, {118, 144, 88}, 0.15f}, {138, 116, 84}, CHERRY_PETAL},
	{{{44, 84, 32}, {108, 136, 70}, 0.4f}, {138, 116, 84}, CHERRY_PETAL},
	{{{58, 88, 38}, {130, 122, 74}, 0.35f}, {138, 116, 84}, CHERRY_PETAL},
	{{{62, 92, 44}, {122, 140, 82}, 0.3f}, {138, 116, 84}, CHERRY_PETAL},
};


//The city's own are first, and how high and wide they are is PaintCity's too.  The others are as large as their pictures have room for, so they aren't to one
//scale.
static const STreeKind		gasTreeKinds[] =
{
	{"plane",			"Plane",				TKG_Tree,	30, 2, 20.5f, 7.4f, &gasCityColours[0]},
	{"poplar",			"Poplar",				TKG_Tree,	16, 1, 21.5f, 3.4f, &gasCityColours[1]},
	{"willow",			"Willow",				TKG_Tree,	22, 2, 17.5f, 7.4f, &gasCityColours[2]},
	{"pine",				"Pine",					TKG_Tree,	30, 1, 21.8f, 5.4f, &gasCityColours[3]},
	{"birch",			"Birch",				TKG_Tree,	22, 1, 20.5f, 5.4f, &gasCityColours[4]},
	{"oak",				"Oak",					TKG_Tree,	28, 1, 17.0f, 7.6f, &gasCityColours[5]},
	{"ginkgo",			"Ginkgo",				TKG_Tree,	24, 2, 20.0f, 5.4f, &gasCityColours[6]},
	{"cherry",			"Cherry",				TKG_Tree,	22, 2, 15.5f, 7.2f, &gasCityColours[7]},
	{"jacaranda",		"Jacaranda",			TKG_Tree,	22, 1, 16.5f, 7.6f, &gasCityColours[8]},
	{"white-stinkwood",	"White stinkwood",		TKG_Tree,	16, 8, 15.0f, 7.6f, &gasCityColours[9]},
	{"hook-thorn",		"Common hook-thorn",	TKG_Tree,	22, 8, 11.5f, 7.6f, &gasCityColours[10]},
	{"canary-pine",		"Canary Island pine",	TKG_Tree,	26, 1, 21.8f, 4.4f, &gasCityColours[11]},
	{"sweet-viburnum",	"Sweet viburnum",		TKG_Tree,	10, 7, 8.0f, 6.4f, &gasCityColours[12]},
	{"lilly-pilly",		"Magenta lilly pilly",	TKG_Tree,	12, 2, 12.0f, 5.6f, &gasCityColours[13]},
	{"bay",				"Bay laurel",			TKG_Tree,	11, 1, 10.5f, 5.8f, &gasCityColours[14]},
	{"fir",				"Fir",					TKG_Tree,	23, 1, 21.8f, 7.0f, NULL},
	{"box",				"Box",					TKG_Tree,	10, 2, 8.0f, 7.4f, NULL},
	{"baobab",			"Baobab",				TKG_Tree,	18, 3, 21.0f, 7.6f, NULL},
	{"sequoia",			"Giant sequoia",		TKG_Tree,	32, 6, 21.8f, 7.6f, NULL},
	{"japanese-maple",	"Japanese maple",		TKG_Tree,	20, 1, 14.0f, 7.6f, NULL},
	{"sugar-maple",		"Sugar maple",			TKG_Tree,	22, 1, 21.0f, 7.6f, NULL},
	{"umbrella-thorn",	"Umbrella thorn",		TKG_Tree,	23, 3, 16.0f, 7.6f, NULL},
	{"dragon-tree",		"Dragon's blood tree",	TKG_Tree,	21, 3, 17.0f, 7.6f, NULL},
	{"cypress",			"Italian cypress",		TKG_Tree,	26, 1, 21.8f, 7.6f, NULL},
	{"stone-pine",		"Stone pine",			TKG_Tree,	23, 4, 20.0f, 7.6f, NULL},
	{"spruce",			"Norway spruce",		TKG_Tree,	12, 2, 21.8f, 7.6f, NULL},
	{"beech",			"European beech",		TKG_Tree,	24, 1, 21.0f, 7.6f, NULL},
	{"horse-chestnut",	"Horse chestnut",		TKG_Tree,	22, 1, 21.0f, 7.6f, NULL},
	{"olive",			"Olive",				TKG_Tree,	22, 1, 14.0f, 7.6f, NULL},
	{"flame-tree",		"Flame tree",			TKG_Tree,	12, 1, 15.0f, 7.6f, NULL},
	{"monkey-puzzle",	"Monkey puzzle",		TKG_Tree,	11, 4, 21.8f, 7.6f, NULL},
	{"red-gum",			"River red gum",		TKG_Tree,	24, 1, 21.0f, 7.6f, NULL},
	{"magnolia",			"Saucer magnolia",		TKG_Tree,	18, 2, 15.0f, 7.6f, NULL},
	{"cedar",			"Cedar of Lebanon",		TKG_Tree,	22, 1, 21.0f, 7.6f, NULL},
	{"aspen",			"Quaking aspen",		TKG_Tree,	31, 1, 21.8f, 7.6f, NULL},
	{"joshua-tree",		"Joshua tree",			TKG_Tree,	19, 6, 16.0f, 7.6f, NULL},
	{"quiver-tree",		"Quiver tree",			TKG_Tree,	22, 1, 17.0f, 7.6f, NULL},
	{"coconut-palm",		"Coconut palm",			TKG_Plant,	0, 1, 21.0f, 7.6f, NULL},
	{"date-palm",		"Date palm",			TKG_Plant,	0, 1, 20.0f, 7.6f, NULL},
	{"rhododendron",		"Rhododendron",			TKG_Tree,	10, 1, 10.0f, 7.6f, NULL},
	{"bougainvillea",	"Bougainvillea",		TKG_Tree,	10, 1, 11.0f, 7.6f, NULL},
	{"lilac",			"Lilac",				TKG_Tree,	10, 1, 14.0f, 7.6f, NULL},
	{"gorse",			"Gorse",				TKG_Tree,	9, 1, 9.0f, 7.6f, NULL},
	{"hibiscus",			"Hibiscus",				TKG_Tree,	9, 1, 12.0f, 7.6f, NULL},
	{"lavender",			"Lavender",				TKG_Plant,	0, 1, 11.0f, 7.4f, NULL},
	{"hydrangea",		"Hydrangea",			TKG_Plant,	0, 4, 11.0f, 7.4f, NULL},
	{"rose",				"Rose",					TKG_Plant,	0, 2, 13.0f, 7.0f, NULL},
	{"protea",			"King protea",			TKG_Plant,	0, 1, 13.0f, 7.2f, NULL},
	{"pampas-grass",		"Pampas grass",			TKG_Plant,	0, 5, 17.0f, 7.4f, NULL},
	{"bamboo",			"Moso bamboo",			TKG_Plant,	0, 2, 21.8f, 7.4f, NULL},
	{"wheat",			"Wheat",				TKG_Plant,	0, 1, 15.0f, 6.6f, NULL},
	{"fountain-grass",	"Fountain grass",		TKG_Plant,	0, 1, 11.0f, 7.4f, NULL},
	{"papyrus",			"Papyrus",				TKG_Plant,	0, 1, 17.0f, 7.4f, NULL},
	{"reed",				"Reeds",				TKG_Plant,	0, 1, 19.0f, 7.2f, NULL},
	{"blue-fescue",		"Blue fescue",			TKG_Plant,	0, 1, 8.0f, 7.0f, NULL},
	{"maize",			"Maize",				TKG_Plant,	0, 1, 20.0f, 7.0f, NULL},
	{"red-grass",		"Red grass",			TKG_Plant,	0, 1, 15.0f, 7.4f, NULL},
	{"spinifex",			"Spinifex",				TKG_Plant,	0, 1, 10.0f, 7.6f, NULL},
	{"feather-grass",	"Feather grass",		TKG_Plant,	0, 1, 14.0f, 7.4f, NULL},
	{"bluegrass",		"Kentucky bluegrass",	TKG_Plant,	0, 1, 6.0f, 7.6f, NULL},
	{"bermuda-grass",	"Bermuda grass",		TKG_Plant,	0, 1, 9.0f, 7.6f, NULL},
	{"st-augustine",		"St Augustine grass",	TKG_Plant,	0, 1, 7.0f, 7.6f, NULL},
	{"chinese-hackberry",	"Chinese hackberry",	TKG_Tree,	22, 1, 18.0f, 7.6f, NULL},
	{"karee",			"Karee",				TKG_Tree,	22, 1, 15.0f, 7.6f, NULL},
	{"wild-olive",		"Wild olive",			TKG_Tree,	22, 1, 15.0f, 7.6f, NULL},
	{"ankle-thorn",		"Ankle thorn",			TKG_Tree,	22, 1, 19.0f, 7.6f, NULL},
	{"red-ironbark",		"Red ironbark",			TKG_Tree,	26, 1, 21.8f, 7.6f, NULL},
	{"pink-flame-tree",	"Pink flame tree",		TKG_Tree,	24, 1, 21.5f, 7.0f, NULL},
	{"river-bushwillow",	"River bushwillow",		TKG_Tree,	22, 1, 18.0f, 7.6f, NULL},
	{"river-oak",		"River oak",			TKG_Tree,	24, 1, 21.8f, 7.0f, NULL},
	{"sweet-thorn",		"Sweet thorn",			TKG_Tree,	22, 1, 15.0f, 7.6f, NULL},
	{"pin-oak",			"Pin oak",				TKG_Tree,	24, 1, 21.0f, 7.4f, NULL},
	{"fever-tree",		"Fever tree",			TKG_Tree,	22, 3, 20.0f, 7.6f, NULL},
	{"privet",			"Glossy privet",		TKG_Tree,	16, 1, 16.0f, 7.6f, NULL},
	{"barberry",			"Japanese barberry",	TKG_Tree,	10, 2, 7.5f, 7.4f, NULL},
	{"num-num",			"Num-num",				TKG_Tree,	10, 2, 9.0f, 7.4f, NULL},
	{"plumbago",			"Cape plumbago",		TKG_Tree,	9, 5, 10.0f, 7.6f, NULL},
};


static const STreeStage		gasTreeStages[] =
{
	{"lush",	0.0f,	0.0f,	1.0f,	0.0f},
	{"well",	0.1f,	0.0f,	0.9f,	0.0f},
	{"thin",	0.42f,	0.15f,	0.55f,	0.0f},
	{"dying",	0.95f,	0.4f,	0.22f,	0.0f},
	{"dead",	1.0f,	0.65f,	0.0f,	0.35f},
};


static const SSolidShade	gsStraw = {146, 112, 60};


static const SPlantSpecies* GetPlant(ETreeKindGenerator eGenerator, int32 iPlant) { return (eGenerator == TKG_Tree) ? GetTreeSpecies(iPlant) : GetPlantKind(iPlant); }


int32 NumTreeKinds(void) { return (int32)(sizeof(gasTreeKinds) / sizeof(STreeKind)); }
int32 NumCityTreeKinds(void) { return CITY_TREE_KINDS; }
const STreeKind* GetTreeKind(int32 iKind) { return &gasTreeKinds[iKind]; }
int32 NumTreeStages(void) { return (int32)(sizeof(gasTreeStages) / sizeof(STreeStage)); }
const STreeStage* GetTreeStage(int32 iStage) { return &gasTreeStages[iStage]; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 FindTreeKind(const char* szName)
{
	int32	i;

	for (i = 0; i < NumTreeKinds(); i++)
	{
		if (StringCompare(gasTreeKinds[i].szName, szName) == 0)
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 FindTreeStage(const char* szName)
{
	int32	i;

	for (i = 0; i < NumTreeStages(); i++)
	{
		if (StringCompare(gasTreeStages[i].szName, szName) == 0)
		{
			return i;
		}
	}
	return -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 GetTreeKindSpecies(const STreeKind* psKind)
{
	int32	i;

	for (i = 0; StringCompare(GetPlant(psKind->eGenerator, i)->szName, psKind->szSpecies) != 0; i++)
	{
	}
	return i;
}


const SPlantSpecies* GetTreeKindPlant(const STreeKind* psKind) { return GetPlant(psKind->eGenerator, GetTreeKindSpecies(psKind)); }
int32 STreeKind::GetSetting(int32 iTree, int32 iPlant) const { return (eGenerator == TKG_Tree) ? iTree : iPlant; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshGenerator> MakeTreeKindGenerator(const STreeKind* psKind)
{
	if (psKind->eGenerator == TKG_Tree)
	{
		return OTMalloc<CMeshTree>();
	}
	return OTMalloc<CMeshPlant>();
}


//////////////////////////////////////////////////////////////////////////
//
// A species has no colours for when it's dying, so its leaves and petals turn to straw.  One without petals
// has a cherry's, for when it's put in blossom.
//
//////////////////////////////////////////////////////////////////////////
void GetTreeKindColours(const STreeKind* psKind, STreeColours* psDest)
{
	const SPlantSpecies*	psSpecies;

	if (psKind->psColours != NULL)
	{
		*psDest = *psKind->psColours;
		return;
	}
	psSpecies = GetTreeKindPlant(psKind);
	*psDest = gasCityColours[FindTreeKind("cherry")];
	psDest->sLeaf = psSpecies->sLeaf;
	psDest->sSick = BlendShades(&psSpecies->sLeaf.sBlade, &gsStraw, TREE_KIND_TURNED);
	if (psSpecies->psFlower != NULL)
	{
		psDest->sPetal = psSpecies->psFlower->sPetal;
		psDest->sFaded = BlendShades(&psSpecies->psFlower->sPetal.sBlade, &gsStraw, TREE_KIND_TURNED);
	}
}

