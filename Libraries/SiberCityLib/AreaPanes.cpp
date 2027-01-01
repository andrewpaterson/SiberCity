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
#include "AreaPanes.h"
#include "AreaChanges.h"


#define CRACK_IN_DARK	130		//How well a crack's seen with no light behind it, of 255.
#define HOLE_LIT_ALPHA	60		//How much of a lit room's light is seen where a window's open.
#define CRACK_LINE		120		//As bright as a crack is, and what's darker is the hole.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::Init(CPictureStore* pcStore, CCityRooms* pcRooms)
{
	mpcStore = pcStore;
	mpcRooms = pcRooms;
	mpcUnder = NULL;
	mcPictures.Init(pcStore);
	masGlass.Init();
	masPanes.Init();
	mpcMarks = NULL;
	masCracks.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masGlass.NumElements(); ui++)
	{
		masGlass.Get(ui)->auiRows.Kill();
		masGlass.Get(ui)->sGlass.Kill();
	}
	masCracks.Kill();
	masPanes.Kill();
	masGlass.Kill();
	mcPictures.Kill();
	mpcMarks = NULL;
	mpcUnder = NULL;
	mpcRooms = NULL;
	mpcStore = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CAreaPanes::NumPanes(void) const { return masPanes.NumElements(); }
SAreaPane* CAreaPanes::GetPane(size uiPane) { return masPanes.Get(uiPane); }
SPictureGlass* CAreaPanes::GetGlass(size uiPicture) { return masGlass.Get(uiPicture); }
size CAreaPanes::NumCracks(void) const { return masCracks.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// The store has more pictures as more of the city is seen.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::Reach(size uiPictures)
{
	SPictureGlass*	psGlass;

	while (masGlass.NumElements() < uiPictures)
	{
		psGlass = masGlass.Add();
		psGlass->bLookedAt = false;
		psGlass->sGlass.Init();
		psGlass->auiRows.Init();
		memset(psGlass->asWalls, 0, sizeof(psGlass->asWalls));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Where a picture's glass is, if that isn't known yet.  Threads may look at different ones at the same time.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::LookAt(size uiPicture)
{
	SPictureGlass*	psGlass;
	size			uiPixel;
	int32			iRows;
	int32			iRow;

	psGlass = masGlass.Get(uiPicture);
	if (psGlass->bLookedAt)
	{
		return;
	}
	psGlass->bLookedAt = true;
	mpcStore->GetWalls()->FindGlass(&psGlass->sGlass, uiPicture);
	if (psGlass->sGlass.asPixels.IsEmpty())
	{
		return;
	}
	for (uiPixel = 0; uiPixel < psGlass->sGlass.asPixels.NumElements(); uiPixel++)
	{
		if (!psGlass->asWalls[psGlass->sGlass.asPixels.Get(uiPixel)->uiSide].bThere)
		{
			FindWallPlace(&psGlass->asWalls[psGlass->sGlass.asPixels.Get(uiPixel)->uiSide], psGlass->sGlass.asPixels.Get(uiPixel), SInt32Vec2(0, 0), 0);
		}
	}
	iRows = mpcStore->GetSize(uiPicture).y;
	uiPixel = 0;
	for (iRow = 0; iRow <= iRows; iRow++)
	{
		while ((uiPixel < psGlass->sGlass.asPixels.NumElements()) && (psGlass->sGlass.asPixels.Get(uiPixel)->uiY < iRow))
		{
			uiPixel++;
		}
		*psGlass->auiRows.Add() = (uint32)uiPixel;
	}
}


//One picture's for each thread at a time.
struct SGlassLooking
{
	CAreaPanes*		pcPanes;
	CArraySize*		pauiPictures;
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void LookAtGlass(void* pvLooking, size uiFrom, size uiEnd)
{
	SGlassLooking*	psLooking;
	size			ui;

	psLooking = (SGlassLooking*)pvLooking;
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		psLooking->pcPanes->LookAt(psLooking->pauiPictures->GetValue(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// All there are in the area, whose pictures have just been chosen.  Near walls that are drawn again over what stands in their room have the
// same glass as the picture they're some of.  pcThreads may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::Find(Ptr<CCityArea> pArea, CCityThreads* pcThreads)
{
	SGlassLooking	sLooking;
	SAreaPicture*	psShown;
	CArraySize		auiPictures;
	SAreaPane		sPane;
	size			ui;

	auiPictures.Init();
	Reach(mpcStore->NumPictures());
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		psShown = pArea->GetShown(ui);
		if (!masGlass.Get(psShown->uiWhole)->bLookedAt)
		{
			auiPictures.Add(psShown->uiWhole);
		}
	}
	auiPictures.MakeUnique();
	sLooking.pcPanes = this;
	sLooking.pauiPictures = &auiPictures;
	ShareAmong(pcThreads, LookAtGlass, &sLooking, auiPictures.NumElements(), 4);
	auiPictures.Kill();

	masPanes.ReInit();
	memset(&sPane, 0, sizeof(SAreaPane));
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		psShown = pArea->GetShown(ui);
		if ((psShown->uiPicture != psShown->uiWhole) || masGlass.Get(psShown->uiWhole)->sGlass.asPixels.IsEmpty())
		{
			continue;
		}
		sPane.uiPicture = psShown->uiPicture;
		sPane.sPlace = psShown->sPlace;
		sPane.iDepth = psShown->iDepth;
		sPane.uiX = (uint16)psShown->uiX;
		sPane.uiY = (uint16)psShown->uiY;
		sPane.uiStorey = (uint16)(psShown->uiLevel / LEVELS_IN_STOREY);
		sPane.uiRoom = mpcRooms->GetRoomBehind(psShown->uiX, psShown->uiY, sPane.uiStorey);
		sPane.uiLook = mpcStore->GetLook(psShown->uiPicture);
		sPane.uiOwn = GetOwnNumber(psShown->uiX, psShown->uiY, psShown->uiLevel);
		sPane.uiPanes = GetPanesNumber(psShown->uiX, psShown->uiY, psShown->uiLevel);
		masPanes.Add(&sPane);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A window is lit by who's in the room behind it, and its blind is down for whoever's asleep or undressed there.  A shop's shutter is down while
// nobody's in it, and what a gang's left of its window is seen while somebody is.  From inside, it's the street that's seen.  A works' roof has no blinds,
// and is lit by the room under it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::ChoosePicture(SAreaPane* psPane, const SGlazing* psGlazing, CCitySimulation* pcSimulation, int32 iTick, ECitySide eSide)
{
	EPaneLight	eLight;
	uint32		uiPanes;
	bool		bLit;
	int32		iDown;

	psPane->auiBlinds[eSide] = 0;
	uiPanes = GetSidePanes(psPane->uiPanes, eSide);
	if (psPane->uiRoom != CITY_NONE)
	{
		bLit = pcSimulation->GetBehaviour()->GetRoomsNow()->IsLit(psPane->uiRoom);
		iDown = pcSimulation->GetBehaviour()->GetRoomsNow()->GetBlinds(psPane->uiRoom);
	}
	else
	{
		bLit = (psGlazing->bLit || (psGlazing->eGlazing == GZ_Works)) && ((psGlazing->eGlazing == GZ_Shop) || (GetWindowFrame(psPane->uiOwn, iTick) == 0));
		iDown = psGlazing->bBlind ? BLINDS_DOWN : 0;
	}
	eLight = bLit ? PL_Lit : PL_Dark;
	psPane->bLit = bLit || !IsSeenSide(eSide);
	if (psGlazing->eGlazing == GZ_Shop)
	{
		if (!bLit)
		{
			psPane->apasPictures[eSide] = mcPictures.GetShutter(psGlazing, psPane->uiLook, uiPanes);
			return;
		}
		eLight = (EPaneLight)(PL_Lit + GetShopFrame(psPane->uiOwn, iTick));
	}
	if ((psGlazing->eGlazing == GZ_Shop) && (mpcMarks != NULL) && (mpcMarks->GetSmashed() != NULL) && (psPane->uiRoom != CITY_NONE) && pcSimulation->GetBehaviour()->GetProtection()->IsRoomSmashed(psPane->uiRoom))
	{
		psPane->apasPictures[eSide] = mpcMarks->GetSmashed();
		return;
	}
	eLight = (!IsSeenSide(eSide) && (psGlazing->eGlazing != GZ_Roof)) ? PL_Inside : eLight;
	iDown = (psGlazing->eGlazing == GZ_Roof) ? 0 : iDown;
	psPane->apasPictures[eSide] = mcPictures.Get(psGlazing, eLight, uiPanes);
	if (iDown > 0)
	{
		psPane->apasBlinds[eSide] = mcPictures.GetBlind(psGlazing, eLight, uiPanes, (psPane->uiRoom != CITY_NONE) ? psPane->uiRoom : psPane->uiOwn);
		psPane->auiBlinds[eSide] = (uint8)((iDown == BLINDS_DOWN) ? GLASS_HEIGHT : (psGlazing->asBoxes[0].uiTop + (psGlazing->asBoxes[0].uiEnd - psGlazing->asBoxes[0].uiTop) * iDown / BLINDS_DOWN));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the city's windows it has, and how they open.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::FindWindows(SAreaPane* psPane, CCityWindows* pcWindows)
{
	const SGlazing*	psGlazing;
	int32			iSide;

	psPane->bFound = true;
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		psGlazing = &masGlass.Get(psPane->uiPicture)->sGlass.asGlazing[iSide];
		psPane->auiWindows[iSide] = CITY_WINDOW_NONE;
		psPane->asOpenings[iSide].Init();
		if ((psGlazing->uiBoxes != 0) && (psPane->uiRoom != CITY_NONE))
		{
			psPane->auiWindows[iSide] = pcWindows->Find(psPane->uiRoom, psPane->uiX, psPane->uiY, (ECitySide)iSide);
			FindOpening(&psPane->asOpenings[iSide], psGlazing, GetSidePanes(psPane->uiPanes, (ECitySide)iSide));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::ChooseOpen(SAreaPane* psPane, CCitySimulation* pcSimulation)
{
	CWindowsNow*	pcWindows;
	uint32			uiWindow;
	int32			iSide;

	pcWindows = pcSimulation->GetBehaviour()->GetWindows();
	if (!psPane->bFound)
	{
		FindWindows(psPane, pcWindows->GetWindows());
	}
	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		uiWindow = psPane->auiWindows[iSide];
		psPane->auiOpen[iSide] = (uint8)((uiWindow != CITY_WINDOW_NONE) ? pcWindows->GetOpen(uiWindow, pcSimulation->GetBehaviour()->GetTicks()) : 0);
		psPane->asHoles[iSide] = COLOUR_CLEAR;
		if ((psPane->auiOpen[iSide] > 0) && IsSeenSide(iSide) && pcSimulation->GetBehaviour()->GetRoomsNow()->IsLit(psPane->uiRoom))
		{
			psPane->asHoles[iSide] = SetAlpha(GetPaneTint(masGlass.Get(psPane->uiPicture)->sGlass.asGlazing[iSide].eGlazing, PL_Lit), HOLE_LIT_ALPHA);
		}
		psPane->abBarred[iSide] = (uiWindow != CITY_WINDOW_NONE) && pcWindows->IsBarred(uiWindow);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How each of them is when the area's next drawn.  pcUnder is what goes over the area before them, whoever's in its rooms among that, and pcMarks has
// which have been shot.  Either may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::Choose(CCitySimulation* pcSimulation, int32 iTick, CAreaOver* pcUnder, CAreaMarks* pcMarks)
{
	SAreaPane*		psPane;
	const SGlazing*	psGlazing;
	size			ui;
	int32			iSide;

	mpcUnder = pcUnder;
	mpcMarks = pcMarks;
	masCracks.ReInit();
	for (ui = 0; ui < masPanes.NumElements(); ui++)
	{
		psPane = masPanes.Get(ui);
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			psGlazing = &masGlass.Get(psPane->uiPicture)->sGlass.asGlazing[iSide];
			if (psGlazing->uiBoxes != 0)
			{
				ChoosePicture(psPane, psGlazing, pcSimulation, iTick, (ECitySide)iSide);
			}
		}
		ChooseOpen(psPane, pcSimulation);
		ChooseCracks(psPane);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far something is outside two edges.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetOutside(int32 i, int32 iFrom, int32 iEnd) { return Greater(0, Greater(iFrom - i, i - (iEnd - 1))); }


//////////////////////////////////////////////////////////////////////////
//
// The pane that was hit, or the nearest if it was hit between them.  A window that isn't divided is one.
//
//////////////////////////////////////////////////////////////////////////
static void FindPane(SPaneBox* psDest, const SGlazing* psGlazing, SInt32Vec2 sHit)
{
	const SPaneLayout*	psLayout;
	SPaneBox			sBox;
	int32				iPanes;
	int32				iNearest;
	int32				iFar;
	int32				i;

	psLayout = GetPaneLayout(psGlazing->eGlazing);
	iPanes = (psLayout != NULL) ? psLayout->iColumns * psLayout->iRows : psGlazing->uiBoxes;
	iNearest = INT32_MAX;
	for (i = 0; i < iPanes; i++)
	{
		if (psLayout != NULL)
		{
			sBox.iLeft = psLayout->aiColumns[i % psLayout->iColumns];
			sBox.iRight = psLayout->aiColumns[i % psLayout->iColumns + 1] - 1;
			sBox.iTop = psLayout->aiRows[i / psLayout->iColumns];
			sBox.iEnd = psLayout->aiRows[i / psLayout->iColumns + 1] - psLayout->iCrossBar;
		}
		else
		{
			sBox.iLeft = psGlazing->asBoxes[i].uiLeft;
			sBox.iRight = psGlazing->asBoxes[i].uiRight;
			sBox.iTop = psGlazing->asBoxes[i].uiTop;
			sBox.iEnd = psGlazing->asBoxes[i].uiEnd;
		}
		iFar = GetOutside(sHit.x, sBox.iLeft, sBox.iRight) + GetOutside(sHit.y, sBox.iTop, sBox.iEnd);
		if (iFar < iNearest)
		{
			iNearest = iFar;
			*psDest = sBox;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which of what's been shot is this one's.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::ChooseCracks(SAreaPane* psPane)
{
	const SGlazing*	psGlazing;
	SAreaCrack*		psShot;
	SPaneCrack		sCrack;
	size			ui;

	psPane->uiFirstCrack = masCracks.NumElements();
	psPane->uiCracks = 0;
	for (ui = 0; (mpcMarks != NULL) && (ui < mpcMarks->NumCracks()); ui++)
	{
		psShot = mpcMarks->GetCrack(ui);
		psGlazing = &masGlass.Get(psPane->uiPicture)->sGlass.asGlazing[psShot->uiSide];
		if ((psShot->uiX != psPane->uiX) || (psShot->uiY != psPane->uiY) || (psShot->uiStorey != psPane->uiStorey) || (psGlazing->uiBoxes == 0))
		{
			continue;
		}
		sCrack.uiSide = psShot->uiSide;
		sCrack.uiKind = psShot->uiKind;
		FindPane(&sCrack.sPane, psGlazing, psShot->sHit);
		sCrack.sHit.Init(Greater(sCrack.sPane.iLeft + 1, Lesser(sCrack.sPane.iRight - 2, psShot->sHit.x)), Greater(sCrack.sPane.iTop + 1, Lesser(sCrack.sPane.iEnd - 2, psShot->sHit.y)));
		masCracks.Add(&sCrack);
		psPane->uiCracks++;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a crack is there, or COLOUR_CLEAR.  It shines with a light behind it, and what's through the hole is dark.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CAreaPanes::GetCrackAt(const SAreaPane* psPane, const SGlassPixel* psPixel)
{
	const SPaneCrack*	psCrack;
	ARGB32				sColour;
	size				ui;

	for (ui = psPane->uiFirstCrack; ui < psPane->uiFirstCrack + psPane->uiCracks; ui++)
	{
		psCrack = masCracks.Get(ui);
		if ((psPixel->uiSide != psCrack->uiSide) || (GetOutside(psPixel->uiAcross, psCrack->sPane.iLeft, psCrack->sPane.iRight) + GetOutside(psPixel->uiDown, psCrack->sPane.iTop, psCrack->sPane.iEnd) > 0))
		{
			continue;
		}
		sColour = mpcMarks->GetCrackColour(psCrack->uiKind, psPixel->uiAcross - psCrack->sHit.x, psPixel->uiDown - psCrack->sHit.y);
		if (sColour != COLOUR_CLEAR)
		{
			return (psPane->bLit || (GetBrightest(sColour) < CRACK_LINE)) ? sColour : SetAlpha(sColour, CRACK_IN_DARK);
		}
	}
	return COLOUR_CLEAR;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow)
{
	size	ui;

	if (mpcUnder != NULL)
	{
		mpcUnder->DrawRows(psRows, pcGlow);
	}
	for (ui = 0; ui < masPanes.NumElements(); ui++)
	{
		DrawPane(psRows, pcGlow, masPanes.Get(ui));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::DrawPane(const SAreaRows* psRows, CAreaGlow* pcGlow, SAreaPane* psPane)
{
	SPictureGlass*	psGlass;
	uint32			uiPixel;
	uint32			uiEnd;
	int32			iRow;
	int32			iRows;
	int32			iPixels;

	psGlass = masGlass.Get(psPane->uiPicture);
	iRows = Lesser((int32)psGlass->auiRows.NumElements() - 1, psRows->iEnd - psPane->sPlace.y);
	for (iRow = Greater(0, psRows->iTop - psPane->sPlace.y); iRow < iRows; iRow++)
	{
		uiEnd = *psGlass->auiRows.Get(iRow + 1);
		for (uiPixel = *psGlass->auiRows.Get(iRow); uiPixel < uiEnd; uiPixel += iPixels)
		{
			//Up to as many as are lit at once, all of them within as many columns.
			iPixels = 1;
			while ((uiPixel + iPixels < uiEnd) && (psGlass->sGlass.asPixels.Get(uiPixel + iPixels)->uiX - psGlass->sGlass.asPixels.Get(uiPixel)->uiX < GLOW_PIXELS))
			{
				iPixels++;
			}
			DrawPixels(psRows, pcGlow, psPane, psGlass->sGlass.asPixels.Get(uiPixel), iPixels, iRow);
		}
	}
	DrawSashes(psRows, pcGlow, psPane);
}


//////////////////////////////////////////////////////////////////////////
//
// Those that have come out of the wall.  Its storey's two levels are two pictures, and it goes with the one that its top is on, which is the later.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::DrawSashes(const SAreaRows* psRows, CAreaGlow* pcGlow, SAreaPane* psPane)
{
	const SGlazing*	psGlazing;
	SOpenSash		sSash;
	int32			iSide;

	for (iSide = 0; iSide < CS_Max; iSide++)
	{
		psGlazing = &masGlass.Get(psPane->uiPicture)->sGlass.asGlazing[iSide];
		sSash.sOpening = psPane->asOpenings[iSide];
		if ((psPane->auiOpen[iSide] == 0) || psPane->abBarred[iSide] || ((sSash.sOpening.eOpens != WN_Swings) && (sSash.sOpening.eOpens != WN_Tilts)) ||
			((psGlazing->uiFirst == 0) != (sSash.sOpening.sPane.iTop < GLASS_HEIGHT / 2)))
		{
			continue;
		}
		sSash.sWall = masGlass.Get(psPane->uiPicture)->asWalls[iSide];
		sSash.sWall.fX += (float32)psPane->sPlace.x;
		sSash.sWall.fY += (float32)psPane->sPlace.y;
		sSash.sWall.fDepth += (float32)psPane->iDepth;
		sSash.eSide = (ECitySide)iSide;
		sSash.iOpen = psPane->auiOpen[iSide];
		DrawSash(psRows, pcGlow, &sSash);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's at a place on a window that's open.  Only the room's light is where its sash was.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 CAreaPanes::GetOpenAt(const SAreaPane* psPane, const SGlassPixel* psPixel, ARGB32 sGlass)
{
	const SWindowOpening*	psOpening;

	psOpening = &psPane->asOpenings[psPixel->uiSide];
	if ((psPixel->uiAcross < psOpening->sPane.iLeft) || (psPixel->uiAcross >= psOpening->sPane.iRight) || (psPixel->uiDown < psOpening->sPane.iTop) || (psPixel->uiDown >= psOpening->sPane.iEnd))
	{
		return sGlass;
	}
	if (psOpening->eOpens == WN_Slides)
	{
		sGlass = GetSlidAt(&psOpening->sPane, psPane->auiOpen[psPixel->uiSide], psPixel->uiAcross, psPixel->uiDown, sGlass);
		return (sGlass != COLOUR_CLEAR) ? sGlass : psPane->asHoles[psPixel->uiSide];
	}
	return psPane->asHoles[psPixel->uiSide];
}


//////////////////////////////////////////////////////////////////////////
//
// Some of a row of one's, no two of them GLOW_PIXELS apart.  What isn't seen through is lit by the signs near it, as a wall is.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::DrawPixels(const SAreaRows* psRows, CAreaGlow* pcGlow, SAreaPane* psPane, const SGlassPixel* psPixels, int32 iPixels, int32 iRow)
{
	ARGB32				asColours[GLOW_PIXELS];		//Only of those that aren't seen through.
	int32				aiDepths[GLOW_PIXELS];		//-1 for the others.
	const SGlassPixel*	psPixel;
	const ARGB32*		pasPicture;
	ARGB32				sColour;
	ARGB32				sCrack;
	ARGB32				sBar;
	size				uiAt;
	bool				bBlind;
	bool				bSolid;
	int32				iFirst;
	int32				iWide;
	int32				iDepth;
	int32				i;
	int32				x;

	iFirst = psPixels[0].uiX;
	iWide = psPixels[iPixels - 1].uiX - iFirst + 1;
	bSolid = false;
	memset(aiDepths, 0xff, (size)iWide * sizeof(int32));
	for (i = 0; i < iPixels; i++)
	{
		psPixel = &psPixels[i];
		x = psPane->sPlace.x + psPixel->uiX;
		uiAt = (size)(psPane->sPlace.y + iRow) * psRows->iWidth + x;
		iDepth = psPane->iDepth + psPixel->uiDepth;
		if ((x < 0) || (x >= psRows->iWidth) || (psRows->piDepths[uiAt] > iDepth))
		{
			continue;
		}
		bBlind = psPixel->uiDown < psPane->auiBlinds[psPixel->uiSide];
		pasPicture = bBlind ? psPane->apasBlinds[psPixel->uiSide] : psPane->apasPictures[psPixel->uiSide];
		sColour = pasPicture[(size)psPixel->uiDown * GLASS_WIDTH + psPixel->uiAcross];
		sColour = ((psPane->auiOpen[psPixel->uiSide] > 0) && !bBlind) ? GetOpenAt(psPane, psPixel, sColour) : sColour;
		sCrack = ((psPane->uiCracks > 0) && (sColour != COLOUR_CLEAR)) ? GetCrackAt(psPane, psPixel) : COLOUR_CLEAR;
		sBar = psPane->abBarred[psPixel->uiSide] ? GetBarAt(&masGlass.Get(psPane->uiPicture)->sGlass.asGlazing[psPixel->uiSide], psPixel->uiAcross, psPixel->uiDown) : COLOUR_CLEAR;
		sColour = (sBar != COLOUR_CLEAR) ? sBar : sColour;
		if (Get8BitAlphaColour(sColour) == 255)
		{
			asColours[psPixel->uiX - iFirst] = bBlind ? MixColour(sCrack, sColour) : sColour;		//Whatever else can't be seen through isn't behind glass.
			aiDepths[psPixel->uiX - iFirst] = iDepth;
			bSolid = true;
		}
		else if (Get8BitAlphaColour(sColour) != 0)
		{
			psRows->puiColours[uiAt] = MixColour(GetOrderedColour(sColour, psRows->bBlueFirst), psRows->puiColours[uiAt]);
			if (sCrack != COLOUR_CLEAR)
			{
				psRows->puiColours[uiAt] = MixColour(GetOrderedColour(sCrack, psRows->bBlueFirst), psRows->puiColours[uiAt]);
			}
		}
	}
	if (bSolid)
	{
		PutSolid(psRows, pcGlow, asColours, aiDepths, psPane->sPlace.x + iFirst, psPane->sPlace.y + iRow, iWide);
	}
}

