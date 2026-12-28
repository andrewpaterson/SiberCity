/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "Model.h"
#include "PixelWork.h"
#include "PropPaintings.h"
#include "PropTakes.h"
#include "TextFiles.h"


#define AGAIN_SHEETS		"again "

#define TAKES_LARGER		3
#define TAKES_EDGE			2		//Of the sheet round a thing.
#define TAKES_GAP			12
#define TAKES_WIDE			1600

#define GUIDE_LIGHT			150		//SumOf what's certainly of the thing in its guide, and not what's behind it.
#define TAKE_DARK			30		//And of what's nothing in a take.


//One turn of a prop on a sheet that's been painted over again.
struct STakeRow
{
	CChars	szSheet;
	CChars	szName;
	int32	aiPlaces[PP_Last];
};


//What better.json says of a prop, or of one turn of it, "<name>:<turn>".
struct SBetterTake
{
	CChars	szName;
	int32	iTake;
};


typedef CArrayTemplate<STakeRow>	CArrayTakeRows;
typedef CArrayTemplate<SBetterTake>	CArrayBetterTakes;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool AddRows(CArrayTakeRows* pasRows, const char* szSheet)
{
	CJSONDocument	cWhere;
	STakeRow*		psRow;
	CChars			szFile;
	size			uiRow;
	bool			bResult;

	szFile.Init(PAINTED_FOLDER);
	szFile.Append(szSheet)->Append(WHERE_ENDING);
	cWhere.Init();
	bResult = ReadJSON(&cWhere, szFile.Text());
	szFile.Kill();
	for (uiRow = bResult ? cWhere.GetFirst(cWhere.GetRoot()) : JSON_NONE; uiRow != JSON_NONE; uiRow = cWhere.GetNext(uiRow))
	{
		psRow = pasRows->Add();
		psRow->szSheet.Init(szSheet);
		psRow->szName.Init(ReadPlaces(&cWhere, uiRow, psRow->aiPlaces));
	}
	cWhere.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Everything that's been painted over again.
//
//////////////////////////////////////////////////////////////////////////
static bool InitRows(CArrayTakeRows* pasRows)
{
	CArrayChars	aszFiles;
	CChars		szSheet;
	bool		bResult;
	size		ui;

	pasRows->Init();
	bResult = true;
	FindFileNames(&aszFiles, PAINTED_FOLDER, "json");
	for (ui = 0; ui < aszFiles.NumElements(); ui++)
	{
		szSheet.Init(aszFiles.GetText(ui));
		if (szSheet.StartsWith(AGAIN_SHEETS) && szSheet.EndsWith(WHERE_ENDING))
		{
			szSheet.RemoveFromEnd(strlen(WHERE_ENDING));
			bResult = AddRows(pasRows, szSheet.Text()) && bResult;
		}
		szSheet.Kill();
	}
	aszFiles.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void KillRows(CArrayTakeRows* pasRows)
{
	size	ui;

	for (ui = 0; ui < pasRows->NumElements(); ui++)
	{
		pasRows->Get(ui)->szSheet.Kill();
		pasRows->Get(ui)->szName.Kill();
	}
	pasRows->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool InitBetter(CArrayBetterTakes* pasBetter)
{
	CJSONDocument	cBetter;
	SBetterTake*	psBetter;
	size			uiNode;
	bool			bResult;

	pasBetter->Init();
	cBetter.Init();
	bResult = ReadJSON(&cBetter, BETTER_FILE);
	for (uiNode = bResult ? cBetter.GetFirst(cBetter.GetRoot()) : JSON_NONE; uiNode != JSON_NONE; uiNode = cBetter.GetNext(uiNode))
	{
		psBetter = pasBetter->Add();
		psBetter->szName.Init(cBetter.GetName(uiNode));
		psBetter->iTake = atoi(cBetter.GetText(uiNode));
	}
	cBetter.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void KillBetter(CArrayBetterTakes* pasBetter)
{
	size	ui;

	for (ui = 0; ui < pasBetter->NumElements(); ui++)
	{
		pasBetter->Get(ui)->szName.Kill();
	}
	pasBetter->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// JSON_NONE if it says nothing of it.
//
//////////////////////////////////////////////////////////////////////////
static size FindBetter(CArrayBetterTakes* pasBetter, const char* szName)
{
	size	ui;

	for (ui = 0; ui < pasBetter->NumElements(); ui++)
	{
		if (pasBetter->Get(ui)->szName.Equals(szName))
		{
			return ui;
		}
	}
	return JSON_NONE;
}


//////////////////////////////////////////////////////////////////////////
//
// The one that's used of all of a prop's turns that nothing else is said of.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetTake(CArrayBetterTakes* pasBetter, const char* szName)
{
	size	ui;

	ui = FindBetter(pasBetter, szName);
	return (ui != JSON_NONE) ? pasBetter->Get(ui)->iTake : 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetTake(CArrayBetterTakes* pasBetter, const char* szName, int32 iTurn)
{
	CChars	szTurn;
	size	ui;

	szTurn.Init(szName);
	szTurn.Append(":")->Append(iTurn);
	ui = FindBetter(pasBetter, szTurn.Text());
	szTurn.Kill();
	return (ui != JSON_NONE) ? pasBetter->Get(ui)->iTake : GetTake(pasBetter, szName);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what's asked for has a row: a prop's name, with its turns or without, or how its sheet's name starts.
//
//////////////////////////////////////////////////////////////////////////
static bool IsAsked(STakeRow* psRow, const char* szAsked)
{
	const char*	szTurns;
	size		uiLength;

	if (strncmp(szAsked, AGAIN_SHEETS, strlen(AGAIN_SHEETS)) == 0)
	{
		return psRow->szSheet.StartsWith(szAsked);
	}
	szTurns = strchr(szAsked, ':');
	uiLength = (szTurns != NULL) ? (size)(szTurns - szAsked) : strlen(szAsked);
	if ((psRow->szName.Length() != uiLength) || (strncmp(psRow->szName.Text(), szAsked, uiLength) != 0))
	{
		return false;
	}
	return (szTurns == NULL) || (strchr(szTurns + 1, '0' + psRow->aiPlaces[PP_Turn]) != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// How much of the thing isn't there in a take. If it's been moved, its edges aren't.
//
//////////////////////////////////////////////////////////////////////////
static int32 CountMissing(CSheet* pcGuide, CSheet* pcTake, const int32* aiPlaces)
{
	int32	iMissing;
	int32	x;
	int32	y;

	iMissing = 0;
	for (y = aiPlaces[PP_SheetY]; y < aiPlaces[PP_SheetY] + aiPlaces[PP_Bottom] - aiPlaces[PP_Top]; y++)
	{
		for (x = aiPlaces[PP_SheetX]; x < aiPlaces[PP_SheetX] + aiPlaces[PP_Right] - aiPlaces[PP_Left]; x++)
		{
			if ((SumOf(pcGuide->GetPaint(x, y)) > GUIDE_LIGHT) && (pcTake->IsClear(x, y) || (SumOf(pcTake->GetPaint(x, y)) < TAKE_DARK)))
			{
				iMissing++;
			}
		}
	}
	return iMissing;
}


//////////////////////////////////////////////////////////////////////////
//
// The thing and a little of the sheet round it.
//
//////////////////////////////////////////////////////////////////////////
static void DrawThing(CSheet* pcPage, CSheet* pcSheet, const int32* aiPlaces, int32 iAcross, int32 iDown)
{
	int32	xSheet;
	int32	ySheet;
	int32	x;
	int32	y;

	for (y = 0; y < aiPlaces[PP_Bottom] - aiPlaces[PP_Top] + 2 * TAKES_EDGE; y++)
	{
		for (x = 0; x < aiPlaces[PP_Right] - aiPlaces[PP_Left] + 2 * TAKES_EDGE; x++)
		{
			xSheet = aiPlaces[PP_SheetX] - TAKES_EDGE + x;
			ySheet = aiPlaces[PP_SheetY] - TAKES_EDGE + y;
			if ((xSheet >= 0) && (xSheet < pcSheet->GetWidth()) && (ySheet >= 0) && (ySheet < pcSheet->GetHeight()) && !pcSheet->IsClear(xSheet, ySheet))
			{
				pcPage->FillSquare(iAcross + x * TAKES_LARGER, iDown + y * TAKES_LARGER, TAKES_LARGER, TAKES_LARGER, pcSheet->GetPaint(xSheet, ySheet));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its guide, and then each take. Says how much each has lost.
//
//////////////////////////////////////////////////////////////////////////
static bool DrawRow(CSheet* pcPage, STakeRow* psRow, int32 iAcross, int32 iDown, int32 iWide)
{
	CFileUtil	cFileUtil;
	CSheet		cGuide;
	CSheet		cTake;
	CChars		szFile;
	bool		bResult;
	int32		iTake;

	szFile.Init(PAINTED_FOLDER);
	szFile.Append(&psRow->szSheet)->Append(" guide.png");
	bResult = cGuide.LoadWhole(szFile.Text());
	szFile.Kill();
	if (!bResult)
	{
		return false;
	}
	DrawThing(pcPage, &cGuide, psRow->aiPlaces, iAcross, iDown);
	for (iTake = 1; bResult && (iTake <= PAINTED_TAKES); iTake++)
	{
		InitTakeName(&szFile, psRow->szSheet.Text(), iTake);
		if (cFileUtil.Exists(szFile.Text()))
		{
			bResult = cTake.LoadWhole(szFile.Text());
			if (bResult)
			{
				DrawThing(pcPage, &cTake, psRow->aiPlaces, iAcross + iWide * iTake, iDown);
				printf(", %d has lost %d", (int)iTake, (int)CountMissing(&cGuide, &cTake, psRow->aiPlaces));
				cTake.Kill();
			}
		}
		szFile.Kill();
	}
	cGuide.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 GetLastTake(STakeRow* psRow)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	int32		iLast;
	int32		iTake;

	iLast = 0;
	for (iTake = 1; iTake <= PAINTED_TAKES; iTake++)
	{
		InitTakeName(&szFile, psRow->szSheet.Text(), iTake);
		iLast = cFileUtil.Exists(szFile.Text()) ? iTake : iLast;
		szFile.Kill();
	}
	return iLast;
}


//////////////////////////////////////////////////////////////////////////
//
// Side by side in rows. It's only measured if pcPage is NULL, and it's drawn on that and listed if it isn't. Gives how high it is, or 0
// if a sheet can't be read.
//
//////////////////////////////////////////////////////////////////////////
static int32 LayOutRows(CSheet* pcPage, CArrayTemplate<STakeRow*>* papsRows, CArrayBetterTakes* pasBetter)
{
	STakeRow*	psRow;
	int32		iAcross;
	int32		iDown;
	int32		iHighest;
	int32		iRow;
	int32		iInRow;
	int32		iWide;
	int32		iAll;
	size		ui;
	bool		bResult;

	iAcross = 0;
	iDown = 0;
	iHighest = 0;
	iRow = 1;
	iInRow = 0;
	bResult = true;
	for (ui = 0; bResult && (ui < papsRows->NumElements()); ui++)
	{
		psRow = *papsRows->Get(ui);
		iWide = (psRow->aiPlaces[PP_Right] - psRow->aiPlaces[PP_Left] + 2 * TAKES_EDGE) * TAKES_LARGER;
		iAll = iWide * (GetLastTake(psRow) + 1);
		if ((iInRow > 0) && (iAcross + iAll > TAKES_WIDE))
		{
			iAcross = 0;
			iDown += iHighest + TAKES_GAP;
			iHighest = 0;
			iRow++;
			iInRow = 0;
		}
		iInRow++;
		if (pcPage != NULL)
		{
			printf("row %d, %d: %s:%d on %s uses %d", (int)iRow, (int)iInRow, psRow->szName.Text(), (int)psRow->aiPlaces[PP_Turn], psRow->szSheet.Text(), (int)GetTake(pasBetter, psRow->szName.Text(), psRow->aiPlaces[PP_Turn]));
			bResult = DrawRow(pcPage, psRow, iAcross, iDown, iWide);
			printf("\n");
		}
		iAcross += iAll + TAKES_GAP;
		iHighest = Greater(iHighest, (psRow->aiPlaces[PP_Bottom] - psRow->aiPlaces[PP_Top] + 2 * TAKES_EDGE) * TAKES_LARGER);
	}
	return bResult ? iDown + iHighest : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// False if any of what's asked for has none, and says which.
//
//////////////////////////////////////////////////////////////////////////
static bool FindAsked(CArrayTemplate<STakeRow*>* papsDest, CArrayTakeRows* pasRows, int iAsked, char** aszAsked)
{
	STakeRow*	psRow;
	size		uiBefore;
	size		ui;
	int			i;

	for (i = 0; i < iAsked; i++)
	{
		uiBefore = papsDest->NumElements();
		for (ui = 0; ui < pasRows->NumElements(); ui++)
		{
			psRow = pasRows->Get(ui);
			if (IsAsked(psRow, aszAsked[i]))
			{
				papsDest->Add(&psRow);
			}
		}
		if (papsDest->NumElements() == uiBefore)
		{
			printf("%s hasn't been painted again\n", aszAsked[i]);
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool LookAtTakes(int iArguments, char** aszArguments)
{
	CArrayTakeRows				asRows;
	CArrayBetterTakes			asBetter;
	CArrayTemplate<STakeRow*>	apsAsked;
	CSheet						cPage;
	bool						bResult;

	apsAsked.Init();
	bResult = InitRows(&asRows);
	bResult = InitBetter(&asBetter) && bResult;
	if (bResult && FindAsked(&apsAsked, &asRows, iArguments - 1, &aszArguments[1]))
	{
		cPage.Init(TAKES_WIDE, LayOutRows(NULL, &apsAsked, &asBetter));
		cPage.Fill(Set32BitColour((uint8)58, (uint8)66, (uint8)72));
		bResult = (LayOutRows(&cPage, &apsAsked, &asBetter) > 0) && cPage.SaveChanged(aszArguments[0]);
		cPage.Kill();
	}
	else
	{
		bResult = false;
	}
	KillBetter(&asBetter);
	KillRows(&asRows);
	apsAsked.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A turn's goes after its prop's others, and a prop's where its name comes.
//
//////////////////////////////////////////////////////////////////////////
static size FindBetterPlace(CArrayBetterTakes* pasBetter, const char* szName)
{
	CChars*		pszOther;
	const char*	szTurn;
	size		uiLength;
	size		uiPlace;
	size		ui;

	szTurn = strchr(szName, ':');
	uiLength = (szTurn != NULL) ? (size)(szTurn - szName) : strlen(szName);
	uiPlace = JSON_NONE;
	for (ui = 0; (szTurn != NULL) && (ui < pasBetter->NumElements()); ui++)
	{
		pszOther = &pasBetter->Get(ui)->szName;
		if ((strncmp(pszOther->Text(), szName, uiLength) == 0) && ((pszOther->Length() == uiLength) || (pszOther->Text()[uiLength] == ':')) && (strcmp(pszOther->Text(), szName) < 0))
		{
			uiPlace = ui + 1;
		}
	}
	for (ui = 0; (uiPlace == JSON_NONE) && (ui < pasBetter->NumElements()); ui++)
	{
		if (strcmp(pasBetter->Get(ui)->szName.Text(), szName) > 0)
		{
			uiPlace = ui;
		}
	}
	return (uiPlace != JSON_NONE) ? uiPlace : pasBetter->NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void SetBetter(CArrayBetterTakes* pasBetter, const char* szName, int32 iTake)
{
	SBetterTake*	psBetter;
	size			ui;

	ui = FindBetter(pasBetter, szName);
	if (ui == JSON_NONE)
	{
		psBetter = pasBetter->InsertAt(FindBetterPlace(pasBetter, szName));
		psBetter->szName.Init(szName);
	}
	else
	{
		psBetter = pasBetter->Get(ui);
	}
	psBetter->iTake = iTake;
}


//////////////////////////////////////////////////////////////////////////
//
// It needn't say anything of a turn that uses what the prop's others do.
//
//////////////////////////////////////////////////////////////////////////
static void SetTurnBetter(CArrayBetterTakes* pasBetter, STakeRow* psRow, int32 iTake)
{
	CChars	szTurn;
	size	ui;

	szTurn.Init(&psRow->szName);
	szTurn.Append(":")->Append(psRow->aiPlaces[PP_Turn]);
	if (iTake != GetTake(pasBetter, psRow->szName.Text()))
	{
		SetBetter(pasBetter, szTurn.Text(), iTake);
	}
	else
	{
		ui = FindBetter(pasBetter, szTurn.Text());
		if (ui != JSON_NONE)
		{
			pasBetter->Get(ui)->szName.Kill();
			pasBetter->RemoveAt(ui);
		}
	}
	szTurn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool HasTake(STakeRow* psRow, int32 iTake)
{
	CFileUtil	cFileUtil;
	CChars		szFile;
	bool		bResult;

	if (iTake == 0)
	{
		return true;
	}
	InitTakeName(&szFile, psRow->szSheet.Text(), iTake);
	bResult = cFileUtil.Exists(szFile.Text());
	if (!bResult)
	{
		printf("%s:%d has no take %d\n", psRow->szName.Text(), (int)psRow->aiPlaces[PP_Turn], (int)iTake);
	}
	szFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A name with its turns is of those only.
//
//////////////////////////////////////////////////////////////////////////
static bool Choose(CArrayBetterTakes* pasBetter, CArrayTakeRows* pasRows, char* szAsked, const char* szTake)
{
	CArrayTemplate<STakeRow*>	apsAsked;
	bool						bResult;
	int32						iTake;
	size						ui;

	iTake = szTake[0] - '0';
	if ((iTake < 0) || (iTake > PAINTED_TAKES) || (szTake[1] != 0))
	{
		printf("%s: a take is 0 for none, or 1 to %d\n", szTake, PAINTED_TAKES);
		return false;
	}
	if (strncmp(szAsked, AGAIN_SHEETS, strlen(AGAIN_SHEETS)) == 0)
	{
		printf("%s: takes are chosen by a prop's name\n", szAsked);
		return false;
	}
	apsAsked.Init();
	bResult = FindAsked(&apsAsked, pasRows, 1, &szAsked);
	for (ui = 0; bResult && (ui < apsAsked.NumElements()); ui++)
	{
		bResult = HasTake(*apsAsked.Get(ui), iTake);
	}
	if (bResult && (strchr(szAsked, ':') == NULL))
	{
		SetBetter(pasBetter, szAsked, iTake);
	}
	for (ui = 0; bResult && (ui < apsAsked.NumElements()); ui++)
	{
		SetTurnBetter(pasBetter, *apsAsked.Get(ui), iTake);
	}
	apsAsked.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool WriteBetter(CArrayBetterTakes* pasBetter)
{
	CChars	szText;
	bool	bResult;
	size	ui;

	szText.Init("{\r\n");
	for (ui = 0; ui < pasBetter->NumElements(); ui++)
	{
		szText.Append("\"")->Append(&pasBetter->Get(ui)->szName)->Append("\": ")->Append(pasBetter->Get(ui)->iTake);
		szText.Append((ui + 1 < pasBetter->NumElements()) ? ",\r\n" : "\r\n");
	}
	szText.Append("}");
	bResult = WriteChanged(BETTER_FILE, &szText);
	szText.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing's written if any can't be chosen.
//
//////////////////////////////////////////////////////////////////////////
bool ChooseTakes(int iArguments, char** aszArguments)
{
	CArrayTakeRows		asRows;
	CArrayBetterTakes	asBetter;
	bool				bResult;
	int					i;

	if (iArguments % 2 != 0)
	{
		printf("each name needs its take after it\n");
		return false;
	}
	bResult = InitRows(&asRows);
	bResult = InitBetter(&asBetter) && bResult;
	for (i = 0; bResult && (i < iArguments); i += 2)
	{
		bResult = Choose(&asBetter, &asRows, aszArguments[i], aszArguments[i + 1]);
	}
	bResult = bResult && WriteBetter(&asBetter);
	KillBetter(&asBetter);
	KillRows(&asRows);
	return bResult;
}

