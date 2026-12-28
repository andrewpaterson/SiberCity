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
#include "PropPaintings.h"


#define WHERE_ENDING	" where.json"
#define PAINTED_TAKES	3
#define PLACE_NUMBERS	7


//The numbers after the name in each row of a sheet's where.json: the turn, where it is on the sheet, and the box of the prop's view
//that's there.
enum EPaintingPlace
{
	PP_Turn,
	PP_SheetX,
	PP_SheetY,
	PP_Left,
	PP_Top,
	PP_Right,
	PP_Bottom,
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPropPaintings::Init(const char* szSheets)
{
	CFileUtil	cFileUtil;
	CArrayChars	aszFiles;
	CChars		szSheet;
	bool		bResult;
	size		ui;

	masPaintings.Init();
	mcBetter.Init();
	bResult = !cFileUtil.Exists(PAINTED_FOLDER "better.json") || ReadJSON(&mcBetter, PAINTED_FOLDER "better.json");
	FindFileNames(&aszFiles, PAINTED_FOLDER, "json");
	for (ui = 0; ui < aszFiles.NumElements(); ui++)
	{
		szSheet.Init(aszFiles.GetText(ui));
		if (szSheet.StartsWith(szSheets) && szSheet.EndsWith(WHERE_ENDING))
		{
			szSheet.RemoveFromEnd(strlen(WHERE_ENDING));
			bResult = AddSheet(szSheet.Text()) && bResult;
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
void CPropPaintings::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masPaintings.NumElements(); ui++)
	{
		masPaintings.Get(ui)->szName.Kill();
		masPaintings.Get(ui)->cPicture.Kill();
	}
	masPaintings.Kill();
	mcBetter.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPropPainting* CPropPaintings::Get(const char* szName, int32 iTurn)
{
	SPropPainting*	psPainting;
	size			ui;

	for (ui = 0; ui < masPaintings.NumElements(); ui++)
	{
		psPainting = masPaintings.Get(ui);
		if ((psPainting->iTurn == iTurn) && psPainting->szName.Equals(szName))
		{
			return psPainting;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// One that's there already is painted over.
//
//////////////////////////////////////////////////////////////////////////
SPropPainting* CPropPaintings::Use(const char* szName, int32 iTurn)
{
	SPropPainting*	psPainting;

	psPainting = Get(szName, iTurn);
	if (psPainting != NULL)
	{
		psPainting->cPicture.Kill();
		return psPainting;
	}
	psPainting = masPaintings.Add();
	psPainting->szName.Init(szName);
	psPainting->iTurn = iTurn;
	psPainting->bAgain = false;
	return psPainting;
}


//////////////////////////////////////////////////////////////////////////
//
// One turn of a prop is painted as another's is.
//
//////////////////////////////////////////////////////////////////////////
void CPropPaintings::CopyTurn(const char* szFrom, const char* szTo, int32 iTurn)
{
	SPropPainting*	psFrom;
	SPropPainting*	psTo;

	if (Get(szFrom, iTurn) == NULL)
	{
		return;
	}
	psTo = Use(szTo, iTurn);
	psFrom = Get(szFrom, iTurn);		//Adding the other may have moved it.
	psTo->bAgain = true;
	psTo->iLeft = psFrom->iLeft;
	psTo->iTop = psFrom->iTop;
	psTo->cPicture.Init(psFrom->cPicture.GetWidth(), psFrom->cPicture.GetHeight());
	psTo->cPicture.Copy(&psFrom->cPicture);
}


//////////////////////////////////////////////////////////////////////////
//
// Initialises it only if it can be read.
//
//////////////////////////////////////////////////////////////////////////
bool CPropPaintings::ReadJSON(CJSONDocument* pcDest, const char* szFileName)
{
	CFileUtil	cFileUtil;
	void*		pvText;
	size		uiSize;
	bool		bResult;

	pvText = cFileUtil.ReadAll(szFileName, &uiSize);
	bResult = (pvText != NULL) && pcDest->Parse((const char*)pvText, uiSize);
	if (!bResult)
	{
		printf("%s: can't be read\n", szFileName);
	}
	free(pvText);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Which of its takes is used. One turn's may be another than the rest's, and is called "<name>:<turn>".
//
//////////////////////////////////////////////////////////////////////////
int32 CPropPaintings::GetBetter(const char* szName, int32 iTurn)
{
	CChars	szOne;
	size	uiNode;

	szOne.Init(szName);
	szOne.Append(":")->Append(iTurn);
	uiNode = mcBetter.GetMember(mcBetter.GetRoot(), szOne.Text());
	szOne.Kill();
	if (uiNode == JSON_NONE)
	{
		uiNode = mcBetter.GetMember(mcBetter.GetRoot(), szName);
	}
	return (uiNode != JSON_NONE) ? atoi(mcBetter.GetText(uiNode)) : 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPropPaintings::AddSheet(const char* szSheet)
{
	CFileUtil		cFileUtil;
	CJSONDocument	cWhere;
	CChars			szName;
	bool			bAgain;
	bool			bResult;
	int32			iTake;

	szName.Init(PAINTED_FOLDER);
	szName.Append(szSheet)->Append(WHERE_ENDING);
	cWhere.Init();
	bResult = ReadJSON(&cWhere, szName.Text());
	szName.Kill();
	bAgain = strncmp(szSheet, "again ", 6) == 0;
	for (iTake = 1; bResult && (iTake <= PAINTED_TAKES); iTake++)
	{
		szName.Init(PAINTED_FOLDER);
		szName.Append(szSheet)->Append(" painted");
		if (iTake > 1)
		{
			szName.Append(" ")->Append(iTake);
		}
		szName.Append(".png");
		if (cFileUtil.Exists(szName.Text()))
		{
			bResult = AddTake(&cWhere, szName.Text(), bAgain, iTake);
		}
		szName.Kill();
	}
	cWhere.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What's wanted of a sheet. It's read only if anything is.
//
//////////////////////////////////////////////////////////////////////////
bool CPropPaintings::AddTake(CJSONDocument* pcWhere, const char* szPicture, bool bAgain, int32 iTake)
{
	SPropPainting*	psOld;
	CSheet			cSheet;
	const char*		szName;
	int32			aiPlaces[PLACE_NUMBERS];
	bool			bLoaded;
	bool			bResult;
	size			uiRow;
	size			uiNode;
	int32			i;

	bLoaded = false;
	bResult = true;
	for (uiRow = pcWhere->GetFirst(pcWhere->GetRoot()); bResult && (uiRow != JSON_NONE); uiRow = pcWhere->GetNext(uiRow))
	{
		uiNode = pcWhere->GetFirst(uiRow);
		szName = pcWhere->GetText(uiNode);
		for (i = 0; i < PLACE_NUMBERS; i++)
		{
			uiNode = pcWhere->GetNext(uiNode);
			aiPlaces[i] = atoi(pcWhere->GetText(uiNode));
		}
		psOld = Get(szName, aiPlaces[PP_Turn]);
		if (bAgain ? (GetBetter(szName, aiPlaces[PP_Turn]) != iTake) : ((iTake > 1) || ((psOld != NULL) && psOld->bAgain)))
		{
			continue;
		}
		if (!bLoaded)
		{
			bResult = cSheet.LoadWhole(szPicture);
			bLoaded = true;
		}
		if (bResult)
		{
			AddPainting(&cSheet, szName, aiPlaces, bAgain);
		}
	}
	if (bLoaded)
	{
		cSheet.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPropPaintings::AddPainting(CSheet* pcSheet, const char* szName, const int32* aiPlaces, bool bAgain)
{
	SPropPainting*	psPainting;
	int32			x;
	int32			y;

	psPainting = Use(szName, aiPlaces[PP_Turn]);
	psPainting->bAgain = psPainting->bAgain || bAgain;
	psPainting->iLeft = aiPlaces[PP_Left];
	psPainting->iTop = aiPlaces[PP_Top];
	psPainting->cPicture.Init(aiPlaces[PP_Right] - aiPlaces[PP_Left], aiPlaces[PP_Bottom] - aiPlaces[PP_Top]);
	for (y = 0; y < psPainting->cPicture.GetHeight(); y++)
	{
		for (x = 0; x < psPainting->cPicture.GetWidth(); x++)
		{
			psPainting->cPicture.Set(x, y, pcSheet->Get(aiPlaces[PP_SheetX] + x, aiPlaces[PP_SheetY] + y));
		}
	}
}

