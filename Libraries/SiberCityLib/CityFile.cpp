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
#include <string.h>
#include "BaseLib/DiskFile.h"
#include "BuildingLooks.h"
#include "TableRows.h"
#include "CityFile.h"


static_assert(PROP_LEVELS == PROP_CLASS_BLOCKS, "A prop has a block of classes in the file for each of its levels.");


#define CITY_SECTIONS_MOST	40		//More than any version has, and as many as go in a sector with the header.
#define CITY_ITEMS_ALIGNED	4		//Bytes.  Every section starts at a multiple of this at least.


//A city's file as it's put together: its sections' items one after another, and the table of where they are.
struct SCityFileParts
{
	SCityHeader						sHeader;
	CArrayTemplate<SCitySection>	asSections;
	CArrayTemplate<uint8>			auiItems;		//From after the header and the most sections there can be.
	bool							bFits;			//Every number so far is no more than its field holds.
};


static_assert(sizeof(SCityHeader) + CITY_SECTIONS_MOST * sizeof(SCitySection) <= CITY_SECTOR_BYTES, "The header and as many sections as there can be are in the file's first sector.");


//What the regions have of one sort, each region's from a sector's start.
struct SRegionBlocks
{
	CArrayTemplate<SCityRegionEntry>	asEntries;
	CArrayTemplate<uint8>				auiBytes;
	uint16								uiMost;		//In one region.

	void Init(void) { asEntries.Init(); auiBytes.Init(); uiMost = 0; }
	void Kill(void) { auiBytes.Kill(); asEntries.Kill(); }
};


//Every section a city has, and the bytes of one of what's in it.
static const uint16	gaauiSections[][2] =
{
	{CITY_SECTION_PATTERNS, sizeof(SCityPattern)},
	{CITY_SECTION_CLASS_BLOCKS, sizeof(SClassBlock)},
	{CITY_SECTION_PICTURES, sizeof(SCityPictureEntry)},
	{CITY_SECTION_PIXELS, 1},
	{CITY_SECTION_REGION_INDEX, sizeof(SCityRegionEntry)},
	{CITY_SECTION_REGIONS, CITY_SECTOR_BYTES},
	{CITY_SECTION_LOTS, sizeof(SCityLot)},
	{CITY_SECTION_REGION_LOTS, sizeof(uint16)},
	{CITY_SECTION_LOT_NUMBERS, sizeof(uint16)},
	{CITY_SECTION_NODES, sizeof(SCityNode)},
	{CITY_SECTION_EDGES, sizeof(SCityEdge)},
	{CITY_SECTION_LAYERS, CITY_SECTOR_BYTES},
	{CITY_SECTION_PROP_KINDS, sizeof(SCityPropKind)},
	{CITY_SECTION_PROP_PICTURES, sizeof(SCityPropPicture)},
	{CITY_SECTION_PROP_INDEX, sizeof(SCityRegionEntry)},
	{CITY_SECTION_PROPS, CITY_SECTOR_BYTES},
	{CITY_SECTION_LINES, sizeof(SCityLine)},
	{CITY_SECTION_STATIONS, sizeof(SCityStation)},
	{CITY_SECTION_ROOMS, sizeof(SCityRoom)},
	{CITY_SECTION_HOMES, sizeof(SCityHome)},
	{CITY_SECTION_TIME, sizeof(SCityTime)},
	{CITY_SECTION_LOT_HOMES, sizeof(SCityLotHomes)},
	{CITY_SECTION_DWELLINGS, sizeof(SCityDwelling)},
	{CITY_SECTION_HOUSEHOLDS, sizeof(SCityHousehold)},
	{CITY_SECTION_PEOPLE, sizeof(SCityPerson)},
	{CITY_SECTION_TIES, sizeof(SCityTies)},
	{CITY_SECTION_POSTS, sizeof(SCityPost)},
	{CITY_SECTION_HOLDERS, sizeof(SItemHolder)},
	{CITY_SECTION_ITEM_INDEX, sizeof(SCityRegionEntry)},
	{CITY_SECTION_ITEMS, CITY_SECTOR_BYTES},
	{CITY_SECTION_BUS_STOPS, sizeof(SCityBusStop)},
	{CITY_SECTION_BUS_LINES, sizeof(SCityBusLine)},
	{CITY_SECTION_BUS_WAYS, sizeof(uint16)},
};


//////////////////////////////////////////////////////////////////////////
//
// Where the items start in the file: a sector on its own holds the header
// and the sections.
//
//////////////////////////////////////////////////////////////////////////
uint32 GetItemsStart(void)
{
	return CITY_SECTOR_BYTES;
}


//////////////////////////////////////////////////////////////////////////
//
// A number for a field of the file.  If it doesn't fit there the city isn't
// written.
//
//////////////////////////////////////////////////////////////////////////
uint16 Narrow16(SCityFileParts* psParts, size uiNumber)
{
	psParts->bFits = psParts->bFits && (uiNumber <= UINT16_MAX);
	return (uint16)uiNumber;
}


uint8 Narrow8(SCityFileParts* psParts, size uiNumber)
{
	psParts->bFits = psParts->bFits && (uiNumber <= UINT8_MAX);
	return (uint8)uiNumber;
}


