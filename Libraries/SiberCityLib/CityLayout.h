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
#ifndef __CITY_LAYOUT_H__
#define __CITY_LAYOUT_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "SupportLib/Int32Rect.h"
#include "CityFormat.h"


#define CITY_CELLS_IN_KILOMETRE		576		//A game cell is 1.75 m a side: 576 are 1,008 m.


//How wide a kind of road is, in game cells, its pavements included.
struct SRoadKind
{
	const char*		szName;
	int32			iWidth;		//An alley may be a cell wider.
	int32			iPavement;	//Each side's.
};


#define LAYOUT_ALONG_X		0x01	//The carriageway of a road running along x is here.  Both: a junction.
#define LAYOUT_ALONG_Y		0x02
#define LAYOUT_CROSSING		0x04	//People cross the road here, in line with the pavement of the road it meets.


struct SLayoutCell
{
	uint8		uiGround;		//ECityGround.
	uint8		uiMarks;		//LAYOUT_... flags.
	uint16		uiRoad;			//The road it's part of, the larger one where two meet.  CITY_NONE on a lot.
	uint16		uiLot;			//CITY_NONE on a road.
	uint16		uiDistrict;		//CITY_NONE on a road between districts.
};


//A straight length of road, pavements included.  It ends at the edges of the roads it meets, or the city's.
struct SLayoutRoad
{
	ECityGround		eKind;
	bool			bAlongX;
	bool			bArcade;	//An alley between shops, paved, with their windows along it.
	CInt32Rect		cRect;
};


//Ground with roads round it (or the city's edge), before an alley and lots divide it.
struct SLayoutBlock
{
	CInt32Rect		cRect;
	ECityDistrict	eDistrict;
	uint16			uiDistrict;
	bool			bArterial;	//An arterial runs along a side.
	bool			bEdge;		//The city's edge does.
};


//How a lot is built on.
enum EBuildingKind
{
	BK_Any,			//CBuildingPlanner picks one that suits it.
	BK_Block,
	BK_ShopRow,
	BK_Court,
	BK_Terraces,
	BK_Capsules,
	BK_Stilts,
	BK_Corner,
	BK_Works,
	BK_MachineHall,
	BK_MarketHall,
	BK_Grown,
	BK_Small,

	BK_Max,
};


struct SLayoutLot
{
	CInt32Rect		cRect;
	uint16			uiBlock;
	uint16			uiDistrict;
	ELotUse			eUse;
	EBuildingKind	eKind;
	int32			iStoreys;	//0 where nothing is built.
	ECitySide		eFront;		//The side its door is on.
	ECityGround		eFrontRoad;
};


//Blocks of one kind that are side by side.
struct SLayoutDistrict
{
	ECityDistrict	eKind;
	int32			iBlocks;
	int32			iLots;
	int32			iLotCells;	//The ground its lots cover.
	int32			iStoreys;	//Its lots' storeys, added up.
};


typedef CArrayTemplate<SLayoutRoad>			CArrayLayoutRoad;
typedef CArrayTemplate<SLayoutBlock>		CArrayLayoutBlock;
typedef CArrayTemplate<SLayoutLot>			CArrayLayoutLot;
typedef CArrayTemplate<SLayoutDistrict>		CArrayLayoutDistrict;


//The city from above, a game cell at a time: which cells are road, pavement and lot, and the roads, blocks, lots and
//districts they belong to.  It's flat and holds nothing of what stands on the ground: the generator (CCityPlanner) fills
//it in, and the fine cells and buildings are made from it.
//
//Every road's edge is on a game cell's edge, so a kerb always falls between two cells.
class CCityLayout
{
protected:
	SInt32Vec2					msSize;
	CArrayTemplate<SLayoutCell>	masCells;
	CArrayLayoutRoad			masRoads;
	CArrayLayoutBlock			masBlocks;
	CArrayLayoutLot				masLots;
	CArrayLayoutDistrict		masDistricts;

public:
	void					Init(int32 iWidth, int32 iDepth);
	void					Kill(void);

	int32					GetWidth(void) const;
	int32					GetDepth(void) const;
	bool					IsInside(int32 x, int32 y) const;
	SLayoutCell*			GetCell(int32 x, int32 y);
	ECityGround				GetGround(int32 x, int32 y);

	CArrayLayoutRoad*		GetRoads(void);
	CArrayLayoutBlock*		GetBlocks(void);
	CArrayLayoutLot*		GetLots(void);
	CArrayLayoutDistrict*	GetDistricts(void);

	uint16					AddRoad(ECityGround eKind, bool bAlongX, CInt32Rect* pcRect);
	uint16					AddLot(CInt32Rect* pcRect, uint16 uiBlock);
	void					MarkCrossings(void);
	void					SetDistricts(void);

	bool					IsSeen(int32 x, int32 y);
	int32					GetSeenPercent(void);
	void					Report(CChars* pszDest);

protected:
	void					StampPavement(uint16 uiRoad);
	void					StampCarriageway(uint16 uiRoad);
	int32					PavementBeyond(int32 x, int32 y, int32 iStepX, int32 iStepY);
	bool					IsPavementOfCrossingRoad(int32 x, int32 y, bool bAlongX);
};


int32		Lesser(int32 i1, int32 i2);
int32		Greater(int32 i1, int32 i2);
bool		IsCarriageway(ECityGround eGround);
SInt32Vec2	GetSideStep(ECitySide eSide);
int32		GetRandomCut(class CRandom* pcRandom, int32 iLength, int32 iPieces, int32 iGap, int32 iMinimum, int32 iMaximum);


extern const SRoadKind		gasRoadKinds[];
extern const char* const	gaszDistrictNames[];
extern const char* const	gaszLotUseNames[];


#endif // __CITY_LAYOUT_H__

