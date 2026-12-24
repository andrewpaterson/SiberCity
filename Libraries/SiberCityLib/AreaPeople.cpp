/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "SupportLib/ImageAccessor.h"
#include "SupportLib/ImageAccessorCreator.h"
#include "SupportLib/ImageChannel.h"
#include "AreaPeople.h"


#define PERSON_DEPTH	(2 * DEPTH_UNITS)	//How much nearer than someone's feet something is before it's in front of them.


//////////////////////////////////////////////////////////////////////////
//
// The painted people are in szDirectory, which may be NULL.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPeople::Init(const char* szDirectory)
{
	mcPictures.Init(szDirectory);
	masSeen.Init();
	masCovered.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CAreaPeople::Kill(void)
{
	masCovered.Kill();
	masSeen.Kill();
	mcPictures.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// How many people were in the area when they were last drawn, those behind
// something too.
//
//////////////////////////////////////////////////////////////////////////
size CAreaPeople::NumSeen(void) const { return masSeen.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// Where someone's feet are on the area's picture.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetPersonPlace(Ptr<CCityArea> pArea, SInt32Vec3 sPlace)
{
	SInt32Vec2	sNorth;
	SInt32Vec2	sFeet;

	//More than it can be is added before dividing, so that it's always rounded the same way.
	sNorth = pArea->GetPlace(0, 0, 0);
	sFeet.x = sNorth.x + ((sPlace.x - sPlace.y) + 0x1000000) * CELL_HALF_WIDTH / (PATTERN_SIZE * WALK_UNITS) - 0x1000000 / (PATTERN_SIZE * WALK_UNITS) * CELL_HALF_WIDTH;
	sFeet.y = sNorth.y + (sPlace.x + sPlace.y) * CELL_HALF_HEIGHT / (PATTERN_SIZE * WALK_UNITS) - sPlace.z * FINE_HEIGHT / WALK_UNITS;
	return sFeet;
}


//////////////////////////////////////////////////////////////////////////
//
// Forgets who was drawn, as the area has been drawn again.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPeople::Forget(void)
{
	masCovered.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
// Puts back what was there, the last pixel first as two people may have
// covered the same one.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPeople::Erase(Ptr<CImage> pImage)
{
	CImageAccessor*	pcColour;
	SCoveredPixel*	psPixel;
	size			ui;

	if (!masCovered.IsEmpty())
	{
		pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		for (ui = masCovered.NumElements(); ui > 0; ui--)
		{
			psPixel = masCovered.Get(ui - 1);
			pcColour->Set(psPixel->uiX, psPixel->uiY, psPixel->auiColour);
		}
		pcColour->Kill();
		masCovered.ReInit();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everyone who's walking in the area, or just outside it with some of
// them in it.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPeople::Find(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation)
{
	SAreaPerson		sSeen;
	SInt32Vec2		sFeet;
	SInt32Vec2		sMiddle;
	size			ui;
	size			uiPlace;
	int32			iFar;

	masSeen.ReInit();
	sMiddle = pArea->GetMiddle();
	iFar = (pArea->GetDepths()->GetWidth() / CELL_HALF_WIDTH + pArea->GetDepths()->GetHeight() / CELL_HALF_HEIGHT) * PATTERN_SIZE * WALK_UNITS;
	for (ui = 0; ui < pcSimulation->NumPeople(); ui++)
	{
		sSeen.psPerson = pcSimulation->GetPerson(ui);
		if (sSeen.psPerson->asWay.IsEmpty() ||
			(sSeen.psPerson->sPlace.x < sMiddle.x * PATTERN_SIZE * WALK_UNITS - iFar) || (sSeen.psPerson->sPlace.x > sMiddle.x * PATTERN_SIZE * WALK_UNITS + iFar) ||
			(sSeen.psPerson->sPlace.y < sMiddle.y * PATTERN_SIZE * WALK_UNITS - iFar) || (sSeen.psPerson->sPlace.y > sMiddle.y * PATTERN_SIZE * WALK_UNITS + iFar))
		{
			continue;
		}
		sFeet = GetPersonPlace(pArea, sSeen.psPerson->sPlace);
		if ((sFeet.x > -PERSON_PICTURE_WIDTH) && (sFeet.x < pArea->GetDepths()->GetWidth() + PERSON_PICTURE_WIDTH) &&
			(sFeet.y >= 0) && (sFeet.y < pArea->GetDepths()->GetHeight() + PERSON_PICTURE_HEIGHT))
		{
			sSeen.iDepth = sSeen.psPerson->sPlace.x + sSeen.psPerson->sPlace.y;
			for (uiPlace = masSeen.NumElements(); (uiPlace > 0) && (masSeen.Get(uiPlace - 1)->iDepth > sSeen.iDepth); uiPlace--)
			{
			}
			masSeen.InsertAt(&sSeen, uiPlace);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Onto the area's picture or a copy of it in another order of colours,
// that nobody is drawn on.
//
//////////////////////////////////////////////////////////////////////////
void CAreaPeople::Draw(Ptr<CImage> pImage, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation)
{
	CImageAccessor*	pcColour;
	CColourPicture*	pcPicture;
	SAreaPerson*	psSeen;
	SCoveredPixel	sCovered;
	SInt32Vec2		sFeet;
	ARGB32			sPixel;
	uint8			auiColour[4];
	size			ui;
	int32			iX;
	int32			iY;
	int32			x;
	int32			y;

	Find(pArea, pcSimulation);
	pcColour = CImageAccessorCreator::Create(&pImage, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
	sCovered.auiColour[3] = 0;
	auiColour[3] = 0;
	for (ui = 0; ui < masSeen.NumElements(); ui++)
	{
		psSeen = masSeen.Get(ui);
		sFeet = GetPersonPlace(pArea, psSeen->psPerson->sPlace);
		pcPicture = mcPictures.Get(psSeen->psPerson->uiLook, psSeen->psPerson->uiFacing, psSeen->psPerson->uiWalked / PERSON_FRAME_UNITS);
		for (y = 0; y < pcPicture->GetHeight(); y++)
		{
			iY = sFeet.y - PERSON_FEET_Y + y;
			for (x = 0; x < pcPicture->GetWidth(); x++)
			{
				iX = sFeet.x - PERSON_FEET_X + x;
				sPixel = pcPicture->Get(x, y);
				if ((sPixel != COLOUR_CLEAR) && (iX >= 0) && (iY >= 0) && (iX < pArea->GetDepths()->GetWidth()) && (iY < pArea->GetDepths()->GetHeight()) &&
					(pArea->GetDepths()->Get(iX, iY) <= psSeen->iDepth + PERSON_DEPTH))
				{
					sCovered.uiX = (uint16)iX;
					sCovered.uiY = (uint16)iY;
					pcColour->Get(iX, iY, sCovered.auiColour);
					masCovered.Add(&sCovered);
					auiColour[0] = (uint8)(sPixel & 0xff);
					auiColour[1] = (uint8)((sPixel >> 8) & 0xff);
					auiColour[2] = (uint8)((sPixel >> 16) & 0xff);
					pcColour->Set(iX, iY, auiColour);
				}
			}
		}
	}
	pcColour->Kill();
}

