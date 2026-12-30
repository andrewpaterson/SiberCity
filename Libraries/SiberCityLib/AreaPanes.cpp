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
	masPanes.Kill();
	masGlass.Kill();
	mcPictures.Kill();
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
	mpcStore->FindGlass(&psGlass->sGlass, uiPicture);
	if (psGlass->sGlass.asPixels.IsEmpty())
	{
		return;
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
	SRoomCell*		psCell;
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
		psCell = mpcRooms->GetCell(psShown->uiX, psShown->uiY, psShown->uiLevel / LEVELS_IN_STOREY);
		sPane.uiPicture = psShown->uiPicture;
		sPane.sPlace = psShown->sPlace;
		sPane.iDepth = psShown->iDepth;
		sPane.uiRoom = (psCell != NULL) ? psCell->uiRoom : (uint16)CITY_NONE;
		sPane.uiLook = mpcStore->GetLook(psShown->uiPicture);
		sPane.uiOwn = GetOwnNumber(psShown->uiX, psShown->uiY, psShown->uiLevel);
		sPane.uiPanes = GetPanesNumber(psShown->uiX, psShown->uiY, psShown->uiLevel);
		masPanes.Add(&sPane);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A window is lit by who's in the room behind it, and its blind is down for whoever's asleep or undressed there.  A shop's shutter is down while
// nobody's in it.  From inside, it's the street that's seen.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::ChoosePicture(SAreaPane* psPane, const SGlazing* psGlazing, CCitySimulation* pcSimulation, int32 iTick, ECitySide eSide)
{
	EPaneLight	eLight;
	uint32		uiPanes;
	bool		bLit;
	int32		iDown;

	psPane->auiBlinds[eSide] = 0;
	uiPanes = psPane->uiPanes + (uint32)eSide * 2;
	if (psPane->uiRoom != CITY_NONE)
	{
		bLit = pcSimulation->GetBehaviour()->IsRoomLit(psPane->uiRoom);
		iDown = pcSimulation->GetBehaviour()->GetBlinds(psPane->uiRoom);
	}
	else
	{
		bLit = psGlazing->bLit && ((psGlazing->eGlazing == GZ_Shop) || (GetWindowFrame(psPane->uiOwn, iTick) == 0));
		iDown = psGlazing->bBlind ? BLINDS_DOWN : 0;
	}
	eLight = bLit ? PL_Lit : PL_Dark;
	if (psGlazing->eGlazing == GZ_Shop)
	{
		if (!bLit)
		{
			psPane->apasPictures[eSide] = mcPictures.GetShutter(psGlazing, psPane->uiLook, uiPanes);
			return;
		}
		eLight = (EPaneLight)(PL_Lit + GetShopFrame(psPane->uiOwn, iTick));
	}
	eLight = IsFarSide(eSide) ? PL_Inside : eLight;
	psPane->apasPictures[eSide] = mcPictures.Get(psGlazing, eLight, uiPanes);
	if (iDown > 0)
	{
		psPane->apasBlinds[eSide] = mcPictures.GetBlind(psGlazing, eLight, uiPanes, (psPane->uiRoom != CITY_NONE) ? psPane->uiRoom : psPane->uiOwn);
		psPane->auiBlinds[eSide] = (uint8)((iDown == BLINDS_DOWN) ? GLASS_HEIGHT : (psGlazing->asBoxes[0].uiTop + (psGlazing->asBoxes[0].uiEnd - psGlazing->asBoxes[0].uiTop) * iDown / BLINDS_DOWN));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How each of them is when the area's next drawn.  pcUnder is what goes over the area before them, whoever's in its rooms among that.  It may be
// NULL.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPanes::Choose(CCitySimulation* pcSimulation, int32 iTick, CAreaOver* pcUnder)
{
	SAreaPane*		psPane;
	const SGlazing*	psGlazing;
	size			ui;
	int32			iSide;

	mpcUnder = pcUnder;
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
	}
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
	size				uiAt;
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
		pasPicture = (psPixel->uiDown < psPane->auiBlinds[psPixel->uiSide]) ? psPane->apasBlinds[psPixel->uiSide] : psPane->apasPictures[psPixel->uiSide];
		sColour = pasPicture[(size)psPixel->uiDown * GLASS_WIDTH + psPixel->uiAcross];
		if (Get8BitAlphaColour(sColour) == 255)
		{
			asColours[psPixel->uiX - iFirst] = sColour;
			aiDepths[psPixel->uiX - iFirst] = iDepth;
			psRows->piDepths[uiAt] = iDepth;
			bSolid = true;
		}
		else if (Get8BitAlphaColour(sColour) != 0)
		{
			psRows->puiColours[uiAt] = MixColour(GetOrderedColour(sColour, psRows->bBlueFirst), psRows->puiColours[uiAt]);
		}
	}
	if (!bSolid)
	{
		return;
	}
	pcGlow->LightPixels(asColours, aiDepths, psPane->sPlace.x + iFirst, psPane->sPlace.y + iRow, iWide);
	for (i = 0; i < iWide; i++)
	{
		if (aiDepths[i] >= 0)
		{
			psRows->puiColours[(size)(psPane->sPlace.y + iRow) * psRows->iWidth + psPane->sPlace.x + iFirst + i] = GetOrderedColour(asColours[i], psRows->bBlueFirst);
		}
	}
}

