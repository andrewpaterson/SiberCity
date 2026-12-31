/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Atomic.h"
#include "StandardLib/Objects.h"
#include "SiberCityLib/CityMaker.h"
#include "SiberCityLib/CityThreads.h"
#include "SiberCityLib/FootPaths.h"
#include "TestLib/Assert.h"
#include "TestCityHelpers.h"


#define THREADS_MANY	8
#define THREADS_PARTS	1000
#define THREADS_ROUNDS	2000


//Work that counts how often each of its parts is done.
struct STestShare
{
	CCityThreads*	pcThreads;
	int32			aiDone[THREADS_PARTS];
	int32			iWrong;			//Parts done by a thread that isn't one of them.
};


//With what's looked at to fill in what it keeps.
class CTestFootRoom : public CFootRoom
{
public:
	int32	CountWrong(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DoParts(void* pvShare, size uiFrom, size uiEnd)
{
	STestShare*	psShare;
	size		ui;

	psShare = (STestShare*)pvShare;
	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		AtomicAdd(&psShare->aiDone[ui], 1);
	}
	if ((GetCityThread() < 0) || (GetCityThread() >= psShare->pcThreads->NumThreads()))
	{
		AtomicAdd(&psShare->iWrong, 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Work that's shared out in the middle of its own.
//
//////////////////////////////////////////////////////////////////////////
static void DoInside(void* pvShare, size uiFrom, size uiEnd)
{
	size	ui;

	for (ui = uiFrom; ui < uiEnd; ui++)
	{
		((STestShare*)pvShare)->pcThreads->Share(DoParts, pvShare, THREADS_PARTS, 100);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int32 CountNotDone(STestShare* psShare, int32 iTimes)
{
	int32	iWrong;
	size	ui;

	iWrong = psShare->iWrong;
	for (ui = 0; ui < THREADS_PARTS; ui++)
	{
		iWrong += (psShare->aiDone[ui] == iTimes) ? 0 : 1;
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// Every part is done once by the time Share returns, however many threads
// there are, however little there is to do, and however soon the next
// piece of work comes after it.
//
//////////////////////////////////////////////////////////////////////////
static void TestSharedOnce(int32 iThreads)
{
	CCityThreads	cThreads;
	STestShare		sShare;
	int32			i;

	cThreads.Init(iThreads);
	AssertInt(iThreads, cThreads.NumThreads());

	memset(&sShare, 0, sizeof(STestShare));
	sShare.pcThreads = &cThreads;
	for (i = 0; i < THREADS_ROUNDS; i++)
	{
		cThreads.Share(DoParts, &sShare, THREADS_PARTS, 7);
	}
	AssertInt(0, CountNotDone(&sShare, THREADS_ROUNDS));

	memset(sShare.aiDone, 0, sizeof(sShare.aiDone));
	cThreads.Share(DoParts, &sShare, 0, 7);
	cThreads.Share(DoParts, &sShare, 7, 7);
	AssertInt(THREADS_PARTS - 7, CountNotDone(&sShare, 1));
	AssertInt(1, sShare.aiDone[6]);

	memset(sShare.aiDone, 0, sizeof(sShare.aiDone));
	cThreads.Share(DoInside, &sShare, 10, 1);
	AssertInt(0, CountNotDone(&sShare, 10));
	AssertInt(0, GetCityThread());
	cThreads.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Where what it says of where the roads are, how high the ground is, and where there's room, isn't what's found by looking.
//
//////////////////////////////////////////////////////////////////////////
int32 CTestFootRoom::CountWrong(void)
{
	SLayoutCell*	psCell;
	int32			iWrong;
	int32			x;
	int32			y;
	bool			bRoad;

	iWrong = 0;
	for (y = -1; y <= mpcPaths->GetSize()->y; y++)
	{
		for (x = -1; x <= mpcPaths->GetSize()->x; x++)
		{
			psCell = mpcPaths->GetLayout()->GetCell(x, y);
			bRoad = (psCell != NULL) && ((psCell->uiGround == CG_Street) || (psCell->uiGround == CG_Arterial)) && ((psCell->uiMarks & LAYOUT_CROSSING) == 0);
			bRoad = bRoad && (((psCell->uiMarks & LAYOUT_ALONG_X) == 0) || ((psCell->uiMarks & LAYOUT_ALONG_Y) == 0));
			iWrong += (IsRoad(x, y) == bRoad) ? 0 : 1;
		}
	}
	for (y = -1; y <= mpcPaths->GetSize()->y * PATTERN_SIZE; y++)
	{
		for (x = -1; x <= mpcPaths->GetSize()->x * PATTERN_SIZE; x++)
		{
			iWrong += ((GetSurface(x, y) == FindSurface(x, y)) && (HasRoom(x, y) == IsClear(x, y))) ? 0 : 1;
		}
	}
	return iWrong;
}


//////////////////////////////////////////////////////////////////////////
//
// What's kept of where people can stand is so all over a city with hills,
// props and railways, whoever filled it in.
//
//////////////////////////////////////////////////////////////////////////
static void TestRoomKept(void)
{
	CCity			cCity;
	CFootPaths		cPaths;
	CTestFootRoom	cRoom;
	CCityThreads	cThreads;

	cCity.Init();
	MakeCity(&cCity, 2, 160, 160);
	cPaths.Init();
	cPaths.Make(cCity.GetLayout(), cCity.GetGrid());
	cRoom.Init(&cPaths);
	cRoom.Make();
	cRoom.Fill(NULL);
	AssertInt(0, cRoom.CountWrong());
	cRoom.Kill();
	cThreads.Init(4);
	cRoom.Init(&cPaths);
	cRoom.Make();
	cRoom.Fill(&cThreads);
	cThreads.Kill();
	AssertInt(0, cRoom.CountWrong());
	cRoom.Kill();
	cPaths.Kill();
	cCity.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityThreads(void)
{
	BeginTests();
	ObjectsInit();

	TestSharedOnce(1);
	TestSharedOnce(2);
	TestSharedOnce(THREADS_MANY);
	TestRoomKept();

	ObjectsKill(false);
	TestStatistics();
}

