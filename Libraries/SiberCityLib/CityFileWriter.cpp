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
#include "BaseLib/Logger.h"
#include "BuildingLooks.h"
#include "CityFileSections.h"
#include "CityPeopleRecords.h"
#include "CityTally.h"
#include "CityFileWriter.h"


//A city's file as it's put together: its sections' items one after another, and the table of where they are.
struct SCityFileParts
{
	SCityHeader						sHeader;
	CArrayTemplate<SCitySection>	asSections;
	CArrayTemplate<uint8>			auiItems;		//From after the header and the most sections there can be.
	bool							bFits;			//Every number so far is no more than its field holds.
};


//What the regions have of one sort, each region's from a sector's start.
struct SRegionBlocks
{
	CArrayTemplate<SCityRegionEntry>	asEntries;
	CArrayTemplate<uint8>				auiBytes;
	uint16								uiMost;		//In one region.

	void Init(void) { asEntries.Init(); auiBytes.Init(); uiMost = 0; }
	void Kill(void) { auiBytes.Kill(); asEntries.Kill(); }
};


//////////////////////////////////////////////////////////////////////////
//
// A number for a field of the file.  If it doesn't fit there the city isn't
// written.
//
//////////////////////////////////////////////////////////////////////////
static uint16 Narrow16(SCityFileParts* psParts, size uiNumber)
{
	psParts->bFits = psParts->bFits && (uiNumber <= UINT16_MAX);
	return (uint16)uiNumber;
}


static uint8 Narrow8(SCityFileParts* psParts, size uiNumber)
{
	psParts->bFits = psParts->bFits && (uiNumber <= UINT8_MAX);
	return (uint8)uiNumber;
}


//////////////////////////////////////////////////////////////////////////
//
// Noughts to where the next of so many bytes starts.
//
//////////////////////////////////////////////////////////////////////////
static void PadBytes(CArrayTemplate<uint8>* pauiBytes, size uiMultiple)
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
static void AddBytes(CArrayTemplate<uint8>* pauiDest, const void* pv, size uiBytes)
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
//
//////////////////////////////////////////////////////////////////////////
static void AddSection(SCityFileParts* psParts, uint16 uiSection, const void* pvItems, size uiItems, size uiMultiple)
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
static void AddSection(SCityFileParts* psParts, uint16 uiSection, CArrayTemplate<M>* pasItems, size uiMultiple)
{
	psParts->bFits = psParts->bFits && (GetSectionItemBytes(uiSection) == sizeof(M));
	AddSection(psParts, uiSection, pasItems->GetData(), pasItems->NumElements(), uiMultiple);
}


//////////////////////////////////////////////////////////////////////////
//
// Bytes that are whole sectors, in a section that counts those.
//
//////////////////////////////////////////////////////////////////////////
static void AddSectors(SCityFileParts* psParts, uint16 uiSection, CArrayTemplate<uint8>* pauiBytes)
{
	AddSection(psParts, uiSection, pauiBytes->GetData(), pauiBytes->NumElements() >> CITY_SECTOR_SHIFT, CITY_SECTOR_BYTES);
}


