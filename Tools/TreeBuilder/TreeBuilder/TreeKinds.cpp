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
#include "ProceduralLib/PlantSpecies.h"
#include "TreeBarks.h"
#include "TreeKinds.h"


#define CITY_TREE_KINDS		17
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
	{{{58, 100, 44}, {124, 150, 82}, 0.35f}, {138, 116, 84}, CHERRY_PETAL},
	{{{82, 108, 50}, {134, 150, 86}, 0.25f}, {138, 116, 84}, CHERRY_PETAL},
};


//The city's own are first, and how high and wide they are is PaintCity's too.  The others are as large as their pictures have room for, so they aren't to one
//scale.
static const STreeKind		gasTreeKinds[] =
{
	{"plane",			"Plane",				PGN_Tree,	30, 2, 20.5f, 7.4f, &gasCityColours[0], 0.0f},
	{"poplar",			"Poplar",				PGN_Tree,	16, 1, 21.5f, 3.4f, &gasCityColours[1], 0.0f},
	{"willow",			"Willow",				PGN_Tree,	22, 2, 17.5f, 7.4f, &gasCityColours[2], 0.0f},
	{"pine",				"Pine",					PGN_Tree,	30, 1, 21.8f, 5.4f, &gasCityColours[3], 0.0f},
	{"birch",			"Birch",				PGN_Tree,	22, 1, 20.5f, 5.4f, &gasCityColours[4], 0.0f},
	{"oak",				"Oak",					PGN_Tree,	28, 1, 17.0f, 7.6f, &gasCityColours[5], 0.0f},
	{"ginkgo",			"Ginkgo",				PGN_Tree,	24, 2, 20.0f, 5.4f, &gasCityColours[6], 0.0f},
	{"cherry",			"Cherry",				PGN_Tree,	22, 2, 15.5f, 7.2f, &gasCityColours[7], 0.0f},
	{"jacaranda",		"Jacaranda",			PGN_Tree,	22, 1, 16.5f, 7.6f, &gasCityColours[8], 0.0f},
	{"white-stinkwood",	"White stinkwood",		PGN_Tree,	16, 8, 15.0f, 7.6f, &gasCityColours[9], 0.0f},
	{"hook-thorn",		"Common hook-thorn",	PGN_Tree,	22, 8, 11.5f, 7.6f, &gasCityColours[10], 0.0f},
	{"canary-pine",		"Canary Island pine",	PGN_Tree,	26, 1, 21.8f, 4.4f, &gasCityColours[11], 0.0f},
	{"sweet-viburnum",	"Sweet viburnum",		PGN_Tree,	10, 7, 8.0f, 6.4f, &gasCityColours[12], 0.0f},
	{"lilly-pilly",		"Magenta lilly pilly",	PGN_Tree,	12, 2, 12.0f, 5.6f, &gasCityColours[13], 0.0f},
	{"bay",				"Bay laurel",			PGN_Tree,	11, 1, 10.5f, 5.8f, &gasCityColours[14], 0.0f},
	{"chinese-hackberry",	"Chinese hackberry",	PGN_Tree,	22, 1, 16.5f, 7.6f, &gasCityColours[15], 0.0f},
	{"karee",			"Karee",				PGN_Tree,	22, 1, 12.5f, 7.6f, &gasCityColours[16], 0.0f},
	{"fir",				"Fir",					PGN_Tree,	23, 1, 21.8f, 7.0f, NULL, 0.0f},
	{"box",				"Box",					PGN_Tree,	10, 2, 8.0f, 7.4f, NULL, 0.0f},
	{"baobab",			"Baobab",				PGN_Tree,	18, 3, 21.0f, 7.6f, NULL, 0.0f},
	{"sequoia",			"Giant sequoia",		PGN_Tree,	32, 6, 21.8f, 7.6f, NULL, 0.0f},
	{"japanese-maple",	"Japanese maple",		PGN_Tree,	20, 1, 14.0f, 7.6f, NULL, 0.0f},
	{"sugar-maple",		"Sugar maple",			PGN_Tree,	22, 1, 21.0f, 7.6f, NULL, 0.0f},
	{"umbrella-thorn",	"Umbrella thorn",		PGN_Tree,	23, 3, 16.0f, 7.6f, NULL, 0.0f},
	{"dragon-tree",		"Dragon's blood tree",	PGN_Tree,	21, 3, 17.0f, 7.6f, NULL, 0.0f},
	{"cypress",			"Italian cypress",		PGN_Tree,	26, 1, 21.8f, 7.6f, NULL, 0.0f},
	{"stone-pine",		"Stone pine",			PGN_Tree,	23, 4, 20.0f, 7.6f, NULL, 0.0f},
	{"spruce",			"Norway spruce",		PGN_Tree,	12, 2, 21.8f, 7.6f, NULL, 0.0f},
	{"beech",			"European beech",		PGN_Tree,	24, 1, 21.0f, 7.6f, NULL, 0.0f},
	{"horse-chestnut",	"Horse chestnut",		PGN_Tree,	22, 1, 21.0f, 7.6f, NULL, 0.0f},
	{"olive",			"Olive",				PGN_Tree,	22, 1, 14.0f, 7.6f, NULL, 0.0f},
	{"flame-tree",		"Flame tree",			PGN_Tree,	12, 1, 15.0f, 7.6f, NULL, 0.0f},
	{"monkey-puzzle",	"Monkey puzzle",		PGN_Tree,	11, 4, 21.8f, 7.6f, NULL, 0.0f},
	{"red-gum",			"River red gum",		PGN_Tree,	24, 1, 21.0f, 7.6f, NULL, 0.0f},
	{"magnolia",			"Saucer magnolia",		PGN_Tree,	18, 2, 15.0f, 7.6f, NULL, 0.0f},
	{"cedar",			"Cedar of Lebanon",		PGN_Tree,	22, 1, 21.0f, 7.6f, NULL, 0.0f},
	{"aspen",			"Quaking aspen",		PGN_Tree,	31, 1, 21.8f, 7.6f, NULL, 0.0f},
	{"joshua-tree",		"Joshua tree",			PGN_Tree,	19, 6, 16.0f, 7.6f, NULL, 0.0f},
	{"quiver-tree",		"Quiver tree",			PGN_Tree,	22, 1, 17.0f, 7.6f, NULL, 0.0f},
	{"coconut-palm",		"Coconut palm",			PGN_Plant,	0, 1, 21.0f, 7.6f, NULL, 0.0f},
	{"date-palm",		"Date palm",			PGN_Plant,	0, 1, 20.0f, 7.6f, NULL, 0.0f},
	{"rhododendron",		"Rhododendron",			PGN_Tree,	10, 1, 10.0f, 7.6f, NULL, 0.0f},
	{"bougainvillea",	"Bougainvillea",		PGN_Tree,	10, 1, 11.0f, 7.6f, NULL, 0.0f},
	{"lilac",			"Lilac",				PGN_Tree,	10, 1, 14.0f, 7.6f, NULL, 0.0f},
	{"gorse",			"Gorse",				PGN_Tree,	9, 1, 9.0f, 7.6f, NULL, 0.0f},
	{"hibiscus",			"Hibiscus",				PGN_Tree,	9, 1, 12.0f, 7.6f, NULL, 0.7f},
	{"lavender",			"Lavender",				PGN_Plant,	0, 1, 11.0f, 7.4f, NULL, 0.0f},
	{"hydrangea",		"Hydrangea",			PGN_Plant,	0, 4, 11.0f, 7.4f, NULL, 0.0f},
	{"rose",				"Rose",					PGN_Plant,	0, 2, 13.0f, 7.0f, NULL, 0.0f},
	{"protea",			"King protea",			PGN_Plant,	0, 1, 13.0f, 7.2f, NULL, 0.0f},
	{"pampas-grass",		"Pampas grass",			PGN_Plant,	0, 5, 17.0f, 7.4f, NULL, 0.0f},
	{"bamboo",			"Moso bamboo",			PGN_Plant,	0, 2, 21.8f, 7.4f, NULL, 0.0f},
	{"wheat",			"Wheat",				PGN_Plant,	0, 1, 15.0f, 6.6f, NULL, 0.0f},
	{"fountain-grass",	"Fountain grass",		PGN_Plant,	0, 1, 11.0f, 7.4f, NULL, 0.0f},
	{"papyrus",			"Papyrus",				PGN_Plant,	0, 1, 17.0f, 7.4f, NULL, 0.0f},
	{"reed",				"Reeds",				PGN_Plant,	0, 1, 19.0f, 7.2f, NULL, 0.0f},
	{"blue-fescue",		"Blue fescue",			PGN_Plant,	0, 1, 8.0f, 7.0f, NULL, 0.0f},
	{"maize",			"Maize",				PGN_Plant,	0, 1, 20.0f, 7.0f, NULL, 0.0f},
	{"red-grass",		"Red grass",			PGN_Plant,	0, 1, 15.0f, 7.4f, NULL, 0.0f},
	{"spinifex",			"Spinifex",				PGN_Plant,	0, 1, 10.0f, 7.6f, NULL, 0.0f},
	{"feather-grass",	"Feather grass",		PGN_Plant,	0, 1, 14.0f, 7.4f, NULL, 0.0f},
	{"bluegrass",		"Kentucky bluegrass",	PGN_Plant,	0, 1, 6.0f, 7.6f, NULL, 0.0f},
	{"bermuda-grass",	"Bermuda grass",		PGN_Plant,	0, 1, 9.0f, 7.6f, NULL, 0.0f},
	{"st-augustine",		"St Augustine grass",	PGN_Plant,	0, 1, 7.0f, 7.6f, NULL, 0.0f},
	{"rubber-plant",		"Rubber plant",			PGN_Plant,	0, 1, 12.0f, 7.0f, NULL, 0.0f},
	{"boston-fern",		"Boston fern",			PGN_Plant,	0, 1, 8.0f, 7.4f, NULL, 0.0f},
	{"wild-olive",		"Wild olive",			PGN_Tree,	22, 1, 15.0f, 7.6f, NULL, 0.0f},
	{"ankle-thorn",		"Ankle thorn",			PGN_Tree,	22, 1, 19.0f, 7.6f, NULL, 0.0f},
	{"red-ironbark",		"Red ironbark",			PGN_Tree,	26, 1, 21.8f, 7.6f, NULL, 0.0f},
	{"pink-flame-tree",	"Pink flame tree",		PGN_Tree,	24, 1, 21.5f, 7.0f, NULL, 0.0f},
	{"river-bushwillow",	"River bushwillow",		PGN_Tree,	22, 1, 18.0f, 7.6f, NULL, 0.0f},
	{"river-oak",		"River oak",			PGN_Tree,	24, 1, 21.8f, 7.0f, NULL, 0.0f},
	{"sweet-thorn",		"Sweet thorn",			PGN_Tree,	22, 1, 15.0f, 7.6f, NULL, 0.0f},
	{"pin-oak",			"Pin oak",				PGN_Tree,	24, 1, 21.0f, 7.4f, NULL, 0.0f},
	{"fever-tree",		"Fever tree",			PGN_Tree,	22, 3, 20.0f, 7.6f, NULL, 0.0f},
	{"privet",			"Glossy privet",		PGN_Tree,	16, 1, 16.0f, 7.6f, NULL, 1.8f},
	{"barberry",			"Japanese barberry",	PGN_Tree,	10, 2, 7.5f, 7.4f, NULL, 1.2f},
	{"num-num",			"Num-num",				PGN_Tree,	10, 2, 9.0f, 7.4f, NULL, 0.0f},
	{"plumbago",			"Cape plumbago",		PGN_Tree,	9, 5, 10.0f, 7.6f, NULL, 0.0f},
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


int32 GetTreeKindSpecies(const STreeKind* psKind) { return FindPlantSpecies(psKind->eGenerator, psKind->szSpecies); }
const SPlantSpecies* GetTreeKindPlant(const STreeKind* psKind) { return GetPlantSpecies(psKind->eGenerator, GetTreeKindSpecies(psKind)); }
int32 STreeKind::GetSetting(int32 iTree, int32 iPlant) const { return (eGenerator == PGN_Tree) ? iTree : iPlant; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMeshGenerator> MakeTreeKindGenerator(const STreeKind* psKind)
{
	if (psKind->eGenerator == PGN_Tree)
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

