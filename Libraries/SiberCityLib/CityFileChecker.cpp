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
#include "BuildingLooks.h"
#include "CityFileSections.h"
#include "FineKind.h"
#include "Guide.h"
#include "CityFileChecker.h"
#include "CityTraffic.h"
#include "DoorCodes.h"
#include "OwnedVehicles.h"


static_assert(CITY_NONE == BEHAVIOUR_NONE, "CCityFileChecker::IsNumberOrNone is asked about both.");


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityFileChecker::Init(CCityFile* pcFile) { mpcFile = pcFile; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CCityFileChecker::IsGood(void)
{
	const SCityHeader*	psHeader;

	psHeader = mpcFile->GetHeader();
	if ((psHeader->uiMagic != CITY_FILE_MAGIC) || (psHeader->uiVersion != CITY_FILE_VERSION) || (psHeader->uiFileBytes != mpcFile->GetBytes()->NumElements()) ||
		(psHeader->uiSections > CITY_SECTIONS_MOST) || (psHeader->uiWidth != psHeader->uiRegionsAcross * REGION_SIZE) || (psHeader->uiDepth != psHeader->uiRegionsDown * REGION_SIZE))
	{
		return false;
	}
	return AreSectionsGood() && ArePicturesGood() && AreRegionsGood() && ArePropsGood() && AreRecordsGood() && AreBusesGood() && AreHomesGood() && AreHouseholdsGood() && ArePeopleGood() && AreItemsGood();
}


//////////////////////////////////////////////////////////////////////////
//
// Each is inside the file, and those every city has are there with items
// of the size this program knows.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFileChecker::AreSectionsGood(void)
{
	const SCitySection*	psSection;
	size				ui;

	psSection = (const SCitySection*)mpcFile->GetBytes()->Get(sizeof(SCityHeader));
	for (ui = 0; ui < mpcFile->GetHeader()->uiSections; ui++)
	{
		if ((psSection[ui].uiOffset % CITY_ITEMS_ALIGNED != 0) || (psSection[ui].uiOffset > mpcFile->GetBytes()->NumElements()) || ((uint64)psSection[ui].uiItemBytes * psSection[ui].uiItems > mpcFile->GetBytes()->NumElements() - psSection[ui].uiOffset))
		{
			return false;
		}
	}
	for (ui = 0; ui < NumSectionKinds(); ui++)
	{
		psSection = mpcFile->FindSection(GetSectionKind(ui));
		if ((psSection == NULL) || (psSection->uiItemBytes != GetSectionItemBytes(GetSectionKind(ui))))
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
bool CCityFileChecker::ArePixelsGood(uint32 uiOffset, uint16 uiBytes, int32 iRows, int32 iWidth)
{
	const uint8*	puiPacked;
	uint32			uiPixels;
	int32			iAt;
	int32			iSpans;
	int32			iWide;

	uiPixels = mpcFile->FindSection(CITY_SECTION_PIXELS)->uiItems;
	if ((uiOffset > uiPixels) || (uiBytes > uiPixels - uiOffset))
	{
		return false;
	}
	puiPacked = mpcFile->GetItems<uint8>(CITY_SECTION_PIXELS) + uiOffset;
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
bool CCityFileChecker::ArePicturesGood(void)
{
	const SCityPattern*			psPattern;
	const SCityPictureEntry*	psPicture;
	uint32						uiPictures;
	uint32						uiItems;
	uint32						ui;

	uiPictures = mpcFile->FindSection(CITY_SECTION_PICTURES)->uiItems;
	psPattern = mpcFile->GetItems<SCityPattern>(CITY_SECTION_PATTERNS, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if (((uint32)psPattern[ui].uiFirstPicture + psPattern[ui].uiPictures > uiPictures) || (psPattern[ui].uiOnlyClass >= FC_Max) ||
			((psPattern[ui].uiClassBlock != CITY_CLASS_BLOCK_NONE) && (psPattern[ui].uiClassBlock >= mpcFile->FindSection(CITY_SECTION_CLASS_BLOCKS)->uiItems)))
		{
			return false;
		}
	}

	psPicture = mpcFile->GetItems<SCityPictureEntry>(CITY_SECTION_PICTURES);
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
bool CCityFileChecker::AreRegionBlocksGood(uint16 uiIndex, uint16 uiSection, size uiBytesBefore, size uiItemBytes, uint16 uiMost)
{
	const SCityRegionEntry*	psEntry;
	uint64					uiBytes;
	uint32					uiRegions;
	uint32					ui;

	psEntry = mpcFile->GetItems<SCityRegionEntry>(uiIndex, &uiRegions);
	if (uiRegions != (uint32)mpcFile->GetHeader()->uiRegionsAcross * mpcFile->GetHeader()->uiRegionsDown)
	{
		return false;
	}
	uiBytes = (uint64)mpcFile->FindSection(uiSection)->uiItems << CITY_SECTOR_SHIFT;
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
bool CCityFileChecker::AreRegionsGood(void)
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

	psEntry = mpcFile->GetItems<SCityRegionEntry>(CITY_SECTION_REGION_INDEX, &uiRegions);
	uiPatterns = mpcFile->FindSection(CITY_SECTION_PATTERNS)->uiItems;
	for (ui = 0; ui < uiRegions; ui++)
	{
		pasColumns = mpcFile->GetRegionColumns(ui)->asColumns;
		pasRuns = mpcFile->GetRegionRuns(ui);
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
			if ((uiLevels > mpcFile->GetHeader()->uiLevels) || (GetGroundLevel(&pasColumns[uiItem]) > (int32)uiLevels))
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
bool CCityFileChecker::ArePropsGood(void)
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

	uiKinds = mpcFile->FindSection(CITY_SECTION_PROP_KINDS)->uiItems;
	uiPictures = mpcFile->FindSection(CITY_SECTION_PROP_PICTURES)->uiItems;
	uiBlocks = mpcFile->FindSection(CITY_SECTION_CLASS_BLOCKS)->uiItems;
	psKind = mpcFile->GetItems<SCityPropKind>(CITY_SECTION_PROP_KINDS);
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
	psPicture = mpcFile->GetItems<SCityPropPicture>(CITY_SECTION_PROP_PICTURES);
	for (ui = 0; ui < uiPictures; ui++)
	{
		if (!ArePixelsGood(psPicture[ui].uiOffset, psPicture[ui].uiBytes, psPicture[ui].uiHeight, psPicture[ui].uiWidth))
		{
			return false;
		}
	}

	if (!AreRegionBlocksGood(CITY_SECTION_PROP_INDEX, CITY_SECTION_PROPS, 0, sizeof(SCityProp), mpcFile->GetHeader()->uiMostProps))
	{
		return false;
	}
	for (ui = 0; IsNumberOf(ui, CITY_SECTION_PROP_INDEX); ui++)
	{
		pasProps = mpcFile->GetRegionProps(ui, &uiProps);
		for (uiProp = 0; uiProp < uiProps; uiProp++)
		{
			if ((pasProps[uiProp].uiProp >= uiKinds) || ((uiProp > 0) && (pasProps[uiProp].uiColumn < pasProps[uiProp - 1].uiColumn)) ||
				(pasProps[uiProp].uiLevel >= mpcFile->GetHeader()->uiLevels + CITY_LEVELS_OVER))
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
bool CCityFileChecker::AreRecordsGood(void)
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

	psHeader = mpcFile->GetHeader();
	uiLots = mpcFile->FindSection(CITY_SECTION_LOTS)->uiItems;
	uiNumbers = mpcFile->FindSection(CITY_SECTION_LOT_NUMBERS)->uiItems;
	uiNodes = mpcFile->FindSection(CITY_SECTION_NODES)->uiItems;
	uiEdges = mpcFile->FindSection(CITY_SECTION_EDGES)->uiItems;
	uiRegions = (uint32)psHeader->uiRegionsAcross * psHeader->uiRegionsDown;
	if ((mpcFile->FindSection(CITY_SECTION_REGION_LOTS)->uiItems != uiRegions + 1) || (mpcFile->FindSection(CITY_SECTION_LAYERS)->uiItems != (uint32)CITY_LAYERS * GetLayerSectors(psHeader->uiWidth, psHeader->uiDepth)))
	{
		return false;
	}

	psLot = mpcFile->GetItems<SCityLot>(CITY_SECTION_LOTS);
	for (ui = 0; ui < uiLots; ui++)
	{
		if ((psLot[ui].uiX + psLot[ui].uiWidth > psHeader->uiWidth) || (psLot[ui].uiY + psLot[ui].uiDepth > psHeader->uiDepth) || (psLot[ui].uiUse >= LU_Max) || (psLot[ui].uiFront >= CS_Max) ||
			((uint16)(psLot[ui].uiDoorX + 1) > psHeader->uiWidth + 1) || ((uint16)(psLot[ui].uiDoorY + 1) > psHeader->uiDepth + 1) ||		//A lot at the city's edge may face out of it.
			((psLot[ui].uiEdge != CITY_NONE) && (psLot[ui].uiEdge >= uiEdges)))
		{
			return false;
		}
	}

	puiFirsts = mpcFile->GetItems<uint16>(CITY_SECTION_REGION_LOTS);
	for (ui = 0; ui < uiRegions; ui++)
	{
		if ((puiFirsts[ui] > puiFirsts[ui + 1]) || (puiFirsts[ui + 1] > uiNumbers))
		{
			return false;
		}
	}
	puiNumbers = mpcFile->GetItems<uint16>(CITY_SECTION_LOT_NUMBERS);
	for (ui = 0; ui < uiNumbers; ui++)
	{
		if (puiNumbers[ui] >= uiLots)
		{
			return false;
		}
	}

	psNode = mpcFile->GetItems<SCityNode>(CITY_SECTION_NODES);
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
	psEdge = mpcFile->GetItems<SCityEdge>(CITY_SECTION_EDGES);
	for (ui = 0; ui < uiEdges; ui++)
	{
		if ((psEdge[ui].uiFrom >= uiNodes) || (psEdge[ui].uiTo >= uiNodes) || (psEdge[ui].uiKind > CG_Alley) || ((psEdge[ui].uiSide != CS_South) && (psEdge[ui].uiSide != CS_East)))
		{
			return false;
		}
	}

	psLine = mpcFile->GetItems<SCityLine>(CITY_SECTION_LINES, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if ((psLine[ui].uiX + psLine[ui].uiWidth > psHeader->uiWidth) || (psLine[ui].uiY + psLine[ui].uiDepth > psHeader->uiDepth) || (psLine[ui].uiKind >= LK_Max))
		{
			return false;
		}
	}
	psStation = mpcFile->GetItems<SCityStation>(CITY_SECTION_STATIONS, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if ((psStation[ui].uiX + psStation[ui].uiWidth > psHeader->uiWidth) || (psStation[ui].uiY + psStation[ui].uiDepth > psHeader->uiDepth) || (psStation[ui].uiLine >= mpcFile->FindSection(CITY_SECTION_LINES)->uiItems))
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
bool CCityFileChecker::AreBusesGood(void)
{
	const SCityBusStop*	psStop;
	const SCityBusLine*	psLine;
	const uint16*		puiWays;
	uint32				uiWays;
	uint32				uiItems;
	uint32				ui;
	uint32				uiAt;

	psStop = mpcFile->GetItems<SCityBusStop>(CITY_SECTION_BUS_STOPS, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if ((psStop[ui].uiX >= mpcFile->GetHeader()->uiWidth) || (psStop[ui].uiY >= mpcFile->GetHeader()->uiDepth) || (psStop[ui].uiSide >= CS_Max))
		{
			return false;
		}
	}
	psLine = mpcFile->GetItems<SCityBusLine>(CITY_SECTION_BUS_LINES);
	puiWays = mpcFile->GetItems<uint16>(CITY_SECTION_BUS_WAYS);
	uiWays = mpcFile->FindSection(CITY_SECTION_BUS_WAYS)->uiItems;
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
// Of an item that a section has.  Nobody and nothing are the same number in a city's records as in its people's.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFileChecker::IsNumberOf(uint32 uiNumber, uint16 uiSection) { return uiNumber < mpcFile->FindSection(uiSection)->uiItems; }
bool CCityFileChecker::IsNumberOrNone(uint16 uiNumber, uint16 uiSection) { return (uiNumber == CITY_NONE) || IsNumberOf(uiNumber, uiSection); }
bool CCityFileChecker::IsHolderOrNone(uint32 uiHolder) { return (uiHolder == ITEM_NONE) || IsNumberOf(uiHolder, CITY_SECTION_HOLDERS); }


//////////////////////////////////////////////////////////////////////////
//
// Every room is in the city, and a home's are its own or everybody's, with
// none of its own left out.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFileChecker::AreHomesGood(void)
{
	const SCityRoom*	psRoom;
	const SCityHome*	psHome;
	uint32				uiRooms;
	uint32				uiItems;
	uint32				ui;
	uint16				uiHome;
	uint8				uiRoom;

	uiRooms = mpcFile->FindSection(CITY_SECTION_ROOMS)->uiItems;
	psRoom = mpcFile->GetItems<SCityRoom>(CITY_SECTION_ROOMS);
	for (ui = 0; ui < uiRooms; ui++)
	{
		if (!IsNumberOf(psRoom[ui].uiLot, CITY_SECTION_LOTS) || !IsNumberOrNone(psRoom[ui].uiHome, CITY_SECTION_HOMES) || (psRoom[ui].uiKind >= RK_Max) ||
			(psRoom[ui].uiX + psRoom[ui].uiWidth > mpcFile->GetHeader()->uiWidth) || (psRoom[ui].uiY + psRoom[ui].uiDepth > mpcFile->GetHeader()->uiDepth))
		{
			return false;
		}
	}

	psHome = mpcFile->GetItems<SCityHome>(CITY_SECTION_HOMES, &uiItems);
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
bool CCityFileChecker::AreHouseholdsGood(void)
{
	const SCityLotHomes*	psLotHomes;
	const SCityDwelling*	psDwelling;
	const SCityHome*		psHome;
	const SHousehold*		psHousehold;
	const SCityPerson*		psPerson;
	uint32					uiDwellings;
	uint32					ui;
	uint32					uiOf;
	uint16					uiWho;
	uint8					uiMember;

	uiDwellings = mpcFile->FindSection(CITY_SECTION_DWELLINGS)->uiItems;
	psLotHomes = mpcFile->GetItems<SCityLotHomes>(CITY_SECTION_LOT_HOMES);
	if ((mpcFile->FindSection(CITY_SECTION_LOT_HOMES)->uiItems != mpcFile->FindSection(CITY_SECTION_LOTS)->uiItems) || ((uiDwellings > 0) && (mpcFile->FindSection(CITY_SECTION_TIME)->uiItems != 1)))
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
	psDwelling = mpcFile->GetItems<SCityDwelling>(CITY_SECTION_DWELLINGS);
	psHome = mpcFile->GetItems<SCityHome>(CITY_SECTION_HOMES);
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

	psPerson = mpcFile->GetItems<SCityPerson>(CITY_SECTION_PEOPLE);
	for (ui = 0; IsNumberOf(ui, CITY_SECTION_HOUSEHOLDS); ui++)
	{
		psHousehold = &(mpcFile->GetItems<SCityHousehold>(CITY_SECTION_HOUSEHOLDS))[ui].sHousehold;
		if ((psHousehold->uiDwelling == BEHAVIOUR_NONE) && (psHousehold->uiPeople == 0))
		{
			continue;	//There isn't one of this number any more.
		}
		if (((psHousehold->uiDwelling != BEHAVIOUR_NONE) && (!IsNumberOf(psHousehold->uiDwelling, CITY_SECTION_DWELLINGS) || (psDwelling[psHousehold->uiDwelling].sDwelling.uiHousehold != ui))) || (psHousehold->uiPeople == 0) ||		//Visitors have none.
			!IsHolderOrNone(psHousehold->uiLarder) || !IsHolderOrNone(psHousehold->uiBin) || !IsHolderOrNone(psHousehold->uiThings) || !IsHolderOrNone(psHousehold->uiPledged))
		{
			return false;
		}
		uiWho = psHousehold->uiFirst;
		for (uiMember = 0; uiMember < psHousehold->uiPeople; uiMember++)
		{
			if (!IsNumberOf(uiWho, CITY_SECTION_PEOPLE) || (psPerson[uiWho].sPerson.uiHousehold != ui))
			{
				return false;
			}
			uiWho = psPerson[uiWho].uiNext;
		}
		if (uiWho != BEHAVIOUR_NONE)
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever's of no household has died or left, and nobody has their number yet.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFileChecker::IsHomeRight(const SCityPerson* psPerson)
{
	if (psPerson->sPerson.uiHousehold == BEHAVIOUR_NONE)
	{
		return psPerson->sCreature.uiLife >= CLF_Hurt;
	}
	return IsNumberOf(psPerson->sPerson.uiHousehold, CITY_SECTION_HOUSEHOLDS) && (psPerson->sCreature.uiHome == (mpcFile->GetItems<SCityHousehold>(CITY_SECTION_HOUSEHOLDS))[psPerson->sPerson.uiHousehold].sHousehold.uiDwelling);
}


//////////////////////////////////////////////////////////////////////////
//
// What everyone has, knows and wears are ones there are, and they live where their household does.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFileChecker::ArePeopleGood(void)
{
	const SCityPerson*	psPerson;
	const SCityTies*	psTies;
	const SCityPost*	psPost;
	uint32				uiPeople;
	uint32				uiItems;
	uint32				ui;
	uint8				uiTie;

	uiPeople = mpcFile->FindSection(CITY_SECTION_PEOPLE)->uiItems;
	psPerson = mpcFile->GetItems<SCityPerson>(CITY_SECTION_PEOPLE);
	for (ui = 0; ui < uiPeople; ui++)
	{
		if (!IsHomeRight(&psPerson[ui]) || !IsNumberOrNone(psPerson[ui].sPerson.uiPost, CITY_SECTION_POSTS) || !IsHolderOrNone(psPerson[ui].sPerson.uiWardrobe) ||
			!IsHolderOrNone(psPerson[ui].sPerson.uiWorn) || (psPerson[ui].sCreature.uiAge >= CAG_Num) || !IsWearRight(&psPerson[ui].sWear))
		{
			return false;
		}
	}

	if (mpcFile->FindSection(CITY_SECTION_TIES)->uiItems != uiPeople)
	{
		return false;
	}
	psTies = mpcFile->GetItems<SCityTies>(CITY_SECTION_TIES);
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
	psPost = mpcFile->GetItems<SCityPost>(CITY_SECTION_POSTS, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if (!IsNumberOrNone(psPost[ui].sPost.uiWho, CITY_SECTION_PEOPLE))
		{
			return false;
		}
	}
	return AreVehiclesGood() && AreCodesGood() && AreOwnersGood() && IsCashGood();
}


//////////////////////////////////////////////////////////////////////////
//
// Every place to park is in the city, and every vehicle stands in one and belongs to somebody there is.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFileChecker::AreVehiclesGood(void)
{
	const SParkingPlace*	psPlace;
	const SOwnedVehicle*	psVehicle;
	uint32					uiItems;
	uint32					ui;

	psPlace = mpcFile->GetItems<SParkingPlace>(CITY_SECTION_PARKING, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if ((psPlace[ui].uiFacing >= CS_Max) || (psPlace[ui].uiAside >= PATTERN_SIZE) || (psPlace[ui].uiX >= mpcFile->GetHeader()->uiWidth) || (psPlace[ui].uiY >= mpcFile->GetHeader()->uiDepth))
		{
			return false;
		}
	}
	psVehicle = mpcFile->GetItems<SOwnedVehicle>(CITY_SECTION_VEHICLES, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if ((psVehicle[ui].uiKind >= VK_Max) || !IsNumberOf(psVehicle[ui].uiPlace, CITY_SECTION_PARKING))
		{
			return false;
		}
		if (((psVehicle[ui].uiOwnerKind == VO_Household) && !IsNumberOf(psVehicle[ui].uiOwner, CITY_SECTION_HOUSEHOLDS)) || (((psVehicle[ui].uiOwnerKind == VO_Work) || (psVehicle[ui].uiOwnerKind == VO_Dealer)) && !IsNumberOf(psVehicle[ui].uiOwner, CITY_SECTION_HOMES)) || (psVehicle[ui].uiOwnerKind > VO_Dealer) || ((psVehicle[ui].uiOwnerKind == VO_City) && !IsNumberOrNone(psVehicle[ui].uiOwner, CITY_SECTION_HOMES)) ||
			!IsNumberOrNone(psVehicle[ui].auiPosts[0], CITY_SECTION_POSTS) || !IsNumberOrNone(psVehicle[ui].auiPosts[1], CITY_SECTION_POSTS) ||
			!IsNumberOrNone(psVehicle[ui].uiOwnPlace, CITY_SECTION_PARKING) || !IsNumberOrNone(psVehicle[ui].uiLentTo, CITY_SECTION_HOUSEHOLDS))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each home has a code that can be typed or none, and whoever's been told one is there.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFileChecker::AreCodesGood(void)
{
	const uint16*		puiCode;
	const SToldCode*	psTold;
	uint32				uiItems;
	uint32				ui;

	puiCode = mpcFile->GetItems<uint16>(CITY_SECTION_CODES, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if ((puiCode[ui] > DOOR_CODES) || !IsNumberOf(ui, CITY_SECTION_HOMES))
		{
			return false;
		}
	}
	psTold = mpcFile->GetItems<SToldCode>(CITY_SECTION_TOLD, &uiItems);
	for (ui = 0; ui < uiItems; ui++)
	{
		if (!IsNumberOf(psTold[ui].uiWho, CITY_SECTION_PEOPLE) || !IsNumberOf(psTold[ui].uiUnit, CITY_SECTION_HOMES))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every home, lot and stall has an owner there is, and so has every corporation, which has a book too.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFileChecker::AreOwnersGood(void)
{
	const SOwner*		psOwner;
	const SCorporation*	psCorporation;
	uint32				uiItems;
	uint32				uiPlaces;
	uint32				ui;

	psOwner = mpcFile->GetItems<SOwner>(CITY_SECTION_OWNERS, &uiItems);
	uiPlaces = mpcFile->FindSection(CITY_SECTION_HOMES)->uiItems + mpcFile->FindSection(CITY_SECTION_LOTS)->uiItems;
	if ((uiItems < uiPlaces) && ((uiItems != 0) || (mpcFile->FindSection(CITY_SECTION_PEOPLE)->uiItems != 0)))
	{
		return false;
	}
	for (ui = 0; ui < uiItems; ui++)
	{
		if ((psOwner[ui].uiKind >= OW_Max) ||
			((psOwner[ui].uiKind == OW_Person) && !IsNumberOf(psOwner[ui].uiWhich, CITY_SECTION_PEOPLE)) ||
			((psOwner[ui].uiKind == OW_Household) && !IsNumberOf(psOwner[ui].uiWhich, CITY_SECTION_HOUSEHOLDS)) ||
			((psOwner[ui].uiKind == OW_Home) && !IsNumberOf(psOwner[ui].uiWhich, CITY_SECTION_HOMES)) ||
			((psOwner[ui].uiKind == OW_Corporation) && !IsNumberOf(psOwner[ui].uiWhich, CITY_SECTION_CORPORATIONS)))
		{
			return false;
		}
	}
	psCorporation = mpcFile->GetItems<SCorporation>(CITY_SECTION_CORPORATIONS, &uiItems);
	if (mpcFile->FindSection(CITY_SECTION_BOOKS)->uiItems != uiItems)
	{
		return false;
	}
	for (ui = 0; ui < uiItems; ui++)
	{
		if (!IsNumberOf(psCorporation[ui].uiOwner, CITY_SECTION_PEOPLE))
		{
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// No household has more cash at home and in its pockets than it has money.  Those in it have been looked at by now.
//
//////////////////////////////////////////////////////////////////////////
bool CCityFileChecker::IsCashGood(void)
{
	const SCityHousehold*	psHousehold;
	const SCityPerson*		psPerson;
	const uint16*			puiPocket;
	uint32					uiItems;
	uint32					ui;
	uint16					uiWho;
	int32					iCash;

	puiPocket = mpcFile->GetItems<uint16>(CITY_SECTION_POCKETS, &uiItems);
	if (uiItems != mpcFile->FindSection(CITY_SECTION_PEOPLE)->uiItems)
	{
		return false;
	}
	psPerson = mpcFile->GetItems<SCityPerson>(CITY_SECTION_PEOPLE);
	psHousehold = mpcFile->GetItems<SCityHousehold>(CITY_SECTION_HOUSEHOLDS);
	for (ui = 0; IsNumberOf(ui, CITY_SECTION_HOUSEHOLDS); ui++)
	{
		if (psHousehold[ui].sHousehold.uiPeople == 0)
		{
			continue;
		}
		iCash = psHousehold[ui].sHousehold.uiAtHome;
		for (uiWho = psHousehold[ui].sHousehold.uiFirst; uiWho != BEHAVIOUR_NONE; uiWho = psPerson[uiWho].uiNext)
		{
			iCash += puiPocket[uiWho];
		}
		if (iCash > psHousehold[ui].sHousehold.iMoney)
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
bool CCityFileChecker::AreItemsGood(void)
{
	const SItem*			pasItems;
	uint32					uiWhose;
	uint32					ui;
	uint16					uiItems;
	uint16					uiItem;
	uint8					uiWhere;

	if (!AreRegionBlocksGood(CITY_SECTION_ITEM_INDEX, CITY_SECTION_ITEMS, 0, sizeof(SItem), mpcFile->GetHeader()->uiMostItems))
	{
		return false;
	}
	for (ui = 0; IsNumberOf(ui, CITY_SECTION_ITEM_INDEX); ui++)
	{
		pasItems = mpcFile->GetRegionItems(ui, &uiItems);
		for (uiItem = 0; uiItem < uiItems; uiItem++)
		{
			uiWhere = (uint8)(pasItems[uiItem].uiWhere >> ITEM_WHERE_SHIFT);
			uiWhose = pasItems[uiItem].auiWhere[0] | ((uint32)pasItems[uiItem].auiWhere[1] << 16);
			if ((pasItems[uiItem].uiKind == ITEM_KIND_NONE) || (uiWhere > IW_Carried) || ((uiWhere == IW_Held) && !IsNumberOf(uiWhose, CITY_SECTION_HOLDERS)) ||
				((uiWhere == IW_Carried) && !IsNumberOf(uiWhose, CITY_SECTION_PEOPLE)) ||
				((pasItems[uiItem].uiOwner != ITEM_NO_OWNER) && !IsNumberOf(pasItems[uiItem].uiOwner, CITY_SECTION_PEOPLE)))
			{
				return false;
			}
		}
	}
	return true;
}
