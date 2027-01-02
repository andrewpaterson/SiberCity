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
#include "PictureStore.h"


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
	mcPainting.Init(this);
	mcWalls.Init(this);
	mszDirectory.Init((szDirectory != NULL) ? szDirectory : "");
	mszProblems.Init();
	masPictures.Init();
	masPictures.AddNum(pcList->NumPictures());
	mcFacades.Init(szDirectory);
	mcSlabs.Init(GetDirectory());
	mcBlades.Init((mcSlabs.NumParts() != 0) ? GetDirectory() : NULL);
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
	mcPropBlades.Init(&mcProps, GetDirectory());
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
		psDest->uiLaidKind = (psMade->uiPart == RP_Dry) ? (uint16)FK_SunkConcrete : *mauiSlabKinds.Get(psMade->uiPicture);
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
// behind the wall, and so are the far walls and what's dry.  What's in front is some of the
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
		for (y = 0; ((psMade->uiPart == RP_Front) || (psMade->uiPart == RP_CutFront)) && (y < pcDest->GetHeight()); y++)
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


size CPictureStore::GetFirstMade(void) { return masPictures.NumElements() - masMade.NumElements(); }
SMadePicture* CPictureStore::GetMade(size uiPicture) { return masMade.Get(uiPicture - GetFirstMade()); }
bool CPictureStore::IsProp(size uiPicture) { return (uiPicture >= NumPatternPictures()) && (uiPicture < GetFirstMade()); }
SPropPicture* CPictureStore::GetProp(size uiPicture) { return IsProp(uiPicture) ? mcProps.Get(uiPicture - NumPatternPictures()) : NULL; }	//NULL for one that isn't a prop's.
bool CPictureStore::HasSlab(size uiPicture) { return (uiPicture >= GetFirstMade()) && (GetMade(uiPicture)->uiSlab != 0); }
bool CPictureStore::HasLitSlab(size uiPicture) { return HasSlab(uiPicture) && IsLitGlass(*mauiSlabKinds.Get(GetListed(uiPicture))); }
bool CPictureStore::HasBlades(size uiPicture)
{
	if (IsProp(uiPicture))
	{
		return mcPropBlades.NumBlades(uiPicture - NumPatternPictures()) != 0;
	}
	return HasSlab(uiPicture) && !IsPart(uiPicture) && (mcBlades.NumBlades(GetMade(uiPicture)->uiSlab - 1) != 0);
}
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
	mcPropBlades.Kill();
	mcBlades.Kill();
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
// A picture of water in a game cell without the water, and its bed as it's laid there.  False if it has no bed.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::FindDryPart(size* puiPicture, int32 x, int32 y)
{
	SMadePicture	sMade;
	size			uiSlab;

	if (!FindPart(puiPicture, RP_Dry))
	{
		return false;
	}
	uiSlab = mcSlabs.Find(FK_SunkConcrete, x, y);
	if (uiSlab != SLAB_NONE)
	{
		sMade = *GetMade(*puiPicture);
		sMade.uiSlab = (uint16)(uiSlab + 1);
		*puiPicture = FindMade(&sMade);
	}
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

	mcPainting.GetFileName(&szFileName, "Finished", uiPicture, ".png");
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
		mcPainting.DrawMask(&cMask, uiPicture);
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

	uiProp = ((psProp->uiState & PROP_BROKEN) != 0) ? GetSmashedProp(GetBrokenProp(GetFullProp(psProp->uiProp))) : psProp->uiProp;
	uiPicture = mcProps.Find(uiProp, GetPropTurn(psProp));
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
// The fine cell of a picture's pattern that a pixel of it shows.  A finished one is taken to be of the same shape as its guide.  False
// for a prop's, and where there's nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::FindSeenCell(SSeenCell* psDest, size uiPicture, SInt32Vec2 sPixel)
{
	SFinePattern	sTurned;
	SFinePattern	sSome;
	SFacadeLook		sLook;

	if (IsProp(uiPicture))
	{
		return false;
	}
	GetTurned(&sTurned, GetMadeLook(&sLook, uiPicture));
	if (IsPart(uiPicture))
	{
		MakeRoomPart(&sSome, &sTurned, (ERoomPart)GetMade(uiPicture)->uiPart);
		return ::FindSeenCell(psDest, &sSome, &sTurned, (ERoomPart)GetMade(uiPicture)->uiPart, SLOPE_FLAT, &mcFacades, &sLook, sPixel);
	}
	return ::FindSeenCell(psDest, &sTurned, &sTurned, RP_Max, mpcList->Get(GetListed(uiPicture))->uiSlope, &mcFacades, &sLook, sPixel);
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
// What its parts work with.
//
//////////////////////////////////////////////////////////////////////////
CCityGrid* CPictureStore::GetGrid(void) { return mpcGrid; }
CPictureList* CPictureStore::GetList(void) { return mpcList; }
CFacades* CPictureStore::GetFacades(void) { return &mcFacades; }
CGroundBlades* CPictureStore::GetBlades(void) { return &mcBlades; }
CPropBlades* CPictureStore::GetPropBlades(void) { return &mcPropBlades; }
const ARGB32* CPictureStore::GetSlabPart(size uiPart) { return mcSlabs.Get(uiPart); }
CPicturePainting* CPictureStore::GetPainting(void) { return &mcPainting; }
CPictureWalls* CPictureStore::GetWalls(void) { return &mcWalls; }


