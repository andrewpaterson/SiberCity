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
#include "PersonFace.h"
#include "PythonMath.h"


static const SPaint		gsFaceShadow = {20, 12, 22};
static const SPaint		gsPilotLight = {164, 109, 77};
static const SFaceEyes	gasEyes[] =
{
	{PN_Worker,			0, 2, 4, false,	{{-1, 3, 'b'}, {0, 3, 'b'}, {1, 3, 'b'}, {2, 3, 'b'}, {-1, 4, 'l'}, {1, 4, 'l'}}},
	{PN_Drifter,		0, 2, 1, true,	{{0, 2, 'l'}, {2, 2, 'l'}, {1, 3, 'm'}}},
	{PN_Executive,		0, 2, 0, true,	{{-1, 1, 'l'}, {2, 1, 'l'}, {1, 2, 'm'}}},
	{PN_Singer,			0, 2, 0, true,	{{-1, -1, 'l'}, {1, -1, 'l'}}},
	{PN_Punk,			0, 2, 0, true,	{{-1, -1, 'l'}, {-1, 0, 'l'}, {1, 2, 'm'}, {1, 1, 'l'}, {0, 1, 'l'}, {-1, 1, 'l'}, {1, 3, 'm'}}},
	{PN_Courier,		1, 3, 0, true,	{}},
	{PN_Loader,			1, 3, 0, true,	{}},
	{PN_Operator,		0, 2, 0, true,	{}},
	{PN_Mechanic,		0, 2, 2, false,	{{-1, 1, 'b'}, {0, 1, 'b'}, {1, 1, 'b'}, {2, 1, 'b'}, {3, 1, 'b'}, {1, 2, 'l'}, {-2, 2, 'b'}}},
	{PN_Docker,			0, 2, 2, false,	{{-1, 1, 'b'}, {0, 1, 'b'}, {1, 1, 'b'}, {2, 1, 'b'}, {3, 1, 'b'}, {1, 2, 'l'}}},
	{PN_Seer,			0, 2, 0, false,	{{1, 0, 'l'}, {-1, 0, 'm'}}},
	{PN_Bruiser,		0, 2, 0, true,	{{0, 1, 'l'}, {1, 1, 'l'}, {1, 2, 'l'}, {2, 1, 'l'}, {3, 1, 'm'}, {1, 3, 'm'}}},
	{PN_Grandmother,	0, 2, 0, true,	{{1, 0, 'l'}, {3, 0, 'm'}, {1, 1, 'l'}, {1, 2, 'm'}}},
	{PN_Student,		1, 3, 1, true,	{{1, 2, 'l'}, {3, 2, 'l'}, {2, 3, 'm'}}},
	{PN_Teenager,		0, 2, 2, false,	{{1, 2, 'l'}}},
	{PN_Pilot,			0, 2, 1, false,	{{-1, 1, 'l'}, {1, 1, 'l'}, {1, 2, 'l'}, {2, 2, 'l'}, {3, 2, 'm'}}},
	{PN_Child,			1, 3, 1, false,	{{1, 2, 'l'}, {3, 2, 'l'}}},
	{PN_Schoolchild,	0, 2, 2, false,	{{1, 2, 'l'}}},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static const SFaceEyes* FindOwnEyes(EPaintedPerson ePerson)
{
	for (const SFaceEyes& s : gasEyes)
	{
		if (s.ePerson == ePerson)
		{
			return &s;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SFaceEyes* FindEyes(EPaintedPerson ePerson)
{
	const SFaceEyes*	psEyes;

	psEyes = FindOwnEyes(gasPaintedPeople[ePerson].eHeadOf);
	return (psEyes != NULL) ? psEyes : FindOwnEyes(ePerson);
}


//////////////////////////////////////////////////////////////////////////
//
// How far apart the hues of two colours are.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetHueApart(const SPaint& a, const SPaint& b)
{
	float64	fA;
	float64	fB;

	fA = SumOf(a);
	fB = SumOf(b);
	return fabs(a.r / fA - b.r / fB) + fabs(a.g / fA - b.g / fB) + fabs(a.b / fA - b.b / fB);
}


struct SWeighedPaint
{
	SPaint	sPaint;
	float64	fWeight;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint GetFaceLight(EPaintedPerson ePerson, const CPixels& cHead)
{
	CListOf<SWeighedPaint>	cPaints;
	const SWeighedPaint*	psMost;
	SPaint					sSkin;
	size					ui;

	if (ePerson == PN_Pilot)
	{
		return gsPilotLight;
	}
	sSkin = gasSkins[gasPaintedPeople[ePerson].eSkin];
	for (const SPixelOf<SPaint>& s : cHead)
	{
		if ((s.x < -3) || (s.x > 4) || (s.y < -3) || (s.y > 4) || (s.t.r <= s.t.g + 14) || (s.t.g <= s.t.b) || (GetHueApart(s.t, sSkin) >= .09))
		{
			continue;
		}
		for (ui = 0; (ui < cPaints.Num()) && !IsSame(cPaints[ui].sPaint, s.t); ui++)
		{
		}
		if (ui == cPaints.Num())
		{
			cPaints.Add({s.t, 0});
		}
		cPaints[ui].fWeight += PySquare(SumOf(s.t) / 300.0);
	}
	if (cPaints.Num() == 0)
	{
		return sSkin;	//None of it's seen, as a helmet's closed over it.
	}
	psMost = &cPaints[0];
	for (const SWeighedPaint& s : cPaints)
	{
		psMost = (s.fWeight > psMost->fWeight) ? &s : psMost;
	}
	return psMost->sPaint;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint ShadeFace(const SPaint& sLight, char cShade)
{
	float64	f;

	switch (cShade)
	{
	case 'l':	f = 1;		break;
	case 'm':	f = .80;	break;
	case 'b':	f = .64;	break;
	default:	f = .20;	break;
	}
	return Rgb((int32)(sLight.r * f + (1 - f) * gsFaceShadow.r), (int32)(sLight.g * f + (1 - f) * gsFaceShadow.g), (int32)(sLight.b * f + (1 - f) * gsFaceShadow.b));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPixels MakeNewFace(EPaintedPerson ePerson, const CPixels& cHead)
{
	const SFaceEyes*	psEyes;
	CPixels				cFace;
	SPaint				sLight;
	int32				i;

	cFace = cHead;
	psEyes = FindEyes(ePerson);
	if (psEyes == NULL)
	{
		return cFace;
	}
	sLight = GetFaceLight(ePerson, cHead);
	for (i = 0; (i < MOST_FACE_MENDS) && (psEyes->asMends[i].cShade != 0); i++)
	{
		cFace.Set(psEyes->asMends[i].x, psEyes->asMends[i].y, ShadeFace(sLight, psEyes->asMends[i].cShade));
	}
	if (psEyes->bBrow)
	{
		cFace.Set(psEyes->xNear, psEyes->y - 1, ShadeFace(sLight, 'b'));
		cFace.Set(psEyes->xFar, psEyes->y - 1, ShadeFace(sLight, 'b'));
	}
	cFace.Set(psEyes->xNear, psEyes->y, ShadeFace(sLight, 'e'));
	cFace.Set(psEyes->xFar, psEyes->y, ShadeFace(sLight, 'e'));
	return cFace;
}