//////////////////////////////////////////////////////////////////////////
//
// Noughts to where the next of so many bytes starts.
//
//////////////////////////////////////////////////////////////////////////
void PadBytes(CArrayTemplate<uint8>* pauiBytes, size uiMultiple)
{
	uint8	uiZero;

	uiZero = 0;
	while (pauiBytes->NumElements() % uiMultiple != 0)
	{
		pauiBytes->Add(&uiZero);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddBytes(CArrayTemplate<uint8>* pauiDest, const void* pv, size uiBytes)
{
	size	uiAt;

	if (uiBytes != 0)
	{
		uiAt = pauiDest->NumElements();
		pauiDest->AddNum(uiBytes);
		memcpy(pauiDest->Get(uiAt), pv, uiBytes);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the file says that one of a section's items is.  0 if it has no such
// section.
//
//////////////////////////////////////////////////////////////////////////
uint16 GetSectionItemBytes(uint16 uiSection)
{
	size	ui;

	for (ui = 0; ui < NUM_ROWS(gaauiSections); ui++)
	{
		if (gaauiSections[ui][0] == uiSection)
		{
			return gaauiSections[ui][1];
		}
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddSection(SCityFileParts* psParts, uint16 uiSection, const void* pvItems, size uiItems, size uiMultiple)
{
	SCitySection*	psSection;

	PadBytes(&psParts->auiItems, uiMultiple);
	psSection = psParts->asSections.Add();
	psSection->uiSection = uiSection;
	psSection->uiItemBytes = GetSectionItemBytes(uiSection);
	psSection->uiItems = (uint32)uiItems;
	psSection->uiOffset = GetItemsStart() + (uint32)psParts->auiItems.NumElements();
	AddBytes(&psParts->auiItems, pvItems, psSection->uiItemBytes * uiItems);
}


//////////////////////////////////////////////////////////////////////////
//
// An array of what the section has.  The city isn't written if it's of
// something else.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void AddSection(SCityFileParts* psParts, uint16 uiSection, CArrayTemplate<M>* pasItems, size uiMultiple)
{
	psParts->bFits = psParts->bFits && (GetSectionItemBytes(uiSection) == sizeof(M));
	AddSection(psParts, uiSection, pasItems->GetData(), pasItems->NumElements(), uiMultiple);
}


//////////////////////////////////////////////////////////////////////////
//
// Bytes that are whole sectors, in a section that counts those.
//
//////////////////////////////////////////////////////////////////////////
void AddSectors(SCityFileParts* psParts, uint16 uiSection, CArrayTemplate<uint8>* pauiBytes)
{
	AddSection(psParts, uiSection, pauiBytes->GetData(), pauiBytes->NumElements() >> CITY_SECTOR_SHIFT, CITY_SECTOR_BYTES);
}


//////////////////////////////////////////////////////////////////////////
//
// The next region's, from a sector's start, whether it has any or not.
// uiCount is how many are in it.
//
//////////////////////////////////////////////////////////////////////////
void AddRegionBlock(SCityFileParts* psParts, SRegionBlocks* psBlocks, size uiCount, const void* pvItems, size uiBytes)
{
	SCityRegionEntry*	psEntry;

	PadBytes(&psBlocks->auiBytes, CITY_SECTOR_BYTES);
	psEntry = psBlocks->asEntries.Add();
	psEntry->uiSector = Narrow16(psParts, psBlocks->auiBytes.NumElements() >> CITY_SECTOR_SHIFT);
	psEntry->uiRuns = Narrow16(psParts, uiCount);
	psBlocks->uiMost = Greater(psBlocks->uiMost, psEntry->uiRuns);
	AddBytes(&psBlocks->auiBytes, pvItems, uiBytes);
}


//////////////////////////////////////////////////////////////////////////
//
// Where each region's are, and then all of them.
//
//////////////////////////////////////////////////////////////////////////
void AddRegionSections(SCityFileParts* psParts, uint16 uiIndex, uint16 uiSection, SRegionBlocks* psBlocks)
{
	PadBytes(&psBlocks->auiBytes, CITY_SECTOR_BYTES);
	AddSection(psParts, uiIndex, &psBlocks->asEntries, 4);
	AddSectors(psParts, uiSection, &psBlocks->auiBytes);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void PackPictureRow(CBoardPicture* pcPicture, int32 y, CArrayTemplate<uint8>* pauiDest)
{
	uint8	uiByte;
	size	uiSpans;
	int32	x;
	int32	iFrom;
	int32	iLast;

	uiByte = 0;
	uiSpans = pauiDest->NumElements();
	pauiDest->Add(&uiByte);
	iLast = 0;
	x = 0;
	while (x < pcPicture->GetWidth())
	{
		if (pcPicture->Get(x, y) == PICTURE_CLEAR)
		{
			x++;
			continue;
		}
		iFrom = x;
		while (pcPicture->Get(x, y) != PICTURE_CLEAR)
		{
			x++;
		}
		(*pauiDest->Get(uiSpans))++;
		uiByte = (uint8)(iFrom - iLast);
		pauiDest->Add(&uiByte);
		uiByte = (uint8)(x - iFrom);
		pauiDest->Add(&uiByte);
		for (iLast = iFrom; iLast < x; iLast++)
		{
			uiByte = (uint8)pcPicture->Get(iLast, y);
			pauiDest->Add(&uiByte);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool IsRowClear(CBoardPicture* pcPicture, int32 y)
{
	int32	x;

	for (x = 0; x < pcPicture->GetWidth(); x++)
	{
		if (pcPicture->Get(x, y) != PICTURE_CLEAR)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Gives an entry its rows and adds them to the pixels.
//
//////////////////////////////////////////////////////////////////////////
void PackPicture(SCityFileParts* psParts, CBoardPicture* pcPicture, SCityPictureEntry* psEntry, CArrayTemplate<uint8>* pauiPixels)
{
	int32	iFirst;
	int32	iEnd;
	int32	y;

	iFirst = 0;
	iEnd = pcPicture->GetHeight();
	while ((iFirst < iEnd) && IsRowClear(pcPicture, iFirst))
	{
		iFirst++;
	}
	while ((iFirst < iEnd) && IsRowClear(pcPicture, iEnd - 1))
	{
		iEnd--;
	}

	psEntry->uiOffset = (uint32)pauiPixels->NumElements();
	psEntry->uiFirstRow = (uint8)iFirst;
	psEntry->uiRows = (uint8)(iEnd - iFirst);
	psEntry->uiHeight = Narrow8(psParts, (size)pcPicture->GetHeight());
	for (y = iFirst; y < iEnd; y++)
	{
		PackPictureRow(pcPicture, y, pauiPixels);
	}
	psEntry->uiBytes = Narrow16(psParts, pauiPixels->NumElements() - psEntry->uiOffset);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint16 AddClassBlock(SClassBlock* psBlock, CArrayTemplate<SClassBlock>* pasBlocks, CHashMapTemplate<SClassBlock, uint16>* pcBlocks)
{
	uint16*	puiBlock;
	bool	bAdded;

	puiBlock = pcBlocks->FindOrAdd(psBlock, &bAdded);
	if (bAdded)
	{
		*puiBlock = (uint16)pasBlocks->NumElements();
		pasBlocks->Add(psBlock);
	}
	return *puiBlock;
}


//////////////////////////////////////////////////////////////////////////
//
// What each prop is and its pictures, their pixels and blocks among the
// patterns'.
//
//////////////////////////////////////////////////////////////////////////
void AddPropKinds(SCityFileParts* psParts, CPictureStore* pcStore, CPropTable* pcProps, CArrayTemplate<SClassBlock>* pasBlocks, CHashMapTemplate<SClassBlock, uint16>* pcBlocks, CArrayTemplate<uint8>* pauiPixels)
{
	CArrayTemplate<SCityPropKind>		asKinds;
	CArrayTemplate<SCityPropPicture>	asPictures;
	const SPropShape*					psShape;
	SPropPicture*						psColours;
	SCityPropKind*						psKind;
	SCityPropPicture*					psPicture;
	CBoardPicture*						pcPicture;
	SClassBlock							sBlock;
	int32								iLevel;
	int32								y;
	size								ui;
	uint8								uiTurn;

	asKinds.Init();
	asPictures.Init();
	for (ui = 0; ui < pcProps->NumProps(); ui++)
	{
		psShape = pcProps->Get((uint16)ui);
		psKind = asKinds.Add();
		memset(psKind, 0, sizeof(SCityPropKind));
		psKind->uiHeight = (uint8)psShape->iHeight;
		for (iLevel = 0; iLevel < PROP_CLASS_BLOCKS; iLevel++)
		{
			psKind->auiClassBlocks[iLevel] = CITY_CLASS_BLOCK_NONE;
			if (iLevel < psShape->iLevels)
			{
				MakeClassBlock(&psShape->asCells[iLevel], &sBlock);
				psKind->auiClassBlocks[iLevel] = AddClassBlock(&sBlock, pasBlocks, pcBlocks);
			}
		}
		for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
		{
			psKind->auiHomes[uiTurn] = (uint8)(psShape->asHomes[uiTurn].x | (psShape->asHomes[uiTurn].y << PROP_PLACE_Y_SHIFT));
			psKind->auiSizes[uiTurn] = (uint8)(psShape->asSizes[uiTurn].x | (psShape->asSizes[uiTurn].y << 4));
			psKind->auiPictures[uiTurn] = (uint16)pcStore->GetPropPictures()->Find((uint16)ui, uiTurn);
		}
	}

	for (ui = 0; ui < pcStore->GetPropPictures()->NumPictures(); ui++)
	{
		psColours = pcStore->GetPropPictures()->Get(ui);
		pcPicture = pcStore->Get(pcStore->NumPatternPictures() + ui);
		psPicture = asPictures.Add();
		psPicture->iLeft = (int16)psColours->sCorner.x;
		psPicture->iTop = (int16)psColours->sCorner.y;
		psPicture->uiWidth = Narrow8(psParts, (size)pcPicture->GetWidth());
		psPicture->uiHeight = Narrow8(psParts, (size)pcPicture->GetHeight());
		psPicture->uiOffset = (uint32)pauiPixels->NumElements();
		for (y = 0; y < pcPicture->GetHeight(); y++)
		{
			PackPictureRow(pcPicture, y, pauiPixels);
		}
		psPicture->uiBytes = Narrow16(psParts, pauiPixels->NumElements() - psPicture->uiOffset);
	}
	AddSection(psParts, CITY_SECTION_PROP_KINDS, &asKinds, 4);
	AddSection(psParts, CITY_SECTION_PROP_PICTURES, &asPictures, 4);
	asPictures.Kill();
	asKinds.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The patterns, what their fine cells are to the W65C816, and a picture
// for every turn and slope each is used in.
//
//////////////////////////////////////////////////////////////////////////
void AddPatterns(SCityFileParts* psParts, CCityMaker* pcMaker, CPictureStore* pcStore)
{
	CArrayTemplate<SCityPattern>			asPatterns;
	CArrayTemplate<SClassBlock>				asBlocks;
	CArrayTemplate<SCityPictureEntry>		asPictures;
	CArrayTemplate<uint8>					auiPixels;
	CHashMapTemplate<SClassBlock, uint16>	cBlocks;
	CHashMapTemplate<uint32, uint32>		cPacked;		//The entry that each of the store's pictures was packed for.
	const SFinePattern*						psFine;
	SCityPattern*							psPattern;
	SCityPictureEntry*						psEntry;
	SCityPicture*							psPicture;
	SClassBlock								sBlock;
	EFineClass								eClass;
	uint32*									puiPacked;
	uint32									uiPicture;
	bool									bAdded;
	size									ui;
	uint8									uiTurn;
	uint8									uiSlope;

	asPatterns.Init();
	asBlocks.Init();
	asPictures.Init();
	auiPixels.Init();
	cBlocks.Init();
	cPacked.Init();
	for (ui = 0; ui < pcMaker->mcPatterns.NumPatterns(); ui++)
	{
		psFine = pcMaker->mcPatterns.Get((uint16)ui);
		psPattern = asPatterns.Add();
		memset(psPattern, 0, sizeof(SCityPattern));
		psPattern->uiClassBlock = CITY_CLASS_BLOCK_NONE;
		psPattern->uiFirstPicture = Narrow16(psParts, asPictures.NumElements());
		eClass = GetOnlyClass(psFine);
		if (eClass != FC_Max)
		{
			psPattern->uiOnlyClass = (uint8)eClass;
		}
		else
		{
			MakeClassBlock(psFine, &sBlock);
			psPattern->uiClassBlock = AddClassBlock(&sBlock, &asBlocks, &cBlocks);
		}

		for (uiSlope = 0; uiSlope < SLOPES; uiSlope++)
		{
			for (uiTurn = 0; uiTurn < PATTERN_TURNS; uiTurn++)
			{
				psPicture = pcMaker->mcPictures.Find((uint16)ui, uiTurn, uiSlope);
				if (psPicture == NULL)
				{
					continue;
				}
				uiPicture = (uint32)(psPicture - pcMaker->mcPictures.Get(0));
				puiPacked = cPacked.FindOrAdd(&uiPicture, &bAdded);
				psEntry = asPictures.Add();
				if (bAdded)
				{
					*puiPacked = (uint32)(asPictures.NumElements() - 1);
					memset(psEntry, 0, sizeof(SCityPictureEntry));
					PackPicture(psParts, pcStore->Get((size)uiPicture), psEntry, &auiPixels);
				}
				else
				{
					*psEntry = *asPictures.Get(*puiPacked);
				}
				psEntry->uiTurn = uiTurn;
				psEntry->uiSlope = uiSlope;
				psPattern->uiPictures++;
			}
		}
	}

	AddPropKinds(psParts, pcStore, pcMaker->mcGrid.GetPropTable(), &asBlocks, &cBlocks, &auiPixels);
	AddSection(psParts, CITY_SECTION_PATTERNS, &asPatterns, 4);
	AddSection(psParts, CITY_SECTION_CLASS_BLOCKS, &asBlocks, 4);
	AddSection(psParts, CITY_SECTION_PICTURES, &asPictures, 4);
	AddSection(psParts, CITY_SECTION_PIXELS, &auiPixels, 4);
	cPacked.Kill();
	cBlocks.Kill();
	auiPixels.Kill();
	asPictures.Kill();
	asBlocks.Kill();
	asPatterns.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddRegions(SCityFileParts* psParts, CCityGrid* pcGrid)
{
	SRegionBlocks	sBlocks;
	SCityRegion*	psRegion;
	size			uiLargest;
	size			ui;

	sBlocks.Init();
	uiLargest = 0;
	for (ui = 0; ui < pcGrid->NumRegions(); ui++)
	{
		psRegion = pcGrid->GetRegion(ui);
		uiLargest = Greater(uiLargest, GetRegionBytes(psRegion->asRuns.NumElements()));
		AddRegionBlock(psParts, &sBlocks, psRegion->asRuns.NumElements(), &psRegion->sColumns, sizeof(SCityRegionColumns));
		AddBytes(&sBlocks.auiBytes, psRegion->asRuns.GetData(), psRegion->asRuns.NumElements() * sizeof(SCityRun));
	}
	psParts->sHeader.uiLargestRegion = Narrow16(psParts, uiLargest);
	AddRegionSections(psParts, CITY_SECTION_REGION_INDEX, CITY_SECTION_REGIONS, &sBlocks);
	sBlocks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddProps(SCityFileParts* psParts, CCityGrid* pcGrid)
{
	SRegionBlocks				sBlocks;
	CArrayTemplate<SCityProp>*	pasProps;
	size						ui;

	sBlocks.Init();
	for (ui = 0; ui < pcGrid->NumRegions(); ui++)
	{
		pasProps = &pcGrid->GetRegion(ui)->asProps;
		AddRegionBlock(psParts, &sBlocks, pasProps->NumElements(), pasProps->GetData(), pasProps->NumElements() * sizeof(SCityProp));
	}
	psParts->sHeader.uiMostProps = sBlocks.uiMost;
	AddRegionSections(psParts, CITY_SECTION_PROP_INDEX, CITY_SECTION_PROPS, &sBlocks);
	sBlocks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What a simulation reads and writes.
//
//////////////////////////////////////////////////////////////////////////
void AddRecords(SCityFileParts* psParts, CCityMaker* pcMaker, CCityPeopleRecords* pcPeople)
{
	CCityRecords*	pcRecords;

	pcRecords = &pcMaker->mcRecords;
	AddSection(psParts, CITY_SECTION_LOTS, &pcPeople->masLots, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_REGION_LOTS, pcRecords->GetRegionLots(), CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_LOT_NUMBERS, pcRecords->GetLotNumbers(), CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_NODES, pcMaker->mcRoads.GetNodes(), CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_EDGES, pcMaker->mcRoads.GetEdges(), CITY_SECTOR_BYTES);
	AddSectors(psParts, CITY_SECTION_LAYERS, pcRecords->GetLayers());
	AddSection(psParts, CITY_SECTION_LINES, pcRecords->GetLines(), CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_STATIONS, pcRecords->GetStations(), CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_ROOMS, pcMaker->mcRooms.GetRooms(), CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_BUS_STOPS, pcMaker->mcBuses.GetStops(), CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_BUS_LINES, pcMaker->mcBuses.GetLines(), CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_BUS_WAYS, pcMaker->mcBuses.GetWays(), CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_HOMES, &pcPeople->masHomes, CITY_SECTOR_BYTES);
}


//////////////////////////////////////////////////////////////////////////
//
// Who lives there and what's theirs, by behaviour's numbers.
//
//////////////////////////////////////////////////////////////////////////
void AddPeople(SCityFileParts* psParts, CCityPeopleRecords* pcPeople)
{
	AddSection(psParts, CITY_SECTION_TIME, &pcPeople->masTime, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_LOT_HOMES, &pcPeople->masLotHomes, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_DWELLINGS, &pcPeople->masDwellings, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_HOUSEHOLDS, &pcPeople->masHouseholds, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_PEOPLE, &pcPeople->masPeople, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_TIES, &pcPeople->masTies, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_POSTS, &pcPeople->masPosts, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_HOLDERS, &pcPeople->masHolders, CITY_SECTOR_BYTES);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddItems(SCityFileParts* psParts, CCityPeopleRecords* pcPeople)
{
	SRegionBlocks	sBlocks;
	uint32			uiFirst;
	uint32			uiItems;
	size			ui;

	sBlocks.Init();
	for (ui = 0; ui + 1 < pcPeople->mauiFirstItems.NumElements(); ui++)
	{
		uiFirst = *pcPeople->mauiFirstItems.Get(ui);
		uiItems = *pcPeople->mauiFirstItems.Get(ui + 1) - uiFirst;
		AddRegionBlock(psParts, &sBlocks, uiItems, pcPeople->masItems.GetData() + uiFirst, (size)uiItems * sizeof(SItem));
	}
	psParts->sHeader.uiMostItems = sBlocks.uiMost;
	AddRegionSections(psParts, CITY_SECTION_ITEM_INDEX, CITY_SECTION_ITEMS, &sBlocks);
	sBlocks.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeHeader(SCityFileParts* psParts, CCityMaker* pcMaker)
{
	SCityHeader*	psHeader;
	int32			iLevels;
	int32			x;
	int32			y;

	psHeader = &psParts->sHeader;
	memset(psHeader, 0, sizeof(SCityHeader));
	iLevels = 0;
	for (y = 0; y < pcMaker->mcGrid.GetDepth(); y++)
	{
		for (x = 0; x < pcMaker->mcGrid.GetWidth(); x++)
		{
			iLevels = Greater(iLevels, pcMaker->mcGrid.GetLevels(x, y));
		}
	}
	psHeader->uiMagic = CITY_FILE_MAGIC;
	psHeader->uiVersion = CITY_FILE_VERSION;
	psHeader->uiSeed = pcMaker->muiSeed;
	psHeader->uiWidth = (uint16)pcMaker->mcGrid.GetWidth();
	psHeader->uiDepth = (uint16)pcMaker->mcGrid.GetDepth();
	psHeader->uiRegionsAcross = (uint16)pcMaker->mcGrid.GetRegionCounts().x;
	psHeader->uiRegionsDown = (uint16)pcMaker->mcGrid.GetRegionCounts().y;
	psHeader->uiLevels = (uint8)iLevels;
}


//////////////////////////////////////////////////////////////////////////
//
// The city as the boards run it from.  The store's pictures are the
// maker's.  pcPeople may be NULL: nobody lives there yet.  False, with no
// file, if there's more of something in it than the file has room to say.
//
//////////////////////////////////////////////////////////////////////////
bool WriteCity(CCityMaker* pcMaker, CPictureStore* pcStore, CCityBehaviour* pcPeople, const char* szFileName)
{
	SCityFileParts		sParts;
	CCityPeopleRecords	cPeople;
	CFileBasic			cFile;
	uint8				auiFirst[CITY_SECTOR_BYTES];
	bool				bResult;

	sParts.asSections.Init();
	sParts.auiItems.Init();
	sParts.bFits = true;
	MakeHeader(&sParts, pcMaker);
	if (pcPeople != NULL)
	{
		pcPeople->PutInRecords();
	}
	cPeople.Init();
	cPeople.Make(pcMaker, pcPeople);
	AddPatterns(&sParts, pcMaker, pcStore);
	AddRegions(&sParts, &pcMaker->mcGrid);
	AddProps(&sParts, &pcMaker->mcGrid);
	AddRecords(&sParts, pcMaker, &cPeople);
	AddPeople(&sParts, &cPeople);
	AddItems(&sParts, &cPeople);
	cPeople.Kill();
	PadBytes(&sParts.auiItems, CITY_SECTOR_BYTES);

	sParts.sHeader.uiSections = (uint16)sParts.asSections.NumElements();
	sParts.sHeader.uiFileBytes = GetItemsStart() + (uint32)sParts.auiItems.NumElements();
	memset(auiFirst, 0, sizeof(auiFirst));
	memcpy(auiFirst, &sParts.sHeader, sizeof(SCityHeader));
	sParts.bFits = sParts.bFits && (sParts.asSections.NumElements() <= CITY_SECTIONS_MOST);
	memcpy(&auiFirst[sizeof(SCityHeader)], sParts.asSections.GetData(), sParts.bFits ? sParts.asSections.NumElements() * sizeof(SCitySection) : 0);

	cFile.Init(DiskFile(szFileName));
	bResult = sParts.bFits && cFile.Open(EFM_Write_Create);
	if (bResult)
	{
		bResult = cFile.WriteData(auiFirst, sizeof(auiFirst)) && cFile.WriteData(sParts.auiItems.GetData(), sParts.auiItems.NumElements());
		bResult = cFile.Close() && bResult;
	}
	cFile.Kill();
	sParts.auiItems.Kill();
	sParts.asSections.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFile::Init(void)
{
	mauiBytes.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFile::Kill(void)
{
	mauiBytes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// False, with nothing loaded, if it isn't there or isn't a good city:
// nothing in one that's loaded is outside its file.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::Load(const char* szFileName)
{
	CFileBasic	cFile;
	bool		bResult;

	cFile.Init(DiskFile(szFileName));
	bResult = Load(&cFile);
	cFile.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The file isn't open yet, and is closed after.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::Load(CFileBasic* pcFile)
{
	filePos		iBytes;
	bool		bResult;

	mauiBytes.ReInit();
	bResult = pcFile->Open(EFM_Read);
	if (bResult)
	{
		iBytes = pcFile->Size();
		bResult = (iBytes >= CITY_SECTOR_BYTES) && (iBytes < 0x7fffffff);
		if (bResult)
		{
			mauiBytes.AddNum((size)iBytes);
			bResult = pcFile->ReadData(mauiBytes.GetData(), (size)iBytes);
		}
		pcFile->Close();
	}

	bResult = bResult && IsGood();
	if (!bResult)
	{
		mauiBytes.ReInit();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SCityHeader* CCityFile::GetHeader(void) { return (const SCityHeader*)mauiBytes.GetData(); }


//////////////////////////////////////////////////////////////////////////
//
// NULL if the file hasn't one.
//
//////////////////////////////////////////////////////////////////////////
const SCitySection* CCityFile::FindSection(uint16 uiSection)
{
	const SCitySection*	pasSections;
	uint16				ui;

	pasSections = (const SCitySection*)mauiBytes.Get(sizeof(SCityHeader));
	for (ui = 0; ui < GetHeader()->uiSections; ui++)
	{
		if (pasSections[ui].uiSection == uiSection)
		{
			return &pasSections[ui];
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const void* CCityFile::GetItems(uint16 uiSection)
{
	return mauiBytes.GetData() + FindSection(uiSection)->uiOffset;
}


//////////////////////////////////////////////////////////////////////////
//
// What a region has of one sort, by where the index says it is.  puiCount is
// how many are there.
//
//////////////////////////////////////////////////////////////////////////
const void* CCityFile::GetRegionBlock(uint16 uiIndex, uint16 uiSection, size uiRegion, uint16* puiCount)
{
	const SCityRegionEntry*	psEntry;

	psEntry = GetItems<SCityRegionEntry>(uiIndex) + uiRegion;
	*puiCount = psEntry->uiRuns;
	return GetItems<uint8>(uiSection) + ((size)psEntry->uiSector << CITY_SECTOR_SHIFT);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SCityRegionColumns* CCityFile::GetRegionColumns(size uiRegion)
{
	uint16	uiRuns;

	return (const SCityRegionColumns*)GetRegionBlock(CITY_SECTION_REGION_INDEX, CITY_SECTION_REGIONS, uiRegion, &uiRuns);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SCityRun* CCityFile::GetRegionRuns(size uiRegion)
{
	return (const SCityRun*)(GetRegionColumns(uiRegion) + 1);
}


//////////////////////////////////////////////////////////////////////////
//
// puiProps and puiItems are how many there are.
//
//////////////////////////////////////////////////////////////////////////
const SCityProp* CCityFile::GetRegionProps(size uiRegion, uint16* puiProps)
{
	return (const SCityProp*)GetRegionBlock(CITY_SECTION_PROP_INDEX, CITY_SECTION_PROPS, uiRegion, puiProps);
}


const SItem* CCityFile::GetRegionItems(size uiRegion, uint16* puiItems)
{
	return (const SItem*)GetRegionBlock(CITY_SECTION_ITEM_INDEX, CITY_SECTION_ITEMS, uiRegion, puiItems);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SCityPictureEntry* CCityFile::FindPicture(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope)
{
	return FindCityPicture(GetItems<SCityPattern>(CITY_SECTION_PATTERNS) + uiPattern, GetItems<SCityPictureEntry>(CITY_SECTION_PICTURES), uiTurn, uiSlope);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFile::Unpack(const SCityPictureEntry* psPicture, CBoardPicture* pcDest)
{
	pcDest->Kill();
	pcDest->Init(PICTURE_WIDTH, psPicture->uiHeight);
	UnpackRows(GetItems<uint8>(CITY_SECTION_PIXELS) + psPicture->uiOffset, psPicture->uiFirstRow, psPicture->uiRows, pcDest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFile::Unpack(const SCityPropPicture* psPicture, CBoardPicture* pcDest)
{
	pcDest->Kill();
	pcDest->Init(psPicture->uiWidth, psPicture->uiHeight);
	UnpackRows(GetItems<uint8>(CITY_SECTION_PIXELS) + psPicture->uiOffset, 0, psPicture->uiHeight, pcDest);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFile::UnpackRows(const uint8* puiPacked, int32 iFirst, int32 iRows, CBoardPicture* pcDest)
{
	int32	iSpans;
	int32	iPixels;
	int32	x;
	int32	y;

	for (y = iFirst; y < iFirst + iRows; y++)
	{
		x = 0;
		for (iSpans = *puiPacked++; iSpans > 0; iSpans--)
		{
			x += *puiPacked++;
			for (iPixels = *puiPacked++; iPixels > 0; iPixels--)
			{
				pcDest->Set(x, y, *puiPacked++);
				x++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::IsGood(void)
{
	const SCityHeader*	psHeader;

	psHeader = GetHeader();
	if ((psHeader->uiMagic != CITY_FILE_MAGIC) || (psHeader->uiVersion != CITY_FILE_VERSION) || (psHeader->uiFileBytes != mauiBytes.NumElements()) ||
		(psHeader->uiSections > CITY_SECTIONS_MOST) || (psHeader->uiWidth != psHeader->uiRegionsAcross * REGION_SIZE) || (psHeader->uiDepth != psHeader->uiRegionsDown * REGION_SIZE))
	{
		return false;
	}
	return AreSectionsGood() && ArePicturesGood() && AreRegionsGood() && ArePropsGood() && AreRecordsGood()  && AreBusesGood()&& AreHomesGood() && AreHouseholdsGood() && ArePeopleGood() && AreItemsGood();
}


//////////////////////////////////////////////////////////////////////////
//
// Each is inside the file, and those every city has are there with items
// of the size this program knows.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::AreSectionsGood(void)
{
	const SCitySection*	psSection;
	size				ui;

	psSection = (const SCitySection*)mauiBytes.Get(sizeof(SCityHeader));
	for (ui = 0; ui < GetHeader()->uiSections; ui++)
	{
		if ((psSection[ui].uiOffset % CITY_ITEMS_ALIGNED != 0) || (psSection[ui].uiOffset > mauiBytes.NumElements()) || ((uint64)psSection[ui].uiItemBytes * psSection[ui].uiItems > mauiBytes.NumElements() - psSection[ui].uiOffset))
		{
			return false;
		}
	}
	for (ui = 0; ui < NUM_ROWS(gaauiSections); ui++)
	{
		psSection = FindSection(gaauiSections[ui][0]);
		if ((psSection == NULL) || (psSection->uiItemBytes != gaauiSections[ui][1]))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a picture's spans keep within its bytes, its bytes within the
// section and its rows within its width.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::ArePixelsGood(uint32 uiOffset, uint16 uiBytes, int32 iRows, int32 iWidth)
{
	const uint8*	puiPacked;
	uint32			uiPixels;
	int32			iAt;
	int32			iSpans;
	int32			iWide;

	uiPixels = FindSection(CITY_SECTION_PIXELS)->uiItems;
	if ((uiOffset > uiPixels) || (uiBytes > uiPixels - uiOffset))
	{
		return false;
	}
	puiPacked = GetItems<uint8>(CITY_SECTION_PIXELS) + uiOffset;
	iAt = 0;
	for (; iRows > 0; iRows--)
	{
		iWide = 0;
		iSpans = (iAt < uiBytes) ? puiPacked[iAt] : 0;
		iAt++;
		while ((iSpans > 0) && (iAt + 2 <= uiBytes))
		{
			iWide += puiPacked[iAt] + puiPacked[iAt + 1];
			iAt += 2 + puiPacked[iAt + 1];
			iSpans--;
		}
		if ((iSpans > 0) || (iWide > iWidth))
		{
			return false;
		}
	}
	return iAt == uiBytes;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::ArePicturesGood(void)
{
	const SCityPattern*			psPattern;
	const SCityPictureEntry*	psPicture;
	uint32						uiPictures;
	uint32						uiItems;
	uint32						ui;

	uiPictures = FindSection(CITY_SECTION_PICTURES)->uiItems;
	psPattern = GetItems<SCityPattern>(CITY_SECTION_PATTERNS, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if (((uint32)psPattern[ui].uiFirstPicture + psPattern[ui].uiPictures > uiPictures) || (psPattern[ui].uiOnlyClass >= FC_Max) ||
			((psPattern[ui].uiClassBlock != CITY_CLASS_BLOCK_NONE) && (psPattern[ui].uiClassBlock >= FindSection(CITY_SECTION_CLASS_BLOCKS)->uiItems)))
		{
			return false;
		}
	}

	psPicture = GetItems<SCityPictureEntry>(CITY_SECTION_PICTURES);
	for (ui = 0; ui < uiPictures; ui++)
	{
		if ((psPicture[ui].uiFirstRow + psPicture[ui].uiRows > psPicture[ui].uiHeight))
		{
			return false;
		}

		if (!ArePixelsGood(psPicture[ui].uiOffset, psPicture[ui].uiBytes, psPicture[ui].uiRows, PICTURE_WIDTH))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every region has a block of one sort, inside its section and with no more
// in it than uiMost.  Before those is uiBytesBefore.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::AreRegionBlocksGood(uint16 uiIndex, uint16 uiSection, size uiBytesBefore, size uiItemBytes, uint16 uiMost)
{
	const SCityRegionEntry*	psEntry;
	uint64					uiBytes;
	uint32					uiRegions;
	uint32					ui;

	psEntry = GetItems<SCityRegionEntry>(uiIndex, &uiRegions);
	if (uiRegions != (uint32)GetHeader()->uiRegionsAcross * GetHeader()->uiRegionsDown)
	{
		return false;
	}
	uiBytes = (uint64)FindSection(uiSection)->uiItems << CITY_SECTOR_SHIFT;
	for (ui = 0; ui < uiRegions; ui++)
	{
		if ((((uint64)psEntry[ui].uiSector << CITY_SECTOR_SHIFT) + uiBytesBefore + psEntry[ui].uiRuns * uiItemBytes > uiBytes) || (psEntry[ui].uiRuns > uiMost))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::AreRegionsGood(void)
{
	const SCityRegionEntry*	psEntry;
	const SCityColumn*		pasColumns;
	const SCityRun*			pasRuns;
	uint32					uiRegions;
	uint32					uiPatterns;
	uint32					uiLevels;
	uint32					uiRun;
	size					ui;
	size					uiItem;

	if (!AreRegionBlocksGood(CITY_SECTION_REGION_INDEX, CITY_SECTION_REGIONS, GetRegionBytes(0), sizeof(SCityRun), UINT16_MAX))
	{
		return false;
	}

	psEntry = GetItems<SCityRegionEntry>(CITY_SECTION_REGION_INDEX, &uiRegions);
	uiPatterns = FindSection(CITY_SECTION_PATTERNS)->uiItems;
	for (ui = 0; ui < uiRegions; ui++)
	{
		pasColumns = GetRegionColumns(ui)->asColumns;
		pasRuns = GetRegionRuns(ui);
		if ((pasColumns[0].uiFirstRun != 0) || (pasColumns[REGION_COLUMNS].uiFirstRun != psEntry[ui].uiRuns))
		{
			return false;
		}
		for (uiItem = 0; uiItem < REGION_COLUMNS; uiItem++)
		{
			if ((pasColumns[uiItem].uiFirstRun > pasColumns[uiItem + 1].uiFirstRun) || (pasColumns[uiItem + 1].uiFirstRun > psEntry[ui].uiRuns))
			{
				return false;
			}
			uiLevels = 0;
			for (uiRun = pasColumns[uiItem].uiFirstRun; uiRun < pasColumns[uiItem + 1].uiFirstRun; uiRun++)
			{
				uiLevels += pasRuns[uiRun].uiLevels;
			}
			if ((uiLevels > GetHeader()->uiLevels) || (GetGroundLevel(&pasColumns[uiItem]) > (int32)uiLevels))
			{
				return false;
			}
		}
		for (uiItem = 0; uiItem < psEntry[ui].uiRuns; uiItem++)
		{
			if ((pasRuns[uiItem].uiPattern >= uiPatterns) || ((pasRuns[uiItem].uiTurn >> RUN_LOOK_SHIFT) >= BUILDING_LOOKS))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every prop is one there is, on a level its column has, and a region's are
// in the order they're looked for in.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::ArePropsGood(void)
{
	const SCityPropKind*	psKind;
	const SCityPropPicture*	psPicture;
	const SCityProp*		pasProps;
	uint32					uiKinds;
	uint32					uiPictures;
	uint32					uiBlocks;
	uint32					ui;
	uint32					uiProp;
	uint16					uiProps;
	int32					i;

	uiKinds = FindSection(CITY_SECTION_PROP_KINDS)->uiItems;
	uiPictures = FindSection(CITY_SECTION_PROP_PICTURES)->uiItems;
	uiBlocks = FindSection(CITY_SECTION_CLASS_BLOCKS)->uiItems;
	psKind = GetItems<SCityPropKind>(CITY_SECTION_PROP_KINDS);
	for (ui = 0; ui < uiKinds; ui++)
	{
		for (i = 0; i < PROP_CLASS_BLOCKS; i++)
		{
			if ((psKind[ui].auiClassBlocks[i] != CITY_CLASS_BLOCK_NONE) && (psKind[ui].auiClassBlocks[i] >= uiBlocks))
			{
				return false;
			}
		}
		for (i = 0; i < PATTERN_TURNS; i++)
		{
			if (psKind[ui].auiPictures[i] >= uiPictures)
			{
				return false;
			}
		}
	}
	psPicture = GetItems<SCityPropPicture>(CITY_SECTION_PROP_PICTURES);
	for (ui = 0; ui < uiPictures; ui++)
	{
		if (!ArePixelsGood(psPicture[ui].uiOffset, psPicture[ui].uiBytes, psPicture[ui].uiHeight, psPicture[ui].uiWidth))
		{
			return false;
		}
	}

	if (!AreRegionBlocksGood(CITY_SECTION_PROP_INDEX, CITY_SECTION_PROPS, 0, sizeof(SCityProp), GetHeader()->uiMostProps))
	{
		return false;
	}
	for (ui = 0; IsNumberOf(ui, CITY_SECTION_PROP_INDEX); ui++)
	{
		pasProps = GetRegionProps(ui, &uiProps);
		for (uiProp = 0; uiProp < uiProps; uiProp++)
		{
			if ((pasProps[uiProp].uiProp >= uiKinds) || ((uiProp > 0) && (pasProps[uiProp].uiColumn < pasProps[uiProp - 1].uiColumn)) ||
				(pasProps[uiProp].uiLevel >= GetHeader()->uiLevels + CITY_LEVELS_OVER))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every number of a lot, a node, an edge or a line is of one there is, and
// the lots, lines and stations are inside the city.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::AreRecordsGood(void)
{
	const SCityHeader*	psHeader;
	const SCityLot*		psLot;
	const SCityNode*	psNode;
	const SCityEdge*	psEdge;
	const SCityLine*	psLine;
	const SCityStation*	psStation;
	const uint16*		puiFirsts;
	const uint16*		puiNumbers;
	uint32				uiLots;
	uint32				uiNumbers;
	uint32				uiNodes;
	uint32				uiEdges;
	uint32				uiRegions;
	uint32				uiItems;
	uint32				ui;
	int32				iSide;

	psHeader = GetHeader();
	uiLots = FindSection(CITY_SECTION_LOTS)->uiItems;
	uiNumbers = FindSection(CITY_SECTION_LOT_NUMBERS)->uiItems;
	uiNodes = FindSection(CITY_SECTION_NODES)->uiItems;
	uiEdges = FindSection(CITY_SECTION_EDGES)->uiItems;
	uiRegions = (uint32)psHeader->uiRegionsAcross * psHeader->uiRegionsDown;
	if ((FindSection(CITY_SECTION_REGION_LOTS)->uiItems != uiRegions + 1) || (FindSection(CITY_SECTION_LAYERS)->uiItems != (uint32)CITY_LAYERS * GetLayerSectors(psHeader->uiWidth, psHeader->uiDepth)))
	{
		return false;
	}

	psLot = GetItems<SCityLot>(CITY_SECTION_LOTS);
	for (ui = 0; ui < uiLots; ui++)
	{
		if ((psLot[ui].uiX + psLot[ui].uiWidth > psHeader->uiWidth) || (psLot[ui].uiY + psLot[ui].uiDepth > psHeader->uiDepth) || (psLot[ui].uiUse >= LU_Max) || (psLot[ui].uiFront >= CS_Max) ||
			((uint16)(psLot[ui].uiDoorX + 1) > psHeader->uiWidth + 1) || ((uint16)(psLot[ui].uiDoorY + 1) > psHeader->uiDepth + 1) ||		//A lot at the city's edge may face out of it.
			((psLot[ui].uiEdge != CITY_NONE) && (psLot[ui].uiEdge >= uiEdges)))
		{
			return false;
		}
	}

	puiFirsts = GetItems<uint16>(CITY_SECTION_REGION_LOTS);
	for (ui = 0; ui < uiRegions; ui++)
	{
		if ((puiFirsts[ui] > puiFirsts[ui + 1]) || (puiFirsts[ui + 1] > uiNumbers))
		{
			return false;
		}
	}
	puiNumbers = GetItems<uint16>(CITY_SECTION_LOT_NUMBERS);
	for (ui = 0; ui < uiNumbers; ui++)
	{
		if (puiNumbers[ui] >= uiLots)
		{
			return false;
		}
	}

	psNode = GetItems<SCityNode>(CITY_SECTION_NODES);
	for (ui = 0; ui < uiNodes; ui++)
	{
		if ((psNode[ui].uiX > psHeader->uiWidth) || (psNode[ui].uiY > psHeader->uiDepth))
		{
			return false;
		}
		for (iSide = 0; iSide < CS_Max; iSide++)
		{
			if ((psNode[ui].auiEdges[iSide] != CITY_NONE) && (psNode[ui].auiEdges[iSide] >= uiEdges))
			{
				return false;
			}
		}
	}
	psEdge = GetItems<SCityEdge>(CITY_SECTION_EDGES);
	for (ui = 0; ui < uiEdges; ui++)
	{
		if ((psEdge[ui].uiFrom >= uiNodes) || (psEdge[ui].uiTo >= uiNodes) || (psEdge[ui].uiKind > CG_Alley) || ((psEdge[ui].uiSide != CS_South) && (psEdge[ui].uiSide != CS_East)))
		{
			return false;
		}
	}

	psLine = GetItems<SCityLine>(CITY_SECTION_LINES, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if ((psLine[ui].uiX + psLine[ui].uiWidth > psHeader->uiWidth) || (psLine[ui].uiY + psLine[ui].uiDepth > psHeader->uiDepth) || (psLine[ui].uiKind >= LK_Max))
		{
			return false;
		}
	}
	psStation = GetItems<SCityStation>(CITY_SECTION_STATIONS, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if ((psStation[ui].uiX + psStation[ui].uiWidth > psHeader->uiWidth) || (psStation[ui].uiY + psStation[ui].uiDepth > psHeader->uiDepth) || (psStation[ui].uiLine >= FindSection(CITY_SECTION_LINES)->uiItems))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every stop is in the city, and every line goes by nodes and calls at stops that there are.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::AreBusesGood(void)
{
	const SCityBusStop*	psStop;
	const SCityBusLine*	psLine;
	const uint16*		puiWays;
	uint32				uiWays;
	uint32				uiItems;
	uint32				ui;
	uint32				uiAt;

	psStop = GetItems<SCityBusStop>(CITY_SECTION_BUS_STOPS, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if ((psStop[ui].uiX >= GetHeader()->uiWidth) || (psStop[ui].uiY >= GetHeader()->uiDepth) || (psStop[ui].uiSide >= CS_Max))
		{
			return false;
		}
	}
	psLine = GetItems<SCityBusLine>(CITY_SECTION_BUS_LINES);
	puiWays = GetItems<uint16>(CITY_SECTION_BUS_WAYS);
	uiWays = FindSection(CITY_SECTION_BUS_WAYS)->uiItems;
	for (ui = 0; IsNumberOf(ui, CITY_SECTION_BUS_LINES); ui++)
	{
		if ((uint32)psLine[ui].uiFirst + psLine[ui].uiNodes + psLine[ui].uiStops > uiWays)
		{
			return false;
		}
		for (uiAt = 0; uiAt < (uint32)psLine[ui].uiNodes + psLine[ui].uiStops; uiAt++)
		{
			if (!IsNumberOf(puiWays[psLine[ui].uiFirst + uiAt], (uiAt < psLine[ui].uiNodes) ? CITY_SECTION_NODES : CITY_SECTION_BUS_STOPS))
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Of an item that a section has.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::IsNumberOf(uint32 uiNumber, uint16 uiSection) { return uiNumber < FindSection(uiSection)->uiItems; }
bool CCityFile::IsNumberOrNone(uint16 uiNumber, uint16 uiSection) { return (uiNumber == CITY_NONE) || IsNumberOf(uiNumber, uiSection); }
bool CCityFile::IsHolderOrNone(uint32 uiHolder) { return (uiHolder == ITEM_NONE) || IsNumberOf(uiHolder, CITY_SECTION_HOLDERS); }


//////////////////////////////////////////////////////////////////////////
//
// Every room is in the city, and a home's are its own or everybody's, with
// none of its own left out.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::AreHomesGood(void)
{
	const SCityRoom*	psRoom;
	const SCityHome*	psHome;
	uint32				uiRooms;
	uint32				uiItems;
	uint32				ui;
	uint16				uiHome;
	uint8				uiRoom;

	uiRooms = FindSection(CITY_SECTION_ROOMS)->uiItems;
	psRoom = GetItems<SCityRoom>(CITY_SECTION_ROOMS);
	for (ui = 0; ui < uiRooms; ui++)
	{
		if (!IsNumberOf(psRoom[ui].uiLot, CITY_SECTION_LOTS) || !IsNumberOrNone(psRoom[ui].uiHome, CITY_SECTION_HOMES) || (psRoom[ui].uiKind >= RK_Max) ||
			(psRoom[ui].uiX + psRoom[ui].uiWidth > GetHeader()->uiWidth) || (psRoom[ui].uiY + psRoom[ui].uiDepth > GetHeader()->uiDepth))
		{
			return false;
		}
	}

	psHome = GetItems<SCityHome>(CITY_SECTION_HOMES, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if (!IsNumberOf(psHome[ui].uiLot, CITY_SECTION_LOTS) || (psHome[ui].uiKind >= HK_Max) || (psHome[ui].uiRooms == 0) || ((uint32)psHome[ui].uiFirstRoom + psHome[ui].uiRooms > uiRooms))
		{
			return false;
		}
		for (uiRoom = 0; uiRoom < psHome[ui].uiRooms; uiRoom++)
		{
			uiHome = psRoom[psHome[ui].uiFirstRoom + uiRoom].uiHome;
			if ((uiHome != ui) && ((uiHome != CITY_NONE) || (uiRoom == 0)))
			{
				return false;
			}
		}
	}
	for (ui = 0; ui < uiRooms; ui++)
	{
		uiHome = psRoom[ui].uiHome;
		if ((uiHome != CITY_NONE) && ((ui < psHome[uiHome].uiFirstRoom) || (ui >= (uint32)psHome[uiHome].uiFirstRoom + psHome[uiHome].uiRooms)))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A household is in the dwelling that says so, and those in it say it's theirs.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::AreHouseholdsGood(void)
{
	const SCityLotHomes*	psLotHomes;
	const SCityDwelling*	psDwelling;
	const SCityHome*		psHome;
	const SHousehold*		psHousehold;
	const SCityPerson*		psPerson;
	uint32					uiDwellings;
	uint32					ui;
	uint32					uiOf;
	uint8					uiMember;

	uiDwellings = FindSection(CITY_SECTION_DWELLINGS)->uiItems;
	psLotHomes = GetItems<SCityLotHomes>(CITY_SECTION_LOT_HOMES);
	if ((FindSection(CITY_SECTION_LOT_HOMES)->uiItems != FindSection(CITY_SECTION_LOTS)->uiItems) || ((uiDwellings > 0) && (FindSection(CITY_SECTION_TIME)->uiItems != 1)))
	{
		return false;
	}
	for (ui = 0; IsNumberOf(ui, CITY_SECTION_LOT_HOMES); ui++)
	{
		if ((uint32)psLotHomes[ui].uiFirstDwelling + psLotHomes[ui].uiDwellings > uiDwellings)
		{
			return false;
		}
	}
	psDwelling = GetItems<SCityDwelling>(CITY_SECTION_DWELLINGS);
	psHome = GetItems<SCityHome>(CITY_SECTION_HOMES);
	for (ui = 0; ui < uiDwellings; ui++)
	{
		if (!IsNumberOf(psDwelling[ui].uiHome, CITY_SECTION_HOMES) || !IsNumberOrNone(psDwelling[ui].sDwelling.uiHousehold, CITY_SECTION_HOUSEHOLDS) ||
			!IsHolderOrNone(psDwelling[ui].sHolders.uiLarder) || !IsHolderOrNone(psDwelling[ui].sHolders.uiBin))
		{
			return false;
		}
	}
	for (ui = 0; IsNumberOf(ui, CITY_SECTION_LOT_HOMES); ui++)
	{
		for (uiOf = 0; uiOf < psLotHomes[ui].uiDwellings; uiOf++)
		{
			if (psHome[psDwelling[psLotHomes[ui].uiFirstDwelling + uiOf].uiHome].uiLot != ui)
			{
				return false;
			}
		}
	}

	psPerson = GetItems<SCityPerson>(CITY_SECTION_PEOPLE);
	for (ui = 0; IsNumberOf(ui, CITY_SECTION_HOUSEHOLDS); ui++)
	{
		psHousehold = &(GetItems<SCityHousehold>(CITY_SECTION_HOUSEHOLDS))[ui].sHousehold;
		if (!IsNumberOf(psHousehold->uiDwelling, CITY_SECTION_DWELLINGS) || (psDwelling[psHousehold->uiDwelling].sDwelling.uiHousehold != ui) || (psHousehold->uiPeople == 0) ||
			!IsNumberOf((uint32)psHousehold->uiFirst + psHousehold->uiPeople - 1, CITY_SECTION_PEOPLE) || !IsHolderOrNone(psHousehold->uiLarder) || !IsHolderOrNone(psHousehold->uiBin))
		{
			return false;
		}
		for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
		{
			if (psPerson[psHousehold->uiFirst + uiMember].sPerson.uiHousehold != ui)
			{
				return false;
			}
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What everyone has, knows and wears are ones there are, and they live where their household does.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::ArePeopleGood(void)
{
	const SCityPerson*	psPerson;
	const SCityTies*	psTies;
	const SCityHousehold*	psHousehold;
	const SCityPost*	psPost;
	uint32				uiPeople;
	uint32				uiItems;
	uint32				ui;
	uint8				uiTie;

	uiPeople = FindSection(CITY_SECTION_PEOPLE)->uiItems;
	psPerson = GetItems<SCityPerson>(CITY_SECTION_PEOPLE);
	psHousehold = GetItems<SCityHousehold>(CITY_SECTION_HOUSEHOLDS);
	for (ui = 0; ui < uiPeople; ui++)
	{
		if (!IsNumberOf(psPerson[ui].sPerson.uiHousehold, CITY_SECTION_HOUSEHOLDS) || (psPerson[ui].sCreature.uiHome != psHousehold[psPerson[ui].sPerson.uiHousehold].sHousehold.uiDwelling) || !IsNumberOrNone(psPerson[ui].sPerson.uiPost, CITY_SECTION_POSTS) || !IsHolderOrNone(psPerson[ui].sPerson.uiWardrobe) ||
			!IsHolderOrNone(psPerson[ui].sPerson.uiWorn) || (psPerson[ui].sCreature.uiAge >= CAG_Num) || !IsWearRight(&psPerson[ui].sWear))
		{
			return false;
		}
	}

	if (FindSection(CITY_SECTION_TIES)->uiItems != uiPeople)
	{
		return false;
	}
	psTies = GetItems<SCityTies>(CITY_SECTION_TIES);
	for (ui = 0; ui < uiPeople; ui++)
	{
		for (uiTie = 0; uiTie < TIES_EACH; uiTie++)
		{
			if (!IsNumberOrNone(psTies[ui].asTies[uiTie].uiWho, CITY_SECTION_PEOPLE))
			{
				return false;
			}
		}
	}
	psPost = GetItems<SCityPost>(CITY_SECTION_POSTS, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if (!IsNumberOrNone(psPost[ui].sPost.uiWho, CITY_SECTION_PEOPLE))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every item is somewhere there is.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFile::AreItemsGood(void)
{
	const SItem*			pasItems;
	uint32					uiWhose;
	uint32					ui;
	uint16					uiItems;
	uint16					uiItem;
	uint8					uiWhere;

	if (!AreRegionBlocksGood(CITY_SECTION_ITEM_INDEX, CITY_SECTION_ITEMS, 0, sizeof(SItem), GetHeader()->uiMostItems))
	{
		return false;
	}
	for (ui = 0; IsNumberOf(ui, CITY_SECTION_ITEM_INDEX); ui++)
	{
		pasItems = GetRegionItems(ui, &uiItems);
		for (uiItem = 0; uiItem < uiItems; uiItem++)
		{
			uiWhere = (uint8)(pasItems[uiItem].uiWhere >> ITEM_WHERE_SHIFT);
			uiWhose = pasItems[uiItem].auiWhere[0] | ((uint32)pasItems[uiItem].auiWhere[1] << 16);
			if ((pasItems[uiItem].uiKind == ITEM_KIND_NONE) || (uiWhere > IW_Carried) || ((uiWhere == IW_Held) && !IsNumberOf(uiWhose, CITY_SECTION_HOLDERS)) ||
				((uiWhere == IW_Carried) && !IsNumberOf(uiWhose, CITY_SECTION_PEOPLE)))
			{
				return false;
			}
		}
	}
	return true;
}

