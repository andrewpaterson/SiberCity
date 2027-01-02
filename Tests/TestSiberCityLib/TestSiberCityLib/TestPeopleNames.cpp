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
#include "BaseLib/HashOf.h"
#include "BaseLib/HashSetString.h"
#include "BaseLib/IntegerHelper.h"
#include "BaseLib/Logger.h"
#include "SiberCityLib/PeopleNames.h"
#include "SiberCityLib/PeopleTables.h"
#include "TestLib/Assert.h"


#define NAMES_TRIED		15000	//As many people as there are in a city.
#define NAMES_LOGGED	60
#define NAMES_LONGEST	32


//////////////////////////////////////////////////////////////////////////
//
// Half of them are from the world, and a sixth from each of the others.
//
//////////////////////////////////////////////////////////////////////////
static void TestOrigins(void)
{
	int32	aiFrom[NO_Max] = {0, 0, 0, 0};
	uint32	ui;
	int32	i;

	for (ui = 0; ui < NAMES_TRIED; ui++)
	{
		aiFrom[GetNameOrigin(HashMix32(131 + ui))]++;
	}
	AssertTrue((aiFrom[NO_World] > NAMES_TRIED * 47 / 100) && (aiFrom[NO_World] < NAMES_TRIED * 53 / 100));
	for (i = NO_African; i < NO_Max; i++)
	{
		AssertTrue((aiFrom[i] > NAMES_TRIED * 14 / 100) && (aiFrom[i] < NAMES_TRIED * 19 / 100));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever has a name that a man and a woman can both have could be a child, and every child has one of those.
//
//////////////////////////////////////////////////////////////////////////
static void TestNamesSuit(void)
{
	CHashSetString<>	szMen;
	CHashSetString<>	szWomen;
	CHashSetString<>	szChildren;
	size				ui;
	uint32				uiNumber;
	int32				iWrong;

	szMen.Init();
	szWomen.Init();
	szChildren.Init();
	for (uiNumber = 0; uiNumber < NAMES_TRIED; uiNumber++)
	{
		szMen.FindOrAddIndex(GetGivenName(uiNumber, PB_Man));
		szWomen.FindOrAddIndex(GetGivenName(uiNumber, PB_Woman));
		szChildren.FindOrAddIndex(GetGivenName(uiNumber, PB_Child));
	}
	iWrong = 0;
	for (ui = 0; ui < szMen.NumElements(); ui++)
	{
		iWrong += (szWomen.HasKey(szMen.GetKey(ui)) != szChildren.HasKey(szMen.GetKey(ui))) ? 1 : 0;
	}
	for (ui = 0; ui < szChildren.NumElements(); ui++)
	{
		iWrong += (szMen.HasKey(szChildren.GetKey(ui)) && szWomen.HasKey(szChildren.GetKey(ui))) ? 0 : 1;
	}
	AssertInt(0, iWrong);
	AssertTrue(szMen.HasKey("Sipho") && !szWomen.HasKey("Sipho"));
	AssertTrue(szWomen.HasKey("Fatima") && !szMen.HasKey("Fatima"));
	AssertTrue(szChildren.HasKey("Lesedi"));
	AssertString(GetGivenName(77, PB_Child), GetGivenName(77, PB_Max));		//Somebody who died before it was known what they were.
	gcLogger.Info2("Given names: ", IntToString((int32)szMen.NumElements()), " of men, ", IntToString((int32)szWomen.NumElements()), " of women and ", IntToString((int32)szChildren.NumElements()), " of children", NULL);
	szChildren.Kill();
	szWomen.Kill();
	szMen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Few of a city's people have the name of another, were none of them related, and a number's name is always the same.
//
//////////////////////////////////////////////////////////////////////////
static void TestNamesDiffer(void)
{
	CHashSetString<>	szNames;
	CHashSetString<>	szFamilies;
	CChars				szName;
	CChars				szFamily;
	CChars				szAgain;
	uint32				ui;
	int32				iWrong;

	szNames.Init();
	szFamilies.Init();
	iWrong = 0;
	for (ui = 0; ui < NAMES_TRIED; ui++)
	{
		szFamily.Init();
		szAgain.Init();
		AppendFamilyName(&szFamily, HashMix32(137 + ui));
		AppendFamilyName(&szAgain, HashMix32(137 + ui));
		szName.Init(GetGivenName(HashMix32(131 + ui), (uint8)((ui % 2 == 0) ? PB_Man : PB_Woman)));
		szName.Append(" ")->Append(&szFamily);
		iWrong += szFamily.Equals(&szAgain) ? 0 : 1;
		iWrong += ((szFamily.Length() < 2) || (szName.Length() > NAMES_LONGEST) || szName.EndsWith(' ') || szName.Contains("  ")) ? 1 : 0;
		szNames.FindOrAddIndex(szName.Text());
		szFamilies.FindOrAddIndex(szFamily.Text());
		if (ui < NAMES_LOGGED)
		{
			gcLogger.Info2("Name: ", szName.Text(), NULL);
		}
		szName.Kill();
		szAgain.Kill();
		szFamily.Kill();
	}
	AssertInt(0, iWrong);
	AssertTrue(szFamilies.HasKey("Dlamini") && szFamilies.HasKey("Naidoo") && szFamilies.HasKey("van der Merwe") && szFamilies.HasKey("Okafor"));
	AssertTrue(szFamilies.NumElements() > 600);
	AssertTrue(szNames.NumElements() > NAMES_TRIED * 85 / 100);
	gcLogger.Info2(IntToString((int32)szNames.NumElements()), " names of ", IntToString(NAMES_TRIED), " people, and ", IntToString((int32)szFamilies.NumElements()), " family names", NULL);
	szFamilies.Kill();
	szNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPeopleNames(void)
{
	BeginTests();

	TestOrigins();
	TestNamesSuit();
	TestNamesDiffer();

	TestStatistics();
}