//////////////////////////////////////////////////////////////////////////
//
// The next region's, from a sector's start, whether it has any or not.
// uiCount is how many are in it.
//
//////////////////////////////////////////////////////////////////////////
static void AddRegionBlock(SCityFileParts* psParts, SRegionBlocks* psBlocks, size uiCount, const void* pvItems, size uiBytes)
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
static void AddRegionSections(SCityFileParts* psParts, uint16 uiIndex, uint16 uiSection, SRegionBlocks* psBlocks)
{
	PadBytes(&psBlocks->auiBytes, CITY_SECTOR_BYTES);
	AddSection(psParts, uiIndex, &psBlocks->asEntries, 4);
	AddSectors(psParts, uiSection, &psBlocks->auiBytes);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void PackPictureRow(CBoardPicture* pcPicture, int32 y, CArrayTemplate<uint8>* pauiDest)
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
static bool IsRowClear(CBoardPicture* pcPicture, int32 y)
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
static void PackPicture(SCityFileParts* psParts, CBoardPicture* pcPicture, SCityPictureEntry* psEntry, CArrayTemplate<uint8>* pauiPixels)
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
static uint16 AddClassBlock(SClassBlock* psBlock, CArrayTemplate<SClassBlock>* pasBlocks, CHashMapTemplate<SClassBlock, uint16>* pcBlocks)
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
static void AddPropKinds(SCityFileParts* psParts, CPictureStore* pcStore, CPropTable* pcProps, CArrayTemplate<SClassBlock>* pasBlocks, CHashMapTemplate<SClassBlock, uint16>* pcBlocks, CArrayTemplate<uint8>* pauiPixels)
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
			psKind->auiSizes[uiTurn] = (uint8)(psShape->asSizes[uiTurn].x | (psShape->asSizes[uiTurn].y << PROP_SIZE_DEEP_SHIFT));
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
static void AddPatterns(SCityFileParts* psParts, CCityMaker* pcMaker, CPictureStore* pcStore)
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
	uint8									uiLean;
	uint8									uiEnd;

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
		if (psPattern == NULL)
		{
			gcLogger.Error("WriteCity: a pattern can't be added");
			psParts->bFits = false;
			break;
		}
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

		uiLean = pcMaker->mcPatterns.GetLean((uint16)ui);
		psPattern->uiLean = uiLean;
		uiEnd = (uint8)((uiLean != SLOPE_FLAT) ? uiLean + 1 : SLOPES);
		for (uiSlope = uiLean; uiSlope < uiEnd; uiSlope++)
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
static void AddRegions(SCityFileParts* psParts, CCityGrid* pcGrid)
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
		uiLargest = (size)Greater((int32)uiLargest, (int32)GetRegionBytes(psRegion->asRuns.NumElements()));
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
static void AddProps(SCityFileParts* psParts, CCityGrid* pcGrid)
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
static void AddRecords(SCityFileParts* psParts, CCityMaker* pcMaker, CCityPeopleRecords* pcPeople)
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
	AddSection(psParts, CITY_SECTION_PARKING, pcMaker->mcGrid.GetParking(), CITY_SECTOR_BYTES);
}


//////////////////////////////////////////////////////////////////////////
//
// Who lives there and what's theirs, by behaviour's numbers.
//
//////////////////////////////////////////////////////////////////////////
static void AddPeople(SCityFileParts* psParts, CCityPeopleRecords* pcPeople)
{
	AddSection(psParts, CITY_SECTION_TIME, &pcPeople->masTime, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_LOT_HOMES, &pcPeople->masLotHomes, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_DWELLINGS, &pcPeople->masDwellings, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_HOUSEHOLDS, &pcPeople->masHouseholds, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_PEOPLE, &pcPeople->masPeople, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_TIES, &pcPeople->masTies, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_POSTS, &pcPeople->masPosts, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_VEHICLES, &pcPeople->masVehicles, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_CODES, &pcPeople->mauiCodes, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_TOLD, &pcPeople->masTold, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_OWNERS, &pcPeople->masOwners, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_CORPORATIONS, &pcPeople->masCorporations, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_PLACE_BOOKS, &pcPeople->masPlaceBooks, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_BOOKS, &pcPeople->masBooks, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_PURSE, &pcPeople->masPurse, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_POCKETS, &pcPeople->mauiPockets, CITY_SECTOR_BYTES);
	AddSection(psParts, CITY_SECTION_HOLDERS, &pcPeople->masHolders, CITY_SECTOR_BYTES);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddItems(SCityFileParts* psParts, CCityPeopleRecords* pcPeople)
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
static void MakeHeader(SCityFileParts* psParts, CCityMaker* pcMaker)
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
	uint8				auiFirst[CITY_HEADER_SECTORS * CITY_SECTOR_BYTES];
	bool				bResult;

	sParts.asSections.Init();
	sParts.auiItems.Init();
	sParts.bFits = true;
	MakeHeader(&sParts, pcMaker);
	if (pcPeople != NULL)
	{
		TallyCity(pcMaker, pcPeople);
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
