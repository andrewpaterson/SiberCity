/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "ProceduralLib/TreeSpecies.h"
#include "CityTrees.h"
#include "OpenGround.h"
#include "Props.h"


#define CITY_TREES_ENOUGH	10		//Counted on a kind of ground, for its kinds to be taken from them alone.


//A species there are pictures of, and its props.
struct SCityTree
{
	const char*	szLatin;
	uint16		uiProp;  //The first of its pictures, at its best.  The others' go on from its healths.
	int32		iPictures;  //The smallest first, and then the larger ones of the same trees.
	uint16		uiStreet;  //PR_Max for one with no small picture, for a pavement.
};


static const SCityTree	gasCityTrees[CITY_PICTURED_TREES] =
{
	{"Platanus x hispanica",	PR_PlaneLush,		6,	PR_StreetPlaneLush},
	{"Populus nigra",			PR_PoplarLush,		3,	PR_Max},
	{"Salix babylonica",		PR_WillowLush,		3,	PR_Max},
	{"Pinus sylvestris",		PR_PineLush,		3,	PR_Max},
	{"Betula pendula",			PR_BirchLush,		6,	PR_Max},
	{"Quercus robur",			PR_OakLush,			6,	PR_Max},
	{"Ginkgo biloba",			PR_GinkgoLush,		3,	PR_StreetGinkgoLush},
	{"Prunus serrulata",		PR_CherryLush,		3,	PR_StreetCherryLush},
	{"Jacaranda mimosifolia",	PR_JacarandaLush,	3,	PR_StreetJacarandaLush},
	{"Celtis africana",			PR_StinkwoodLush,	3,	PR_StreetStinkwoodLush},
	{"Senegalia caffra",		PR_HookThornLush,	3,	PR_StreetHookThornLush},
	{"Pinus canariensis",		PR_CanaryPineLush,	3,	PR_Max},
	{"Viburnum odoratissimum",	PR_ViburnumLush,	3,	PR_Max},
	{"Syzygium paniculatum",	PR_LillyPillyLush,	3,	PR_Max},
	{"Laurus nobilis",			PR_LaurelLush,		3,	PR_Max},
	{"Celtis sinensis",			PR_HackberryLush,	3,	PR_StreetHackberryLush},
	{"Searsia lancea",			PR_KareeLush,		3,	PR_StreetKareeLush},
};


//////////////////////////////////////////////////////////////////////////
//
// NULL for one there's no picture of.
//
//////////////////////////////////////////////////////////////////////////
static const SCityTree* FindCityTree(int32 iSpecies)
{
	int32	i;

	for (i = 0; i < CITY_PICTURED_TREES; i++)
	{
		if (StringCompare(gasCityTrees[i].szLatin, GetTreeSpecies(iSpecies)->szLatin) == 0)
		{
			return &gasCityTrees[i];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTrees::Init(int32 iPlace)
{
	int32	i;

	for (i = 0; i < PGR_NumGrounds; i++)
	{
		Gather(iPlace, (EPlantGround)i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityTrees::Kill(void)
{
	memset(maiNumTrees, 0, sizeof(maiNumTrees));
}


//////////////////////////////////////////////////////////////////////////
//
// Those of a ground, or of every ground if too few of what was counted on
// it have a picture: one ginkgo and one cherry in all the gardens don't make
// half of a city's gardens cherries.  A pavement's need a small picture.
//
//////////////////////////////////////////////////////////////////////////
void CCityTrees::Gather(int32 iPlace, EPlantGround eGround)
{
	const SCityTree*	psTree;
	SPlaceTree			sTree;
	int32				iCounted;
	int32				iSpecies;
	int32				iPass;
	int32				i;

	iCounted = 0;
	for (iPass = 0; (iPass < 2) && (iCounted < CITY_TREES_ENOUGH); iPass++)
	{
		iCounted = 0;
		maiNumTrees[eGround] = 0;
		for (iSpecies = 0; iSpecies < NumTreeSpecies(); iSpecies++)
		{
			psTree = FindCityTree(iSpecies);
			if ((psTree == NULL) || ((eGround == PGR_Street) && (psTree->uiStreet == PR_Max)))
			{
				continue;
			}
			sTree.iSpecies = iSpecies;
			sTree.iCounted = 0;
			for (i = 0; i < PGR_NumGrounds; i++)
			{
				sTree.iCounted += ((iPass == 1) || (i == eGround)) ? CountPlaceSpecies(iPlace, (EPlantGround)i, GetTreeSpecies(iSpecies)->szLatin) : 0;
			}
			if (sTree.iCounted > 0)
			{
				maasTrees[eGround][maiNumTrees[eGround]] = sTree;
				maiNumTrees[eGround]++;
				iCounted += sTree.iCounted;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A ground with none of its own has every ground's, so either all have some
// or the pavements alone may have none.
//
//////////////////////////////////////////////////////////////////////////
bool CCityTrees::HasPlace(void) { return (maiNumTrees[PGR_Street] > 0) && (maiNumTrees[PGR_Park] > 0); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static uint16 GetPicture(const SCityTree* psTree, uint32 uiWhich)
{
	return (uint16)(psTree->uiProp + (uiWhich % psTree->iPictures) * PH_Max * TREE_PROPS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityTrees::Pick(EPlantGround eGround, uint32 uiChance, uint32 uiWhich)
{
	return GetPicture(FindCityTree(PickPlaceTree(maasTrees[eGround], maiNumTrees[eGround], uiChance)), uiWhich);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 CCityTrees::PickStreet(uint16 uiProp, uint32 uiChance)
{
	if (HasPlace() && IsStreetTree(uiProp))
	{
		return FindCityTree(PickPlaceTree(maasTrees[PGR_Street], maiNumTrees[PGR_Street], uiChance))->uiStreet;
	}
	return uiProp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 GetTreePicture(uint16 uiProp, uint32 uiWhich)
{
	int32	i;

	for (i = 0; i < CITY_PICTURED_TREES; i++)
	{
		if (gasCityTrees[i].uiProp == uiProp)
		{
			return GetPicture(&gasCityTrees[i], uiWhich);
		}
	}
	return uiProp;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsStreetTree(uint16 uiProp)
{
	int32	i;

	for (i = 0; i < CITY_PICTURED_TREES; i++)
	{
		if ((uiProp != PR_Max) && (gasCityTrees[i].uiStreet == uiProp))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Vacant ground is let grow, as a reserve is.  What's round a building is
// its garden.
//
//////////////////////////////////////////////////////////////////////////
EPlantGround GetTreeGround(ELotUse eUse)
{
	if (eUse == LU_Park)
	{
		return PGR_Park;
	}
	return (eUse == LU_Vacant) ? PGR_Reserve : PGR_Garden;
}

