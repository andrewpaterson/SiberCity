/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "SiberCityLib/CityNumbers.h"
#include "PersonCutout.h"


#define CHIN_PIXELS		10


struct SSpot
{
	int32	x;
	int32	y;
	SPaint	sPaint;
};


//A chin between the face and the collar, from the head's joint.
static const SSpot	gasChin[CHIN_PIXELS] =
{
	{0, 5, {153, 120, 101}}, {1, 5, {153, 120, 101}}, {2, 5, {153, 120, 101}}, {3, 5, {83, 68, 63}},
	{0, 6, {107, 77, 60}}, {1, 6, {153, 120, 101}}, {2, 6, {107, 77, 60}},
	{0, 7, {57, 33, 23}}, {1, 7, {57, 33, 23}}, {2, 7, {57, 33, 23}},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsGrey(const SPaint& c, int32 iLeast = 100)
{
	return (Spread(c) < 50) && (MostOf(c) > iLeast);
}


//////////////////////////////////////////////////////////////////////////
//
// The collar's steel, and there's a chin over it, or it looks like a beard.
//
//////////////////////////////////////////////////////////////////////////
static void MendWorker(CPixels* pcMended, const CPixels& cPixels, const SPoint& sHead)
{
	const SPaint*	psPaint;

	for (const SPixelOf<SPaint>& s : cPixels)
	{
		if ((sHead.y + 4 <= s.y) && (s.y <= sHead.y + 7) && (-5 <= s.x - sHead.x) && (s.x - sHead.x <= 4) && (s.t.r > s.t.b * 1.8) && (s.t.r > 50) && !((128 < s.t.r) && (s.t.r < 178) && (s.t.b > 70)))
		{
			pcMended->Set(s.At(), (s.t.r > 150) ? Rgb(75, 89, 108) : Rgb(42, 49, 64));
		}
	}
	for (const SSpot& s : gasChin)
	{
		psPaint = cPixels.Get(sHead.x + s.x, sHead.y + s.y);
		if ((psPaint != NULL) && ((psPaint->r > psPaint->b * 1.8) || (MostOf(*psPaint) < 80)))
		{
			pcMended->Set(sHead.x + s.x, sHead.y + s.y, s.sPaint);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The collar's the cardigan's, not white.
//
//////////////////////////////////////////////////////////////////////////
static void MendGrandmother(CPixels* pcMended, const CPixels& cPixels, const SPoint& sHead)
{
	for (const SPixelOf<SPaint>& s : cPixels)
	{
		if ((sHead.y + 4 <= s.y) && (s.y <= sHead.y + 6) && (abs(s.x - sHead.x) <= 5) && IsGrey(s.t))
		{
			pcMended->Set(s.At(), (MostOf(s.t) > 150) ? Rgb(105, 56, 47) : Rgb(70, 42, 38));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A dark pleated skirt and thick black tights, not a long blue coat over bare legs.
//
//////////////////////////////////////////////////////////////////////////
static void MendTeenager(CPixels* pcMended, const CPixels& cPixels, int32 yTop)
{
	int32	iDown;
	int32	iGrey;

	for (const SPixelOf<SPaint>& s : cPixels)
	{
		iDown = s.y - yTop;
		if ((iDown >= 23) && (s.t.b > s.t.r + 18) && (s.t.b > 50) && (iDown < 36))
		{
			iGrey = Lesser(66, 20 + s.t.b / 4);
			pcMended->Set(s.At(), Rgb(iGrey, iGrey, iGrey + 7));
		}
		else if ((iDown >= 26) && (s.t.r > s.t.b + 20) && (s.t.r > 45))
		{
			pcMended->Set(s.At(), Rgb(30, 29, 36));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Dark shoes and socks.
//
//////////////////////////////////////////////////////////////////////////
static void MendSchoolchild(CPixels* pcMended, const CPixels& cPixels, int32 yTop)
{
	int32	iDown;

	for (const SPixelOf<SPaint>& s : cPixels)
	{
		iDown = s.y - yTop;
		if ((iDown >= 27) && IsGrey(s.t, 60))
		{
			pcMended->Set(s.At(), (MostOf(s.t) > 95) ? Rgb(38, 42, 58) : Rgb(24, 27, 38));
		}
		else if ((iDown >= 31) && (s.t.r > s.t.b + 25) && (s.t.r > 100))
		{
			pcMended->Set(s.At(), Rgb(30, 36, 60));
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels MendPerson(EPaintedPerson ePerson, bool bBack, const CPixels& cPixels, const SPoint& sHead, int32 yTop)
{
	CPixels	cMended;

	cMended = cPixels;
	if ((ePerson == PN_Worker) && !bBack)
	{
		MendWorker(&cMended, cPixels, sHead);
	}
	if ((ePerson == PN_Grandmother) && !bBack)
	{
		MendGrandmother(&cMended, cPixels, sHead);
	}
	if ((ePerson == PN_Teenager) && bBack)
	{
		MendTeenager(&cMended, cPixels, sHead.y + yTop);
	}
	if ((ePerson == PN_Schoolchild) && bBack)
	{
		MendSchoolchild(&cMended, cPixels, sHead.y + yTop);
	}
	return cMended;
}

