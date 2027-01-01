/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2027 Andrew Paterson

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
#include "BuildingNames.h"
#include "TableRows.h"


#define NAMES_STEP		29		//Lots that are numbered one after the other have names this far apart,
#define ENDINGS_STEP	11		//and endings,
#define NAMES_SEEDED	7919	//from a place in the lists that's the city's.
#define TOWER_STOREYS	12		//Offices that are as high are a tower.


static const char* const	gaszNames[] =
{
	"Marula", "Acacia", "Protea", "Baobab", "Jacaranda", "Milkwood", "Yellowwood", "Karee", "Tamboti", "Aloe", "Syringa", "Camphor",
	"Meridian", "Orbit", "Saturn", "Vector", "Halcyon", "Argus", "Zenith", "Delta", "Polaris", "Vega", "Altair", "Sirius", "Corona", "Mercury",
	"Titan", "Atlas", "Juno", "Ceres", "Kestrel", "Heron", "Ibis", "Falcon", "Lapwing", "Hadeda", "Sunbird", "Weaver", "Granite", "Basalt", "Quartz",
	"Amber", "Onyx", "Cobalt", "Copper", "Silver", "Harbour", "Signal", "Ridge", "Carlisle", "Lantern", "Monarch", "Regent",
};


static const char* const	gaszFlatEndings[] = { "Court", "Heights", "Mansions", "Gardens", "Flats" };
static const char* const	gaszOfficeEndings[] = { "House", "Centre", "Building" };


//What a building is that has a storey to it, by ELotUse.
static const char* const	gaszBuildings[] =
{
	"a vacant lot", "a park", "a car park", "an office building", "a computer bureau", "a hotel", "a shop", "a house", "a school", "a clinic", "a police station", "a factory", "a warehouse", "a power station", "a yard", "a stack of homes",
	"a prison", "the canal", "a railway arch", "a shop under the motorway", "a slip road",
};
static_assert(NUM_ROWS(gaszBuildings) == LU_Max, "A row for each use.");


//////////////////////////////////////////////////////////////////////////
//
// Only the big ones that people live in, stay at or have their offices in.
//
//////////////////////////////////////////////////////////////////////////
bool HasBuildingName(uint8 uiUse, int32 iStoreys)
{
	return ((uiUse == LU_Apartments) || (uiUse == LU_Offices) || (uiUse == LU_Hotel)) && (iStoreys >= NAMED_STOREYS);
}


//////////////////////////////////////////////////////////////////////////
//
// The same for as long as there's the city, as it's from nothing but the city's seed and which lot it is.
//
//////////////////////////////////////////////////////////////////////////
void AppendBuildingName(CChars* pszDest, uint32 uiSeed, uint16 uiLot, uint8 uiUse, int32 iStoreys)
{
	uint32		uiPlace;
	const char*	szName;

	uiPlace = uiSeed % NAMES_SEEDED;
	szName = gaszNames[(uiPlace + (uint32)uiLot * NAMES_STEP) % NUM_ROWS(gaszNames)];
	uiPlace += (uint32)uiLot * ENDINGS_STEP + uiLot / NUM_ROWS(gaszNames);
	switch (uiUse)
	{
	case LU_Hotel:
		pszDest->Append((uiPlace % 2 == 0) ? "the Hotel " : "the ")->Append(szName)->Append((uiPlace % 2 == 0) ? "" : " Hotel");
		break;
	case LU_Offices:
		pszDest->Append(szName)->Append(" ")->Append((iStoreys >= TOWER_STOREYS) ? "Tower" : gaszOfficeEndings[uiPlace % NUM_ROWS(gaszOfficeEndings)]);
		break;
	default:
		pszDest->Append(szName)->Append(" ")->Append(gaszFlatEndings[uiPlace % NUM_ROWS(gaszFlatEndings)]);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "a block of flats" or "a warehouse".
//
//////////////////////////////////////////////////////////////////////////
void AppendBuildingKind(CChars* pszDest, uint8 uiUse, int32 iStoreys)
{
	if ((uiUse == LU_Apartments) && (iStoreys > 2))
	{
		pszDest->Append("a block of flats");
	}
	else if ((uiUse == LU_Shops) && (iStoreys > 2))
	{
		pszDest->Append("a block of shops");
	}
	else
	{
		pszDest->Append(gaszBuildings[uiUse]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Such as "the ground floor", or "the 3rd floor".
//
//////////////////////////////////////////////////////////////////////////
void AppendStorey(CChars* pszDest, int32 iStorey, int32 iStoreys)
{
	static const char* const	aszEndings[] = { "th", "st", "nd", "rd" };
	int32						iOnes;

	if (iStorey <= 0)
	{
		pszDest->Append("the ground floor");
	}
	else if (iStorey == iStoreys - 1)
	{
		pszDest->Append("the top floor");
	}
	else
	{
		iOnes = ((iStorey / 10) % 10 == 1) ? 0 : iStorey % 10;
		pszDest->Append("the ")->Append(iStorey)->Append(aszEndings[(iOnes <= 3) ? iOnes : 0])->Append(" floor");
	}
}

