/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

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
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "PeoplePictures.h"
#include "PictureStore.h"


#define PALETTE_PEOPLE		960		//How many of them its colours are chosen for.


//////////////////////////////////////////////////////////////////////////
//
// The grid and the list outlive the store.  szDirectory may be NULL, and
// then everything is a guide.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::Init(CCityGrid* pcGrid, CPictureList* pcList, const char* szDirectory)
{
	SStoredPicture*	psStored;
	CColourPicture*	pcProp;
	CFileUtil		cFileUtil;
	CChars			szFinished;
	size			ui;
	bool			bAny;

	mpcGrid = pcGrid;
	mpcList = pcList;
	mszDirectory.Init((szDirectory != NULL) ? szDirectory : "");
	mszProblems.Init();
	masPictures.Init();
	masPictures.AddNum(pcList->NumPictures());
	mcFacades.Init(szDirectory);
	szFinished.Init(mszDirectory.Text());
	szFinished.Append(_FS_)->Append("Finished");
	bAny = (szDirectory != NULL) && cFileUtil.IsDirectory(szFinished.Text());
	szFinished.Kill();
	for (ui = 0; ui < pcList->NumPictures(); ui++)
	{
		psStored = masPictures.Get(ui);
		InitStored(psStored);
		psStored->cColours.Init();
		psStored->bFinished = bAny && LoadFinished(ui);
	}
	mcProps.Init(pcGrid->GetPropTable(), szDirectory);
	mszProblems.Append(mcProps.GetProblems());
	for (ui = 0; ui < mcProps.NumPictures(); ui++)
	{
		psStored = masPictures.Add();
		InitStored(psStored);
		pcProp = &mcProps.Get(ui)->cColours;
		psStored->cColours.Init(pcProp->GetWidth(), pcProp->GetHeight());
		psStored->cColours.Draw(pcProp, 0, 0);
		psStored->bFinished = mcProps.Get(ui)->bFinished;
	}
	MakePartPictures();
	MakeSlabPictures();
	mbPalette = false;
	for (ui = 0; ui < BD_Max; ui++)
	{
		mabWeavers[ui] = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All that any of the list's pictures have.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::MakePartPictures(void)
{
	SStoredPicture*	psStored;
	SCityPicture*	psPicture;
	SPartPicture	sPart;
	SFinePattern	sTurned;
	uint32			uiIndex;
	size			ui;
	int32			i;

	masPartPictures.Init();
	mauiParts.Init();
	for (ui = 0; ui < NumPatternPictures(); ui++)
	{
		psPicture = mpcList->Get(ui);
		TurnPattern(&sTurned, mpcGrid->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn);
		for (i = 0; i < RP_Max; i++)
		{
			uiIndex = UINT32_MAX;
			if ((psPicture->uiSlope == SLOPE_FLAT) && HasRoomPart(&sTurned, (ERoomPart)i))
			{
				uiIndex = (uint32)masPartPictures.NumElements();
				sPart.uiPicture = ui;
				sPart.ePart = (ERoomPart)i;
				masPartPictures.Add(&sPart);
				psStored = masPictures.Add();
				InitStored(psStored);
				psStored->cColours.Init();
				psStored->bFinished = true;
			}
			mauiParts.Add(&uiIndex);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A cut is from the guide, as a finished picture shows nothing of what's
// behind the wall.  What's in front is some of the picture it's drawn
// over.  Either picture may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawPartPicture(CColourPicture* pcDest, CDepthPicture* pcDepths, size uiPicture)
{
	CColourPicture	cGuide;
	SCityPicture*	psPicture;
	SPartPicture*	psPart;
	SFinePattern	sTurned;
	SFinePattern	sSome;
	int32			x;
	int32			y;

	psPart = masPartPictures.Get(uiPicture - GetFirstPart());
	psPicture = mpcList->Get(psPart->uiPicture);
	TurnPattern(&sTurned, mpcGrid->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn);
	MakeRoomPart(&sSome, &sTurned, psPart->ePart);
	cGuide.Init();
	DrawGuide(&cGuide, &sSome, 0, SLOPE_FLAT, NULL, pcDepths, &mcFacades, &sTurned);
	if (pcDest != NULL)
	{
		pcDest->Kill();
		pcDest->Init(cGuide.GetWidth(), cGuide.GetHeight());
		pcDest->Draw(&cGuide, 0, 0);
		if (psPart->ePart == RP_CutFront)
		{
			MakeRoomPart(&sSome, &sTurned, RP_Cut);
			DrawGuide(&cGuide, &sSome, 0, SLOPE_FLAT, NULL, NULL, &mcFacades, &sTurned);
		}
		for (y = 0; (psPart->ePart != RP_Cut) && (y < pcDest->GetHeight()); y++)
		{
			for (x = 0; x < pcDest->GetWidth(); x++)
			{
				if (pcDest->Get(x, y) != COLOUR_CLEAR)
				{
					pcDest->Set(x, y, (psPart->ePart == RP_CutFront) ? cGuide.Get(x, y) : GetColours(psPart->uiPicture)->Get(x, y));
				}
			}
		}
	}
	cGuide.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Every part of a slab there is on any of the list's pictures of ground.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::MakeSlabPictures(void)
{
	SStoredPicture*	psStored;
	STurnedPattern	sPattern;
	SSlabPicture	sSlab;
	uint64			uiKey;
	uint32			uiIndex;
	size			ui;
	int32			iLevel;
	int32			x;
	int32			y;

	mcSlabs.Init(mszDirectory.Empty() ? NULL : mszDirectory.Text());
	masSlabPictures.Init();
	mcSlabIndices.Init();
	mauiSlabKinds.Init();
	for (ui = 0; ui < NumPatternPictures(); ui++)
	{
		*mauiSlabKinds.Add() = FindSlabKind(ui);
	}

	for (y = 0; (mcSlabs.NumParts() != 0) && (y < mpcGrid->GetDepth()); y++)
	{
		for (x = 0; x < mpcGrid->GetWidth(); x++)
		{
			for (iLevel = mpcGrid->GetGroundLevel(x, y); iLevel < mpcGrid->GetLevels(x, y); iLevel++)
			{
				sPattern = mpcGrid->GetPattern(x, y, iLevel);
				if (sPattern.uiPattern == PATTERN_AIR)
				{
					continue;
				}
				sSlab.uiPicture = GetIndex(FindPicture(sPattern.uiPattern, sPattern.uiTurn, mpcGrid->GetSlope(x, y)));
				sSlab.uiPart = FindSlabPart(sSlab.uiPicture, x, y, iLevel);
				uiKey = GetSlabKey(sSlab.uiPicture, sSlab.uiPart);
				if ((sSlab.uiPart != SLAB_NONE) && (mcSlabIndices.Get(&uiKey) == NULL))
				{
					uiIndex = (uint32)masSlabPictures.NumElements();
					mcSlabIndices.Put(&uiKey, &uiIndex);
					masSlabPictures.Add(&sSlab);
				}
			}
		}
	}

	for (ui = 0; ui < masSlabPictures.NumElements(); ui++)
	{
		psStored = masPictures.Add();
		InitStored(psStored);
		psStored->cColours.Init();
		psStored->bFinished = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::InitStored(SStoredPicture* psStored)
{
	int32	i;

	for (i = 0; i < BD_Max; i++)
	{
		psStored->abWoven[i] = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawSlabPicture(size uiPicture)
{
	SSlabPicture*	psSlab;

	psSlab = masSlabPictures.Get(uiPicture - GetFirstSlab());
	mcFacades.LayGround(*mauiSlabKinds.Get(psSlab->uiPicture), mcSlabs.Get(psSlab->uiPart));
	DrawGuideOf(&masPictures.Get(uiPicture)->cColours, psSlab->uiPicture);
	mcFacades.LayGround(FK_Air, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Of what can be seen from above in a picture of the list's, the kind that
// has slabs, and the most of it if there are more.  A finished picture's
// ground stays as it was painted.
//
//////////////////////////////////////////////////////////////////////////
uint16 CPictureStore::FindSlabKind(size uiPicture)
{
	const SFinePattern*	psPattern;
	int32				aiSeen[FK_Max];
	uint16				uiBest;
	uint16				uiKind;
	int32				x;
	int32				y;
	int32				z;

	uiBest = FK_Air;
	if (!IsFinished(uiPicture))
	{
		memset(aiSeen, 0, sizeof(aiSeen));
		psPattern = mpcGrid->GetPatterns()->Get(mpcList->Get(uiPicture)->uiPattern);
		for (y = 0; y < PATTERN_SIZE; y++)
		{
			for (x = 0; x < PATTERN_SIZE; x++)
			{
				uiKind = FK_Air;
				for (z = PATTERN_SIZE - 1; (z >= 0) && (uiKind == FK_Air); z--)
				{
					uiKind = psPattern->auiKinds[GetFineIndex(x, y, z)];
				}
				if (mcSlabs.HasSlabs(uiKind))
				{
					aiSeen[uiKind]++;
					uiBest = ((uiBest == FK_Air) || (aiSeen[uiKind] > aiSeen[uiBest])) ? uiKind : uiBest;
				}
			}
		}
	}
	return uiBest;
}


//////////////////////////////////////////////////////////////////////////
//
// SLAB_NONE for what isn't open ground or a roof.
//
//////////////////////////////////////////////////////////////////////////
size CPictureStore::FindSlabPart(size uiPicture, int32 x, int32 y, int32 iLevel)
{
	uint16	uiKind;

	uiKind = *mauiSlabKinds.Get(uiPicture);
	if ((uiKind == FK_Air) || ((iLevel != mpcGrid->GetGroundLevel(x, y)) && !mcSlabs.IsRoof(uiKind)) || (mpcGrid->GetPattern(x, y, iLevel + 1).uiPattern != PATTERN_AIR))
	{
		return SLAB_NONE;
	}
	return mcSlabs.Find(uiKind, x, y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint64 CPictureStore::GetSlabKey(size uiPicture, size uiPart) { return (uint64)uiPicture << 32 | (uint32)uiPart; }
size CPictureStore::NumToPaint(void) { return GetFirstPart(); }
size CPictureStore::GetFirstPart(void) { return GetFirstSlab() - masPartPictures.NumElements(); }
size CPictureStore::GetFirstSlab(void) { return masPictures.NumElements() - masSlabPictures.NumElements(); }
bool CPictureStore::IsProp(size uiPicture) { return (uiPicture >= NumPatternPictures()) && (uiPicture < GetFirstPart()); }
bool CPictureStore::HasSlab(size uiPicture) { return uiPicture >= GetFirstSlab(); }
bool CPictureStore::IsPart(size uiPicture) { return (uiPicture >= GetFirstPart()) && !HasSlab(uiPicture); }


//////////////////////////////////////////////////////////////////////////
//
// The HCP65 shows people too, who aren't in any of these pictures.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::ChoosePalette(void)
{
	CPaletteChooser	cChooser;
	CPeoplePictures	cPeople;
	size			ui;
	SPersonWear		sWear;
	uint32			uiPerson;

	cChooser.Init();
	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		cChooser.Add(GetColours(ui));
	}
	cPeople.Init(mszDirectory.Empty() ? NULL : mszDirectory.Text());
	for (uiPerson = 0; uiPerson < PALETTE_PEOPLE; uiPerson++)
	{
		MakePersonWear(&sWear, uiPerson, (EPersonAge)(uiPerson % AG_Max), (uiPerson & 4) != 0);
		cPeople.Restart();
		cChooser.Add(&cPeople.Draw(&sWear, (EPersonPose)(uiPerson % PO_Max), (uint8)(uiPerson / PO_Max % CS_Max), uiPerson)->cColours);
	}
	cPeople.Kill();
	cChooser.Choose(&msPalette);
	cChooser.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Into a board's colours.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::WeavePicture(size uiPicture, EBoard eBoard)
{
	SStoredPicture*	psStored;

	if (!mabWeavers[eBoard])
	{
		mabWeavers[eBoard] = true;
		macWeavers[eBoard].Init(GetPalette(eBoard));
	}
	psStored = masPictures.Get(uiPicture);
	psStored->abWoven[eBoard] = true;
	psStored->acPictures[eBoard].Init();
	psStored->acPictures[eBoard].SetFromColours(GetColours(uiPicture), &macWeavers[eBoard]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::Kill(void)
{
	size	ui;
	int32	i;

	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		for (i = 0; i < BD_Max; i++)
		{
			if (masPictures.Get(ui)->abWoven[i])
			{
				masPictures.Get(ui)->acPictures[i].Kill();
			}
		}
		masPictures.Get(ui)->cColours.Kill();
	}
	for (i = 0; i < BD_Max; i++)
	{
		if (mabWeavers[i])
		{
			macWeavers[i].Kill();
		}
	}
	masPictures.Kill();
	mcProps.Kill();
	mauiSlabKinds.Kill();
	mcSlabIndices.Kill();
	masSlabPictures.Kill();
	mauiParts.Kill();
	masPartPictures.Kill();
	mcSlabs.Kill();
	mcFacades.Kill();
	mszProblems.Kill();
	mszDirectory.Kill();
	mpcList = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::IsFinished(size uiPicture) { return masPictures.Get(uiPicture)->bFinished; }
size CPictureStore::NumPictures(void) const { return masPictures.NumElements(); }
size CPictureStore::NumPatternPictures(void) const { return mpcList->NumPictures(); }
CPropPictures* CPictureStore::GetPropPictures(void) { return &mcProps; }
SCityPicture* CPictureStore::FindPicture(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope) { return mpcList->Find(uiPattern, uiTurn, uiSlope); }
size CPictureStore::GetIndex(SCityPicture* psPicture) { return (size)(psPicture - mpcList->Get(0)); }
const char* CPictureStore::GetProblems(void) { return mszProblems.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// The SFT65's colours need no palette, so it's NULL.  The HCP65's isn't
// chosen until it's first asked for.
//
//////////////////////////////////////////////////////////////////////////
const SBoardPalette* CPictureStore::GetPalette(EBoard eBoard)
{
	if (eBoard != BD_HCP65)
	{
		return NULL;
	}
	if (!mbPalette)
	{
		mbPalette = true;
		ChoosePalette();
	}
	return &msPalette;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBoardPicture* CPictureStore::Get(size uiPicture, EBoard eBoard)
{
	if (!masPictures.Get(uiPicture)->abWoven[eBoard])
	{
		WeavePicture(uiPicture, eBoard);
	}
	return &masPictures.Get(uiPicture)->acPictures[eBoard];
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CColourPicture* CPictureStore::GetColours(size uiPicture)
{
	CColourPicture*	pcColours;

	pcColours = &masPictures.Get(uiPicture)->cColours;
	if (pcColours->GetWidth() == 0)
	{
		if (uiPicture < NumPatternPictures())
		{
			DrawGuideOf(pcColours, uiPicture);
		}
		else if (HasSlab(uiPicture))
		{
			DrawSlabPicture(uiPicture);
		}
		else if (IsPart(uiPicture))
		{
			DrawPartPicture(pcColours, NULL, uiPicture);
		}
	}
	return pcColours;
}


//////////////////////////////////////////////////////////////////////////
//
// The picture that's the same shape and size, whose depths are used: ground
// with a slab on it is as it is without.
//
//////////////////////////////////////////////////////////////////////////
size CPictureStore::GetShape(size uiPicture)
{
	return HasSlab(uiPicture) ? masSlabPictures.Get(uiPicture - GetFirstSlab())->uiPicture : uiPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// A part of a picture, in place of it.  False if it has none.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::FindPart(size* puiPicture, ERoomPart ePart)
{
	uint32	uiIndex;

	if (*puiPicture >= NumPatternPictures())
	{
		return false;
	}
	uiIndex = *mauiParts.Get(*puiPicture * RP_Max + ePart);
	if (uiIndex == UINT32_MAX)
	{
		return false;
	}
	*puiPicture = GetFirstPart() + uiIndex;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Without drawing it if it hasn't been.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CPictureStore::GetSize(size uiPicture)
{
	CColourPicture*	pcColours;

	uiPicture = IsPart(uiPicture) ? masPartPictures.Get(uiPicture - GetFirstPart())->uiPicture : GetShape(uiPicture);
	if (uiPicture < NumPatternPictures())
	{
		return SInt32Vec2(PICTURE_WIDTH, GetPictureHeight(mpcList->Get(uiPicture)->uiSlope));
	}
	pcColours = &masPictures.Get(uiPicture)->cColours;
	return SInt32Vec2(pcColours->GetWidth(), pcColours->GetHeight());
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if the city has no such picture.
//
//////////////////////////////////////////////////////////////////////////
CBoardPicture* CPictureStore::Get(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope)
{
	SCityPicture*	psPicture;

	psPicture = FindPicture(uiPattern, uiTurn, uiSlope);
	return (psPicture != NULL) ? Get(GetIndex(psPicture)) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Ground with a slab on it isn't counted: it was never a guide to paint.
//
//////////////////////////////////////////////////////////////////////////
size CPictureStore::NumFinished(void)
{
	size	ui;
	size	uiFinished;

	uiFinished = 0;
	for (ui = 0; ui < GetFirstPart(); ui++)
	{
		uiFinished += IsFinished(ui) ? 1 : 0;
	}
	return uiFinished;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::GetFileName(CChars* pszDest, const char* szFolder, size uiPicture, const char* szEnd)
{
	pszDest->Init(mszDirectory.Text());
	pszDest->Append(_FS_)->Append(szFolder)->Append(_FS_);
	AppendName(pszDest, uiPicture);
	pszDest->Append(szEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// The name of a picture's files, without the folder and the end.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::AppendName(CChars* pszDest, size uiPicture)
{
	pszDest->AppendHexLower(mpcList->Get(uiPicture)->uiHash, 16);
}


//////////////////////////////////////////////////////////////////////////
//
// A picture into the folder of the finished ones, where the next store
// finds it.  One that's there already isn't written over.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::SaveFinished(size uiPicture, CColourPicture* pcColours)
{
	CFileUtil	cFileUtil;
	CChars		szFileName;
	bool		bResult;

	GetFileName(&szFileName, "Finished", uiPicture, ".png");
	bResult = !cFileUtil.Exists(szFileName.Text()) && pcColours->Save(szFileName.Text());
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces the guide with the finished picture, if there is one and it's
// the tile's size or a sheet's.  Of a sheet, only what its mask has white
// is taken.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::LoadFinished(size uiPicture)
{
	CFileUtil		cFileUtil;
	CColourPicture	cLoaded;
	CColourPicture	cMask;
	CColourPicture*	pcGuide;
	CChars			szFileName;
	const char*		szProblem;
	int32			iLeft;
	int32			iTop;
	int32			x;
	int32			y;

	GetFileName(&szFileName, "Finished", uiPicture, ".png");
	if (!cFileUtil.Exists(szFileName.Text()))
	{
		szFileName.Kill();
		return false;
	}

	pcGuide = GetColours(uiPicture);
	szProblem = NULL;
	iLeft = 0;
	iTop = 0;
	cMask.Init();
	cLoaded.Init();
	if (!cLoaded.Load(szFileName.Text()))
	{
		szProblem = "can't be read";
	}
	else if ((cLoaded.GetWidth() == SHEET_WIDTH) && (cLoaded.GetHeight() == SHEET_HEIGHT))
	{
		iLeft = SHEET_CORNER_X - CELL_HALF_WIDTH;
		iTop = SHEET_CORNER_Y + 2 * CELL_HALF_HEIGHT - pcGuide->GetHeight();
		DrawMask(&cMask, uiPicture);
	}
	else if ((cLoaded.GetWidth() != pcGuide->GetWidth()) || (cLoaded.GetHeight() != pcGuide->GetHeight()))
	{
		szProblem = "is neither the tile's size nor a sheet's";
	}

	if (szProblem != NULL)
	{
		mszProblems.Append(szFileName.Text())->Append(": ")->Append(szProblem)->Append("\n");
	}
	else
	{
		for (y = 0; y < pcGuide->GetHeight(); y++)
		{
			for (x = 0; x < pcGuide->GetWidth(); x++)
			{
				if ((cMask.GetWidth() == 0) || (cMask.Get(x + iLeft, y + iTop) == COLOUR_WHITE))
				{
					pcGuide->Set(x, y, cLoaded.Get(x + iLeft, y + iTop));
				}
			}
		}
	}
	cLoaded.Kill();
	cMask.Kill();
	szFileName.Kill();
	return szProblem == NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Which picture a game cell has, and where its upper left corner is from
// the city's northern corner.  False if nothing is there.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::FindCell(int32 x, int32 y, int32 iLevel, size* puiPicture, SInt32Vec2* psPlace)
{
	STurnedPattern	sPattern;

	sPattern = mpcGrid->GetPattern(x, y, iLevel);
	if (sPattern.uiPattern == PATTERN_AIR)
	{
		return false;
	}
	*puiPicture = GetIndex(FindPicture(sPattern.uiPattern, sPattern.uiTurn, mpcGrid->GetSlope(x, y)));
	*psPlace = GetScreenPlace(x, y, mpcGrid->GetBase(x, y) + iLevel * PATTERN_SIZE);
	psPlace->x -= CELL_HALF_WIDTH;
	psPlace->y += 2 * CELL_HALF_HEIGHT - GetPictureHeight(mpcGrid->GetSlope(x, y));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, but ground that has slabs is the picture of it with the part of
// one that's laid there.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::FindShownCell(int32 x, int32 y, int32 iLevel, size* puiPicture, SInt32Vec2* psPlace)
{
	uint64	uiKey;
	size	uiPart;

	if (!FindCell(x, y, iLevel, puiPicture, psPlace))
	{
		return false;
	}
	uiPart = FindSlabPart(*puiPicture, x, y, iLevel);
	if (uiPart != SLAB_NONE)
	{
		uiKey = GetSlabKey(*puiPicture, uiPart);
		*puiPicture = GetFirstSlab() + *mcSlabIndices.Get(&uiKey);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same of a prop that's in the column.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::FindProp(int32 x, int32 y, const SCityProp* psProp, size* puiPicture, SInt32Vec2* psPlace)
{
	size	uiPicture;

	uiPicture = mcProps.Find(psProp->uiProp, psProp->uiPlace >> PROP_TURN_SHIFT);
	*puiPicture = NumPatternPictures() + uiPicture;
	*psPlace = GetFineScreenPlace(mpcGrid->GetPropPlace(x, y, psProp));
	psPlace->x += mcProps.Get(uiPicture)->sCorner.x;
	psPlace->y += mcProps.Get(uiPicture)->sCorner.y;
}


//////////////////////////////////////////////////////////////////////////
//
// The props that stand on one level of a column, once that level is
// drawn, as DrawCell does it.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawProps(CBoardPicture* pcDest, int32 iLeft, int32 iTop, int32 x, int32 y, int32 iLevel)
{
	SCityProp*	psProp;
	SInt32Vec2	sPlace;
	size		uiPicture;
	size		uiProps;

	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
	{
		if (psProp->uiLevel == iLevel)
		{
			FindProp(x, y, psProp, &uiPicture, &sPlace);
			pcDest->Draw(Get(uiPicture), iLeft + sPlace.x, iTop + sPlace.y);
		}
		psProp++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same in full colour.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawProps(CColourPicture* pcDest, int32 iLeft, int32 iTop, int32 x, int32 y, int32 iLevel)
{
	SCityProp*	psProp;
	SInt32Vec2	sPlace;
	size		uiPicture;
	size		uiProps;

	for (uiProps = mpcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
	{
		if (psProp->uiLevel == iLevel)
		{
			FindProp(x, y, psProp, &uiPicture, &sPlace);
			pcDest->Draw(GetColours(uiPicture), iLeft + sPlace.x, iTop + sPlace.y);
		}
		psProp++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell's picture onto one whose (iLeft, iTop) is where the city's
// northern corner is.  Cells are drawn from the farthest to the nearest,
// and each column from the ground up.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawCell(CBoardPicture* pcDest, int32 iLeft, int32 iTop, int32 x, int32 y, int32 iLevel)
{
	SInt32Vec2	sPlace;
	size		uiPicture;

	if (FindShownCell(x, y, iLevel, &uiPicture, &sPlace))
	{
		pcDest->Draw(Get(uiPicture), iLeft + sPlace.x, iTop + sPlace.y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The same in full colour.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawCell(CColourPicture* pcDest, int32 iLeft, int32 iTop, int32 x, int32 y, int32 iLevel)
{
	SInt32Vec2	sPlace;
	size		uiPicture;

	if (FindShownCell(x, y, iLevel, &uiPicture, &sPlace))
	{
		pcDest->Draw(GetColours(uiPicture), iLeft + sPlace.x, iTop + sPlace.y);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a picture's place is on the ground, and not something that
// stands on it.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::IsGround(size uiPicture)
{
	SInt32Vec3	sPlace;

	sPlace = mpcList->Get(uiPicture)->sPlace;
	return sPlace.z == mpcGrid->GetGroundLevel(sPlace.x, sPlace.y);
}


//////////////////////////////////////////////////////////////////////////
//
// The guide, though the picture is finished.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawGuideOf(CColourPicture* pcDest, size uiPicture)
{
	SCityPicture*	psPicture;

	psPicture = mpcList->Get(uiPicture);
	DrawGuide(pcDest, mpcGrid->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn, psPicture->uiSlope, NULL, NULL, &mcFacades);
}


//////////////////////////////////////////////////////////////////////////
//
// What a picture's two sides that can be seen are of.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::GetSides(size uiPicture, uint16* puiEast, uint16* puiSouth)
{
	SCityPicture*	psPicture;
	SFinePattern	sTurned;

	psPicture = mpcList->Get(uiPicture);
	TurnPattern(&sTurned, mpcGrid->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn);
	GetFacadeKinds(&sTurned, CS_East, puiEast);
	GetFacadeKinds(&sTurned, CS_South, puiSouth);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of a building's painted walls can be seen in it.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::HasWall(size uiPicture)
{
	uint16	auiEast[PATTERN_SIZE * PATTERN_SIZE];
	uint16	auiSouth[PATTERN_SIZE * PATTERN_SIZE];

	GetSides(uiPicture, auiEast, auiSouth);
	return (mcFacades.Find(auiEast) != NULL) || (mcFacades.Find(auiSouth) != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a painted fan can be seen in it.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::HasFan(size uiPicture)
{
	uint16	auiEast[PATTERN_SIZE * PATTERN_SIZE];
	uint16	auiSouth[PATTERN_SIZE * PATTERN_SIZE];

	GetSides(uiPicture, auiEast, auiSouth);
	return !masPictures.Get(uiPicture)->bFinished && (mcFacades.HasFan(auiEast) || mcFacades.HasFan(auiSouth));
}


//////////////////////////////////////////////////////////////////////////
//
// The picture with its fan turned, iTurn of FAN_TURNS.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawTurnedFan(CColourPicture* pcDest, size uiPicture, int32 iTurn)
{
	mcFacades.TurnFans(iTurn);
	DrawGuideOf(pcDest, uiPicture);
	mcFacades.TurnFans(0);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it has a window that's on a wall that's painted with a light behind it and without, and which it is.
//
//////////////////////////////////////////////////////////////////////////
EWindowLight CPictureStore::GetWindowLight(size uiPicture)
{
	uint16			auiEast[PATTERN_SIZE * PATTERN_SIZE];
	uint16			auiSouth[PATTERN_SIZE * PATTERN_SIZE];
	EWindowLight	eLight;

	if (masPictures.Get(uiPicture)->bFinished)
	{
		return WL_None;
	}
	GetSides(uiPicture, auiEast, auiSouth);
	eLight = mcFacades.GetWindowLight(auiEast);
	return (eLight != WL_None) ? eLight : mcFacades.GetWindowLight(auiSouth);
}


//////////////////////////////////////////////////////////////////////////
//
// With its light out if it's lit, and lit if it isn't.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawSwitchedWindow(CColourPicture* pcDest, size uiPicture)
{
	mcFacades.SwitchWindows(true);
	DrawGuideOf(pcDest, uiPicture);
	mcFacades.SwitchWindows(false);
}


//////////////////////////////////////////////////////////////////////////
//
// How near what a picture shows is.  A finished one is taken to be of the
// same shape as its guide.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawDepths(CDepthPicture* pcDest, size uiPicture)
{
	CColourPicture	cGuide;
	SCityPicture*	psPicture;

	uiPicture = GetShape(uiPicture);
	if (IsPart(uiPicture))
	{
		DrawPartPicture(NULL, pcDest, uiPicture);
		return;
	}
	if (uiPicture >= NumPatternPictures())
	{
		mcProps.DrawDepths(pcDest, uiPicture - NumPatternPictures());
		return;
	}
	cGuide.Init();
	psPicture = mpcList->Get(uiPicture);
	DrawGuide(&cGuide, mpcGrid->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn, psPicture->uiSlope, NULL, pcDest);
	cGuide.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A picture with all that's round it at its place in the city, finished
// where it is.  Ground is as the city shows it, the ground in front over
// its sides and nothing standing on it, as with its sides seen it would be
// painted as a block.  Anything else is on top of all that's round it, so
// that the whole of it can be painted.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawSheet(CColourPicture* pcDest, size uiPicture)
{
	SInt32Vec3	sPlace;
	SInt32Vec2	sScreen;
	int32		iLeft;
	int32		iTop;
	int32		iLevel;
	int32		i;
	int32		x;
	int32		y;
	bool		bGround;

	pcDest->Kill();
	pcDest->Init(SHEET_WIDTH, SHEET_HEIGHT);
	bGround = IsGround(uiPicture);
	sPlace = mpcList->Get(uiPicture)->sPlace;
	sScreen = GetScreenPlace(sPlace.x, sPlace.y, mpcGrid->GetBase(sPlace.x, sPlace.y) + sPlace.z * PATTERN_SIZE);
	iLeft = SHEET_CORNER_X - sScreen.x;
	iTop = SHEET_CORNER_Y - sScreen.y;
	for (i = 0; i < 27; i++)
	{
		x = sPlace.x + (i / 3) % 3 - 1;
		y = sPlace.y + i / 9 - 1;
		iLevel = sPlace.z + i % 3 - 1;
		if (!bGround || (iLevel <= mpcGrid->GetGroundLevel(x, y)))
		{
			DrawCell(pcDest, iLeft, iTop, x, y, iLevel);
		}
	}
	if (!bGround)
	{
		DrawCell(pcDest, iLeft, iTop, sPlace.x, sPlace.y, sPlace.z);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// White where a picture's sheet is to be painted: all that's seen of it
// there.  It's made from guides, so it's the same whichever of the
// pictures round it are finished.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawMask(CColourPicture* pcDest, size uiPicture)
{
	CColourPicture	cGuide;
	SInt32Vec3		sPlace;
	SInt32Vec2		sMiddle;
	SInt32Vec2		sScreen;
	size			uiFront;
	int32			iLevel;
	int32			i;
	int32			x;
	int32			y;
	bool			bGround;

	pcDest->Kill();
	pcDest->Init(SHEET_WIDTH, SHEET_HEIGHT);
	pcDest->Fill(COLOUR_BLACK);
	cGuide.Init();
	DrawGuideOf(&cGuide, uiPicture);
	cGuide.Recolour(COLOUR_WHITE);
	pcDest->Draw(&cGuide, SHEET_CORNER_X - CELL_HALF_WIDTH, SHEET_CORNER_Y + 2 * CELL_HALF_HEIGHT - cGuide.GetHeight());

	//The picture is the 14th of the 27 drawn, and those after it are in front of it.
	bGround = IsGround(uiPicture);
	sPlace = mpcList->Get(uiPicture)->sPlace;
	sMiddle = GetScreenPlace(sPlace.x, sPlace.y, mpcGrid->GetBase(sPlace.x, sPlace.y) + sPlace.z * PATTERN_SIZE);
	for (i = 14; bGround && (i < 27); i++)
	{
		x = sPlace.x + (i / 3) % 3 - 1;
		y = sPlace.y + i / 9 - 1;
		iLevel = sPlace.z + i % 3 - 1;
		if ((iLevel <= mpcGrid->GetGroundLevel(x, y)) && FindCell(x, y, iLevel, &uiFront, &sScreen))
		{
			DrawGuideOf(&cGuide, uiFront);
			cGuide.Recolour(COLOUR_BLACK);
			pcDest->Draw(&cGuide, SHEET_CORNER_X + sScreen.x - sMiddle.x, SHEET_CORNER_Y + sScreen.y - sMiddle.y);
		}
	}
	cGuide.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::WriteText(const char* szName, CChars* psz)
{
	CTextFile	cFile;
	CChars		szFileName;
	bool		bResult;

	szFileName.Init(mszDirectory.Text());
	szFileName.Append(_FS_)->Append(szName);
	cFile.Init(psz->Text());
	bResult = cFile.Write(szFileName.Text());
	cFile.Kill();
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What's needed to paint the pictures, into the store's folder: for the
// first uiMost that aren't finished, in Guides the guide, in Sheets it
// among its neighbours, and in Masks white where the sheet is to be
// painted; Pictures.txt, every picture in the order to make them, with
// what PixelLab is told, and every prop; the props' sheets in PropGuides;
// and Palette.gpl, the board's colours.  A finished picture's guide, sheet and mask are taken away, and no other
// file is, as someone may have work in the folders.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::WriteForPainting(size uiMost)
{
	CFileUtil					cFileUtil;
	CArrayTemplate<SSeenKind>	asSeen;
	CColourPicture				cGuide;
	CColourPicture				cSheet;
	CColourPicture				cMask;
	SCityPicture*				psPicture;
	CChars						szFileName;
	CChars						szList;
	CChars						szPalette;
	const char*					aszFolders[4] = {"Finished", "Guides", "Sheets", "Masks"};
	bool						bResult;
	size						ui;
	size						uiWritten;
	int32						i;

	bResult = true;
	for (i = 0; i < 4; i++)
	{
		szFileName.Init(mszDirectory.Text());
		szFileName.Append(_FS_)->Append(aszFolders[i]);
		cFileUtil.TouchDir(szFileName.Text());
		bResult = cFileUtil.IsDirectory(szFileName.Text()) && bResult;
		szFileName.Kill();
	}

	szList.Init();
	uiWritten = 0;
	cGuide.Init();
	cSheet.Init();
	cMask.Init();
	for (ui = 0; bResult && (ui < mpcList->NumPictures()); ui++)
	{
		psPicture = mpcList->Get(ui);
		asSeen.Init();
		DrawGuide(&cGuide, mpcGrid->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn, psPicture->uiSlope, &asSeen, NULL, &mcFacades);
		szList.AppendHexLower(psPicture->uiHash, 16);
		szList.Append(IsFinished(ui) ? " finished " : " to make ")->Append(psPicture->uiUses)->Append(" times: ");
		DescribeSeen(&szList, &asSeen, psPicture->uiSlope);
		szList.Append("\n");
		asSeen.Kill();

		if (IsFinished(ui))
		{
			for (i = 1; i < 4; i++)
			{
				GetFileName(&szFileName, aszFolders[i], ui, ".png");
				if (cFileUtil.Exists(szFileName.Text()))
				{
					bResult = cFileUtil.Delete(szFileName.Text()) && bResult;
				}
				szFileName.Kill();
			}
		}
		else if (uiWritten < uiMost)
		{
			uiWritten++;
			GetFileName(&szFileName, "Guides", ui, ".png");
			bResult = cGuide.Save(szFileName.Text());
			szFileName.Kill();

			DrawSheet(&cSheet, ui);
			GetFileName(&szFileName, "Sheets", ui, ".png");
			bResult = cSheet.Save(szFileName.Text()) && bResult;
			szFileName.Kill();

			DrawMask(&cMask, ui);
			GetFileName(&szFileName, "Masks", ui, ".png");
			bResult = cMask.Save(szFileName.Text()) && bResult;
			szFileName.Kill();
		}
	}
	cMask.Kill();
	cSheet.Kill();
	cGuide.Kill();

	bResult = bResult && mcProps.WriteForPainting(mpcGrid, &szList) && WriteText("Pictures.txt", &szList);
	szList.Kill();
	szPalette.Init();
	WriteBoardPalette(&szPalette);
	bResult = bResult && WriteText("Palette.gpl", &szPalette);
	szPalette.Kill();
	return bResult;
}

