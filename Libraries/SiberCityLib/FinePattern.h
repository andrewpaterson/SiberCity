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
#ifndef __FINE_PATTERN_H__
#define __FINE_PATTERN_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/HashMapTemplate.h"
#include "CityFormat.h"
#include "FineKind.h"


#define PATTERN_CELLS		512
#define PATTERN_AIR			0		//The pattern a table starts with, all air.
#define KERB_RAMP			3		//Fine cells in from its side that a dropped kerb takes to come up from the road.


//A game cell's worth of fine cells, each an EFineKind: x (eastwards) first, then y (southwards), then z (up).
struct SFinePattern
{
	uint16	auiKinds[PATTERN_CELLS];
};


//A pattern and how many quarter turns it's given, each taking its north side to the east.
struct STurnedPattern
{
	uint16	uiPattern;
	uint8	uiTurn;
	uint8	uiLook;		//Of the building it's of (BuildingLooks.h), or 0.
};


size		GetFineIndex(int32 x, int32 y, int32 z);
void		ClearPattern(SFinePattern* psPattern);
void		FillPattern(SFinePattern* psPattern, int32 iLeft, int32 iTop, int32 iBottom, int32 iRight, int32 iFar, int32 iHigh, uint16 uiKind);
void		FillSide(SFinePattern* psPattern, ECitySide eSide, int32 iFrom, int32 iTo, int32 iIn, int32 iInTo, int32 iBottom, int32 iHigh, uint16 uiKind);
void		GetSidePlace(int32 iSide, int32 iAlong, int32 iIn, int32* px, int32* py);
void		TurnPattern(SFinePattern* psDest, const SFinePattern* psSource, uint8 uiTurn);
uint16		GetTurnedKind(const SFinePattern* psPattern, uint8 uiTurn, int32 x, int32 y, int32 z);
int32		GetRampRise(const SFinePattern* psPattern, uint8 uiTurn, int32 iX, int32 iY, int32 z, int32 iUnit, int32 iFull);
bool		IsPatternEmpty(const SFinePattern* psPattern);
void		MakeClassBlock(const SFinePattern* psPattern, SClassBlock* psDest);
EFineClass	GetOnlyClass(const SFinePattern* psPattern);
uint64		GetPictureHash(const SFinePattern* psPattern, uint8 uiTurn, uint8 uiSlope);


//Every pattern a city uses, each once: a pattern added that is another turned is found to be that one, with its turn.
//The first added of the four is the one kept.
//
//One that leans goes up by a fine cell towards a side, whatever the ground under it does, as a road on its way up on piers
//has to.  It's never found to be another turned.
class CPatternTable
{
protected:
	CArrayTemplate<SFinePattern>				masPatterns;
	CArrayTemplate<uint8>						mauiLeans;		//By pattern: a slope and LEAN_DOWN or LEAN_OVER, or SLOPE_FLAT.
	CHashMapTemplate<SFinePattern, uint16>		mcIndices;

public:
	void					Init(void);
	void					Kill(void);

	STurnedPattern			Add(const SFinePattern* psPattern);
	STurnedPattern			AddLeaning(const SFinePattern* psPattern, uint8 uiLean);
	bool					Find(const SFinePattern* psPattern, STurnedPattern* psDest);
	const SFinePattern*		Get(uint16 uiPattern);
	uint8					GetLean(uint16 uiPattern);
	size					NumPatterns(void) const;
};


#endif // __FINE_PATTERN_H__

