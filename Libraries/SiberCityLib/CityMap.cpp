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
#include "StandardLib/Objects.h"
#include "CityMap.h"
#include "TableRows.h"
#include "LinePlanner.h"


struct SMapColour
{
	uint8	uiRed;
	uint8	uiGreen;
	uint8	uiBlue;
};


static const SMapColour	gasGroundColours[] =
{
	{96,	96,		104},	//Arterial.
	{72,	72,		80},	//Street.
	{52,	50,		54},	//Alley.
	{132,	132,	136},	//Pavement.
};
static_assert(NUM_ROWS(gasGroundColours) == CG_Lot, "A row for each ground but a lot's.");


static const char* const	gaszGroundNames[] =
{
	"main road",
	"street",
	"alley",
	"pavement",
};
static_assert(NUM_ROWS(gaszGroundNames) == CG_Lot, "A name for each ground but a lot's.");


static const SMapColour	gasDistrictColours[] =
{
	{64,	100,	244},	//Dense commerce, and both are blue.
	{112,	176,	250},	//Light commerce.
	{44,	184,	84},	//Dense housing, and both are green.
	{152,	220,	116},	//Light housing.
	{236,	216,	112},	//Light industry, and both are yellow.
	{236,	172,	20},	//Industry.
};
static_assert(NUM_ROWS(gasDistrictColours) == CD_Max, "A row for each district.");


static const SMapColour	gasLineColours[] =
{
	{0,		0,		0},
	{44,	132,	164},	//Canal.
	{226,	122,	84},	//Railway, as its trains' stripe.
	{206,	200,	176},	//Motorway.
};
static_assert(NUM_ROWS(gasLineColours) == LK_Max, "A row for each kind of line.");


static const SMapColour	gsStationColour =	{72,	244,	228};


const char* const	gaszMapColourNames[CMC_Max] =
{
	"Districts",
	"Uses",
	"Traffic",
	"Pollution",
	"Crime",
	"Land value",
};


#define LAYER_LEAST_PERCENT	12		//How bright a layer is where there's none of it.


//How much of a layer's most each of its key's colours is.
static const struct
{
	int32		iAmount;
	const char*	szName;
}
gasLayerKeys[] =
{
	{0,		"none"},
	{85,	"a little"},
	{170,	"a lot"},
	{255,	"the most"},
};


//At its most, and which of the file's layers it is.
static const struct
{
	SMapColour	sColour;
	uint8		uiLayer;
}
gasLayerColours[] =
{
	{{255,	176,	64},	CITY_LAYER_TRAFFIC},
	{{176,	220,	72},	CITY_LAYER_POLLUTION},
	{{255,	72,		64},	CITY_LAYER_CRIME},
	{{88,	232,	236},	CITY_LAYER_LAND_VALUE},
};


//As the districts are: business is blue, homes are green and industry's yellow.  What's the city's own is none of those, as
//it's seen among the districts too.
static const SMapColour	gasUseColours[] =
{
	{92,	84,		72},	//Vacant.
	{44,	112,	72},	//Park.
	{120,	120,	132},	//Car park.
	{64,	100,	244},	//Offices.
	{84,	208,	240},	//Data hall.
	{152,	132,	248},	//Hotel.
	{112,	176,	250},	//Shops.
	{72,	204,	96},	//Apartments.
	{240,	164,	208},	//School.
	{244,	244,	244},	//Clinic.
	{232,	56,	212},	//Police.
	{236,	172,	20},	//Factory.
	{188,	156,	72},	//Warehouse.
	{255,	56,	44},	//Power station.
	{176,	168,	148},	//Yard.
	{40,	120,	150},	//Canal.
	{176,	176,	200},	//Railway arch.
	{150,	142,	130},	//Under the motorway.
	{196,	186,	174},	//Slip road.
};
static_assert(NUM_ROWS(gasUseColours) == LU_Max, "A row for each use.");


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 ScaleMapColour(const SMapColour* psColour, int32 iPercent)
{
	int32	iRed;
	int32	iGreen;
	int32	iBlue;

	iRed = Lesser(psColour->uiRed * iPercent / 100, 255);
	iGreen = Lesser(psColour->uiGreen * iPercent / 100, 255);
	iBlue = Lesser(psColour->uiBlue * iPercent / 100, 255);
	return Set32BitColour((uint32)iRed, (uint32)iGreen, (uint32)iBlue, (uint32)255);
}


