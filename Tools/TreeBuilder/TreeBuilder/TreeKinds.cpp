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
#include "ProceduralLib/TreeSpecies.h"
#include "TreeKinds.h"


#define CITY_TREE_KINDS	8
#define CHERRY_PETAL	{{226, 142, 176}, {188, 92, 132}, 0.2f}, {134, 92, 84}


//High, wide and the leaves' colours are those of PaintCity's gasTreeKinds, and the last two's leaves are their species's.
static const STreeKind		gasTreeKinds[] =
{
	{"plane",	"Plane",	30, 2, 20.5f, 7.4f, {{62, 104, 74}, {120, 146, 106}, 0.3f},	{132, 104, 58}, CHERRY_PETAL},
	{"poplar",	"Poplar",	16, 1, 21.5f, 3.4f, {{66, 112, 86}, {126, 150, 116}, 0.35f},	{140, 122, 62}, CHERRY_PETAL},
	{"willow",	"Willow",	22, 2, 17.5f, 7.4f, {{88, 122, 78}, {142, 162, 114}, 0.25f},	{136, 118, 66}, CHERRY_PETAL},
	{"pine",	"Pine",		20, 4, 21.8f, 5.4f, {{40, 84, 74}, {74, 70, 50}, 0.15f},		{122, 78, 52}, CHERRY_PETAL},
	{"birch",	"Birch",	22, 1, 20.5f, 5.4f, {{104, 138, 82}, {158, 176, 118}, 0.3f},	{158, 132, 62}, CHERRY_PETAL},
	{"oak",		"Oak",		28, 1, 17.0f, 7.6f, {{54, 88, 62}, {116, 138, 92}, 0.35f},	{120, 84, 50}, CHERRY_PETAL},
	{"ginkgo",	"Ginkgo",	24, 2, 20.0f, 5.4f, {{206, 166, 66}, {226, 196, 112}, 0.3f},	{142, 108, 52}, CHERRY_PETAL},
	{"cherry",	"Cherry",	22, 2, 15.5f, 7.2f, {{104, 126, 62}, {150, 150, 96}, 0.4f},	{134, 92, 84}, CHERRY_PETAL},
	{"fir",		"Fir",		20, 1, 21.8f, 7.0f, {{32, 68, 40}, {86, 74, 46}, 0.15f},		{122, 78, 52}, CHERRY_PETAL},
	{"bush",	"Bush",		10, 1, 8.0f, 7.4f, {{58, 104, 44}, {120, 152, 84}, 0.45f},	{120, 84, 50}, CHERRY_PETAL},
};


static const STreeStage		gasTreeStages[] =
{
	{"lush",	0.0f,	0.0f,	1.0f,	0.0f},
	{"well",	0.1f,	0.0f,	0.9f,	0.0f},
	{"thin",	0.42f,	0.15f,	0.55f,	0.0f},
	{"dying",	0.95f,	0.4f,	0.22f,	0.0f},
	{"dead",	1.0f,	0.65f,	0.0f,	0.35f},
};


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

	for (i = 0; StringCompare(GetTreeSpecies(i)->szName, psKind->szSpecies) != 0; i++)
	{
	}
	return i;
}

