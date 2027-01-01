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
#ifndef __SIGHT_BLOBS_H__
#define __SIGHT_BLOBS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Int32Vec2.h"
#include "BaseLib/Int32Vec3.h"


//Somebody, or a vehicle, that may be one of many in the same place.
struct SSightPoint
{
	SInt32Vec3	sPlace;		//In WALK_UNITS.
	uint16		uiWho;
	bool		bTaken;		//It's in a blob already.
};


//So many of them close together.
struct SSightBlob
{
	size	uiPoint;		//The one nearest the middle of them.
	int32	iMany;
};


//Where in a city the most of something are close together, whatever they're doing there.  Each is in one blob at most, and no two blobs are
//beside each other.
class CSightBlobs
{
protected:
	CArrayTemplate<SSightPoint>	masPoints;
	CArrayTemplate<int32>		maiBlocks;		//How many are in each block that aren't in a blob yet,
	CArrayTemplate<int32>		maiRound;		//and how many in it and the eight round it.
	SInt32Vec2					msBlocks;
	int32						miBlock;		//Game cells.

public:
	void			Init(SInt32Vec2 sCells, int32 iBlock);
	void			Kill(void);

	void			Add(SInt32Vec3 sPlace, uint16 uiWho);
	bool			TakeMost(int32 iLeast, SSightBlob* psDest);
	SSightPoint*	GetPoint(size uiPoint);

protected:
	SInt32Vec2		GetBlock(const SSightPoint* psPoint);
	void			AddToBlock(SInt32Vec2 sBlock, int32 iBy);
	size			FindMiddle(SInt32Vec2 sBlock);
};


#endif // __SIGHT_BLOBS_H__