//////////////////////////////////////////////////////////////////////////
//
// The highest of the lines that's there, over what it crosses.  The strips
// have lanes and slip roads at their sides, which aren't the line, and the
// canal's basin is outside its strip.
//
//////////////////////////////////////////////////////////////////////////
ELineKind GetMapLine(CCityLayout* pcLayout, int32 x, int32 y)
{
	SLayoutLine*	psLine;
	SLayoutCell*	psCell;
	ELineKind		eLine;
	int32			iAcross;
	int32			iSide;
	size			ui;

	psCell = pcLayout->GetCell(x, y);
	eLine = ((psCell->uiLot != CITY_NONE) && (pcLayout->GetLots()->Get(psCell->uiLot)->eUse == LU_Canal)) ? LK_Canal : LK_None;
	for (ui = 0; ui < pcLayout->GetLines()->NumElements(); ui++)
	{
		psLine = pcLayout->GetLines()->Get(ui);
		if ((psLine->eKind == LK_Canal) || (psLine->eKind <= eLine) || (x < psLine->cRect.GetLeft()) || (x >= psLine->cRect.GetRight()) || (y < psLine->cRect.GetTop()) || (y >= psLine->cRect.GetBottom()))
		{
			continue;
		}
		iAcross = GetAcross(&psLine->cRect, psLine->bAlongX, x, y);
		iSide = LINE_LANE_WIDTH + ((psLine->eKind == LK_Motorway) ? SLIP_WIDTH : 0);
		if ((iAcross >= iSide) && (iAcross < gasLineKinds[psLine->eKind].iWidth - iSide))
		{
			eLine = psLine->eKind;
		}
	}
	return eLine;
}


