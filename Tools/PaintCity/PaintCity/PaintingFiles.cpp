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
#include <string.h>
#include "BaseLib/TextParser.h"
#include "PaintingFiles.h"
#include "PeopleSheets.h"
#include "Sheet.h"
#include "TextFiles.h"


#define NAME_END		" x.png"
#define FIELD_LENGTH	32
#define PAINTED_ALPHA	128			//What's clearer isn't there.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetSideName(bool bBack)
{
	return bBack ? "back" : "front";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
EFigurePose FindPose(const char* szName)
{
	int32	i;

	for (i = 0; (i < FP_Max) && (strcmp(gasPosePairs[i].szName, szName) != 0); i++)
	{
	}
	return (EFigurePose)i;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ReadPixels(CPixels* pcDest, const char* szFileName)
{
	CSheet	cSheet;
	int32	x;
	int32	y;

	*pcDest = CPixels();
	if (!cSheet.LoadWhole(szFileName))
	{
		return false;
	}
	for (y = 0; y < cSheet.GetHeight(); y++)
	{
		for (x = 0; x < cSheet.GetWidth(); x++)
		{
			if (Get8BitAlphaColour(cSheet.Get(x, y)) > PAINTED_ALPHA)
			{
				pcDest->Set(x, y, cSheet.GetPaint(x, y));
			}
		}
	}
	cSheet.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPaintings::ReadFolder(const char* szFolder)
{
	CArrayChars	aszFiles;
	SPainting	sPainting;
	char		szPath[MOST_PATH];
	const char*	szFile;
	size		ui;
	bool		bResult;

	bResult = true;
	snprintf(szPath, MOST_PATH, PEOPLE_PAINTED_FOLDER "%s", szFolder);
	FindFileNames(&aszFiles, szPath, "png");
	for (ui = 0; (ui < aszFiles.NumElements()) && bResult; ui++)
	{
		szFile = aszFiles.GetText(ui);
		if (strstr(szFile, NAME_END) == NULL)
		{
			continue;
		}
		snprintf(szPath, MOST_PATH, PEOPLE_PAINTED_FOLDER "%s/%s", szFolder, szFile);
		bResult = ReadPixels(&sPainting.cPixels, szPath);
		if (bResult)
		{
			snprintf(sPainting.szName, PAINTING_NAME, "%s/%s", szFolder, szFile);
			*strstr(sPainting.szName, NAME_END) = 0;
			mcPaintings.Add(sPainting);
		}
	}
	aszFiles.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a's before b.
//
//////////////////////////////////////////////////////////////////////////
static bool IsPaintingBefore(const SPainting* a, const SPainting* b)
{
	return strcmp(a->szName, b->szName) < 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPaintings::Init(void)
{
	CListOf<const SPainting*>	cSorted;
	CListOf<SPainting>			cPaintings;
	const SPainting*			psPainting;
	bool						bResult;

	bResult = ReadFolder("painted") && ReadFolder("guides") && ReadFolder("walks");
	for (const SPainting& s : mcPaintings)
	{
		psPainting = &s;
		cSorted.Add(psPainting);
	}
	cSorted.Sort(IsPaintingBefore);
	cPaintings.Reserve(cSorted.Num());
	for (const SPainting* ps : cSorted)
	{
		cPaintings.Add(*ps);
	}
	mcPaintings = std::move(cPaintings);
	bResult = bResult && ReadPlaces(&mcPoses, PLACES_FILE, POSE_FIELDS) && ReadPlaces(&mcArms, ARMS_FILE, POSE_FIELDS) && ReadPlaces(&mcLies, LIES_FILE, LIE_FIELDS) && ReadPlaces(&mcFalls, FALLS_FILE, FALL_FIELDS);
	bResult = bResult && ReadPlaces(&mcRuns, RUNS_FILE, STEP_FIELDS) && ReadPlaces(&macWalks[0], WALKS_FRONT_FILE, STEP_FIELDS) && ReadPlaces(&macWalks[1], WALKS_BACK_FILE, STEP_FIELDS);
	return bResult && ReadPlaces(&mcAnimations, ANIMATIONS_FILE, ANIMATION_FIELDS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CPaintings::FindFrom(const char* szName) const
{
	size	uiFrom;
	size	uiTo;
	size	uiMiddle;

	uiFrom = 0;
	uiTo = mcPaintings.Num();
	while (uiFrom < uiTo)
	{
		uiMiddle = (uiFrom + uiTo) / 2;
		if (strcmp(mcPaintings[uiMiddle].szName, szName) < 0)
		{
			uiFrom = uiMiddle + 1;
		}
		else
		{
			uiTo = uiMiddle;
		}
	}
	return uiFrom;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const CPixels* CPaintings::Find(const char* szName) const
{
	size	ui;

	ui = FindFrom(szName);
	return ((ui < mcPaintings.Num()) && (strcmp(mcPaintings[ui].szName, szName) == 0)) ? &mcPaintings[ui].cPixels : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CPaintings::GetName(const CPixels* pcPixels) const
{
	for (const SPainting& s : mcPaintings)
	{
		if (&s.cPixels == pcPixels)
		{
			return s.szName;
		}
	}
	return "";
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const CPixels& CPaintings::Get(const char* szName) const
{
	return *Find(szName);
}


//////////////////////////////////////////////////////////////////////////
//
// A space, a letter and, if there may be one, a number.
//
//////////////////////////////////////////////////////////////////////////
static bool IsTake(const char* szEnding, bool bNumbered)
{
	size	ui;

	if ((szEnding[0] != ' ') || (szEnding[1] < 'a') || (szEnding[1] > 'z'))
	{
		return false;
	}
	for (ui = 2; bNumbered && (szEnding[ui] >= '0') && (szEnding[ui] <= '9'); ui++)
	{
	}
	return szEnding[ui] == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The one with no letter comes last, as the "x.png" that it ends in is after every letter there's been.
//
//////////////////////////////////////////////////////////////////////////
CTakes CPaintings::FindTakes(const char* szName, bool bNumbered) const
{
	CTakes			cTakes;
	const CPixels*	pcPixels;
	size			uiLength;
	size			ui;

	uiLength = strlen(szName);
	for (ui = FindFrom(szName); (ui < mcPaintings.Num()) && (strncmp(mcPaintings[ui].szName, szName, uiLength) == 0); ui++)
	{
		if (IsTake(&mcPaintings[ui].szName[uiLength], bNumbered))
		{
			pcPixels = &mcPaintings[ui].cPixels;
			cTakes.Add(pcPixels);
		}
	}
	pcPixels = Find(szName);
	if (pcPixels != NULL)
	{
		cTakes.Add(pcPixels);
	}
	return cTakes;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool ReadField(CTextParser* pcParser, SPaintedPlace* psPlace, char cField)
{
	char	szField[FIELD_LENGTH];
	int32	i;

	if (strchr("nqs", cField) != NULL)
	{
		if (pcParser->GetIdentifier(szField, FIELD_LENGTH) != TRITRUE)
		{
			return false;
		}
		switch (cField)
		{
		case 'n':	psPlace->ePerson = FindPerson(szField);						break;
		case 'q':	psPlace->ePose = FindPose(szField);							break;
		default:	psPlace->bBack = strcmp(szField, GetSideName(true)) == 0;	break;
		}
		return true;
	}
	if (pcParser->GetInteger(&i) != TRITRUE)
	{
		return false;
	}
	switch (cField)
	{
	case 'k':	psPlace->iStep = i;		break;
	case 'h':	psPlace->iSheet = i;	break;
	case 'i':	psPlace->iCell = i;		break;
	case 'l':	psPlace->iLeft = i;		break;
	default:	psPlace->iUp = i;		break;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool ReadPlace(CTextParser* pcParser, SPaintedPlace* psPlace, const char* szFields)
{
	size	ui;

	*psPlace = {PN_None, FP_Max, false, 0, 0, 0, 0, 0};
	for (ui = 0; szFields[ui] != 0; ui++)
	{
		if (((ui != 0) && (pcParser->GetExactCharacter(',') != TRITRUE)) || !ReadField(pcParser, psPlace, szFields[ui]))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool ReadPlaces(CPlaces* pcDest, const char* szFileName, const char* szFields)
{
	CTextParser		cParser;
	CChars			szText;
	SPaintedPlace	sPlace;
	char			szPath[MOST_PATH];
	bool			bResult;

	pcDest->Empty();
	snprintf(szPath, MOST_PATH, PEOPLE_PAINTED_FOLDER "%s", szFileName);
	if (!ReadText(&szText, szPath))
	{
		return false;
	}
	cParser.Init(&szText);
	bResult = true;
	for (cParser.SkipWhitespace(); bResult && (cParser.RemainingLength() > 0); cParser.SkipWhitespace())
	{
		bResult = ReadPlace(&cParser, &sPlace, szFields);
		if (bResult && (sPlace.ePerson != PN_None))
		{
			pcDest->Add(sPlace);
		}
	}
	if (!bResult)
	{
		printf("%s, line %d: isn't a place\n", szPath, (int)cParser.Line() + 1);
	}
	cParser.Kill();
	szText.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AppendPlace(CChars* pszText, const SPaintedPlace& sPlace, const char* szFields)
{
	size	ui;

	for (ui = 0; szFields[ui] != 0; ui++)
	{
		if (ui != 0)
		{
			pszText->Append(',');
		}
		switch (szFields[ui])
		{
		case 'n':	pszText->Append(gasPaintedPeople[sPlace.ePerson].szName);	break;
		case 'q':	pszText->Append(gasPosePairs[sPlace.ePose].szName);			break;
		case 's':	pszText->Append(GetSideName(sPlace.bBack));					break;
		case 'k':	pszText->Append(sPlace.iStep);								break;
		case 'h':	pszText->Append(sPlace.iSheet);								break;
		case 'i':	pszText->Append(sPlace.iCell);								break;
		case 'l':	pszText->Append(sPlace.iLeft);								break;
		default:	pszText->Append(sPlace.iUp);								break;
		}
	}
	pszText->Append('\n');
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool WritePlaces(const char* szFileName, const char* szFields, const CPlaces& cNew, bool bSheets)
{
	CPlaces	cOld;
	CChars	szText;
	char	szPath[MOST_PATH];
	bool	bReplaced;
	bool	bResult;

	if (!ReadPlaces(&cOld, szFileName, szFields))
	{
		return false;
	}
	szText.Init();
	for (const SPaintedPlace& sOld : cOld)
	{
		bReplaced = false;
		for (const SPaintedPlace& sNew : cNew)
		{
			bReplaced = bReplaced || ((sNew.ePerson == sOld.ePerson) && (!bSheets || (sNew.iSheet == sOld.iSheet)));
		}
		if (!bReplaced)
		{
			AppendPlace(&szText, sOld, szFields);
		}
	}
	for (const SPaintedPlace& sNew : cNew)
	{
		AppendPlace(&szText, sNew, szFields);
	}
	snprintf(szPath, MOST_PATH, PEOPLE_PAINTED_FOLDER "%s", szFileName);
	bResult = WriteChanged(szPath, &szText);
	szText.Kill();
	return bResult;
}

