/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "PersonPaintings.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void GetPaintingFileName(CChars* pszDest, const char* szDirectory, uint8 uiPainting)
{
	pszDest->Init(szDirectory);
	pszDest->Append(_FS_ "People" _FS_ "Painted" _FS_)->Append(gasPersonPaintings[uiPainting].szName)->Append(".png");
}


//////////////////////////////////////////////////////////////////////////
//
// Each part has a row from in front and one from behind.  The left half is as it was painted, and the right half says of
// each pixel how near it is, whose colour it has and how bright.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetPaintingSheetSize(void)
{
	SInt32Vec2	sSize;
	int32		i;

	sSize.Init(0, 0);
	for (i = 0; i < PP_Max; i++)
	{
		sSize.x = Greater(sSize.x, gasPaintingCells[i].uiWidth * gasPaintingCells[i].uiFrames * 2);
		sSize.y += gasPaintingCells[i].uiHeight * PERSON_FACES;
	}
	return sSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaintedPixel GetPaintedPixel(ARGB32 sColour, ARGB32 sHow)
{
	SPaintedPixel	sPixel;
	int32			iWhose;

	iWhose = Get8BitGreenColour(sHow);
	sPixel.sColour = sColour;
	sPixel.uiTag = (uint8)((iWhose > 192) ? PT_Hair : ((iWhose > 64) ? PT_Skin : PT_Max));
	sPixel.uiPercent = (uint8)Get8BitBlueColour(sHow);
	sPixel.uiNear = (uint8)Get8BitRedColour(sHow);
	return sPixel;
}


//////////////////////////////////////////////////////////////////////////
//
// szDirectory may be NULL, and then nobody's painted.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPaintings::Init(const char* szDirectory)
{
	CPictureReader	cReader;
	CColourPicture*	pcSheet;
	CChars			szFileName;
	uint8			ui;

	masParts.Init();
	masPixels.Init();
	mszProblems.Init();
	cReader.Init();
	for (ui = 0; (szDirectory != NULL) && (ui < PERSON_PAINTINGS); ui++)
	{
		GetPaintingFileName(&szFileName, szDirectory, ui);
		cReader.Add(szFileName.Text());
		szFileName.Kill();
	}
	for (ui = 0; ui < PERSON_PAINTINGS; ui++)
	{
		mauiFirst[ui] = masParts.NumElements();
		pcSheet = (szDirectory != NULL) ? GetSheet(&cReader, ui) : NULL;
		mabRead[ui] = pcSheet != NULL;
		if (mabRead[ui])
		{
			AddSheet(pcSheet);
		}
	}
	cReader.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPaintings::Kill(void)
{
	mszProblems.Kill();
	masPixels.Kill();
	masParts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CPersonPaintings::GetProblems(void) { return mszProblems.Text(); }
SPaintedPixel* CPersonPaintings::GetPixels(SPersonPart* psPart) { return masPixels.Get(psPart->uiFirst); }


//////////////////////////////////////////////////////////////////////////
//
// A part of one that Find has given.  It may be nothing.
//
//////////////////////////////////////////////////////////////////////////
SPersonPart* CPersonPaintings::Get(uint8 uiPainting, EPaintingPart ePart, uint8 uiFace, uint8 uiFrame)
{
	size	uiPart;
	int32	i;

	uiPart = mauiFirst[uiPainting];
	for (i = 0; i < ePart; i++)
	{
		uiPart += (size)gasPaintingCells[i].uiFrames * PERSON_FACES;
	}
	return masParts.Get(uiPart + (size)uiFace * gasPaintingCells[ePart].uiFrames + uiFrame);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if there isn't one that can be used.
//
//////////////////////////////////////////////////////////////////////////
CColourPicture* CPersonPaintings::GetSheet(CPictureReader* pcReader, uint8 uiPainting)
{
	CColourPicture*	pcSheet;
	SInt32Vec2		sSize;

	sSize = GetPaintingSheetSize();
	pcSheet = pcReader->Get(uiPainting);
	if (pcSheet == NULL)
	{
		mszProblems.Append(pcReader->GetFileName(uiPainting))->Append(": can't be read\n");
	}
	else if ((pcSheet->GetWidth() != sSize.x) || (pcSheet->GetHeight() != sSize.y))
	{
		mszProblems.Append(pcReader->GetFileName(uiPainting))->Append(": isn't the size of its frames\n");
		pcSheet = NULL;
	}
	return pcSheet;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPaintings::AddSheet(CColourPicture* pcSheet)
{
	const SPaintingCell*	psCell;
	int32					iTop;
	int32					iPart;
	int32					iFace;
	int32					iFrame;

	iTop = 0;
	for (iPart = 0; iPart < PP_Max; iPart++)
	{
		psCell = &gasPaintingCells[iPart];
		for (iFace = 0; iFace < PERSON_FACES; iFace++)
		{
			for (iFrame = 0; iFrame < psCell->uiFrames; iFrame++)
			{
				AddPart(pcSheet, psCell, iFrame * psCell->uiWidth, iTop);
			}
			iTop += psCell->uiHeight;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A frame off a sheet, without the empty rows and columns round it.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPaintings::AddPart(CColourPicture* pcSheet, const SPaintingCell* psCell, int32 iLeft, int32 iTop)
{
	SPersonPart		sPart;
	SPaintedPixel	sPixel;
	SInt32Vec2		sLow;
	SInt32Vec2		sHigh;
	int32			x;
	int32			y;

	sLow.Init(psCell->uiWidth, psCell->uiHeight);
	sHigh.Init(-1, -1);
	for (y = 0; y < psCell->uiHeight; y++)
	{
		for (x = 0; x < psCell->uiWidth; x++)
		{
			if (pcSheet->Get(iLeft + x, iTop + y) != COLOUR_CLEAR)
			{
				sLow.Init(Lesser(sLow.x, x), Lesser(sLow.y, y));
				sHigh.Init(Greater(sHigh.x, x), Greater(sHigh.y, y));
			}
		}
	}

	sPart.uiFirst = masPixels.NumElements();
	sPart.uiWidth = (uint8)Greater(0, sHigh.x - sLow.x + 1);
	sPart.uiHeight = (uint8)Greater(0, sHigh.y - sLow.y + 1);
	sPart.iLeft = (int8)(sLow.x - psCell->uiLeft);
	sPart.iTop = (int8)(sLow.y - psCell->uiUp);
	masParts.Add(&sPart);
	for (y = sLow.y; y <= sHigh.y; y++)
	{
		for (x = sLow.x; x <= sHigh.x; x++)
		{
			sPixel = GetPaintedPixel(pcSheet->Get(iLeft + x, iTop + y), pcSheet->Get(iLeft + pcSheet->GetWidth() / 2 + x, iTop + y));
			masPixels.Add(&sPixel);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether someone's part can be what's worn in a slot.  The legs are PS_Middle, with what's on the feet.
//
//////////////////////////////////////////////////////////////////////////
bool IsPaintedAs(uint8 uiPainting, const SPersonWear* psWear, EPersonSlot eSlot)
{
	const SPersonPainting*	psPainting;
	uint32					uiStyles;

	psPainting = &gasPersonPaintings[uiPainting];
	if ((psPainting->uiBuild != psWear->uiBuild) || (psWear->auiStyles[eSlot] == PERSON_NO_PACK))
	{
		return false;
	}
	switch (eSlot)
	{
	case PS_Legs:	uiStyles = psPainting->uiLegs;		break;
	case PS_Middle:	uiStyles = psPainting->uiMiddles;	break;
	case PS_Top:	uiStyles = psPainting->uiTops;		break;
	case PS_Pack:	uiStyles = psPainting->uiPacks;		break;
	default:		uiStyles = psPainting->uiHeads;		break;
	}
	return ((uiStyles & PAINTING_BIT(psWear->auiStyles[eSlot])) != 0) && ((eSlot != PS_Middle) || IsPaintedAs(uiPainting, psWear, PS_Legs));
}


//////////////////////////////////////////////////////////////////////////
//
// One of those that are painted as what's worn in a slot, always the same one for its cloth: PAINTING_NONE if there are
// none.  A head that's only worn with its own top is the one that's worn with that, and what's only worn in a cloth is
// what's worn when it's that.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonPaintings::Pick(const SPersonWear* psWear, EPersonSlot eSlot, uint8 uiTop)
{
	uint8	auiFound[PERSON_PAINTINGS];
	int32	iFound;
	uint8	uiCloth;
	uint8	ui;
	bool	bOwnCloth;

	iFound = 0;
	bOwnCloth = false;
	for (ui = 0; ui < PERSON_PAINTINGS; ui++)
	{
		if (!mabRead[ui] || !IsPaintedAs(ui, psWear, eSlot))
		{
			continue;
		}
		if ((eSlot == PS_Head) && gasPersonPaintings[ui].bAlone)
		{
			if (ui == uiTop)
			{
				return ui;
			}
			continue;
		}
		uiCloth = ((eSlot == PS_Top) || (eSlot == PS_Middle)) ? gasPersonPaintings[ui].uiCloth : (uint8)PERSON_CLOTHS;
		if ((uiCloth != PERSON_CLOTHS) && (uiCloth != psWear->auiCloths[eSlot]))
		{
			continue;
		}
		if ((uiCloth != PERSON_CLOTHS) && !bOwnCloth)
		{
			bOwnCloth = true;
			iFound = 0;
		}
		if ((uiCloth != PERSON_CLOTHS) || !bOwnCloth)
		{
			auiFound[iFound] = ui;
			iFound++;
		}
	}
	return (iFound == 0) ? (uint8)PAINTING_NONE : auiFound[psWear->auiCloths[eSlot] % iFound];
}


//////////////////////////////////////////////////////////////////////////
//
// Whose parts are what someone has on.  False if any of it but the pack isn't painted, as what's painted and what's
// modelled don't look right together on one person.  What's all in one piece, a long coat or a suit, is one painting's:
// the one that has their feet right.  A tight suit's legs are its own top's, and a gang's too.
// Whoever's in a towel, or in nothing, is one painting from the neck down.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonPaintings::Find(const SPersonWear* psWear, SPaintedWear* psDest)
{
	uint8	uiLegs;

	uiLegs = Pick(psWear, PS_Middle, PAINTING_NONE);
	psDest->auiPaintings[PP_Legs] = uiLegs;
	psDest->auiPaintings[PP_Top] = (((psWear->auiStyles[PS_Top] < WT_Coat) && (psWear->auiStyles[PS_Top] != WT_Bare)) || (uiLegs == PAINTING_NONE)) ? Pick(psWear, PS_Top, PAINTING_NONE) : uiLegs;
	if (((psWear->auiStyles[PS_Top] == WT_TightSuit) || (psWear->auiStyles[PS_Top] == WT_GangJacket)) && (psDest->auiPaintings[PP_Top] != PAINTING_NONE) && IsPaintedAs(psDest->auiPaintings[PP_Top], psWear, PS_Middle))
	{
		psDest->auiPaintings[PP_Legs] = psDest->auiPaintings[PP_Top];
	}
	psDest->auiPaintings[PP_Head] = Pick(psWear, PS_Head, psDest->auiPaintings[PP_Top]);
	psDest->auiPaintings[PP_Pack] = Pick(psWear, PS_Pack, PAINTING_NONE);
	return (psDest->auiPaintings[PP_Top] != PAINTING_NONE) && (psDest->auiPaintings[PP_Legs] != PAINTING_NONE) && (psDest->auiPaintings[PP_Head] != PAINTING_NONE);
}