//////////////////////////////////////////////////////////////////////////
//
// How bright so much of a layer is, of the most there can be.
//
//////////////////////////////////////////////////////////////////////////
static int32 GetLayerPercent(int32 iAmount)
{
	return LAYER_LEAST_PERCENT + iAmount * (100 - LAYER_LEAST_PERCENT) / 255;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a lot is somewhere to be found on the map, whatever's round it.
//
//////////////////////////////////////////////////////////////////////////
static bool IsLandmark(ELotUse eUse)
{
	return (eUse == LU_School) || (eUse == LU_Clinic) || (eUse == LU_Police) || (eUse == LU_PowerStation);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsInStation(CCityLayout* pcLayout, int32 x, int32 y)
{
	CInt32Rect*	pcRect;
	size		ui;

	for (ui = 0; ui < pcLayout->GetStations()->NumElements(); ui++)
	{
		pcRect = &pcLayout->GetStations()->Get(ui)->cRect;
		if ((x >= pcRect->GetLeft()) && (x < pcRect->GetRight()) && (y >= pcRect->GetTop()) && (y < pcRect->GetBottom()))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What colour a game cell of the map is, before it's made brighter or darker, and which line it's of.  A station's the
// railway's.
//
//////////////////////////////////////////////////////////////////////////
static const SMapColour* FindMapColour(CCityLayout* pcLayout, int32 x, int32 y, ECityMapColours eColours, ELineKind* peLine)
{
	SLayoutCell*	psCell;
	SLayoutLot*		psLot;

	if (IsInStation(pcLayout, x, y))
	{
		*peLine = LK_Railway;
		return &gsStationColour;
	}
	*peLine = GetMapLine(pcLayout, x, y);
	if (*peLine != LK_None)
	{
		return &gasLineColours[*peLine];
	}
	psCell = pcLayout->GetCell(x, y);
	if (psCell->uiGround != CG_Lot)
	{
		return &gasGroundColours[psCell->uiGround];
	}
	if (psCell->uiLot == CITY_NONE)
	{
		return &gasUseColours[LU_Vacant];
	}
	psLot = pcLayout->GetLots()->Get(psCell->uiLot);
	if ((eColours == CMC_District) && (psLot->uiDistrict != CITY_NONE) && (psLot->eUse != LU_Yard) && !IsLandmark(psLot->eUse))
	{
		return &gasDistrictColours[pcLayout->GetDistricts()->Get(psLot->uiDistrict)->eKind];
	}
	return &gasUseColours[psLot->eUse];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetCityMapColour(CCityLayout* pcLayout, int32 x, int32 y, ECityMapColours eColours)
{
	SLayoutCell*		psCell;
	SLayoutCell*		psWest;
	SLayoutCell*		psNorth;
	SLayoutLot*			psLot;
	const SMapColour*	psColour;
	ELineKind			eLine;
	int32				iPercent;

	psColour = FindMapColour(pcLayout, x, y, eColours, &eLine);
	if (eLine != LK_None)
	{
		return ScaleMapColour(psColour, 100);
	}
	psCell = pcLayout->GetCell(x, y);
	if (psCell->uiGround != CG_Lot)
	{
		return ScaleMapColour(psColour, ((psCell->uiMarks & LAYOUT_CROSSING) != 0) ? 170 : 100);
	}
	if (psCell->uiLot == CITY_NONE)
	{
		return ScaleMapColour(psColour, 60);
	}

	psLot = pcLayout->GetLots()->Get(psCell->uiLot);
	iPercent = 34 + psLot->iStoreys * 11;
	iPercent = (psLot->iStoreys > 5) ? 150 : iPercent;
	iPercent = IsLandmark(psLot->eUse) ? 100 : iPercent;
	psWest = pcLayout->GetCell(x - 1, y);
	psNorth = pcLayout->GetCell(x, y - 1);
	if (((psWest != NULL) && (psWest->uiLot != psCell->uiLot)) || ((psNorth != NULL) && (psNorth->uiLot != psCell->uiLot)))
	{
		iPercent = iPercent / 2;
	}
	return ScaleMapColour(psColour, iPercent);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the key's colours a game cell is, on a map that isn't of a layer.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetCityMapKeyColour(CCityLayout* pcLayout, int32 x, int32 y, ECityMapColours eColours)
{
	ELineKind	eLine;

	return ScaleMapColour(FindMapColour(pcLayout, x, y, eColours, &eLine), 100);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddMapKey(CArrayTemplate<SCityMapKey>* pasDest, const SMapColour* psColour, int32 iPercent, const char* szName)
{
	SCityMapKey		sKey;

	sKey.sColour = ScaleMapColour(psColour, iPercent);
	sKey.szName = szName;
	pasDest->Add(&sKey);
}


//////////////////////////////////////////////////////////////////////////
//
// Every colour the map can have and what it's of: what's on the lots, then the lines over them and the streets.  Yards and
// landmarks are their own colours among the districts too.
//
//////////////////////////////////////////////////////////////////////////
void GetCityMapKey(ECityMapColours eColours, CArrayTemplate<SCityMapKey>* pasDest)
{
	size	ui;
	int32	i;

	if (eColours >= CMC_Traffic)
	{
		for (ui = 0; ui < NUM_ROWS(gasLayerKeys); ui++)
		{
			AddMapKey(pasDest, &gasLayerColours[eColours - CMC_Traffic].sColour, GetLayerPercent(gasLayerKeys[ui].iAmount), gasLayerKeys[ui].szName);
		}
		return;
	}
	if (eColours == CMC_District)
	{
		for (ui = 0; ui < NUM_ROWS(gasDistrictColours); ui++)
		{
			AddMapKey(pasDest, &gasDistrictColours[ui], 100, gaszDistrictNames[ui]);
		}
	}
	for (i = 0; i < LU_Max; i++)
	{
		if ((i != LU_Canal) && ((eColours == CMC_Use) || (i == LU_Vacant) || (i == LU_Yard) || IsLandmark((ELotUse)i) || IsLineUse((ELotUse)i)))
		{
			AddMapKey(pasDest, &gasUseColours[i], 100, gaszLotUseNames[i]);
		}
	}
	AddMapKey(pasDest, &gsStationColour, 100, "train station");
	for (i = LK_Canal; i < (int32)NUM_ROWS(gasLineColours); i++)
	{
		AddMapKey(pasDest, &gasLineColours[i], 100, gasLineKinds[i].szName);
	}
	for (i = CG_Arterial; i <= CG_Pavement; i++)
	{
		AddMapKey(pasDest, &gasGroundColours[i], 100, gaszGroundNames[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the brightness of its colours is.
//
//////////////////////////////////////////////////////////////////////////
const char* GetCityMapNote(ECityMapColours eColours)
{
	return (eColours >= CMC_Traffic) ? "The brighter, the more of it.  Streets are darker." : "The brighter, the higher it's built, but for landmarks.";
}


//////////////////////////////////////////////////////////////////////////
//
// Another number whenever a map of the city there is has to be drawn again: only the layers' ever are.
//
//////////////////////////////////////////////////////////////////////////
uint32 GetCityMapChanges(ECityMapColours eColours, CCityLayers* pcLayers)
{
	return (eColours >= CMC_Traffic) ? pcLayers->GetChanges(gasLayerColours[eColours - CMC_Traffic].uiLayer) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Dark where there's none of it, and darker still on what isn't a lot.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetLayerColour(CCityLayout* pcLayout, CCityLayers* pcLayers, int32 x, int32 y, ECityMapColours eColours)
{
	int32	iPercent;

	iPercent = GetLayerPercent(pcLayers->Get(gasLayerColours[eColours - CMC_Traffic].uiLayer, SInt32Vec2(x, y)));
	iPercent = (pcLayout->GetGround(x, y) == CG_Lot) ? iPercent : iPercent * 5 / 8;
	return ScaleMapColour(&gasLayerColours[eColours - CMC_Traffic].sColour, iPercent);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CImage> DrawCityMap(CCityLayout* pcLayout, ECityMapColours eColours, int32 iScale, ELifetime eLifetime, CCityLayers* pcLayers)
{
	Ptr<CImage>		pImage;
	ARGB32*			psPixels;
	int32			iWidth;
	int32			iHeight;
	int32			x;
	int32			y;

	iWidth = pcLayout->GetWidth() * iScale;
	iHeight = pcLayout->GetDepth() * iScale;
	pImage = OLMalloc<CImage>(eLifetime, (uint32)iWidth, (uint32)iHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	psPixels = (ARGB32*)pImage->GetData();
	for (y = 0; y < iHeight; y++)
	{
		for (x = 0; x < iWidth; x++)
		{
			psPixels[(size)y * iWidth + x] = (eColours >= CMC_Traffic) ? GetLayerColour(pcLayout, pcLayers, x / iScale, y / iScale, eColours) : GetCityMapColour(pcLayout, x / iScale, y / iScale, eColours);
		}
	}
	pImage->Changed();
	return pImage;
}

