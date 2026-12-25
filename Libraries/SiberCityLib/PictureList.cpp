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
#include "PictureList.h"


//A picture and what is round one of its places, and how often the two are found together.
struct SPictureSurroundings
{
	uint32		uiPicture;
	uint32		uiAround;		//A hash of the pictures at the 26 places round it.
};


struct SSurroundingsUse
{
	SInt32Vec3	sPlace;
	uint32		uiUses;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 GetPictureKey(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope)
{
	return ((uint32)uiPattern << 8) | ((uint32)uiSlope << 2) | uiTurn;
}


//////////////////////////////////////////////////////////////////////////
//
// The most used first; two used alike by their hashes, so the order
// doesn't depend on where they were found.
//
//////////////////////////////////////////////////////////////////////////
int ComparePictureUses(const void* pv1, const void* pv2)
{
	const SCityPicture*	ps1;
	const SCityPicture*	ps2;

	ps1 = (const SCityPicture*)pv1;
	ps2 = (const SCityPicture*)pv2;
	if (ps1->uiUses != ps2->uiUses)
	{
		return (ps1->uiUses > ps2->uiUses) ? -1 : 1;
	}
	return (ps1->uiHash < ps2->uiHash) ? -1 : ((ps1->uiHash > ps2->uiHash) ? 1 : 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureList::Init(void)
{
	masPictures.Init();
	mcIndices.Init();
	mcFromPattern.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureList::Kill(void)
{
	mcFromPattern.Kill();
	mcIndices.Kill();
	masPictures.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CPictureList::NumPictures(void) const { return masPictures.NumElements(); }
SCityPicture* CPictureList::Get(size uiPicture) { return masPictures.Get(uiPicture); }


//////////////////////////////////////////////////////////////////////////
//
// The pictures of everything on the grid but air.
//
//////////////////////////////////////////////////////////////////////////
void CPictureList::Gather(CCityGrid* pcGrid)
{
	STurnedPattern	sPattern;
	SInt32Vec3		sPlace;
	int32			iLevels;

	Kill();
	Init();
	for (sPlace.y = 0; sPlace.y < pcGrid->GetDepth(); sPlace.y++)
	{
		for (sPlace.x = 0; sPlace.x < pcGrid->GetWidth(); sPlace.x++)
		{
			iLevels = pcGrid->GetLevels(sPlace.x, sPlace.y);
			for (sPlace.z = 0; sPlace.z < iLevels; sPlace.z++)
			{
				sPattern = pcGrid->GetPattern(sPlace.x, sPlace.y, sPlace.z);
				if (sPattern.uiPattern != PATTERN_AIR)
				{
					AddUse(pcGrid, sPattern.uiPattern, sPattern.uiTurn, pcGrid->GetSlope(sPlace.x, sPlace.y), sPlace);
				}
			}
		}
	}
	PickPlaces(pcGrid);
	SortByUses();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CPictureList::AddUse(CCityGrid* pcGrid, uint16 uiPattern, uint8 uiTurn, uint8 uiSlope, SInt32Vec3 sPlace)
{
	SCityPicture*	psPicture;
	uint32*			puiFromPattern;
	uint32*			puiIndex;
	uint32			uiKey;
	uint64			uiHash;
	bool			bAdded;

	uiKey = GetPictureKey(uiPattern, uiTurn, uiSlope);
	puiFromPattern = mcFromPattern.FindOrAdd(&uiKey, &bAdded);
	if (bAdded)
	{
		uiHash = GetPictureHash(pcGrid->GetPatterns()->Get(uiPattern), uiTurn, uiSlope);
		puiIndex = mcIndices.FindOrAdd(&uiHash, &bAdded);
		if (bAdded)
		{
			*puiIndex = (uint32)masPictures.NumElements();
			psPicture = masPictures.Add();
			psPicture->uiHash = uiHash;
			psPicture->uiPattern = uiPattern;
			psPicture->uiTurn = uiTurn;
			psPicture->uiSlope = uiSlope;
			psPicture->uiUses = 0;
			psPicture->sPlace = sPlace;
			psPicture->uiAlike = 0;
		}
		*puiFromPattern = *puiIndex;
	}
	masPictures.Get(*puiFromPattern)->uiUses++;
	return *puiFromPattern;
}


//////////////////////////////////////////////////////////////////////////
//
// Gives each picture the place whose surroundings it's found in most
// often, the first of them.  A picture made beside the pictures it's most
// often beside is the one that joins best.
//
//////////////////////////////////////////////////////////////////////////
void CPictureList::PickPlaces(CCityGrid* pcGrid)
{
	CHashMapTemplate<SPictureSurroundings, SSurroundingsUse>	cSurroundings;
	SPictureSurroundings		sKey;
	SSurroundingsUse*			psUse;
	SCityPicture*				psPicture;
	STurnedPattern				sPattern;
	SInt32Vec3					sPlace;
	uint32						auiAround[27];
	uint32						uiKey;
	size						ui;
	bool						bAdded;
	int32						iLevels;
	int32						i;
	int32						x;
	int32						y;

	cSurroundings.Init();
	for (sPlace.y = 0; sPlace.y < pcGrid->GetDepth(); sPlace.y++)
	{
		for (sPlace.x = 0; sPlace.x < pcGrid->GetWidth(); sPlace.x++)
		{
			iLevels = pcGrid->GetLevels(sPlace.x, sPlace.y);
			for (sPlace.z = 0; sPlace.z < iLevels; sPlace.z++)
			{
				sPattern = pcGrid->GetPattern(sPlace.x, sPlace.y, sPlace.z);
				if (sPattern.uiPattern == PATTERN_AIR)
				{
					continue;
				}
				uiKey = GetPictureKey(sPattern.uiPattern, sPattern.uiTurn, pcGrid->GetSlope(sPlace.x, sPlace.y));
				sKey.uiPicture = *mcFromPattern.Get(&uiKey);
				for (i = 0; i < 27; i++)
				{
					x = sPlace.x + i % 3 - 1;
					y = sPlace.y + (i / 3) % 3 - 1;
					sPattern = pcGrid->GetPattern(x, y, sPlace.z + i / 9 - 1 - pcGrid->GetGroundLevel(sPlace.x, sPlace.y) + pcGrid->GetGroundLevel(x, y));
					auiAround[i] = GetPictureKey(sPattern.uiPattern, sPattern.uiTurn, pcGrid->GetSlope(x, y));
				}
				sKey.uiAround = HashBytes(auiAround, sizeof(auiAround));
				psUse = cSurroundings.FindOrAdd(&sKey, &bAdded);
				if (bAdded)
				{
					psUse->sPlace = sPlace;
					psUse->uiUses = 0;
				}
				psUse->uiUses++;
			}
		}
	}

	for (ui = 0; ui < cSurroundings.NumElements(); ui++)
	{
		psPicture = masPictures.Get(cSurroundings.GetKey(ui)->uiPicture);
		psUse = cSurroundings.GetValue(ui);
		if (psUse->uiUses > psPicture->uiAlike)
		{
			psPicture->uiAlike = psUse->uiUses;
			psPicture->sPlace = psUse->sPlace;
		}
	}
	cSurroundings.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureList::SortByUses(void)
{
	CArrayTemplate<uint64>	auiOld;
	size					ui;

	auiOld.Init();
	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		auiOld.Add(&masPictures.Get(ui)->uiHash);
	}
	masPictures.QuickSort(ComparePictureUses);

	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		*mcIndices.Get(&masPictures.Get(ui)->uiHash) = (uint32)ui;
	}
	for (ui = 0; ui < mcFromPattern.NumElements(); ui++)
	{
		*mcFromPattern.GetValue(ui) = *mcIndices.Get(auiOld.Get(*mcFromPattern.GetValue(ui)));
	}
	auiOld.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if the city has no such picture.
//
//////////////////////////////////////////////////////////////////////////
SCityPicture* CPictureList::Find(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope)
{
	uint32*	puiIndex;
	uint32	uiKey;

	uiKey = GetPictureKey(uiPattern, uiTurn, uiSlope);
	puiIndex = mcFromPattern.Get(&uiKey);
	return (puiIndex != NULL) ? masPictures.Get(*puiIndex) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SCityPicture* CPictureList::Find(uint64 uiHash)
{
	uint32*	puiIndex;

	puiIndex = mcIndices.Get(&uiHash);
	return (puiIndex != NULL) ? masPictures.Get(*puiIndex) : NULL;
}

