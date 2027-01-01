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
#include "BuildingNames.h"
#include "CardText.h"
#include "GangNames.h"
#include "City.h"
#include "CityMap.h"
#include "ColourPicture.h"
#include "TableRows.h"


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


static const char* const	gaszKeyNames[] =
{
	"main road",
	"street",
	"alley",
	"pavement",
};
static_assert(NUM_ROWS(gaszKeyNames) == CG_Lot, "A name for each ground but a lot's.");


static const SMapColour	gasDistrictColours[] =
{
	{64,	100,	244},	//Dense commerce, and both are blue.
	{112,	176,	250},	//Light commerce.
	{44,	184,	84},	//Dense housing, and both are green.
	{152,	220,	116},	//Light housing.
	{236,	216,	112},	//Light industry, and both are yellow.
	{236,	172,	20},	//Industry.
	{204,	108,	84},	//The slum.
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
	"Gangs",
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
	{204,	108,	84},	//Stack.
	{150,	60,		110},	//Prison.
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
static ARGB32 ScaleMapColour(const SMapColour* psColour, int32 iPercent)
{
	return ScaleColour(Set32BitColour(psColour->uiRed, psColour->uiGreen, psColour->uiBlue), iPercent, 100);
}


//////////////////////////////////////////////////////////////////////////
//
// Those after the uses' are of the layers.
//
//////////////////////////////////////////////////////////////////////////
static bool IsLayerMap(ECityMapColours eColours) { return (eColours >= CMC_Traffic) && (eColours <= CMC_LandValue); }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static SMapColour GetGangColour(uint8 uiGang)
{
	static const SMapColour	sNobodys = {58, 62, 70};
	SMapColour				sColour;

	if (uiGang >= GANG_NAMES)
	{
		return sNobodys;
	}
	sColour.uiRed = gasGangNames[uiGang].uiRed;
	sColour.uiGreen = gasGangNames[uiGang].uiGreen;
	sColour.uiBlue = gasGangNames[uiGang].uiBlue;
	return sColour;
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
	SLayoutLot*		psLot;
	ELineKind		eLine;
	int32			iAcross;
	size			ui;

	psLot = pcLayout->GetLotAt(x, y);
	eLine = ((psLot != NULL) && (psLot->eUse == LU_Canal)) ? LK_Canal : LK_None;
	for (ui = 0; ui < pcLayout->GetLines()->NumElements(); ui++)
	{
		psLine = pcLayout->GetLines()->Get(ui);
		if ((psLine->eKind == LK_Canal) || (psLine->eKind <= eLine) || !psLine->cRect.ContainsPoint(x, y))
		{
			continue;
		}
		iAcross = GetAcross(&psLine->cRect, psLine->bAlongX, x, y) - gasLineKinds[psLine->eKind].iMargin;
		if ((iAcross >= 0) && (iAcross < GetDeckWidth(psLine->eKind)))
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
	return (eUse == LU_School) || (eUse == LU_Clinic) || (eUse == LU_Police) || (eUse == LU_PowerStation) || (eUse == LU_Prison);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsInStation(CCityLayout* pcLayout, int32 x, int32 y)
{
	size	ui;

	for (ui = 0; ui < pcLayout->GetStations()->NumElements(); ui++)
	{
		if (pcLayout->GetStations()->Get(ui)->cRect.ContainsPoint(x, y))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// What colour a game cell of the map is, and how bright: the higher it's built the brighter, and half as bright where another
// lot begins.  A station's the railway's.
//
//////////////////////////////////////////////////////////////////////////
static const SMapColour* FindMapColour(CCityLayout* pcLayout, int32 x, int32 y, ECityMapColours eColours, int32* piPercent)
{
	SLayoutCell*	psCell;
	SLayoutCell*	psWest;
	SLayoutCell*	psNorth;
	SLayoutLot*		psLot;
	ELineKind		eLine;

	*piPercent = 100;
	if (IsInStation(pcLayout, x, y))
	{
		return &gsStationColour;
	}
	eLine = GetMapLine(pcLayout, x, y);
	if (eLine != LK_None)
	{
		return &gasLineColours[eLine];
	}
	psCell = pcLayout->GetCell(x, y);
	if (psCell->uiGround != CG_Lot)
	{
		*piPercent = ((psCell->uiMarks & LAYOUT_CROSSING) != 0) ? 170 : 100;
		return &gasGroundColours[psCell->uiGround];
	}
	psLot = pcLayout->GetLotAt(x, y);
	if (psLot == NULL)
	{
		*piPercent = 60;
		return &gasUseColours[LU_Vacant];
	}

	if (!IsLandmark(psLot->eUse))
	{
		*piPercent = (psLot->iStoreys > 5) ? 150 : 34 + psLot->iStoreys * 11;
	}
	psWest = pcLayout->GetCell(x - 1, y);
	psNorth = pcLayout->GetCell(x, y - 1);
	if (((psWest != NULL) && (psWest->uiLot != psCell->uiLot)) || ((psNorth != NULL) && (psNorth->uiLot != psCell->uiLot)))
	{
		*piPercent = *piPercent / 2;
	}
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
	const SMapColour*	psColour;
	int32				iPercent;

	psColour = FindMapColour(pcLayout, x, y, eColours, &iPercent);
	return ScaleMapColour(psColour, iPercent);
}


//////////////////////////////////////////////////////////////////////////
//
// Which of the key's colours a game cell is, on a map that isn't of a layer.
//
//////////////////////////////////////////////////////////////////////////
ARGB32 GetCityMapKeyColour(CCityLayout* pcLayout, int32 x, int32 y, ECityMapColours eColours)
{
	int32	iPercent;

	return ScaleMapColour(FindMapColour(pcLayout, x, y, eColours, &iPercent), 100);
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
	SMapColour	sColour;
	size		ui;
	int32		i;

	if (IsLayerMap(eColours))
	{
		for (ui = 0; ui < NUM_ROWS(gasLayerKeys); ui++)
		{
			AddMapKey(pasDest, &gasLayerColours[eColours - CMC_Traffic].sColour, GetLayerPercent(gasLayerKeys[ui].iAmount), gasLayerKeys[ui].szName);
		}
		return;
	}
	if (eColours == CMC_Gangs)
	{
		for (ui = 0; ui < GANG_NAMES; ui++)
		{
			sColour = GetGangColour((uint8)ui);
			AddMapKey(pasDest, &sColour, 100, gasGangNames[ui].szName);
		}
		sColour = GetGangColour(UINT8_MAX);
		AddMapKey(pasDest, &sColour, 100, "nobody's");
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
		AddMapKey(pasDest, &gasGroundColours[i], 100, gaszKeyNames[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the brightness of its colours is.
//
//////////////////////////////////////////////////////////////////////////
const char* GetCityMapNote(ECityMapColours eColours)
{
	if (eColours == CMC_Gangs)
	{
		return "Whose streets they are.  Streets are darker.";
	}
	return IsLayerMap(eColours) ? "The brighter, the more of it.  Streets are darker." : "The brighter, the higher it's built, but for landmarks.";
}


//////////////////////////////////////////////////////////////////////////
//
// Another number whenever a map of the city there is has to be drawn again: only the layers' ever are.
//
//////////////////////////////////////////////////////////////////////////
uint32 GetCityMapChanges(ECityMapColours eColours, CCityLayers* pcLayers)
{
	if (eColours == CMC_Gangs)
	{
		return pcLayers->GetGangChanges();
	}
	return IsLayerMap(eColours) ? pcLayers->GetChanges(gasLayerColours[eColours - CMC_Traffic].uiLayer) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Dark where there's none of it, and darker still on what isn't a lot.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 GetLayerColour(CCityLayout* pcLayout, CCityLayers* pcLayers, int32 x, int32 y, ECityMapColours eColours)
{
	SMapColour	sGang;
	int32		iPercent;

	if (eColours == CMC_Gangs)
	{
		sGang = GetGangColour(pcLayers->GetGang(SInt32Vec2(x, y)));
		return ScaleMapColour(&sGang, (pcLayout->GetGround(x, y) == CG_Lot) ? 100 : 62);
	}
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
	ARGB32*			psRow;
	ARGB32			sColour;
	int32			iWidth;
	int32			x;
	int32			y;
	int32			i;

	iWidth = pcLayout->GetWidth() * iScale;
	pImage = MakeColourImage(eLifetime, iWidth, pcLayout->GetDepth() * iScale);
	for (y = 0; y < pcLayout->GetDepth(); y++)
	{
		//A row of its pixels, and then the same again below it for as many as the scale is.
		psRow = (ARGB32*)pImage->GetData() + (size)y * iScale * iWidth;
		for (x = 0; x < pcLayout->GetWidth(); x++)
		{
			sColour = (IsLayerMap(eColours) || (eColours == CMC_Gangs)) ? GetLayerColour(pcLayout, pcLayers, x, y, eColours) : GetCityMapColour(pcLayout, x, y, eColours);
			for (i = 0; i < iScale; i++)
			{
				psRow[x * iScale + i] = sColour;
			}
		}
		for (i = 1; i < iScale; i++)
		{
			memcpy(psRow + (size)i * iWidth, psRow, iWidth * sizeof(ARGB32));
		}
	}
	pImage->Changed();
	return pImage;
}


//////////////////////////////////////////////////////////////////////////
//
// The name that's nearest to how much of a layer there is, as its key has them.
//
//////////////////////////////////////////////////////////////////////////
static const char* GetLayerAmountName(int32 iAmount)
{
	size	uiNearest;
	size	ui;

	uiNearest = 0;
	for (ui = 1; ui < NUM_ROWS(gasLayerKeys); ui++)
	{
		if (abs(gasLayerKeys[ui].iAmount - iAmount) < abs(gasLayerKeys[uiNearest].iAmount - iAmount))
		{
			uiNearest = ui;
		}
	}
	return gasLayerKeys[uiNearest].szName;
}


//////////////////////////////////////////////////////////////////////////
//
// A line or a station is what's seen from above, whatever's under it.
//
//////////////////////////////////////////////////////////////////////////
static void AppendMapPlace(CChars* pszDest, CCityLayout* pcLayout, SInt32Vec2 sCell)
{
	SLayoutCell*	psCell;
	SLayoutLot*		psLot;
	ELineKind		eLine;

	eLine = GetMapLine(pcLayout, sCell.x, sCell.y);
	psCell = pcLayout->GetCell(sCell.x, sCell.y);
	psLot = pcLayout->GetLotAt(sCell.x, sCell.y);
	if (IsInStation(pcLayout, sCell.x, sCell.y))
	{
		AppendCapital(pszDest, "train station");
	}
	else if (eLine != LK_None)
	{
		AppendCapital(pszDest, gasLineKinds[eLine].szName);
	}
	else if (psCell->uiGround != CG_Lot)
	{
		AppendCapital(pszDest, ((psCell->uiMarks & LAYOUT_CROSSING) != 0) ? "crossing" : gaszKeyNames[psCell->uiGround]);
	}
	else if (psLot == NULL)
	{
		AppendCapital(pszDest, gaszLotUseNames[LU_Vacant]);
	}
	else
	{
		AppendCapital(pszDest, gaszLotUseNames[psLot->eUse]);
		if (psLot->iStoreys > 0)
		{
			pszDest->Append(", ")->Append(psLot->iStoreys)->Append((psLot->iStoreys == 1) ? " storey" : " storeys");
		}
		if (psLot->uiDistrict != CITY_NONE)
		{
			pszDest->Append("\n");
			AppendCapital(pszDest, gaszDistrictNames[pcLayout->GetDistricts()->Get(psLot->uiDistrict)->eKind]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A line with the name of one of the big buildings that have one.
//
//////////////////////////////////////////////////////////////////////////
void AppendLotName(CChars* pszDest, CCity* pcCity, uint16 uiLot)
{
	SLayoutLot*	psLot;
	CChars		szName;

	psLot = (uiLot != CITY_NONE) ? pcCity->GetLayout()->GetLots()->Get(uiLot) : NULL;
	if ((psLot != NULL) && HasBuildingName((uint8)psLot->eUse, psLot->iStoreys))
	{
		szName.Init();
		AppendBuildingName(&szName, pcCity->GetSeed(), uiLot, (uint8)psLot->eUse, psLot->iStoreys);
		AppendCapital(pszDest, szName.Text());
		pszDest->Append("\n");
		szName.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AppendCityMapTip(CChars* pszDest, CCity* pcCity, SInt32Vec2 sCell, ECityMapColours eColours, CCityLayers* pcLayers)
{
	SLayoutCell*	psCell;
	uint8			uiGang;

	psCell = pcCity->GetLayout()->GetCell(sCell.x, sCell.y);
	if (psCell == NULL)
	{
		return;
	}
	AppendLotName(pszDest, pcCity, psCell->uiLot);
	AppendMapPlace(pszDest, pcCity->GetLayout(), sCell);
	if (eColours == CMC_Gangs)
	{
		uiGang = pcLayers->GetGang(sCell);
		pszDest->Append((uiGang < GANG_NAMES) ? "\nStreets of the " : "\nNobody's streets")->Append((uiGang < GANG_NAMES) ? gasGangNames[uiGang].szName : "");
	}
	else if (IsLayerMap(eColours))
	{
		pszDest->Append("\n")->Append(gaszMapColourNames[eColours])->Append(": ");
		pszDest->Append(GetLayerAmountName(pcLayers->Get(gasLayerColours[eColours - CMC_Traffic].uiLayer, sCell)));
	}
}

