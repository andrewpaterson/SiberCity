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
#include "BaseLib/HashOf.h"
#include "BaseLib/IntegerHelper.h"
#include "ProceduralLib/BehaviourStepper.h"
#include "ProceduralLib/BehaviourTimetable.h"
#include "CityGrid.h"
#include "CityNumbers.h"
#include "FootPaths.h"
#include "PropOrder.h"
#include "Props.h"
#include "TableRows.h"
#include "OutsiderWork.h"


#define CRADLE_STOP_TICKS	160		//At each storey, for its windows,
#define CRADLE_MOVE_TICKS	48		//and from one to the next.
#define CRADLE_WIDE			8		//The room that it needs, in fine cells, with whoever's in it.
#define CRADLE_DEEP			4
#define CRADLE_LEAST_UP		(STOREY_HEIGHT + PATTERN_SIZE)	//It comes no nearer to the ground than this.


//When there's anybody at a kind of work.
struct SOutsiderHours
{
	uint8		uiKind;		//EOutsiderWork.
	uint16		uiProp;
	uint16		uiBegins;	//Minutes of the day.
	uint16		uiEnds;
	bool		bWeekdays;	//Only on those.
	uint8		uiChance;	//Of 100, that one's worked at on any day.
	const char*	szName;
};


static const SOutsiderHours	gasHours[] =
{
	//Kind.		Prop.			Begins.		Ends.		Weekdays.	Chance.	Name.
	{OJ_Cradle,	PR_WallCradle,	7 * 60,		17 * 60,	true,		80,		"Washes the windows from this cradle"},
	{OJ_Crane,	PR_DockCrane,	6 * 60,		20 * 60,	false,		85,		"Works this crane"},
	{OJ_Barge,	PR_BargeStern,	6 * 60,		22 * 60,	false,		60,		"Looks after this barge"},
};
static_assert(NUM_ROWS(gasHours) == OJ_Max, "Hours for each kind of work.");


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
const char* GetOutsiderWorkName(uint8 uiKind) { return gasHours[uiKind].szName; }


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void COutsiderWork::Init(void) { masWork.Init(); }
void COutsiderWork::Kill(void) { masWork.Kill(); }
size COutsiderWork::NumWork(void) const { return masWork.NumElements(); }
SOutsiderWork* COutsiderWork::Get(size uiWork) { return masWork.Get(uiWork); }


