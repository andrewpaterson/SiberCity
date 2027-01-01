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
#include "SiberCityLib/ViewFit.h"
#include "TestLib/Assert.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AssertAreaFit(int32 iWidth, int32 iHeight, int32 iLeastWidth, int32 iLeastHeight, int32 iAreaWidth, int32 iAreaHeight, int32 iTimes)
{
	SInt32Vec2	sArea;
	int32		iActual;

	GetAreaFit(SInt32Vec2(iWidth, iHeight), SInt32Vec2(iLeastWidth, iLeastHeight), &sArea, &iActual);
	AssertInt(iAreaWidth, sArea.x);
	AssertInt(iAreaHeight, sArea.y);
	AssertInt(iTimes, iActual);
	AssertTrue((sArea.x * iTimes >= iWidth) && (sArea.y * iTimes >= iHeight));
	AssertTrue((sArea.x * iTimes < iWidth + 9 * iTimes) && (sArea.y * iTimes < iHeight + iTimes));
}


//////////////////////////////////////////////////////////////////////////
//
// Whatever the size of the space the area fills it, with no more than its edges
// left over.
//
//////////////////////////////////////////////////////////////////////////
void TestViewFitArea(void)
{
	AssertAreaFit(1280, 1040, 640, 480, 640, 520, 2);
	AssertAreaFit(1280, 1040, 320, 240, 320, 260, 4);
	AssertAreaFit(1920, 1080, 640, 480, 960, 540, 2);
	AssertAreaFit(2560, 1440, 640, 480, 856, 480, 3);
	AssertAreaFit(1279, 1039, 640, 480, 1280, 1039, 1);
	AssertAreaFit(1283, 963, 640, 480, 648, 482, 2);
	AssertAreaFit(300, 200, 640, 480, 304, 200, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The mark's in the middle but by the edges, and a map with room to spare is.
//
//////////////////////////////////////////////////////////////////////////
void TestViewFitScroll(void)
{
	AssertInt(192, GetMapScroll(288, 576, 192));
	AssertInt(0, GetMapScroll(0, 576, 192));
	AssertInt(0, GetMapScroll(96, 576, 192));
	AssertInt(1, GetMapScroll(97, 576, 192));
	AssertInt(384, GetMapScroll(575, 576, 192));
	AssertInt(0, GetMapScroll(400, 576, 576));
	AssertInt(-12, GetMapScroll(400, 576, 600));
}


//////////////////////////////////////////////////////////////////////////
//
// It stays as it is until the mark would go out of sight.
//
//////////////////////////////////////////////////////////////////////////
void TestViewFitKeepScroll(void)
{
	AssertInt(192, KeepMapScroll(192, 288, 576, 192));
	AssertInt(192, KeepMapScroll(192, 192, 576, 192));
	AssertInt(192, KeepMapScroll(192, 383, 576, 192));
	AssertInt(193, KeepMapScroll(192, 384, 576, 192));
	AssertInt(150, KeepMapScroll(192, 150, 576, 192));
	AssertInt(0, KeepMapScroll(192, -40, 576, 192));
	AssertInt(384, KeepMapScroll(192, 700, 576, 192));
	AssertInt(-12, KeepMapScroll(5, 400, 576, 600));
}


//////////////////////////////////////////////////////////////////////////
//
// The mark goes about in what's shown with the map as it is, and only once it's out of sight is it in the middle.
//
//////////////////////////////////////////////////////////////////////////
void TestViewFitStayScroll(void)
{
	AssertInt(192, StayMapScroll(192, 288, 576, 192));
	AssertInt(192, StayMapScroll(192, 192, 576, 192));
	AssertInt(192, StayMapScroll(192, 383, 576, 192));
	AssertInt(288, StayMapScroll(192, 384, 576, 192));
	AssertInt(95, StayMapScroll(192, 191, 576, 192));
	AssertInt(0, StayMapScroll(192, 20, 576, 192));
	AssertInt(384, StayMapScroll(192, 560, 576, 192));
	AssertInt(-12, StayMapScroll(5, 400, 576, 600));

	//There may be less of the map to show from there than there's room for now.
	AssertInt(276, StayMapScroll(384, 400, 576, 300));
}


//////////////////////////////////////////////////////////////////////////
//
// Pulled by hand it goes anywhere on the map, whatever's marked, and one with room to spare stays in the middle.
//
//////////////////////////////////////////////////////////////////////////
void TestViewFitPullScroll(void)
{
	AssertInt(192, PullMapScroll(192, 576, 192));
	AssertInt(0, PullMapScroll(-30, 576, 192));
	AssertInt(384, PullMapScroll(500, 576, 192));
	AssertInt(0, PullMapScroll(40, 576, 576));
	AssertInt(-12, PullMapScroll(40, 576, 600));
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell's picture is 80 pixels wide and its ground 40 high.
//
//////////////////////////////////////////////////////////////////////////
void TestViewFitReach(void)
{
	AssertInt(4, GetAreaReach(SInt32Vec2(640, 480)).x);
	AssertInt(6, GetAreaReach(SInt32Vec2(640, 480)).y);
	AssertInt(2, GetAreaReach(SInt32Vec2(320, 240)).x);
	AssertInt(3, GetAreaReach(SInt32Vec2(320, 240)).y);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestViewFit(void)
{
	BeginTests();

	TestViewFitArea();
	TestViewFitScroll();
	TestViewFitKeepScroll();
	TestViewFitStayScroll();
	TestViewFitPullScroll();
	TestViewFitReach();

	TestStatistics();
}

