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
#ifndef __CITY_PLANNER_H__
#define __CITY_PLANNER_H__
#include "BaseLib/StdRandom.h"
#include "BlockDivider.h"
#include "LinePlanner.h"


#define DISTRICT_DEPTHS		5


//The limits the planner keeps to, in game cells but where it says.  InitCityLimits gives them their usual values.
struct SCityLimits
{
	int32	iSuperblockMin;		//The arterials cut the city into superblocks this long and deep: 250 to 400 m.
	int32	iSuperblockMax;
	int32	iBlockMin;			//The streets cut those into blocks: 60 to 120 m.
	int32	iBlockMax;
	int32	iAlleyDepth;		//A block at least this deep has an alley through it.
	int32	iIndustryAreas;		//As many as this, by chance,
	int32	iIndustryPercent;	//and how much of the blocks' ground they have between them.
	int32	iTallMost;			//How many buildings are higher than iStoreysUsual, all at the back of the city,
	int32	iStoreysUsual;
	int32	iStoreysMax;		//and the highest of them.
};


//How likely a kind of district is at each depth of the city, and beside each kind.
struct SDistrictKind
{
	int32	aiDepths[DISTRICT_DEPTHS];	//From the back of the city, where x and y are least, to the front.
	int32	iArterial;					//Of 100: how much likelier along an arterial.
	int32	aiBeside[CD_Max];			//Of 100: how much likelier for each neighbour of that kind.
};


struct SLotUseKind
{
	int32	iStoreysMin;				//At the front of the city and of its block.
	int32	iStoreysMax;				//At the back of both.  A tall one has more.
	int32	aiWeight[CD_Max];			//How often a lot of each district is used so, against the others.
	int32	iAtLeast;					//The city has this many, whatever chance gives.
};


//Lays out a city on a CCityLayout from a seed: the same seed, size and limits give the same city.
//
//Plan does it in the order a city is cut up:
//	arterials	Right across, cutting the square into superblocks.
//	lines		The canal, the railway and the motorway, through the superblocks: CLinePlanner.
//	streets		Each superblock is split in two again and again, at a random place within the limits, until what's left
//				is a block.  A split is put where its ends are clearest of the streets opposite, so roads meet in line
//				or well apart wherever the blocks' limits leave room for it.
//	districts	First one to three areas of industry, each grown block by block.  Every other block is then given the kind
//				that chance picks by how far back it is and what's beside it, and picks again a few times more, so that
//				like comes to stand by like without the city being in bands.  Last of all the slum's cut off a block or two of
//				them: SlumPlanner.
//	blocks		Each is divided into alleys, arcades, yards and lots: CBlockDivider, or CSlumDivider in the slum.
//	uses		Each lot's use, by its district, and its storeys, more at the back of the city and of the block.  The city is
//				only ever looked at from the south east, so what's low is put in front of what's high.
class CCityPlanner
{
protected:
	CCityLayout*				mpcLayout;
	SCityLimits					msLimits;
	CRandom						mcRandom;
	CRandom						mcSlumRandom;	//One of its own, so that the rest of a city stays as it is when the slums are planned otherwise.
	CInt32Rect					macCornerStreets[2];	//Those along the outside of the canal's turn, before they're laid and after.
	int32						miCornerStreets;
	uint16						muiPrison;		//The block that's one, or CITY_NONE.
	CArrayTemplate<CInt32Rect>	macSuperblocks;
	CArrayTemplate<SInt32Vec2>	masAcross;			//Where the superblocks start and end, by x and by y.
	CArrayTemplate<SInt32Vec2>	masDown;
	CLinePlanner				mcLines;

public:
	void	Init(CCityLayout* pcLayout, uint32 uiSeed);
	void	Init(CCityLayout* pcLayout, uint32 uiSeed, SCityLimits* psLimits);
	void	Kill(void);

	void	Plan(void);

protected:
	void	PlanArterials(void);
	void	PlanLines(void);
	void	PlanStreets(void);
	void	PlanDistricts(void);
	void	PlanBlocks(void);
	void	PlanUses(void);

	void	CutAxis(int32 iLength, CArrayTemplate<SInt32Vec2>* pasPieces);
	bool	PickLines(bool bTurned);
	bool	PickPlace(SInt32Vec2* psPiece, int32 iWidth, int32 iLeast, int32 iLeastAfter, int32* piPlace);
	bool	CanTurn(SInt32Vec2* psPiece, int32 iPlace, bool bDocks) const;
	void	SplitByLines(CInt32Rect* pcRect, SLayoutLine* psAlongX, SLayoutLine* psAlongY);
	void	FindCornerStreets(void);
	void	GetCornerStreets(CInt32Rect* pcRect, CInt32Rect* pcFirst, CInt32Rect* pcSecond, CInt32Rect* pacStreets);
	void	SplitAtCorner(CInt32Rect* pcRect, CInt32Rect* pcFirst, CInt32Rect* pcSecond);
	void	CutAcross(CInt32Rect* pcRect, bool bAlongX, SLayoutLine* psLine, int32 iLeastEnd, CArrayTemplate<SInt32Vec2>* pasPieces);
	void	SplitSuperblock(CInt32Rect* pcRect, bool bDocks);
	int32	FindSplit(CInt32Rect* pcRect, bool bAlongX, int32 iLeastBefore, int32 iLeastAfter);
	bool	CanCut(int32 iLength, int32 iShort) const;
	bool	CanEnd(int32 iLength, int32 iLeast) const;
	int32	GetClearance(int32 x, int32 y, int32 iStepX, int32 iStepY);
	bool	IsCornerStreet(int32 x, int32 y, CInt32Rect* pcStreet);
	void	AddBlock(CInt32Rect* pcRect, bool bDocks);
	bool	RoadRunsBeside(CInt32Rect* pcRect, ECityGround eKind);

	int32	GetDepthPercent(CInt32Rect* pcRect);
	int32	PickIndustryBlock(int32 iApart);
	bool	IsNearIndustry(CInt32Rect* pcRect, int32 iApart);
	bool	AreNeighbours(size uiFirst, size uiSecond);
	void	GrowIndustry(size uiSeed, int64 iCells);
	void	PickDistrict(size uiBlock);
	void	LabelDistricts(void);

	ELotUse	PickUse(SLayoutLot* psLot);
	void	MoveToStreets(void);
	void	ShowStations(void);
	void	AddMissingUses(void);
	void	SetStoreys(SLayoutLot* psLot);
	void	RaiseTall(void);
};


void	InitCityLimits(SCityLimits* psLimits);


extern const SDistrictKind	gasDistrictKinds[];
extern const SLotUseKind	gasLotUseKinds[];


#endif // __CITY_PLANNER_H__

