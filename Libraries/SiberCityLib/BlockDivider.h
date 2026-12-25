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
#ifndef __BLOCK_DIVIDER_H__
#define __BLOCK_DIVIDER_H__
#include "BaseLib/StdRandom.h"
#include "CityLayout.h"


//How long a lot may be along its road, by its district.
struct SLotLengths
{
	int32	iMin;
	int32	iMax;
};


//What each kind of district's blocks are divided by.
struct SBlockKind
{
	SLotLengths	sLengths;
	int32		iGaps;		//Of 100 lots, how many have a gap before them,
	int32		iArcades;	//and of 100 gaps, how many are arcades.  The rest are yards that open on the street.
};


//Some of a block's ground, along the block and across it, that has a road or an alley on one side or both.
struct SBlockStrip
{
	int32	iFrom;
	int32	iTo;
	int32	iOuter;			//Its edge on the outside of the block.  It may be more or less than iInner.
	int32	iInner;
	bool	bOuterRoad;
	bool	bInnerRoad;
	bool	bFront;			//On the side towards whoever looks at the city, where there are more gaps.
};


//Divides a block into alleys, arcades, yards and the lots that are built on.
//
//An alley goes right along the block's length, or bends half way, or ends in a court.  Each side of it is a strip of lots:
//a deep one has yards behind the lots, or a second row of lots on the alley with a yard between the two.  Between lots
//there may be a gap: an arcade, or a yard that goes from the street to the alley.
//
//Every lot that's built on is on a road or an alley, whatever yards are beside it.
//
//It's all worked out along the block and across it, and turned to the way the block lies when it's put on the layout.
class CBlockDivider
{
protected:
	CCityLayout*	mpcLayout;
	CRandom*		mpcRandom;
	uint16			muiBlock;
	CInt32Rect		mcBlock;
	bool			mbAlongX;

public:
	void	Init(CCityLayout* pcLayout, CRandom* pcRandom);
	void	Kill(void);

	void	Divide(uint16 uiBlock, int32 iAlleyDepth);

protected:
	void	DivideTwoRows(int32 iLength, int32 iDepth);
	void	DivideByAlley(int32 iLength, int32 iDepth, bool bLowRoad, bool bHighRoad);
	void	DivideRoundCourt(int32 iLength, int32 iDepth, int32 iAlley, int32 iWidth);
	void	DivideStrip(int32 iFrom, int32 iTo, int32 iOuter, int32 iInner, bool bOuterRoad, bool bInnerRoad);
	int32	AddGap(SBlockStrip* psStrip, int32 iPlace, int32 iMost);
	void	AddPiece(SBlockStrip* psStrip, int32 iFrom, int32 iTo);

	bool	IsLikely(int32 iPercent);
	void	Turn(CInt32Rect* pcDest, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2);
	void	AddAlley(bool bAlong, int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2, bool bArcade);
	void	AddLot(int32 iFrom, int32 iTo, int32 iAcross1, int32 iAcross2, ELotUse eUse);
};


extern const SBlockKind	gasBlockKinds[];


#endif // __BLOCK_DIVIDER_H__

