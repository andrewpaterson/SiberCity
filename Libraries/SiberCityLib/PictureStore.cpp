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
#include "PictureStore.h"
#include "TableRows.h"


//In the store's own.  All but the first are for a picture that isn't finished.
static const char* const	gaszPaintingFolders[] = {"Finished", "Guides", "Sheets", "Masks"};


//////////////////////////////////////////////////////////////////////////
//
// The grid and the list outlive the store.  szDirectory may be NULL, and
// then everything is a guide.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::Init(CCityGrid* pcGrid, CPictureList* pcList, const char* szDirectory)
{
	SStoredPicture*	psStored;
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
	mcSlabs.Init(GetDirectory());
	masMade.Init();
	mcMadeIndices.Init();
	mauiParts.Init();
	mauiSlabKinds.Init();
	szFinished.Init(mszDirectory.Text());
	szFinished.Append(_FS_)->Append("Finished");
	bAny = (szDirectory != NULL) && cFileUtil.IsDirectory(szFinished.Text());
	szFinished.Kill();
	for (ui = 0; ui < pcList->NumPictures(); ui++)
	{
		psStored = masPictures.Get(ui);
		psStored->cColours.Init();
		psStored->bFinished = bAny && LoadFinished(ui);
	}
	mcProps.Init(pcGrid->GetPropTable(), szDirectory);
	mszProblems.Append(mcProps.GetProblems());
	for (ui = 0; ui < mcProps.NumPictures(); ui++)
	{
		psStored = masPictures.Add();
		psStored->cColours.Init();
		psStored->bFinished = mcProps.Get(ui)->bFinished;
	}
	LookAtList();
}


