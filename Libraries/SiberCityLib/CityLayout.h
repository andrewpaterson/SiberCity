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
#include "CitySides.h"


#define CITY_CELLS_IN_KILOMETRE		576		//A game cell is 1.75 m a side: 576 are 1,008 m.
#define CITY_CELLS_ACROSS			608		//A city is a little more than that each way, for as many to live in it as in a square kilometre with smaller bedrooms and no lobbies.


//How wide a kind of road is, in game cells, its pavements included.
struct SRoadKind
{
	int32			iWidth;		//An alley may be a cell wider.
	int32			iPavement;	//Each side's.
};


#define LAYOUT_ALONG_X		0x01	//The carriageway of a road running along x is here.  Both: a junction.
#define LAYOUT_ALONG_Y		0x02
#define LAYOUT_CROSSING		0x04	//People cross the road here, in line with the pavement of the road it meets.
#define LAYOUT_WATER		0x08	//A bridge: there's water under the road.
#define LAYOUT_LINE			0x10	//The road goes through the strip of ground a line has, so it's at the height that is.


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


#define LINE_LANE_WIDTH		2					//Of the lanes along the railway and the motorway.
#define SLIP_WIDTH			2
#define QUAY_WIDTH			3
#define GROUND_LOWEST		(8 * PATTERN_SIZE)	//In fine cells: room for three storeys under it, and for what those stand on.


struct SLineKind
{
	const char*		szName;
	int32			iWidth;		//The strip of ground it has, in game cells: with its quays, or the lanes along it.
	int32			iMargin;	//How much of that is at each side of what it is itself, its deck or its water.
	int32			iHeight;	//Its water's, or that of what runs on it, in fine cells over the city's lowest ground, which all of its strip is at.
};


//Straight, as long as the city or as a leg of the canal, which turns a corner once.
struct SLayoutLine
{
	ELineKind		eKind;
	bool			bAlongX;
	CInt32Rect		cRect;		//All of its strip.
};


//Where trains stop: a platform over each of the lanes beside the viaduct, with stairs down at both ends.
struct SLayoutStation
{
	uint16			uiLine;
	CInt32Rect		cRect;		//As long as the platforms and as wide as the line's strip.
};


//Ground with roads round it (or the city's edge), before an alley and lots divide it.  A line's strip is one from each
//road it crosses to the next.
struct SLayoutBlock
{
	CInt32Rect		cRect;
	ECityDistrict	eDistrict;
	uint16			uiDistrict;
	bool			bArterial;	//An arterial runs along a side.
	bool			bEdge;		//The city's edge does.
	bool			bDocks;		//It's on the canal's basin.
	ELineKind		eLine;		//LK_None if it isn't a line's.
	uint16			uiLine;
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
	BK_HouseRow,
	BK_Shanty,
	BK_Showroom,	//A car dealer's.
	BK_Stack,		//The slum's: each storey has walls of its own.

	BK_Max,
};


//What a lot is to a dealer: where they sell, or the car park beside it, which has the cars that they've for sale.
enum EDealer
{
	DL_None,
	DL_Smart,
	DL_Cheap,		//Used cars, under strings of lamps.
	DL_Scooters,	//A shop on a main street, with no car park: what it sells stands on the pavement before it.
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
	EDealer			eDealer;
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
typedef CArrayTemplate<SLayoutLine>			CArrayLayoutLine;
typedef CArrayTemplate<SLayoutStation>		CArrayLayoutStation;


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
	CArrayLayoutLine			masLines;
	CArrayLayoutStation			masStations;

public:
	void					Init(int32 iWidth, int32 iDepth);
	void					Kill(void);

	int32					GetWidth(void) const;
	int32					GetDepth(void) const;
	bool					IsInside(int32 x, int32 y) const;
	SLayoutCell*			GetCell(int32 x, int32 y);
	size					GetCellIndex(int32 x, int32 y);
	ECityGround				GetGround(int32 x, int32 y);
	SLayoutLot*				GetLotAt(int32 x, int32 y);				//NULL outside the city and on a road.
	SLayoutRoad*			GetRoadAt(int32 x, int32 y);			//NULL outside it and on a lot.
	ECityDistrict			GetDistrictAt(int32 x, int32 y, ECityDistrict eNone);
	SLayoutBlock*			GetBlockOf(const SLayoutLot* psLot);
	ECityDistrict			GetDistrictOf(const SLayoutLot* psLot);	//Its block's.

	CArrayLayoutRoad*		GetRoads(void);
	CArrayLayoutBlock*		GetBlocks(void);
	CArrayLayoutLot*		GetLots(void);
	CArrayLayoutDistrict*	GetDistricts(void);
	CArrayLayoutLine*		GetLines(void);
	CArrayLayoutStation*	GetStations(void);

	uint16					AddRoad(ECityGround eKind, bool bAlongX, CInt32Rect* pcRect);
	SLayoutBlock*			AddBlock(const CInt32Rect* pcRect, ELineKind eLine, uint16 uiLine);
	size					CutBlock(size uiBlock, int32 iLength, bool bFar, int32 iAlley);
	uint16					AddLot(CInt32Rect* pcRect, uint16 uiBlock);
	bool					FindFront(const CInt32Rect* pcRect, int32 iSides, ECitySide* peSide, ECityGround* peRoad);	//False if none of those sides, of 1 << ECitySide, is on a road.
	void					MarkCrossings(void);
	void					SetDistricts(void);

	bool					IsSeen(int32 x, int32 y);
	int32					GetSeenPercent(void);
	void					Report(CChars* pszDest);

protected:
	bool					IsOnEdge(const CInt32Rect* pcRect) const;
	void					StampPavement(uint16 uiRoad);
	void					StampCarriageway(uint16 uiRoad);
	int32					PavementBeyond(int32 x, int32 y, int32 iStepX, int32 iStepY);
	bool					IsPavementOfCrossingRoad(int32 x, int32 y, bool bAlongX);
};


int32		GetLotLength(const SLayoutLot* psLot);
int32		GetLotDepth(const SLayoutLot* psLot);
void		GetPlaceInLot(const SLayoutLot* psLot, int32 x, int32 y, int32* piAlong, int32* piBack);
SInt32Vec2	GetLotPlace(const SLayoutLot* psLot, int32 iAlong, int32 iBack);
bool		IsCarriageway(ECityGround eGround);
bool		IsLineUse(ELotUse eUse);
bool		IsGoodsUse(ELotUse eUse);
int32		GetDeckWidth(ELineKind eKind);
int32		GetLineHeight(ELineKind eKind);
int32		GetRandomCut(class CRandom* pcRandom, int32 iLength, int32 iPieces, int32 iGap, int32 iMinimum, int32 iMaximum);


extern const SRoadKind		gasRoadKinds[];
extern const SLineKind		gasLineKinds[];
extern const char* const	gaszDistrictNames[];
extern const char* const	gaszLotUseNames[];


bool	IsCommerce(ECityDistrict eDistrict);
int32	GetLotsApart(const SLayoutLot* psFirst, const SLayoutLot* psSecond);


#endif // __CITY_LAYOUT_H__

