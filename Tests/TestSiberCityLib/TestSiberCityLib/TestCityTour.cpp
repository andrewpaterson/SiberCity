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
#include "BaseLib/GlobalMemory.h"
#include "SiberCityLib/CityUnits.h"
#include "SiberCityLib/SightBlobs.h"
#include "TestLib/Assert.h"


static SInt32Vec3 GetCellMiddle(int32 x, int32 y) { return SInt32Vec3(x * TRAFFIC_CELL + TRAFFIC_CELL / 2, y * TRAFFIC_CELL + TRAFFIC_CELL / 2, 0); }


/** The most that are together come first, wherever the blocks' edges are, each is counted once, and those on their own aren't at all. **/
static void TestSightBlobs(void)
{
	CSightBlobs		cBlobs;
	SSightBlob		sBlob;
	int32			i;

	cBlobs.Init(SInt32Vec2(64, 48), 4);
	AssertFalse(cBlobs.TakeMost(0, &sBlob));
	for (i = 0; i < 5; i++)
	{
		cBlobs.Add(GetCellMiddle(13 + i, 20), (uint16)i);  //Over the edge between two blocks.
	}
	for (i = 0; i < 3; i++)
	{
		cBlobs.Add(GetCellMiddle(62, 45 + i), (uint16)(10 + i));
	}
	cBlobs.Add(GetCellMiddle(40, 20), 20);
	cBlobs.Add(SInt32Vec3(-TRAFFIC_CELL, TRAFFIC_CELL, 0), 21);  //On its way in.

	AssertTrue(cBlobs.TakeMost(2, &sBlob));
	AssertInt(5, sBlob.iMany);
	AssertInt(2, cBlobs.GetPoint(sBlob.uiPoint)->uiWho);
	AssertTrue(cBlobs.TakeMost(2, &sBlob));
	AssertInt(3, sBlob.iMany);
	AssertInt(11, cBlobs.GetPoint(sBlob.uiPoint)->uiWho);
	AssertFalse(cBlobs.TakeMost(2, &sBlob));
	AssertTrue(cBlobs.TakeMost(1, &sBlob));
	AssertTrue(cBlobs.TakeMost(1, &sBlob));
	AssertInt(1, sBlob.iMany);
	AssertFalse(cBlobs.TakeMost(1, &sBlob));
	cBlobs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void TestCityTour(void)
{
	BeginTests();

	TestSightBlobs();

	TestStatistics();
}