//////////////////////////////////////////////////////////////////////////
//
// What may be made from each of the list's.  None of them is until it's
// found somewhere.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::LookAtList(void)
{
	SCityPicture*	psPicture;
	SFinePattern	sTurned;
	size			ui;
	uint8			uiParts;
	int32			i;

	for (ui = 0; ui < NumPatternPictures(); ui++)
	{
		psPicture = mpcList->Get(ui);
		GetTurned(&sTurned, ui);
		uiParts = 0;
		for (i = 0; i < RP_Max; i++)
		{
			uiParts |= ((psPicture->uiSlope == SLOPE_FLAT) && HasRoomPart(&sTurned, (ERoomPart)i)) ? 1 << i : 0;
		}
		mauiParts.Add(&uiParts);
		*mauiSlabKinds.Add() = FindSlabKind(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As it was given: NULL if there isn't one.
//
//////////////////////////////////////////////////////////////////////////
const char* CPictureStore::GetDirectory(void)
{
	return mszDirectory.Empty() ? NULL : mszDirectory.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// Its index, and it's added if this is the first that's been asked for of
// it.  Only its uiPicture, uiSlab, uiLook and uiPart are used.
//
//////////////////////////////////////////////////////////////////////////
size CPictureStore::FindMade(const SMadePicture* psMade)
{
	SStoredPicture*	psStored;
	SMadePicture	sAdded;
	SMadePicture	sOther;
	uint64			uiKey;
	uint32			uiIndex;
	uint32*			puiIndex;

	uiKey = GetMadeKey(psMade);
	puiIndex = mcMadeIndices.Get(&uiKey);
	if (puiIndex != NULL)
	{
		return *puiIndex;
	}

	//What it's drawn from or measured by is there before it.
	sAdded = *psMade;
	sAdded.uiShape = sAdded.uiPicture;
	sAdded.uiWhole = sAdded.uiPicture;
	if ((sAdded.uiPart != RP_Max) && (sAdded.uiLook != LOOK_NONE))
	{
		sOther = sAdded;
		sOther.uiPart = RP_Max;
		sAdded.uiWhole = (uint32)FindMade(&sOther);
		sOther = sAdded;
		sOther.uiLook = LOOK_NONE;
		sAdded.uiShape = (uint32)FindMade(&sOther);
	}
	uiIndex = (uint32)masPictures.NumElements();
	if ((sAdded.uiPart != RP_Max) && (sAdded.uiShape == sAdded.uiPicture))
	{
		sAdded.uiShape = uiIndex;
	}
	mcMadeIndices.Put(&uiKey, &uiIndex);
	masMade.Add(&sAdded);
	psStored = masPictures.Add();
	psStored->cColours.Init();
	psStored->bFinished = true;
	return uiIndex;
}


//////////////////////////////////////////////////////////////////////////
//
// How a picture's walls and ground are painted.  Returns which of the list's it's from.
//
//////////////////////////////////////////////////////////////////////////
size CPictureStore::GetMadeLook(SFacadeLook* psDest, size uiPicture)
{
	SMadePicture*	psMade;

	psDest->Init();
	if (uiPicture < GetFirstMade())
	{
		return uiPicture;
	}
	psMade = GetMade(uiPicture);
	psDest->Init(psMade->uiLook);
	if (psMade->uiSlab != 0)
	{
		psDest->uiLaidKind = *mauiSlabKinds.Get(psMade->uiPicture);
		psDest->pasLaid = mcSlabs.Get(psMade->uiSlab - 1);
	}
	return psMade->uiPicture;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
uint64 CPictureStore::GetMadeKey(const SMadePicture* psMade)
{
	return (uint64)psMade->uiPicture << 32 | (uint64)psMade->uiSlab << 16 | (uint64)psMade->uiLook << 8 | psMade->uiPart;
}


//////////////////////////////////////////////////////////////////////////
//
// A cut is from the guide, as a finished picture shows nothing of what's
// behind the wall, and so are the far walls.  What's in front is some of the
// picture it's drawn over.  Either picture may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawPartPicture(CColourPicture* pcDest, CDepthPicture* pcDepths, size uiPicture)
{
	CColourPicture	cGuide;
	CColourPicture*	pcWhole;
	SMadePicture*	psMade;
	SFinePattern	sTurned;
	SFinePattern	sSome;
	SFacadeLook		sLook;
	int32			x;
	int32			y;

	psMade = GetMade(uiPicture);
	GetTurned(&sTurned, psMade->uiPicture);
	MakeRoomPart(&sSome, &sTurned, (ERoomPart)psMade->uiPart);
	pcWhole = ((pcDest != NULL) && (psMade->uiPart == RP_Front)) ? GetColours(psMade->uiWhole) : NULL;
	GetMadeLook(&sLook, uiPicture);
	cGuide.Init();
	DrawGuide(&cGuide, &sSome, 0, SLOPE_FLAT, NULL, pcDepths, &mcFacades, &sTurned, (ERoomPart)psMade->uiPart, &sLook);
	if (pcDest != NULL)
	{
		pcDest->Copy(&cGuide);
		if (psMade->uiPart == RP_CutFront)
		{
			MakeRoomPart(&sSome, &sTurned, RP_Cut);
			DrawGuide(&cGuide, &sSome, 0, SLOPE_FLAT, NULL, NULL, &mcFacades, &sTurned, RP_Cut, &sLook);
		}
		for (y = 0; (psMade->uiPart != RP_Cut) && !IsFarPart((ERoomPart)psMade->uiPart) && (y < pcDest->GetHeight()); y++)
		{
			for (x = 0; x < pcDest->GetWidth(); x++)
			{
				if (pcDest->Get(x, y) != COLOUR_CLEAR)
				{
					pcDest->Set(x, y, (psMade->uiPart == RP_CutFront) ? cGuide.Get(x, y) : pcWhole->Get(x, y));
				}
			}
		}
	}
	cGuide.Kill();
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
size CPictureStore::NumToPaint(void) { return GetFirstMade(); }
size CPictureStore::GetFirstMade(void) { return masPictures.NumElements() - masMade.NumElements(); }
SMadePicture* CPictureStore::GetMade(size uiPicture) { return masMade.Get(uiPicture - GetFirstMade()); }
bool CPictureStore::IsProp(size uiPicture) { return (uiPicture >= NumPatternPictures()) && (uiPicture < GetFirstMade()); }
SPropPicture* CPictureStore::GetProp(size uiPicture) { return IsProp(uiPicture) ? mcProps.Get(uiPicture - NumPatternPictures()) : NULL; }	//NULL for one that isn't a prop's.
bool CPictureStore::HasSlab(size uiPicture) { return (uiPicture >= GetFirstMade()) && (GetMade(uiPicture)->uiSlab != 0); }
bool CPictureStore::HasLitSlab(size uiPicture) { return HasSlab(uiPicture) && IsLitGlass(*mauiSlabKinds.Get(GetListed(uiPicture))); }
bool CPictureStore::IsPart(size uiPicture) { return (uiPicture >= GetFirstMade()) && (GetMade(uiPicture)->uiPart != RP_Max); }
size CPictureStore::GetListed(size uiPicture) { return (uiPicture >= GetFirstMade()) ? GetMade(uiPicture)->uiPicture : uiPicture; }
uint8 CPictureStore::GetLook(size uiPicture) { return (uiPicture >= GetFirstMade()) ? GetMade(uiPicture)->uiLook : LOOK_NONE; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		masPictures.Get(ui)->cColours.Kill();
	}
	masPictures.Kill();
	mcProps.Kill();
	mauiSlabKinds.Kill();
	mauiParts.Kill();
	mcMadeIndices.Kill();
	masMade.Kill();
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
//
//
//////////////////////////////////////////////////////////////////////////
CColourPicture* CPictureStore::GetColours(size uiPicture)
{
	CColourPicture*	pcColours;

	if (IsProp(uiPicture))
	{
		return &GetProp(uiPicture)->cColours;
	}
	pcColours = &masPictures.Get(uiPicture)->cColours;
	if (pcColours->GetWidth() == 0)
	{
		if (IsPart(uiPicture))
		{
			DrawPartPicture(pcColours, NULL, uiPicture);
		}
		else
		{
			DrawMade(pcColours, uiPicture);
		}
	}
	return pcColours;
}


//////////////////////////////////////////////////////////////////////////
//
// The picture that's the same shape and size, whose depths are used: ground
// with a slab on it is as it is without, and a wall whatever its look.
//
//////////////////////////////////////////////////////////////////////////
size CPictureStore::GetShape(size uiPicture)
{
	return (uiPicture >= GetFirstMade()) ? GetMade(uiPicture)->uiShape : uiPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// Whose colours have to be there before a picture's are drawn: near walls are some of the picture that they're drawn over.
// Threads may draw different pictures at the same time once they are, and otherwise it's itself.
//
//////////////////////////////////////////////////////////////////////////
size CPictureStore::GetSource(size uiPicture)
{
	return (IsPart(uiPicture) && (GetMade(uiPicture)->uiPart == RP_Front)) ? GetMade(uiPicture)->uiWhole : uiPicture;
}


//////////////////////////////////////////////////////////////////////////
//
// A part of a picture, in place of it.  False if it has none.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::FindPart(size* puiPicture, ERoomPart ePart)
{
	SMadePicture	sMade;

	if (IsProp(*puiPicture) || IsPart(*puiPicture) || HasSlab(*puiPicture) || ((*mauiParts.Get(GetListed(*puiPicture)) & (1 << ePart)) == 0))
	{
		return false;
	}
	memset(&sMade, 0, sizeof(SMadePicture));
	sMade.uiPicture = (uint32)*puiPicture;
	if (*puiPicture >= GetFirstMade())
	{
		sMade = *GetMade(*puiPicture);
	}
	sMade.uiPart = (uint8)ePart;
	*puiPicture = FindMade(&sMade);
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

	uiPicture = GetListed(uiPicture);
	if (uiPicture < NumPatternPictures())
	{
		return SInt32Vec2(PICTURE_WIDTH, GetPictureHeight(mpcList->Get(uiPicture)->uiSlope));
	}
	pcColours = GetColours(uiPicture);
	return SInt32Vec2(pcColours->GetWidth(), pcColours->GetHeight());
}


//////////////////////////////////////////////////////////////////////////
//
// What's made from the list's isn't counted: it was never a guide to paint.
//
//////////////////////////////////////////////////////////////////////////
size CPictureStore::NumFinished(void)
{
	size	ui;
	size	uiFinished;

	uiFinished = 0;
	for (ui = 0; ui < GetFirstMade(); ui++)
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
// Where a tile's picture is on the sheet it's painted in.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2 GetTileOnSheet(CColourPicture* pcTile)
{
	return SInt32Vec2(SHEET_CORNER_X - CELL_HALF_WIDTH, SHEET_CORNER_Y + 2 * CELL_HALF_HEIGHT - pcTile->GetHeight());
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
	SInt32Vec2		sTile;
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
	sTile.Init(0, 0);
	cMask.Init();
	cLoaded.Init();
	if (!cLoaded.Load(szFileName.Text()))
	{
		szProblem = "can't be read";
	}
	else if ((cLoaded.GetWidth() == SHEET_WIDTH) && (cLoaded.GetHeight() == SHEET_HEIGHT))
	{
		sTile = GetTileOnSheet(pcGuide);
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
				if ((cMask.GetWidth() == 0) || (cMask.Get(sTile.x + x, sTile.y + y) == COLOUR_WHITE))
				{
					pcGuide->Set(x, y, cLoaded.Get(sTile.x + x, sTile.y + y));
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
// Where the northern corner of a game cell's bottom is on the screen.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 CPictureStore::GetPlace(SInt32Vec3 sCell)
{
	return GetScreenPlace(sCell.x, sCell.y, mpcGrid->GetBase(sCell.x, sCell.y) + sCell.z * PATTERN_SIZE);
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
	*puiPicture = GetIndex(FindPicture(sPattern.uiPattern, sPattern.uiTurn, mpcGrid->GetPictureSlope(x, y, sPattern)));
	*psPlace = GetPlace(SInt32Vec3(x, y, iLevel));
	psPlace->x -= CELL_HALF_WIDTH;
	psPlace->y += 2 * CELL_HALF_HEIGHT - GetPictureHeight(mpcGrid->GetPictureSlope(x, y, sPattern));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The same, but as it's shown there: ground that has slabs with the part of
// one that's laid there, and a building's walls in its look.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::FindShownCell(int32 x, int32 y, int32 iLevel, size* puiPicture, SInt32Vec2* psPlace)
{
	SMadePicture	sMade;
	size			uiPart;

	if (!FindCell(x, y, iLevel, puiPicture, psPlace))
	{
		return false;
	}
	memset(&sMade, 0, sizeof(SMadePicture));
	sMade.uiPicture = (uint32)*puiPicture;
	sMade.uiPart = RP_Max;
	uiPart = FindSlabPart(*puiPicture, x, y, iLevel);
	sMade.uiSlab = (uint16)((uiPart != SLAB_NONE) ? uiPart + 1 : 0);
	if (!IsFinished(*puiPicture))
	{
		sMade.uiLook = mpcGrid->GetPattern(x, y, iLevel).uiLook;
	}
	if ((sMade.uiSlab != 0) || (sMade.uiLook != LOOK_NONE))
	{
		*puiPicture = FindMade(&sMade);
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
	uint16	uiProp;

	uiProp = ((psProp->uiState & PROP_BROKEN) != 0) ? GetSmashedProp(GetBrokenProp(psProp->uiProp)) : psProp->uiProp;
	uiPicture = mcProps.Find(uiProp, psProp->uiPlace >> PROP_TURN_SHIFT);
	*puiPicture = NumPatternPictures() + uiPicture;
	*psPlace = GetFineScreenPlace(mpcGrid->GetPropPlace(x, y, psProp));
	psPlace->x += mcProps.Get(uiPicture)->sCorner.x;
	psPlace->y += mcProps.Get(uiPicture)->sCorner.y;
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

	sPlace = mpcList->Get(GetListed(uiPicture))->sPlace;
	return sPlace.z == mpcGrid->GetGroundLevel(sPlace.x, sPlace.y);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some of a road is in it, that may be up on piers.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::HasYellowLine(size uiPicture)
{
	const SFinePattern*	psPattern;
	size				ui;

	psPattern = mpcGrid->GetPatterns()->Get(mpcList->Get(GetListed(uiPicture))->uiPattern);
	for (ui = 0; ui < PATTERN_CELLS; ui++)
	{
		if (psPattern->auiKinds[ui] == FK_YellowRoadLine)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The guide, though the picture is finished.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawGuideOf(CColourPicture* pcDest, size uiPicture, CArrayTemplate<SSeenKind>* pasSeen, const SFacadeLook* psLook)
{
	SCityPicture*	psPicture;

	psPicture = mpcList->Get(uiPicture);
	DrawGuide(pcDest, mpcGrid->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn, psPicture->uiSlope, pasSeen, NULL, &mcFacades, NULL, RP_Max, psLook);
}


//////////////////////////////////////////////////////////////////////////
//
// The guide of what a picture's from, as the picture is made.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawMade(CColourPicture* pcDest, size uiPicture)
{
	SFacadeLook	sLook;

	uiPicture = GetMadeLook(&sLook, uiPicture);
	DrawGuideOf(pcDest, uiPicture, NULL, &sLook);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::GetTurned(SFinePattern* psDest, size uiPicture)
{
	SCityPicture*	psPicture;

	psPicture = mpcList->Get(uiPicture);
	TurnPattern(psDest, mpcGrid->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn);
}


//////////////////////////////////////////////////////////////////////////
//
// What a picture's two sides that can be seen are of.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::GetSides(SPatternSides* psDest, size uiPicture)
{
	SFinePattern	sTurned;

	GetTurned(&sTurned, GetListed(uiPicture));
	GetFacadeKinds(&sTurned, CS_East, psDest->auiEast);
	GetFacadeKinds(&sTurned, CS_South, psDest->auiSouth);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether one of a building's painted walls can be seen in it.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::HasWall(size uiPicture)
{
	SPatternSides	sSides;

	GetSides(&sSides, uiPicture);
	return (mcFacades.Find(sSides.auiEast) != NULL) || (mcFacades.Find(sSides.auiSouth) != NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a painted fan can be seen in it.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::HasFan(size uiPicture)
{
	SPatternSides	sSides;

	GetSides(&sSides, uiPicture);
	return !IsFinished(GetListed(uiPicture)) && (mcFacades.HasFan(sSides.auiEast) || mcFacades.HasFan(sSides.auiSouth));
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a room's picture shows the inside of a wall that a fan's built into.  bUpper if that's its upper half, and fMiddle is how far along the wall its middle is,
// in fine cells.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::HasFarFan(size uiPicture, ECitySide* peSide, bool* pbUpper, float32* pfMiddle)
{
	SFinePattern	sTurned;
	int32			iSide;
	int32			iHigh;
	int32			iFirst;
	int32			iCells;
	int32			i;

	if (IsProp(uiPicture) || (IsPart(uiPicture) && (GetMade(uiPicture)->uiPart != RP_Cut) && !IsFarPart((ERoomPart)GetMade(uiPicture)->uiPart)))
	{
		return false;
	}
	GetTurned(&sTurned, GetListed(uiPicture));
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		for (iHigh = 0; IsFarSide((ECitySide)iSide) && (iHigh < PATTERN_SIZE); iHigh += PATTERN_SIZE - 1)
		{
			iFirst = PATTERN_SIZE;
			iCells = 0;
			for (i = 0; i < PATTERN_SIZE; i++)
			{
				if (sTurned.auiKinds[(iSide == CS_North) ? GetFineIndex(i, 0, iHigh) : GetFineIndex(0, i, iHigh)] == FK_VentGrille)
				{
					iFirst = (i < iFirst) ? i : iFirst;
					iCells++;
				}
			}
			if ((iCells > 0) && (iCells < PATTERN_SIZE - 1))		//Not a wall that's all grille.
			{
				*peSide = (ECitySide)iSide;
				*pbUpper = iHigh == 0;
				*pfMiddle = (float32)iFirst + (float32)iCells * 0.5f;
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The picture with its fan turned, once for each of FAN_TURNS.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawTurnedFans(CColourPicture* pacDest, size uiPicture)
{
	SCityPicture*	psPicture;
	SFacadeLook		sLook;

	psPicture = mpcList->Get(GetMadeLook(&sLook, uiPicture));
	DrawTurnedGuides(pacDest, FAN_TURNS, mpcGrid->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn, psPicture->uiSlope, &mcFacades, &sLook);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether some of one of its near walls is seen through.  A finished picture's glass is as it was painted.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::HasGlass(size uiPicture)
{
	SPatternSides	sSides;
	SGlazing		sGlazing;

	if (IsProp(uiPicture) || IsFinished(GetListed(uiPicture)))
	{
		return false;
	}
	GetSides(&sSides, uiPicture);
	return mcFacades.GetGlazing(&sGlazing, sSides.auiEast) || mcFacades.GetGlazing(&sGlazing, sSides.auiSouth);
}


//////////////////////////////////////////////////////////////////////////
//
// The same of a wall that's only seen from inside.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::HasFarGlass(size uiPicture)
{
	SFinePattern	sTurned;
	SGlazing		sGlazing;
	uint16			auiKinds[PATTERN_SIZE * PATTERN_SIZE];
	int32			iSide;

	if (IsProp(uiPicture) || IsFinished(GetListed(uiPicture)))
	{
		return false;
	}
	GetTurned(&sTurned, GetListed(uiPicture));
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		if (IsFarSide((ECitySide)iSide))
		{
			GetFacadeKinds(&sTurned, (ECitySide)iSide, auiKinds);
			if (mcFacades.GetGlazing(&sGlazing, auiKinds))
			{
				return true;
			}
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Where its glass is.  Nothing's added to it for a picture that has none.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::FindGlass(SWallGlass* psDest, size uiPicture)
{
	CColourPicture	cGuide;
	SCityPicture*	psPicture;
	SFinePattern	sTurned;
	SFinePattern	sSome;

	if (!HasGlass(uiPicture) && !HasFarGlass(uiPicture))
	{
		return;
	}
	psPicture = mpcList->Get(GetListed(uiPicture));
	GetTurned(&sTurned, GetListed(uiPicture));
	sSome = sTurned;
	if (IsPart(uiPicture))
	{
		MakeRoomPart(&sSome, &sTurned, (ERoomPart)GetMade(uiPicture)->uiPart);
	}
	cGuide.Init();
	DrawGuide(&cGuide, &sSome, 0, psPicture->uiSlope, NULL, NULL, &mcFacades, &sTurned, IsPart(uiPicture) ? (ERoomPart)GetMade(uiPicture)->uiPart : RP_Max, NULL, psDest);
	cGuide.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A shop's shutter in one of its style's looks, GLASS_WIDTH by GLASS_HEIGHT, or NULL.
//
//////////////////////////////////////////////////////////////////////////
const ARGB32* CPictureStore::GetShutter(uint8 uiStyle, uint8 uiLook) { return mcFacades.GetShutter(uiStyle, GetLookSheet(uiLook)); }


//////////////////////////////////////////////////////////////////////////
//
// A bit for each side of a game cell that has a door that slides in its picture.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPictureStore::GetDoorSides(size uiPicture)
{
	const SFinePattern*	psPattern;
	SCityPicture*		psPicture;
	int32				iSide;
	int32				x;
	int32				y;
	uint8				uiSides;

	if (IsProp(uiPicture) || IsFinished(GetListed(uiPicture)))
	{
		return 0;
	}
	psPicture = mpcList->Get(GetListed(uiPicture));
	psPattern = mpcGrid->GetPatterns()->Get(psPicture->uiPattern);
	uiSides = 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		GetSidePlace(iSide, PATTERN_SIZE / 2, 0, &x, &y);
		//Of the lower half of a storey or of the upper.
		if (IsSlidingDoorKind(GetTurnedKind(psPattern, psPicture->uiTurn, x, y, PATTERN_SIZE / 2)) || IsSlidingDoorKind(GetTurnedKind(psPattern, psPicture->uiTurn, x, y, 0)))
		{
			uiSides |= (uint8)(1 << iSide);
		}
	}
	return uiSides;
}


//////////////////////////////////////////////////////////////////////////
//
// A bit for each side that's a part of a door that lorries use, which goes up.  Those that a shop has over its window don't reach its edges,
// and are down for as long as it's shut up.
//
//////////////////////////////////////////////////////////////////////////
uint8 CPictureStore::GetShutterSides(size uiPicture)
{
	const SFinePattern*	psPattern;
	SCityPicture*		psPicture;
	int32				iSide;
	int32				x;
	int32				y;
	uint8				uiSides;

	if (IsProp(uiPicture) || IsFinished(GetListed(uiPicture)))
	{
		return 0;
	}
	psPicture = mpcList->Get(GetListed(uiPicture));
	psPattern = mpcGrid->GetPatterns()->Get(psPicture->uiPattern);
	uiSides = 0;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		GetSidePlace(iSide, 0, 0, &x, &y);
		if (IsRisingDoorKind(GetTurnedKind(psPattern, psPicture->uiTurn, x, y, PATTERN_SIZE / 2)) || IsRisingDoorKind(GetTurnedKind(psPattern, psPicture->uiTurn, x, y, 0)))
		{
			uiSides |= (uint8)(1 << iSide);
		}
	}
	return uiSides;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the door on that side of a picture is in two halves: it's wider than a single one, or it's a lift's.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::HasDoubleDoor(size uiPicture, ECitySide eSide)
{
	const SFinePattern*	psPattern;
	SCityPicture*		psPicture;
	uint16				uiKind;
	int32				x;
	int32				y;
	int32				z;

	psPicture = mpcList->Get(GetListed(uiPicture));
	psPattern = mpcGrid->GetPatterns()->Get(psPicture->uiPattern);
	for (z = 0; z <= PATTERN_SIZE / 2; z += PATTERN_SIZE / 2)
	{
		GetSidePlace(eSide, 1, 0, &x, &y);
		uiKind = GetTurnedKind(psPattern, psPicture->uiTurn, x, y, z);
		if (IsSlidingDoorKind(uiKind))
		{
			return true;
		}
		GetSidePlace(eSide, PATTERN_SIZE / 2, 0, &x, &y);
		if (GetTurnedKind(psPattern, psPicture->uiTurn, x, y, z) == FK_LiftDoor)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// A picture as it is with nothing in the doorway on one of its sides.  The lift's there if it's that one's.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawOpened(CColourPicture* pcDest, CDepthPicture* pcDepths, size uiPicture, ECitySide eSide)
{
	SFinePattern	sTurned;
	SFinePattern	sOpened;
	SFacadeLook		sLook;
	uint16*			puiKind;
	int32			i;
	int32			x;
	int32			y;
	int32			z;
	bool			bLift;

	GetTurned(&sTurned, GetListed(uiPicture));
	sOpened = sTurned;
	bLift = false;
	if (IsPart(uiPicture))
	{
		MakeRoomPart(&sOpened, &sTurned, (ERoomPart)GetMade(uiPicture)->uiPart);
	}
	for (z = 0; z < PATTERN_SIZE; z++)
	{
		for (i = 0; i < PATTERN_SIZE; i++)
		{
			GetSidePlace(eSide, i, 0, &x, &y);
			puiKind = &sOpened.auiKinds[GetFineIndex(x, y, z)];
			bLift = bLift || ((*puiKind == FK_LiftDoor) && (z == PATTERN_SIZE / 2));		//Only in the half that has its floor.
			*puiKind = (IsSlidingDoorKind(*puiKind) || IsRisingDoorKind(*puiKind)) ? (uint16)FK_Air : *puiKind;
		}
	}
	for (i = 0; bLift && (i < (FLOOR_SURFACE_Z + 1) * PATTERN_SIZE * PATTERN_SIZE); i++)
	{
		sOpened.auiKinds[i] = (sOpened.auiKinds[i] == FK_Air) ? (uint16)FK_FloorSlab : sOpened.auiKinds[i];
	}
	GetMadeLook(&sLook, uiPicture);
	DrawGuide(pcDest, &sOpened, 0, SLOPE_FLAT, NULL, pcDepths, &mcFacades, &sTurned, RP_Max, &sLook);
}


//////////////////////////////////////////////////////////////////////////
//
// One that isn't the city's, with the painted walls and floors that its kinds have.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawPattern(CColourPicture* pcDest, CDepthPicture* pcDepths, const SFinePattern* psPattern) { DrawGuide(pcDest, psPattern, 0, SLOPE_FLAT, NULL, pcDepths, &mcFacades); }


//////////////////////////////////////////////////////////////////////////
//
// How near what a picture shows is.  A finished one is taken to be of the
// same shape as its guide, but nothing's there where it's clear, and what
// it has outside the guide is as near as what's under that in it.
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
	DrawGuide(&cGuide, mpcGrid->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn, psPicture->uiSlope, NULL, pcDest, &mcFacades);
	cGuide.Kill();
	if (IsFinished(uiPicture))
	{
		FitDepths(pcDest, GetColours(uiPicture));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::FitDepths(CDepthPicture* pcDest, CColourPicture* pcColours)
{
	int32	x;
	int32	y;

	for (y = pcDest->GetHeight() - 1; y >= 0; y--)
	{
		for (x = 0; x < pcDest->GetWidth(); x++)
		{
			if (pcColours->Get(x, y) == COLOUR_CLEAR)
			{
				pcDest->Set(x, y, 0);
			}
			else if (pcDest->Get(x, y) == 0)
			{
				pcDest->Set(x, y, pcDest->Get(x, y + 1));
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell's picture onto one whose (iLeft, iTop) is where the city's
// northern corner is.  Cells are drawn from the farthest to the nearest,
// and each column from the ground up.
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
// The props that stand on one level of a column, once that level is
// drawn, as DrawCell does it.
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
	SInt32Vec3	sAround;
	SInt32Vec2	sScreen;
	int32		iLeft;
	int32		iTop;
	int32		i;
	bool		bGround;

	pcDest->Kill();
	pcDest->Init(SHEET_WIDTH, SHEET_HEIGHT);
	bGround = IsGround(uiPicture);
	sPlace = mpcList->Get(uiPicture)->sPlace;
	sScreen = GetPlace(sPlace);
	iLeft = SHEET_CORNER_X - sScreen.x;
	iTop = SHEET_CORNER_Y - sScreen.y;
	for (i = 0; i < CELLS_ROUND; i++)
	{
		sAround = GetCellRound(sPlace, i);
		if (!bGround || (sAround.z <= mpcGrid->GetGroundLevel(sAround.x, sAround.y)))
		{
			DrawCell(pcDest, iLeft, iTop, sAround.x, sAround.y, sAround.z);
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
	SInt32Vec3		sAround;
	SInt32Vec2		sTile;
	SInt32Vec2		sMiddle;
	SInt32Vec2		sScreen;
	size			uiFront;
	int32			i;
	bool			bGround;

	pcDest->Kill();
	pcDest->Init(SHEET_WIDTH, SHEET_HEIGHT);
	pcDest->Fill(COLOUR_BLACK);
	cGuide.Init();
	DrawGuideOf(&cGuide, uiPicture);
	cGuide.Recolour(COLOUR_WHITE);
	sTile = GetTileOnSheet(&cGuide);
	pcDest->Draw(&cGuide, sTile.x, sTile.y);

	//Those that are drawn after it are in front of it.
	bGround = IsGround(uiPicture);
	sPlace = mpcList->Get(uiPicture)->sPlace;
	sMiddle = GetPlace(sPlace);
	for (i = CELL_MIDDLE + 1; bGround && (i < CELLS_ROUND); i++)
	{
		sAround = GetCellRound(sPlace, i);
		if ((sAround.z <= mpcGrid->GetGroundLevel(sAround.x, sAround.y)) && FindCell(sAround.x, sAround.y, sAround.z, &uiFront, &sScreen))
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
// What there is for each picture that's to be painted, and first of all where it's put once it is.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::MakeFolders(void)
{
	CFileUtil	cFileUtil;
	CChars		szFolder;
	bool		bResult;
	size		ui;

	bResult = true;
	for (ui = 0; ui < NUM_ROWS(gaszPaintingFolders); ui++)
	{
		szFolder.Init(mszDirectory.Text());
		szFolder.Append(_FS_)->Append(gaszPaintingFolders[ui]);
		cFileUtil.TouchDir(szFolder.Text());
		bResult = cFileUtil.IsDirectory(szFolder.Text()) && bResult;
		szFolder.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Its guide, sheet and mask, once it has been painted from them.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::DeletePainting(size uiPicture)
{
	CFileUtil	cFileUtil;
	CChars		szFileName;
	bool		bResult;
	size		ui;

	bResult = true;
	for (ui = 1; ui < NUM_ROWS(gaszPaintingFolders); ui++)
	{
		GetFileName(&szFileName, gaszPaintingFolders[ui], uiPicture, ".png");
		if (cFileUtil.Exists(szFileName.Text()))
		{
			bResult = cFileUtil.Delete(szFileName.Text()) && bResult;
		}
		szFileName.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::SavePainting(const char* szFolder, size uiPicture, CColourPicture* pcPicture)
{
	CChars	szFileName;
	bool	bResult;

	GetFileName(&szFileName, szFolder, uiPicture, ".png");
	bResult = pcPicture->Save(szFileName.Text());
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What's needed to paint the pictures, into the store's folder: for the
// first uiMost that aren't finished, in Guides the guide, in Sheets it
// among its neighbours, and in Masks white where the sheet is to be
// painted; Pictures.txt, every picture in the order to make them, with
// what PixelLab is told, and every prop; and the props' sheets in
// PropGuides.  A finished picture's guide, sheet and mask are taken away,
// and no other file is, as someone may have work in the folders.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::WriteForPainting(size uiMost)
{
	CArrayTemplate<SSeenKind>	asSeen;
	CColourPicture				cGuide;
	CColourPicture				cSheet;
	CColourPicture				cMask;
	SCityPicture*				psPicture;
	CChars						szList;
	bool						bResult;
	size						ui;
	size						uiWritten;

	bResult = MakeFolders();
	szList.Init();
	uiWritten = 0;
	cGuide.Init();
	cSheet.Init();
	cMask.Init();
	for (ui = 0; bResult && (ui < mpcList->NumPictures()); ui++)
	{
		psPicture = mpcList->Get(ui);
		asSeen.Init();
		DrawGuideOf(&cGuide, ui, &asSeen);
		AppendName(&szList, ui);
		szList.Append(IsFinished(ui) ? " finished " : " to make ")->Append(psPicture->uiUses)->Append(" times: ");
		DescribeSeen(&szList, &asSeen, psPicture->uiSlope);
		szList.Append("\n");
		asSeen.Kill();

		if (IsFinished(ui))
		{
			bResult = DeletePainting(ui);
		}
		else if (uiWritten < uiMost)
		{
			uiWritten++;
			DrawSheet(&cSheet, ui);
			DrawMask(&cMask, ui);
			bResult = SavePainting("Guides", ui, &cGuide);
			bResult = SavePainting("Sheets", ui, &cSheet) && bResult;
			bResult = SavePainting("Masks", ui, &cMask) && bResult;
		}
	}
	cMask.Kill();
	cSheet.Kill();
	cGuide.Kill();

	bResult = bResult && mcProps.WriteForPainting(mpcGrid, &szList) && WriteText("Pictures.txt", &szList);
	szList.Kill();
	return bResult;
}

