/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestSiberCityLib

Codaphela TestSiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestSiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestSiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "SiberCityLib/FinePattern.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
// The table is in the enumeration's order, and each kind has words of its
// own and a class.
//
//////////////////////////////////////////////////////////////////////////
void TestFineKindTable(void)
{
	int32	i;
	int32	j;

	for (i = 0; i < FK_Max; i++)
	{
		AssertInt(i, gasFineKinds[i].eKind);
		AssertTrue(gasFineKinds[i].eClass < FC_Max);
		AssertBool(i == FK_Air, gasFineKinds[i].eClass == FC_Air);
		for (j = 0; j < i; j++)
		{
			if (StringCompare(gasFineKinds[i].szWords, gasFineKinds[j].szWords) == 0)
			{
				AssertString("", gasFineKinds[i].szWords);
			}
		}
	}
	AssertInt(16, FC_Max);
	AssertInt(FK_Air, GetFineKind(FK_Max)->eKind);
	AssertTrue(IsFineKindSolid(FK_Brick));
	AssertFalse(IsFineKindSolid(FK_Water));
	AssertString("machine", GetFineClassName(GetFineKind(FK_Keyboard)->eClass));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestFinePatternTurn(void)
{
	SFinePattern	sNorth;
	SFinePattern	sEast;
	SFinePattern	sTurned;
	SFinePattern	sAgain;
	uint8			uiTurn;
	int32			i;

	//A kerb along the north with a pole near its west end.
	ClearPattern(&sNorth);
	FillPattern(&sNorth, 0, 0, 1, 8, 1, 2, FK_ConcreteKerb);
	sNorth.auiKinds[GetFineIndex(2, 1, 5)] = FK_Pole;
	AssertInt(FK_ConcreteKerb, sNorth.auiKinds[GetFineIndex(7, 0, 1)]);
	AssertInt(FK_Air, sNorth.auiKinds[GetFineIndex(7, 1, 1)]);

	TurnPattern(&sTurned, &sNorth, 1);
	AssertInt(FK_ConcreteKerb, sTurned.auiKinds[GetFineIndex(7, 0, 1)]);
	AssertInt(FK_ConcreteKerb, sTurned.auiKinds[GetFineIndex(7, 7, 1)]);
	AssertInt(FK_Pole, sTurned.auiKinds[GetFineIndex(6, 2, 5)]);

	//Made by its side it comes to the same.
	ClearPattern(&sEast);
	FillSide(&sEast, CS_East, 0, 8, 0, 1, 1, 2, FK_ConcreteKerb);
	FillSide(&sEast, CS_East, 2, 3, 1, 2, 5, 6, FK_Pole);
	AssertMemory(&sEast, &sTurned, sizeof(SFinePattern));

	for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
	{
		TurnPattern(&sTurned, &sNorth, uiTurn);
		for (i = 0; i < PATTERN_CELLS; i++)
		{
			if (sTurned.auiKinds[i] != GetTurnedKind(&sNorth, uiTurn, i & 7, (i >> 3) & 7, i >> 6))
			{
				AssertInt(-1, i);
			}
		}
		TurnPattern(&sAgain, &sTurned, (4 - uiTurn) & 3);
		AssertMemory(&sNorth, &sAgain, sizeof(SFinePattern));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestPatternTable(void)
{
	CPatternTable	cTable;
	SFinePattern	sPattern;
	STurnedPattern	sFound;
	int32			iSide;

	cTable.Init();
	AssertSize(1, cTable.NumPatterns());
	AssertTrue(IsPatternEmpty(cTable.Get(PATTERN_AIR)));

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		ClearPattern(&sPattern);
		FillSide(&sPattern, (ECitySide)iSide, 0, 8, 0, 1, 1, 2, FK_ConcreteKerb);
		sFound = cTable.Add(&sPattern);
		AssertInt(1, sFound.uiPattern);
		AssertInt(iSide, sFound.uiTurn);
	}

	//The same whichever way it's turned.
	ClearPattern(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 1, FK_Asphalt);
	AssertFalse(cTable.Find(&sPattern, &sFound));
	sFound = cTable.Add(&sPattern);
	AssertInt(2, sFound.uiPattern);
	AssertInt(0, sFound.uiTurn);
	sFound = cTable.Add(&sPattern);
	AssertInt(2, sFound.uiPattern);
	AssertInt(0, sFound.uiTurn);

	ClearPattern(&sPattern);
	sFound = cTable.Add(&sPattern);
	AssertInt(PATTERN_AIR, sFound.uiPattern);
	AssertSize(3, cTable.NumPatterns());
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A picture's name is of what's seen: the same for a pattern that looks
// the same turned, another for another turn, slope or kind.  The numbers
// are those of finished pictures' files, so they never change.
//
//////////////////////////////////////////////////////////////////////////
void TestPictureHash(void)
{
	SFinePattern	sPattern;
	uint64			uiHash;

	ClearPattern(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 1, FK_Asphalt);
	uiHash = GetPictureHash(&sPattern, 0, 0);
	AssertTrue(uiHash == GetPictureHash(&sPattern, 3, 0));
	AssertTrue(uiHash != GetPictureHash(&sPattern, 0, 1));

	FillSide(&sPattern, CS_North, 0, 8, 0, 1, 0, 1, FK_Gutter);
	AssertTrue(uiHash != GetPictureHash(&sPattern, 0, 0));
	AssertTrue(GetPictureHash(&sPattern, 0, 0) != GetPictureHash(&sPattern, 1, 0));
	AssertLongLongIntHex((int64)0xc8ff60dc7123a5dfull, (int64)uiHash);
}


//////////////////////////////////////////////////////////////////////////
//
// One that leans is another pattern than the same that doesn't, or that
// leans another way, and is the one that's found only by how it leans.
//
//////////////////////////////////////////////////////////////////////////
void TestLeaningPatterns(void)
{
	CPatternTable	cTable;
	SFinePattern	sPattern;
	STurnedPattern	sLevel;
	STurnedPattern	sLeans;
	STurnedPattern	sOther;

	cTable.Init();
	ClearPattern(&sPattern);
	FillPattern(&sPattern, 0, 0, 0, 8, 8, 3, FK_Concrete);
	sLeans = cTable.AddLeaning(&sPattern, SLOPE_NORTH_WEST | SLOPE_NORTH_EAST | LEAN_OVER);
	sLevel = cTable.Add(&sPattern);
	sOther = cTable.AddLeaning(&sPattern, SLOPE_NORTH_WEST | SLOPE_NORTH_EAST | LEAN_DOWN);
	AssertTrue(sLeans.uiPattern != sLevel.uiPattern);
	AssertTrue(sLeans.uiPattern != sOther.uiPattern);
	AssertInt(sLeans.uiPattern, cTable.AddLeaning(&sPattern, SLOPE_NORTH_WEST | SLOPE_NORTH_EAST | LEAN_OVER).uiPattern);
	AssertInt(sLevel.uiPattern, cTable.Add(&sPattern).uiPattern);
	AssertInt(SLOPE_NORTH_WEST | SLOPE_NORTH_EAST | LEAN_OVER, cTable.GetLean(sLeans.uiPattern));
	AssertInt(SLOPE_FLAT, cTable.GetLean(sLevel.uiPattern));
	AssertInt(SLOPE_FLAT, cTable.GetLean(PATTERN_AIR));
	AssertSize(4, cTable.NumPatterns());
	cTable.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestFinePattern(void)
{
	BeginTests();

	TestFineKindTable();
	TestFinePatternTurn();
	TestPatternTable();
	TestLeaningPatterns();
	TestPictureHash();

	TestStatistics();
}

