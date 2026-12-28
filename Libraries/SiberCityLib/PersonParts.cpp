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
#include <string.h>
#include "PersonParts.h"


//What a set colour has of red, green and blue, in halves of the most.  The same as gasSetColours in PaintCity's PeopleSheets.cpp.
static const uint8	gaauiTagColours[PT_Max][3] =
{
	{2, 1, 0},
	{2, 0, 0},
	{0, 2, 0},
	{0, 2, 2},
	{2, 2, 2},
	{0, 0, 2},
	{2, 0, 2},
	{0, 1, 2},
	{2, 2, 0},
};


//A block, from a slot's joint.
struct SPlainPart
{
	int8		iLeft;
	int8		iTop;
	uint8		uiWidth;
	uint8		uiHeight;
	EPersonTag	eTag;
};


static const SPlainPart	gasPlainParts[PS_Max] =
{
	{-6, -13, 11, 15, PT_Dark},
	{-6, -25, 12, 14, PT_Cloth},
	{-7, -15, 15, 16, PT_Cloth},
	{-3, -13, 6, 9, PT_Cloth},
	{-4, -5, 9, 10, PT_Skin},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void GetPartFileName(CChars* pszDest, const char* szDirectory, EPersonSlot eSlot, uint8 uiStyle)
{
	pszDest->Init(szDirectory);
	pszDest->Append(_FS_ "People" _FS_)->Append(gasPersonSlots[eSlot].szFolder)->Append(_FS_)->Append(gasPersonSlots[eSlot].paszStyles[uiStyle])->Append(".png");
}


//////////////////////////////////////////////////////////////////////////
//
// What a sheet's pixel is of, how bright and how near.
//
//////////////////////////////////////////////////////////////////////////
SPartPixel GetPartPixel(ARGB32 sColour, ARGB32 sNear)
{
	SPartPixel	sPixel;
	int32		aiColour[3];
	int32		aiHalves[3];	//Of the most of the three that each is.
	int32		iMost;
	int32		i;
	uint8		uiTag;
	bool		bSame;

	sPixel.uiTag = PT_Max;
	sPixel.uiPercent = 0;
	sPixel.uiNear = 0;
	if (Get8BitAlphaColour(sColour) < 128)
	{
		return sPixel;
	}

	aiColour[0] = Get8BitRedColour(sColour);
	aiColour[1] = Get8BitGreenColour(sColour);
	aiColour[2] = Get8BitBlueColour(sColour);
	iMost = Greater(1, GetBrightest(sColour));
	for (i = 0; i < 3; i++)
	{
		aiHalves[i] = (aiColour[i] * 4 > iMost * 3) ? 2 : ((aiColour[i] * 4 > iMost) ? 1 : 0);
	}
	for (uiTag = 0; uiTag < PT_Max; uiTag++)
	{
		bSame = true;
		for (i = 0; i < 3; i++)
		{
			bSame = bSame && (aiHalves[i] == gaauiTagColours[uiTag][i]);
		}
		if (bSame)
		{
			sPixel.uiTag = uiTag;
			sPixel.uiPercent = (uint8)(iMost * 100 / PERSON_FULL_COLOUR);
			sPixel.uiNear = Get8BitRedColour(sNear);
			return sPixel;
		}
	}
	return sPixel;
}


//////////////////////////////////////////////////////////////////////////
//
// szDirectory may be NULL, and then they're all plain.
//
//////////////////////////////////////////////////////////////////////////
void CPersonParts::Init(const char* szDirectory)
{
	CPictureReader		cReader;
	CColourPicture*		pcSheet;
	const SPersonSlot*	psSlot;
	CChars				szFileName;
	size				uiSheet;
	int32				iSlot;
	int32				iRow;
	int32				iFrame;
	uint8				uiStyle;

	masParts.Init();
	masPixels.Init();
	mszProblems.Init();
	cReader.Init();
	for (iSlot = 0; (szDirectory != NULL) && (iSlot < PS_Max); iSlot++)
	{
		for (uiStyle = 0; uiStyle < gasPersonSlots[iSlot].uiStyles; uiStyle++)
		{
			GetPartFileName(&szFileName, szDirectory, (EPersonSlot)iSlot, uiStyle);
			cReader.Add(szFileName.Text());
			szFileName.Kill();
		}
	}
	uiSheet = 0;
	for (iSlot = 0; iSlot < PS_Max; iSlot++)
	{
		psSlot = &gasPersonSlots[iSlot];
		mauiFirst[iSlot] = masParts.NumElements();
		for (uiStyle = 0; uiStyle < psSlot->uiStyles; uiStyle++)
		{
			pcSheet = (szDirectory != NULL) ? GetSheet(&cReader, uiSheet, psSlot) : NULL;
			for (iRow = 0; iRow < PB_Max * PERSON_FACES; iRow++)
			{
				for (iFrame = 0; iFrame < psSlot->uiFrames; iFrame++)
				{
					if (pcSheet != NULL)
					{
						AddPart(pcSheet, (EPersonSlot)iSlot, iRow, iFrame);
					}
					else
					{
						AddPlainPart((EPersonSlot)iSlot);
					}
				}
			}
			uiSheet++;
		}
	}
	cReader.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonParts::Kill(void)
{
	mszProblems.Kill();
	masPixels.Kill();
	masParts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CPersonParts::NumParts(void) const { return masParts.NumElements(); }
const char* CPersonParts::GetProblems(void) { return mszProblems.Text(); }
SPartPixel* CPersonParts::GetPixels(SPersonPart* psPart) { return masPixels.Get(psPart->uiFirst); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPersonPart* CPersonParts::Get(EPersonSlot eSlot, uint8 uiStyle, uint8 uiBuild, uint8 uiFace, uint8 uiFrame)
{
	return masParts.Get(mauiFirst[eSlot] + (((size)uiStyle * PB_Max + uiBuild) * PERSON_FACES + uiFace) * gasPersonSlots[eSlot].uiFrames + uiFrame);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if there isn't one that can be used.
//
//////////////////////////////////////////////////////////////////////////
CColourPicture* CPersonParts::GetSheet(CPictureReader* pcReader, size uiSheet, const SPersonSlot* psSlot)
{

	return pcReader->GetSized(uiSheet, psSlot->uiWidth * psSlot->uiFrames * 2, psSlot->uiHeight * PB_Max * PERSON_FACES, &mszProblems);
}


//////////////////////////////////////////////////////////////////////////
//
// A frame off a sheet, without the empty rows and columns round it.  Its joint is at (iJointX, iJointY) in its cell, and
// pcDrawn is given where on the sheet it is.
//
//////////////////////////////////////////////////////////////////////////
void StartPersonPart(SPersonPart* psDest, CInt32Rect* pcDrawn, CColourPicture* pcSheet, CInt32Rect* pcCell, int32 iJointX, int32 iJointY, size uiFirst)
{
	pcSheet->FindDrawn(pcDrawn, pcCell);
	psDest->uiFirst = uiFirst;
	psDest->uiWidth = (uint8)pcDrawn->GetWidth();
	psDest->uiHeight = (uint8)pcDrawn->GetHeight();
	psDest->iLeft = (int8)(pcDrawn->GetLeft() - pcCell->GetLeft() - iJointX);
	psDest->iTop = (int8)(pcDrawn->GetTop() - pcCell->GetTop() - iJointY);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonParts::AddPart(CColourPicture* pcSheet, EPersonSlot eSlot, int32 iRow, int32 iFrame)
{
	const SPersonSlot*	psSlot;
	SPartPixel			sPixel;
	CInt32Rect			cCell;
	CInt32Rect			cDrawn;
	int32				x;
	int32				y;

	psSlot = &gasPersonSlots[eSlot];
	cCell.Init(iFrame * psSlot->uiWidth, iRow * psSlot->uiHeight, (iFrame + 1) * psSlot->uiWidth, (iRow + 1) * psSlot->uiHeight);
	StartPersonPart(masParts.Add(), &cDrawn, pcSheet, &cCell, psSlot->uiLeft, psSlot->uiUp, masPixels.NumElements());
	for (y = cDrawn.GetTop(); y < cDrawn.GetBottom(); y++)
	{
		for (x = cDrawn.GetLeft(); x < cDrawn.GetRight(); x++)
		{
			sPixel = GetPartPixel(pcSheet->Get(x, y), pcSheet->Get(pcSheet->GetWidth() / 2 + x, y));
			masPixels.Add(&sPixel);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonParts::AddPlainPart(EPersonSlot eSlot)
{
	const SPlainPart*	psPlain;
	SPersonPart			sPart;
	SPartPixel			sPixel;
	int32				i;

	psPlain = &gasPlainParts[eSlot];
	sPart.uiFirst = masPixels.NumElements();
	sPart.uiWidth = psPlain->uiWidth;
	sPart.uiHeight = psPlain->uiHeight;
	sPart.iLeft = psPlain->iLeft;
	sPart.iTop = psPlain->iTop;
	masParts.Add(&sPart);
	sPixel.uiTag = (uint8)psPlain->eTag;
	sPixel.uiNear = PERSON_NEAR_MIDDLE;
	for (i = 0; i < psPlain->uiWidth * psPlain->uiHeight; i++)
	{
		sPixel.uiPercent = (uint8)((i % psPlain->uiWidth < psPlain->uiWidth / 2) ? 100 : 72);
		masPixels.Add(&sPixel);
	}
}

