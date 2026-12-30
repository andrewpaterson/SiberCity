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
void GetPaintingFileName(CChars* pszDest, const char* szDirectory, uint8 uiPainting, bool bTurned)
{
	CChars	szName;

	szName.Init(gasPersonPaintings[uiPainting].szName);
	szName.Append(bTurned ? " turned" : "");
	GetPaintedFileName(pszDest, szDirectory, "People" _FS_ "Painted", szName.Text());
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each part has a row from in front and one from behind.  The left half is as it was painted, and the right half says of
// each pixel how near it is, whose colour it has and how bright.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetPaintingSheetSize(int32 iFaces)
{
	SInt32Vec2	sSize;
	int32		i;

	sSize.Init(0, 0);
	for (i = 0; i < PP_Max; i++)
	{
		sSize.x = Greater(sSize.x, gasPaintingCells[i].uiWidth * gasPaintingCells[i].uiFrames * 2);
		sSize.y += gasPaintingCells[i].uiHeight * iFaces;
	}
	return sSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetTurnedSheetSize(void)
{
	SInt32Vec2	sSize;

	sSize = GetPaintingSheetSize(TURNED_FACES);
	sSize.y += TURNED_FACES * 2;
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
	sPixel.uiTag = (uint8)((iWhose > 192) ? PT_Hair : ((iWhose > 64) ? PT_Skin : ((iWhose > 24) ? PT_Cloth : PT_Max)));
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
	CColourPicture	cTurned;
	CChars			szFileName;
	SInt32Vec2		sSize;
	uint8			ui;

	masParts.Init();
	masPixels.Init();
	masTurned.Init();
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
			AddSheet(pcSheet, PERSON_FACES);
		}
	}
	cReader.Kill();
	sSize = GetTurnedSheetSize();
	for (ui = 0; ui < PERSON_PAINTINGS; ui++)
	{
		mauiTurnedJoints[ui] = PAINTING_NONE;
		if (!mabRead[ui])
		{
			continue;
		}
		GetPaintingFileName(&szFileName, szDirectory, ui, true);
		cTurned.Init();
		if (cTurned.LoadSized(szFileName.Text(), sSize.x, sSize.y))
		{
			AddTurned(ui, &cTurned);
		}
		cTurned.Kill();
		szFileName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPaintings::Kill(void)
{
	mszProblems.Kill();
	masTurned.Kill();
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
	return GetPart(mauiFirst[uiPainting], ePart, PERSON_FACES, uiFace, uiFrame);
}


//////////////////////////////////////////////////////////////////////////
//
// The same of one that IsTurned.
//
//////////////////////////////////////////////////////////////////////////
SPersonPart* CPersonPaintings::GetTurned(uint8 uiPainting, EPaintingPart ePart, uint8 uiTurned, uint8 uiFrame)
{
	return GetPart(mauiTurned[uiPainting], ePart, TURNED_FACES, uiTurned, uiFrame);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaintingJoints* CPersonPaintings::GetTurnedJoints(uint8 uiPainting, uint8 uiTurned, uint8 uiFrame)
{
	return masTurned.Get(((size)mauiTurnedJoints[uiPainting] * TURNED_FACES + uiTurned) * PAINTING_FRAMES + uiFrame);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether all that somebody has on is painted facing that way, one of TURNED_FACES, in the frames of a pose.  If it isn't they're drawn the nearest way
// that they are, all of them, as parts that face two ways don't look right together.  A pack that isn't is put on them as it is.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonPaintings::IsTurned(const SPaintedWear* psPainted, uint8 uiTurned, uint8 uiLegs, uint8 uiTop, uint8 uiHead)
{
	const uint8*	auiPaintings;

	auiPaintings = psPainted->auiPaintings;
	return HasTurned(auiPaintings[PP_Legs], PP_Legs, uiTurned, uiLegs) && HasTurned(auiPaintings[PP_Top], PP_Top, uiTurned, uiTop) && HasTurned(auiPaintings[PP_Head], PP_Head, uiTurned, uiHead);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPersonPaintings::HasTurned(uint8 uiPainting, EPaintingPart ePart, uint8 uiTurned, uint8 uiFrame)
{
	return (uiTurned != TURNED_NONE) && (mauiTurnedJoints[uiPainting] != PAINTING_NONE) && (GetTurned(uiPainting, ePart, uiTurned, uiFrame)->uiWidth != 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPersonPart* CPersonPaintings::GetPart(size uiFirst, EPaintingPart ePart, int32 iFaces, uint8 uiFace, uint8 uiFrame)
{
	int32	i;

	for (i = 0; i < ePart; i++)
	{
		uiFirst += (size)gasPaintingCells[i].uiFrames * iFaces;
	}
	return masParts.Get(uiFirst + (size)uiFace * gasPaintingCells[ePart].uiFrames + uiFrame);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if there isn't one that can be used.
//
//////////////////////////////////////////////////////////////////////////
CColourPicture* CPersonPaintings::GetSheet(CPictureReader* pcReader, uint8 uiPainting)
{
	SInt32Vec2	sSize;

	sSize = GetPaintingSheetSize();
	return pcReader->GetSized(uiPainting, sSize.x, sSize.y, &mszProblems);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SPersonJoint GetPaintedJoint(ARGB32 sColour)
{
	SPersonJoint	sJoint;

	sJoint.iX = (int8)((int32)Get8BitRedColour(sColour) - 128);
	sJoint.iY = (int8)((int32)Get8BitGreenColour(sColour) - 128);
	sJoint.iNear = (int8)((int32)Get8BitBlueColour(sColour) - 128);
	return sJoint;
}


//////////////////////////////////////////////////////////////////////////
//
// The ways between that one of them is painted facing, from a sheet of GetTurnedSheetSize.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPaintings::AddTurned(uint8 uiPainting, CColourPicture* pcSheet)
{
	SPaintingJoints*	psJoints;
	int32				iTop;
	int32				iFace;
	int32				iFrame;

	mauiTurned[uiPainting] = masParts.NumElements();
	mauiTurnedJoints[uiPainting] = (uint8)(masTurned.NumElements() / (TURNED_FACES * PAINTING_FRAMES));
	AddSheet(pcSheet, TURNED_FACES);
	iTop = GetPaintingSheetSize(TURNED_FACES).y;
	for (iFace = 0; iFace < TURNED_FACES; iFace++)
	{
		for (iFrame = 0; iFrame < PAINTING_FRAMES; iFrame++)
		{
			psJoints = masTurned.Add();
			psJoints->sHips = GetPaintedJoint(pcSheet->Get(iFrame, iTop + iFace * 2));
			psJoints->sHead = GetPaintedJoint(pcSheet->Get(iFrame, iTop + iFace * 2 + 1));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPaintings::AddSheet(CColourPicture* pcSheet, int32 iFaces)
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
		for (iFace = 0; iFace < iFaces; iFace++)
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
//
//////////////////////////////////////////////////////////////////////////
void CPersonPaintings::AddPart(CColourPicture* pcSheet, const SPaintingCell* psCell, int32 iLeft, int32 iTop)
{
	SPaintedPixel	sPixel;
	CInt32Rect		cCell;
	CInt32Rect		cDrawn;
	int32			x;
	int32			y;

	cCell.Init(iLeft, iTop, iLeft + psCell->uiWidth, iTop + psCell->uiHeight);
	StartPersonPart(masParts.Add(), &cDrawn, pcSheet, &cCell, psCell->uiLeft, psCell->uiUp, masPixels.NumElements());
	for (y = cDrawn.GetTop(); y < cDrawn.GetBottom(); y++)
	{
		for (x = cDrawn.GetLeft(); x < cDrawn.GetRight(); x++)
		{
			sPixel = GetPaintedPixel(pcSheet->Get(x, y), pcSheet->Get(pcSheet->GetWidth() / 2 + x, y));
			masPixels.Add(&sPixel);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether nobody could tell who's in what they've on, which is only painted once.
//
//////////////////////////////////////////////////////////////////////////
static bool IsBuildHidden(const SPersonWear* psWear) { return (psWear->auiStyles[PS_Top] == WT_EnforcerArmour) && (psWear->uiBuild != PB_Child); }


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
	if (((psPainting->uiBuild != psWear->uiBuild) && !IsBuildHidden(psWear)) || (psWear->auiStyles[eSlot] == PERSON_NO_PACK))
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
// One of those that are painted as what's worn in a slot, always the same one for its cloth, or for whose head it is: PAINTING_NONE if there are
// none.  A head that's only worn with its own top is the one that's worn with that, and what's only worn in a cloth is
// what's worn when it's that.  A head that's only for whoever's grey is what they have.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPersonPaintings::Pick(const SPersonWear* psWear, EPersonSlot eSlot, uint8 uiTop)
{
	uint8	auiFound[PERSON_PAINTINGS];
	int32	iFound;
	int32	iWhich;
	uint8	uiCloth;
	uint8	ui;
	bool	bGrey;
	bool	bOnly;
	bool	bAnyOnly;

	iFound = 0;
	bAnyOnly = false;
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
		bGrey = (eSlot == PS_Head) && gasPersonPaintings[ui].bGrey;
		if (((uiCloth != PERSON_CLOTHS) && (uiCloth != psWear->auiCloths[eSlot])) || (bGrey && (psWear->uiHair != PERSON_HAIR_GREY)))
		{
			continue;
		}
		bOnly = (uiCloth != PERSON_CLOTHS) || bGrey;
		if (bOnly && !bAnyOnly)
		{
			bAnyOnly = true;
			iFound = 0;
		}
		if (bOnly || !bAnyOnly)
		{
			auiFound[iFound] = ui;
			iFound++;
		}
	}
	if (iFound == 0)
	{
		return PAINTING_NONE;
	}
	//Whoever they are, and not what they've on, so that they don't have another face whenever they change.
	iWhich = (eSlot == PS_Head) ? (psWear->uiSkin + psWear->uiHair + psWear->uiLight + psWear->uiTrim) : psWear->auiCloths[eSlot];
	return auiFound[iWhich % iFound];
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
