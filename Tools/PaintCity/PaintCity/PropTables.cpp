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
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/FileUtil.h"
#include "PropTables.h"


#define CITY_LIBRARY	"Libraries/SiberCityLib/"
#define MOST_PARTS		6		//GetBoxedName has " one" to " six" for a thing's props, and SPropShape's szName holds so many letters.
#define MOST_LETTERS	23
#define PART_LETTERS	6


//A box of fine cells of one kind.
struct SCellBox
{
	int32	x0;
	int32	y0;
	int32	z0;
	int32	x1;
	int32	y1;
	int32	z1;
	uint16	uiKind;
};


//One game cell of a prop.  What's put in a box is taken out of it.
struct SCellBlock
{
	uint16	auiKinds[MODEL_HIGHEST][MODEL_CELLS][MODEL_CELLS];
};


//////////////////////////////////////////////////////////////////////////
//
// Initialises pszDest.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadText(CChars* pszDest, const char* szFileName)
{
	CFileUtil	cFileUtil;
	void*		pvText;
	size		uiSize;

	pvText = cFileUtil.ReadAll(szFileName, &uiSize);
	if (pvText == NULL)
	{
		printf("%s: can't be read\n", szFileName);
		return false;
	}
	pszDest->Init((const char*)pvText, (size)0, uiSize);
	free(pvText);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The kinds' names in the order of EFineKind, from its header, as a program has only their numbers.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadKindNames(CArrayChars* paszNames)
{
	CChars		szText;
	const char*	szAt;
	size		uiLength;

	paszNames->Init();
	if (!ReadText(&szText, CITY_LIBRARY "FineKind.h"))
	{
		return false;
	}
	for (szAt = strstr(szText.Text(), "\n\tFK_"); szAt != NULL; szAt = strstr(szAt + 1, "\n\tFK_"))
	{
		for (uiLength = 0; isalnum((uint8)szAt[2 + uiLength]) || (szAt[2 + uiLength] == '_'); uiLength++);
		paszNames->Add(szAt, 2, 2 + uiLength);
	}
	szText.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What a prop's called in EProp: "roof hut" is PR_RoofHut.
//
//////////////////////////////////////////////////////////////////////////
static void MakeEnumName(CChars* pszDest, const char* szName)
{
	bool	bFirst;

	pszDest->Init("PR_");
	bFirst = true;
	for (; *szName != 0; szName++)
	{
		if (*szName != ' ')
		{
			pszDest->Append((char)(bFirst ? toupper((uint8)*szName) : tolower((uint8)*szName)));
		}
		bFirst = *szName == ' ';
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsAll(const SCellBlock* psBlock, const SCellBox* psBox)
{
	int32	x;
	int32	y;
	int32	z;

	for (z = psBox->z0; z < psBox->z1; z++)
	{
		for (y = psBox->y0; y < psBox->y1; y++)
		{
			for (x = psBox->x0; x < psBox->x1; x++)
			{
				if ((x >= MODEL_CELLS) || (y >= MODEL_CELLS) || (z >= MODEL_HIGHEST) || (psBlock->auiKinds[z][y][x] != psBox->uiKind))
				{
					return false;
				}
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// As long from there as it can be, then as deep, then as high.
//
//////////////////////////////////////////////////////////////////////////
static void GrowBox(SCellBox* psBox, const SCellBlock* psBlock)
{
	do
	{
		psBox->x1++;
	}
	while (IsAll(psBlock, psBox));
	psBox->x1--;
	do
	{
		psBox->y1++;
	}
	while (IsAll(psBlock, psBox));
	psBox->y1--;
	do
	{
		psBox->z1++;
	}
	while (IsAll(psBlock, psBox));
	psBox->z1--;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TakeBox(SCellBlock* psBlock, const SCellBox* psBox)
{
	int32	x;
	int32	y;
	int32	z;

	for (z = psBox->z0; z < psBox->z1; z++)
	{
		for (y = psBox->y0; y < psBox->y1; y++)
		{
			for (x = psBox->x0; x < psBox->x1; x++)
			{
				psBlock->auiKinds[z][y][x] = MODEL_NO_KIND;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Few boxes that make a part's cells, from the ground up. Gives how many.
//
//////////////////////////////////////////////////////////////////////////
static int32 AppendBoxes(CChars* pszRows, SCellBlock* psBlock, const char* szProp, CArrayChars* paszKinds)
{
	SCellBox	sBox;
	char		szRow[256];
	int32		iBoxes;
	int32		x;
	int32		y;
	int32		z;

	iBoxes = 0;
	for (z = 0; z < MODEL_HIGHEST; z++)
	{
		for (y = 0; y < MODEL_CELLS; y++)
		{
			for (x = 0; x < MODEL_CELLS; x++)
			{
				if (psBlock->auiKinds[z][y][x] == MODEL_NO_KIND)
				{
					continue;
				}
				sBox = {x, y, z, x + 1, y + 1, z + 1, psBlock->auiKinds[z][y][x]};
				GrowBox(&sBox, psBlock);
				TakeBox(psBlock, &sBox);
				snprintf(szRow, sizeof(szRow), "\t{%s,\t{%d, %d, %d},\t{%d, %d, %d},\t%s},\n", szProp, (int)sBox.x0, (int)sBox.y0, (int)sBox.z0, (int)sBox.x1, (int)sBox.y1, (int)sBox.z1,
					paszKinds->GetText(sBox.uiKind));
				pszRows->Append(szRow);
				iBoxes++;
			}
		}
	}
	return iBoxes;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void CopyPart(SCellBlock* psDest, SDrawnModel* psDrawn, int32 iPart)
{
	int32	x;
	int32	y;
	int32	z;

	for (z = 0; z < MODEL_HIGHEST; z++)
	{
		for (y = 0; y < MODEL_CELLS; y++)
		{
			for (x = 0; x < MODEL_CELLS; x++)
			{
				psDest->auiKinds[z][y][x] = psDrawn->auiKinds[psDrawn->pcModel->GetCellIndex(iPart % psDrawn->pcModel->miWide * MODEL_CELLS + x, iPart / psDrawn->pcModel->miWide * MODEL_CELLS + y, z)];
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its row in gasThings and those of its parts in gasBoxes.
//
//////////////////////////////////////////////////////////////////////////
static bool AppendProp(CChars* pszThings, CChars* pszBoxes, int32* piBoxes, SDrawnModel* psDrawn, const char* szProp, CArrayChars* paszKinds)
{
	SCellBlock	sBlock;
	CModel*		pcModel;
	char		szText[256];
	int32		iBoxes;
	int32		i;

	pcModel = psDrawn->pcModel;
	if ((pcModel->NumParts() > MOST_PARTS) || (pcModel->mszName.Length() + ((pcModel->NumParts() > 1) ? PART_LETTERS : 0) > MOST_LETTERS))
	{
		printf("%s: its name's too long, or it's on too many game cells\n", pcModel->mszName.Text());
		return false;
	}
	snprintf(szText, sizeof(szText), "\t{%s,\t%d,\t%d,\t\"%s\"},\n", szProp, (int)pcModel->miWide, (int)pcModel->miDeep, pcModel->mszName.Text());
	pszThings->Append(szText);
	for (i = 0; i < pcModel->NumParts(); i++)
	{
		if (i == 0)
		{
			snprintf(szText, sizeof(szText), "%s", szProp);
		}
		else
		{
			snprintf(szText, sizeof(szText), "%s + %d", szProp, (int)i);
		}
		CopyPart(&sBlock, psDrawn, i);
		iBoxes = AppendBoxes(pszBoxes, &sBlock, szText, paszKinds);
		if (iBoxes == 0)
		{
			printf("%s: there's nothing in its game cell %d\n", pcModel->mszName.Text(), (int)i);
			return false;
		}
		*piBoxes += iBoxes;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces what's between the first szAfter and the next szBefore.
//
//////////////////////////////////////////////////////////////////////////
static bool ReplaceBetween(CChars* pszText, const char* szAfter, const char* szBefore, const char* szNew, const char* szFileName)
{
	size	uiFrom;
	size	uiTo;

	uiFrom = pszText->Find(szAfter);
	uiTo = (uiFrom != ARRAY_ELEMENT_NOT_FOUND) ? pszText->Find(uiFrom + strlen(szAfter), szBefore) : ARRAY_ELEMENT_NOT_FOUND;
	if ((pszText->Occurrences(szAfter) != 1) || (uiTo == ARRAY_ELEMENT_NOT_FOUND))
	{
		printf("%s: hasn't what goes round the table\n", szFileName);
		return false;
	}
	uiFrom += strlen(szAfter);
	pszText->Remove(uiFrom, uiTo);
	pszText->Insert(uiFrom, szNew);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool WriteChanged(const char* szFileName, CChars* pszText)
{
	CChars	szOld;
	FILE*	pf;
	bool	bSame;

	if (!ReadText(&szOld, szFileName))
	{
		return false;
	}
	bSame = szOld.Equals(pszText);
	szOld.Kill();
	if (!bSame)
	{
		pf = fopen(szFileName, "wb");
		if (pf == NULL)
		{
			printf("%s: can't be written\n", szFileName);
			return false;
		}
		fwrite(pszText->Text(), 1, pszText->Length(), pf);
		fclose(pf);
	}
	printf("%s %s\n", szFileName, bSame ? "is the same" : "changed");
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// szLast is what the number after the last prop's is one more than, if it isn't the last there itself.
//
//////////////////////////////////////////////////////////////////////////
static bool WriteNumbers(const char* szNumbers, const char* szLast)
{
	CChars	szText;
	bool	bResult;

	if (!ReadText(&szText, CITY_LIBRARY "Props.h"))
	{
		return false;
	}
	bResult = ReplaceBetween(&szText, "\tPR_Boxed,\t\t\t//The first that's made of the boxes in PropBoxes.cpp, some on more than one game cell.\n", "\n\tPR_OtherColours", szNumbers, "Props.h") &&
		ReplaceBetween(&szText, "\n\tPR_OtherColours", ",", szLast, "Props.h") && WriteChanged(CITY_LIBRARY "Props.h", &szText);
	szText.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool WriteBoxes(const char* szThings, const char* szBoxes)
{
	CChars	szText;
	bool	bResult;

	if (!ReadText(&szText, CITY_LIBRARY "PropBoxes.cpp"))
	{
		return false;
	}
	bResult = ReplaceBetween(&szText, "gasThings[] =\n{\n", "};", szThings, "PropBoxes.cpp") && ReplaceBetween(&szText, "gasBoxes[] =\n{\n", "};", szBoxes, "PropBoxes.cpp") &&
		WriteChanged(CITY_LIBRARY "PropBoxes.cpp", &szText);
	szText.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool WritePropTables(CDrawnModels* pcDrawn)
{
	CArrayChars	aszKinds;
	CChars		szNumbers;
	CChars		szThings;
	CChars		szBoxes;
	CChars		szProp;
	CChars		szAfter;		//What the next prop's number is, if it isn't only one more than the last one's.
	bool		bResult;
	int32		iBoxes;
	size		ui;

	bResult = ReadKindNames(&aszKinds);
	szNumbers.Init();
	szThings.Init();
	szBoxes.Init();
	szAfter.Init(" = PR_Boxed");
	iBoxes = 0;
	for (ui = 0; bResult && (ui < pcDrawn->NumDrawn()); ui++)
	{
		MakeEnumName(&szProp, pcDrawn->Get(ui)->pcModel->mszName.Text());
		szNumbers.Append("\t")->Append(&szProp)->Append(&szAfter)->Append(",\n");
		szAfter.Set("");
		if (pcDrawn->Get(ui)->pcModel->NumParts() > 1)
		{
			szAfter.Append(" = ")->Append(&szProp)->Append(" + ")->Append(pcDrawn->Get(ui)->pcModel->NumParts());
		}
		bResult = AppendProp(&szThings, &szBoxes, &iBoxes, pcDrawn->Get(ui), szProp.Text(), &aszKinds);
		szProp.Kill();
	}
	bResult = bResult && WriteNumbers(szNumbers.Text(), szAfter.Text()) && WriteBoxes(szThings.Text(), szBoxes.Text());
	if (bResult)
	{
		printf("%d things, %d boxes\n", (int)pcDrawn->NumDrawn(), (int)iBoxes);
	}
	szAfter.Kill();
	szBoxes.Kill();
	szThings.Kill();
	szNumbers.Kill();
	aszKinds.Kill();
	return bResult;
}

