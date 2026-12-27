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
#include "SupportLib/ImageAccessor.h"
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/ImageChannel.h"
#include "AreaChanges.h"


//All in ticks, of 20 a second.
#define WINDOW_ROUND		1200	//The least time between a window that's used going on and going on again.
#define NEON_ROUND			300		//Between bouts of flickering.
#define NEON_BOUT			44
#define NEON_LETTER_TICKS	14		//For each part of a sign to come on after the one before it.
#define NEON_LETTER_ROUND	220
#define SHOP_ROUND			400
#define SHOP_TICKS			9
#define BEACON_ROUND		36
#define BEACON_ON			12
#define SCREEN_TICKS		7
#define SHOW_BETWEEN		4		//Ticks that a big screen has none of its pictures.


//////////////////////////////////////////////////////////////////////////
//
// A number that has nothing to do with it to look at, but is always the
// same one.
//
//////////////////////////////////////////////////////////////////////////
uint32 MixNumber(uint32 uiNumber)
{
	uiNumber ^= uiNumber >> 16;
	uiNumber *= 0x7feb352d;
	uiNumber ^= uiNumber >> 15;
	uiNumber *= 0x846ca68b;
	return uiNumber ^ (uiNumber >> 16);
}


//////////////////////////////////////////////////////////////////////////
//
// By where in the city it is.  Both levels of a storey have the same, as a
// window or a fan is on both.
//
//////////////////////////////////////////////////////////////////////////
uint32 GetOwnNumber(SAreaPicture* psShown)
{
	return MixNumber(((uint32)psShown->uiX << 20) ^ ((uint32)psShown->uiY << 8) ^ (uint32)(psShown->uiLevel / LEVELS_IN_STOREY));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::Init(CCityGrid* pcGrid, CPictureStore* pcStore, CCityRooms* pcRooms)
{
	mpcGlow = NULL;
	mpcRooms = pcRooms;
	mcPictures.Init(pcStore, pcGrid->GetPropTable());
	masChanges.Init();
	mauiPixels.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::Kill(void)
{
	mauiPixels.Kill();
	masChanges.Kill();
	mcPictures.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CAreaChanges::NumChanges(void) const { return masChanges.NumElements(); }
SAreaChange* CAreaChanges::GetChange(size uiChange) { return masChanges.Get(uiChange); }
SChangingPicture* CAreaChanges::GetPicture(SAreaChange* psChange) { return mcPictures.Get(psChange->uiPicture); }		//Only until the next is asked for: there may be more of them then.


//////////////////////////////////////////////////////////////////////////
//
// All there are in the area, which has just been drawn.
//
//////////////////////////////////////////////////////////////////////////
void CAreaChanges::Find(Ptr<CCityArea> pArea)
{
	SAreaPicture*		psShown;
	SChangingPicture*	psPicture;
	SChangingPixel*		psPixel;
	SRoomCell*			psCell;
	SAreaChange			sChange;
	uint16				uiPixel;
	size				ui;

	mpcGlow = pArea->GetGlow();
	masChanges.ReInit();
	mauiPixels.ReInit();
	for (ui = 0; ui < pArea->NumShown(); ui++)
	{
		psShown = pArea->GetShown(ui);
		psPicture = mcPictures.Get(psShown->uiPicture);
		if (psPicture == NULL)
		{
			continue;
		}
		sChange.uiPicture = psShown->uiPicture;
		sChange.sPlace = psShown->sPlace;
		sChange.uiX = psShown->uiX;
		sChange.uiY = psShown->uiY;
		psCell = ((psPicture->eChange == PC_Window) || (psPicture->eChange == PC_Shop)) ? mpcRooms->GetCell(psShown->uiX, psShown->uiY, psShown->uiLevel / LEVELS_IN_STOREY) : NULL;
		sChange.uiRoom = (psCell != NULL) ? psCell->uiRoom : CITY_NONE;
		sChange.uiOwn = GetOwnNumber(psShown);
		sChange.uiFirst = mauiPixels.NumElements();
		sChange.iFrame = ((psPicture->eChange == PC_Shop) && psPicture->bDark) ? SHOP_FRAMES - 1 : 0;
		for (uiPixel = 0; uiPixel < psPicture->asPixels.NumElements(); uiPixel++)
		{
			psPixel = psPicture->asPixels.Get(uiPixel);
			if (pArea->GetDepths()->IsSeen(psShown->uiPicture, psShown->sPlace.x, psShown->sPlace.y, psShown->iDepth, psPixel->uiX, psPixel->uiY))
			{
				mauiPixels.Add(&uiPixel);
			}
		}
		sChange.iPixels = (int32)(mauiPixels.NumElements() - sChange.uiFirst);
		if (sChange.iPixels > 0)
		{
			masChanges.Add(&sChange);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Which frame it's on.  A window's lit by who's behind it.  What else is
// alike doesn't all behave alike: most signs never change.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaChanges::GetFrame(SAreaChange* psChange, CCitySimulation* pcSimulation, int32 iTick)
{
	ETrafficLight		eLight;
	SChangingPicture*	psPicture;
	uint32				uiOwn;
	int32				iSort;
	int32				iLate;		//How far it is from the others like it.
	int32				iRound;
	int32				iAt;

	psPicture = GetPicture(psChange);
	uiOwn = psChange->uiOwn;
	iSort = (int32)(uiOwn % 12);
	iLate = (int32)((uiOwn >> 8) & 0xffff);
	switch (psPicture->eChange)
	{
	case PC_Window:
		if (psChange->uiRoom != CITY_NONE)
		{
			return (pcSimulation->GetBehaviour()->IsRoomLit(psChange->uiRoom) == psPicture->bDark) ? 1 : 0;
		}
		if (psPicture->bDark)
		{
			return 0;
		}
		iRound = WINDOW_ROUND + (int32)((uiOwn >> 4) % (3 * WINDOW_ROUND));
		iAt = (iTick + iLate) % iRound;
		return ((iSort < 5) && (iAt < iRound * (2 + iSort) / 10)) ? 1 : 0;

	case PC_Shop:
		if ((psChange->uiRoom != CITY_NONE) ? !pcSimulation->GetBehaviour()->IsRoomLit(psChange->uiRoom) : psPicture->bDark)
		{
			return psPicture->iFrames - 1;
		}
		if (iSort == 0)
		{
			iAt = (iTick + iLate) % (SHOP_ROUND + (int32)((uiOwn >> 5) % SHOP_ROUND));
			return (iAt < NEON_BOUT) ? (int32)(MixNumber(uiOwn + (uint32)(iAt / 2)) & 1) * 2 : 0;	//A tube that's going.
		}
		return ((iSort < 5) && (MixNumber(uiOwn + (uint32)(iTick / SHOP_TICKS)) % 3 == 0)) ? 1 : 0;	//Something's on its screens.

	case PC_Fan:
		return (iSort < 9) ? (iTick / (1 + iSort % 2) + iLate) % psPicture->iFrames : 0;

	case PC_Neon:
		if (iSort < 5)
		{
			iAt = (iTick + iLate) % (NEON_ROUND + (int32)((uiOwn >> 5) % NEON_ROUND));
			return (iAt < NEON_BOUT) ? (int32)(MixNumber(uiOwn + (uint32)(iAt / 3)) & 1) : 0;
		}
		if (iSort < 8)
		{
			iAt = (iTick + iLate) % NEON_LETTER_ROUND;
			if (iAt < NEON_LETTERS * NEON_LETTER_TICKS)
			{
				return 1 + iAt / NEON_LETTER_TICKS;
			}
			return ((iAt >= NEON_LETTER_ROUND - 32) && ((iAt / 8) & 1)) ? 1 : 0;
		}
		return 0;

	case PC_Screen:
		return 1 + (iTick / SCREEN_TICKS + iLate) % SCREEN_FRAMES;

	case PC_Show:
		//Both its halves are alike.
		iAt = iTick + psPicture->iLate;
		return ((iAt % SHOW_TICKS) < SHOW_BETWEEN) ? SCREEN_SHOWS : (iAt / SHOW_TICKS) % SCREEN_SHOWS;

	case PC_Beacon:
		return ((iTick + iLate) % BEACON_ROUND < BEACON_ON) ? 0 : 1;

	case PC_TrafficLight:
		//What's seen of one is what those who are going north see.
		return pcSimulation->GetTraffic()->FindLight(psChange->uiX, psChange->uiY, CS_North, &eLight) ? 1 + eLight : 0;

	default:
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Changes the pixels of those that aren't as they were when they were last
// drawn, on the area's picture or on a copy of it in another order of
// colours.  Returns how many of them there were.
//
//////////////////////////////////////////////////////////////////////////
int32 CAreaChanges::Draw(Ptr<CImage> pImage, CCitySimulation* pcSimulation, int32 iTick)
{
	CImageAccessor*		pcColour;
	SAreaChange*		psChange;
	SChangingPicture*	psPicture;
	SChangingPixel*		psPixel;
	ARGB32				sColour;
	uint8				auiColour[4];
	uint16				uiPixel;
	size				ui;
	int32				iFrame;
	int32				iChanged;
	int32				i;

	pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	auiColour[3] = 0;
	iChanged = 0;
	for (ui = 0; ui < masChanges.NumElements(); ui++)
	{
		psChange = masChanges.Get(ui);
		iFrame = GetFrame(psChange, pcSimulation, iTick);
		if (iFrame == psChange->iFrame)
		{
			continue;
		}
		psChange->iFrame = iFrame;
		psPicture = GetPicture(psChange);
		iChanged++;
		for (i = 0; i < psChange->iPixels; i++)
		{
			uiPixel = *mauiPixels.Get(psChange->uiFirst + i);
			psPixel = psPicture->asPixels.Get(uiPixel);
			sColour = *psPicture->asColours.Get(iFrame * psPicture->asPixels.NumElements() + uiPixel);
			auiColour[0] = (uint8)(sColour & 0xff);
			auiColour[1] = (uint8)((sColour >> 8) & 0xff);
			auiColour[2] = (uint8)((sColour >> 16) & 0xff);
			mpcGlow->Light(psChange->sPlace.x + psPixel->uiX, psChange->sPlace.y + psPixel->uiY, auiColour);
			pcColour->Set(psChange->sPlace.x + psPixel->uiX, psChange->sPlace.y + psPixel->uiY, auiColour);
		}
	}
	pcColour->Kill();
	return iChanged;
}