//////////////////////////////////////////////////////////////////////////
//
// Wherever one of their props stands in the city.
//
//////////////////////////////////////////////////////////////////////////
void COutsiderWork::Make(CCityGrid* pcGrid)
{
	SOutsiderWork	sWork;
	SCityProp*		psProp;
	SInt32Vec3		sFine;
	size			uiProps;
	size			ui;
	int32			x;
	int32			y;

	masWork.ReInit();
	for (y = 0; y < pcGrid->GetDepth(); y++)
	{
		for (x = 0; x < pcGrid->GetWidth(); x++)
		{
			for (uiProps = pcGrid->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
			{
				for (ui = 0; ui < NUM_ROWS(gasHours); ui++)
				{
					if (gasHours[ui].uiProp == psProp->uiProp)
					{
						sFine = pcGrid->GetPropPlace(x, y, psProp);
						sWork.sPlace.Init(sFine.x * WALK_UNITS, sFine.y * WALK_UNITS, sFine.z * WALK_UNITS);
						sWork.uiKind = gasHours[ui].uiKind;
						sWork.uiTurn = (uint8)GetPropTurn(psProp);
						sWork.uiDown = (sWork.uiKind == OJ_Cradle) ? FindDown(pcGrid, sFine, psProp->uiProp, sWork.uiTurn) : (uint16)0;
						masWork.Add(&sWork);
					}
				}
				psProp++;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How many storeys down there's nothing hung on the wall or standing by it, and that there's time for in a day.
//
//////////////////////////////////////////////////////////////////////////
uint16 COutsiderWork::FindDown(CCityGrid* pcGrid, SInt32Vec3 sFine, uint16 uiProp, uint8 uiTurn)
{
	SInt32Vec2	sSize;
	int32		iMost;
	int32		iDown;
	int32		x;
	int32		y;
	int32		z;

	sSize = pcGrid->GetPropTable()->Get(uiProp)->asSizes[uiTurn];
	iMost = ((gasHours[OJ_Cradle].uiEnds - gasHours[OJ_Cradle].uiBegins) * TICKS_IN_MINUTE - CRADLE_STOP_TICKS) / (2 * (CRADLE_STOP_TICKS + CRADLE_MOVE_TICKS));
	for (iDown = 1; iDown <= iMost; iDown++)
	{
		for (z = sFine.z - iDown * STOREY_HEIGHT; z < sFine.z - (iDown - 1) * STOREY_HEIGHT; z++)
		{
			if (z < pcGrid->GetGroundHeight(sFine.x / PATTERN_SIZE, sFine.y / PATTERN_SIZE) + CRADLE_LEAST_UP)
			{
				return (uint16)(iDown - 1);
			}
			for (y = sFine.y; y < sFine.y + sSize.y; y++)
			{
				for (x = sFine.x; x < sFine.x + sSize.x; x++)
				{
					if (pcGrid->GetKind(x, y, z) != FK_Air)
					{
						return (uint16)(iDown - 1);
					}
				}
			}
		}
	}
	return (uint16)iMost;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether there's anybody there.  The weekend's when it is for the CCityBehaviour, and a day off is the same whenever it's asked about.
//
//////////////////////////////////////////////////////////////////////////
bool COutsiderWork::IsAtWork(size uiWork, int32 iDay, int32 iMinute)
{
	const SOutsiderHours*	psHours;

	psHours = &gasHours[Get(uiWork)->uiKind];
	return (iMinute >= psHours->uiBegins) && (iMinute < psHours->uiEnds) && (!psHours->bWeekdays || (iDay % DAYS_IN_WEEK < 5)) &&
		(HashMix32((uint32)uiWork * 263u + (uint32)iDay) % 100 < psHours->uiChance);
}


//////////////////////////////////////////////////////////////////////////
//
// How far below its highest place a cradle is, in WALK_UNITS, and whether it's moving.  It stops at each storey on its way down and on its way up, goes down
// again as often as there's time for in a day, and is back at the top before whoever's in it goes home.
//
//////////////////////////////////////////////////////////////////////////
int32 COutsiderWork::GetDown(size uiWork, int32 iDay, int32 iMinute, int32 iTick, bool* pbMoving)
{
	int32	iStorey;
	int32	iOneWay;
	int32	iTicks;
	int32	iAll;

	*pbMoving = false;
	if ((Get(uiWork)->uiDown == 0) || !IsAtWork(uiWork, iDay, iMinute))
	{
		return 0;
	}
	iStorey = CRADLE_STOP_TICKS + CRADLE_MOVE_TICKS;
	iOneWay = Get(uiWork)->uiDown * iStorey;
	iTicks = (iMinute - gasHours[OJ_Cradle].uiBegins) * TICKS_IN_MINUTE + iTick;
	iAll = 2 * iOneWay + CRADLE_STOP_TICKS;		//As long at the bottom as anywhere else.
	if (iTicks / iAll >= (gasHours[OJ_Cradle].uiEnds - gasHours[OJ_Cradle].uiBegins) * TICKS_IN_MINUTE / iAll)
	{
		return 0;
	}
	iTicks %= iAll;
	iTicks = Lesser(iTicks, iAll - 1 - iTicks);		//Up as it went down.
	*pbMoving = iTicks % iStorey >= CRADLE_STOP_TICKS;
	return (iTicks / iStorey * CRADLE_MOVE_TICKS + Greater(0, iTicks % iStorey - CRADLE_STOP_TICKS)) * STOREY_HEIGHT * WALK_UNITS / CRADLE_MOVE_TICKS;
}

