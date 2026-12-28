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
#include <math.h>
#include <string.h>
#include "PythonMath.h"
#include "ModelPaints.h"
#include "NeonModels.h"


#define TUBE_LINES		24
#define TUBE_POINTS		64
#define TUBE_ARC		14
#define CAR_SIGN_WIDE	14
#define CAR_SIGN_HIGH	7
#define TUBE_NONE		9.0		//How far away a tube is that a sign hasn't got.


//Tubes of one colour, each a line from point to point across a sign.
struct STubes
{
	int32	iLines;
	int32	iPoints;
	int32	aiEnds[TUBE_LINES];		//The point after the last of each.
	float64	afX[TUBE_POINTS];
	float64	afY[TUBE_POINTS];
};


//A design, with the first tubes and the second's.
struct SSignDesign
{
	const char*	szName;
	bool		bBlade;			//It stands out from the wall, and is seen from both sides.
	int32		iWide;			//Along the wall, or out from it.
	int32		iHigh;
	void		(*Make)(STubes* psFirst, STubes* psSecond);
};


//A colour, and the one that goes with it for the part of a sign that's another tube.
struct SNeonColour
{
	const char*	szName;
	SPaint		sColour;
	SPaint		sOther;
};


const SPaint	gsBoard = {17, 24, 30, false};
const SPaint	gsFrame = {54, 68, 72, false};
const SPaint	gsDull = {34, 44, 50, false};
const SPaint	gsWhite = {255, 255, 255, false};


const SNeonColour	gasNeonColours[] =
{
	{"pink", {255, 74, 172, false}, {84, 232, 250, false}},
	{"cyan", {84, 232, 250, false}, {255, 74, 172, false}},
	{"violet", {168, 96, 255, false}, {255, 172, 66, false}},
	{"green", {136, 250, 96, false}, {255, 74, 172, false}},
	{"red", {255, 66, 62, false}, {255, 172, 66, false}},
	{"amber", {255, 172, 66, false}, {84, 232, 250, false}},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddPoint(STubes* psTubes, float64 x, float64 y)
{
	psTubes->afX[psTubes->iPoints] = x;
	psTubes->afY[psTubes->iPoints] = y;
	psTubes->iPoints++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void EndLine(STubes* psTubes)
{
	psTubes->aiEnds[psTubes->iLines] = psTubes->iPoints;
	psTubes->iLines++;
}


//////////////////////////////////////////////////////////////////////////
//
// A tube through each point of a list: x, y, x, y...
//
//////////////////////////////////////////////////////////////////////////
template<class... Args>
static void AddLine(STubes* psTubes, Args... args)
{
	const float64	af[] = {(float64)args...};
	size			ui;

	for (ui = 0; ui < sizeof...(args); ui += 2)
	{
		AddPoint(psTubes, af[ui], af[ui + 1]);
	}
	EndLine(psTubes);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddArc(STubes* psTubes, float64 x, float64 y, float64 fAcross, float64 fUp, float64 fFrom, float64 fTo, int32 iPieces = TUBE_ARC)
{
	float64	fRound;
	int32	i;

	for (i = 0; i <= iPieces; i++)
	{
		fRound = PyRadians(fFrom + (fTo - fFrom) * i / iPieces);
		AddPoint(psTubes, x + fAcross * cos(fRound), y + fUp * sin(fRound));
	}
	EndLine(psTubes);
}


//////////////////////////////////////////////////////////////////////////
//
// How far a place is from the nearest tube.
//
//////////////////////////////////////////////////////////////////////////
static float64 GetDistance(const STubes& sTubes, float64 u, float64 v)
{
	float64	fNearest;
	float64	dx;
	float64	dy;
	float64	fLength;
	float64	k;
	int32	iLine;
	int32	i;

	fNearest = (sTubes.iLines == 0) ? TUBE_NONE : 1e9;
	i = 0;
	for (iLine = 0; iLine < sTubes.iLines; iLine++)
	{
		for (; i + 1 < sTubes.aiEnds[iLine]; i++)
		{
			dx = sTubes.afX[i + 1] - sTubes.afX[i];
			dy = sTubes.afY[i + 1] - sTubes.afY[i];
			fLength = dx * dx + dy * dy;
			k = (fLength != 0) ? PyGreater(0, PyLesser(1, ((u - sTubes.afX[i]) * dx + (v - sTubes.afY[i]) * dy) / fLength)) : 0;
			fNearest = PyLesser(fNearest, PyHypot(u - sTubes.afX[i] - k * dx, v - sTubes.afY[i] - k * dy));
		}
		i++;
	}
	return fNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// The colour of a place on a sign: a tube is nearly white along its middle, and its board is lit beside it.
//
//////////////////////////////////////////////////////////////////////////
static SPaint GetTubes(float64 u, float64 v, const STubes& sFirst, const STubes& sSecond, const SPaint& sColour, const SPaint& sOther, const SPaint& sBack)
{
	SPaint	sNearest;
	float64	fFirst;
	float64	fSecond;
	float64	f;

	fFirst = GetDistance(sFirst, u, v);
	fSecond = GetDistance(sSecond, u, v);
	f = (fFirst <= fSecond) ? fFirst : fSecond;
	sNearest = (fFirst <= fSecond) ? sColour : sOther;
	if (f < .11)
	{
		return Blend(sNearest, gsWhite, .62);
	}
	if (f < .27)
	{
		return sNearest;
	}
	if (sBack.bOpen)
	{
		return Open();
	}
	return Blend(sBack, sNearest, (f < .55) ? .34 : ((f < 1) ? .16 : .05));
}


//////////////////////////////////////////////////////////////////////////
//
// The strokes of one of nine letters that nobody can read, each on 2 by 2.
//
//////////////////////////////////////////////////////////////////////////
static void GetGlyph(STubes* psGlyph, int32 iGlyph)
{
	memset(psGlyph, 0, sizeof(STubes));
	switch (iGlyph)
	{
	case 0:
		AddLine(psGlyph, 0, 2, 2, 2);
		AddLine(psGlyph, 1, 2, 1, .8, .2, 0);
		AddLine(psGlyph, 0, 1.1, 2, 1.1);
		break;
	case 1:
		AddLine(psGlyph, 0, 1.9, 2, 1.9, 1.7, .8, .6, 0);
		AddLine(psGlyph, .9, 1.3, .9, .9);
		break;
	case 2:
		AddLine(psGlyph, .2, 2, 0, 1);
		AddLine(psGlyph, .2, 1.7, 1.9, 1.7, 1.5, .6, .6, 0);
		break;
	case 3:
		AddLine(psGlyph, 0, 1.6, 2, 1.6);
		AddLine(psGlyph, .6, 2.1, .6, .8);
		AddLine(psGlyph, 1.5, 2.1, 1.5, .9, .7, 0);
		break;
	case 4:
		AddLine(psGlyph, 0, 2, 2, 2, 2, 0, 0, 0, 0, 2);
		AddLine(psGlyph, 0, 1, 2, 1);
		break;
	case 5:
		AddLine(psGlyph, .1, 1.9, 1.9, 1.9);
		AddLine(psGlyph, 1, 1.9, 1, 0);
		AddLine(psGlyph, .1, 0, 1.9, 0);
		break;
	case 6:
		AddLine(psGlyph, 0, 0, 1, 2, 2, 0);
		AddLine(psGlyph, .5, .8, 1.5, .8);
		break;
	case 7:
		AddLine(psGlyph, 1, 2.1, 1, 0);
		AddLine(psGlyph, 0, 1.4, 2, 1.4);
		AddLine(psGlyph, .2, .2, .2, .8);
		AddLine(psGlyph, 1.8, .2, 1.8, .8);
		break;
	default:
		AddLine(psGlyph, 0, 2, .4, 1.3);
		AddLine(psGlyph, .9, 2, 1.2, 1.4);
		AddLine(psGlyph, 2, 2, 1.6, .8, .4, 0);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Letters one after another, each so far across and down from the last.
//
//////////////////////////////////////////////////////////////////////////
template<class... Args>
static void AddGlyphs(STubes* psTubes, float64 x, float64 y, float64 fAcross, float64 fDown, float64 fScale, Args... args)
{
	const int32	ai[] = {args...};
	STubes		sGlyph;
	int32		iPoint;
	int32		iLine;
	int32		i;

	for (i = 0; i < (int32)sizeof...(args); i++)
	{
		GetGlyph(&sGlyph, ai[i]);
		iPoint = 0;
		for (iLine = 0; iLine < sGlyph.iLines; iLine++)
		{
			for (; iPoint < sGlyph.aiEnds[iLine]; iPoint++)
			{
				AddPoint(psTubes, x + i * fAcross + sGlyph.afX[iPoint] * fScale, y + i * fDown + sGlyph.afY[iPoint] * fScale);
			}
			EndLine(psTubes);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBowl(STubes* psFirst, STubes* psSecond)
{
	AddLine(psFirst, .6, 2.8, 5.4, 2.8);
	AddArc(psFirst, 3, 2.8, 2.2, 2.2, 180, 360);
	AddLine(psFirst, 2, .55, 4, .55);
	AddLine(psSecond, 1.9, 3.5, 1.6, 4.2, 2, 4.7, 1.7, 5.4);
	AddLine(psSecond, 3.2, 3.5, 2.9, 4.2, 3.3, 4.7, 3, 5.4);
	AddLine(psSecond, 4, 3.1, 5.5, 5.4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeEye(STubes* psFirst, STubes* psSecond)
{
	AddArc(psFirst, 3.5, .6, 3.2, 3.6, 20, 160);
	AddArc(psFirst, 3.5, 4.4, 3.2, 3.6, 200, 340);
	AddArc(psSecond, 3.5, 2.5, 1, 1, 0, 360);
	AddArc(psSecond, 3.5, 2.5, .25, .25, 0, 360);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDice(STubes* psFirst, STubes* psSecond)
{
	AddLine(psFirst, .6, .6, 3.6, .6, 3.6, 3.6, .6, 3.6, .6, .6);
	AddLine(psFirst, .6, 3.6, 2, 5.2, 5.2, 5.2, 3.6, 3.6);
	AddLine(psFirst, 5.2, 5.2, 5.2, 2, 3.6, .6);
	AddArc(psSecond, 1.3, 1.3, .2, .2, 0, 360, 6);
	AddArc(psSecond, 2.1, 2.1, .2, .2, 0, 360, 6);
	AddArc(psSecond, 2.9, 2.9, .2, .2, 0, 360, 6);
	AddArc(psSecond, 4.4, 2.9, .2, .2, 0, 360, 6);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGlass(STubes* psFirst, STubes* psSecond)
{
	AddLine(psFirst, .5, 5.2, 4.5, 5.2, 2.5, 2.7, .5, 5.2);
	AddLine(psFirst, 2.5, 2.7, 2.5, .6);
	AddLine(psFirst, 1.4, .6, 3.6, .6);
	AddLine(psSecond, 1.3, 4.3, 3.7, 4.3);
	AddArc(psSecond, 3.3, 4.9, .4, .4, 0, 360, 8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeArrow(STubes* psFirst, STubes* psSecond)
{
	AddLine(psFirst, .6, 1.7, 4, 1.7, 4, .6, 6.5, 2.5, 4, 4.4, 4, 3.3, .6, 3.3, .6, 1.7);
	AddLine(psSecond, 1.3, 2.5, 5, 2.5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBolt(STubes* psFirst, STubes* psSecond)
{
	AddLine(psFirst, 3.2, 5.5, 1, 2.7, 2.5, 2.7, 1.7, .5, 4.2, 3.4, 2.6, 3.4, 3.2, 5.5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCross(STubes* psFirst, STubes* psSecond)
{
	AddLine(psFirst, 1.7, .5, 3.3, .5, 3.3, 1.7, 4.5, 1.7, 4.5, 3.3, 3.3, 3.3, 3.3, 4.5, 1.7, 4.5, 1.7, 3.3, .5, 3.3, .5, 1.7, 1.7, 1.7, 1.7, .5);
	AddLine(psSecond, 2.5, 1.4, 2.5, 3.6);
	AddLine(psSecond, 1.4, 2.5, 3.6, 2.5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWords(STubes* psFirst, STubes* psSecond)
{
	AddGlyphs(psFirst, .5, 1, 2.2, 0, .85, 0, 1, 4);
	AddLine(psSecond, .4, .5, 6.6, .5);
	AddLine(psSecond, .4, 3.5, 6.6, 3.5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeMoreWords(STubes* psFirst, STubes* psSecond)
{
	AddGlyphs(psFirst, .5, 1.1, 2.2, 0, .85, 3, 6, 2);
	AddLine(psSecond, .4, .4, 6.6, .4, 6.6, 3.6, .4, 3.6, .4, .4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBladeWords(STubes* psFirst, STubes* psSecond)
{
	AddGlyphs(psFirst, .6, 9.2, 0, -2.8, .9, 0, 3, 5, 1);
	AddLine(psSecond, .25, .3, .25, 11.7);
	AddLine(psSecond, 2.75, .3, 2.75, 11.7);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBladeBowl(STubes* psFirst, STubes* psSecond)
{
	AddGlyphs(psFirst, 1, 3.4, 0, -2.7, 1, 2, 7);
	AddLine(psFirst, .5, 8.4, 3.5, 8.4);
	AddArc(psFirst, 2, 8.4, 1.4, 1.5, 180, 360);
	AddLine(psSecond, 1.4, 9, 1.2, 9.8, 1.6, 10.4, 1.4, 11.2);
	AddLine(psSecond, 2.5, 9, 2.3, 9.8, 2.7, 10.4, 2.5, 11.2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBladeArrow(STubes* psFirst, STubes* psSecond)
{
	AddLine(psFirst, 1.3, 11.3, 2.7, 11.3, 2.7, 4, 3.6, 4, 2, .7, .4, 4, 1.3, 4, 1.3, 11.3);
	AddLine(psSecond, 2, 10.4, 2, 9.4);
	AddLine(psSecond, 2, 8.6, 2, 7.6);
	AddLine(psSecond, 2, 6.8, 2, 5.8);
	AddLine(psSecond, 2, 5, 2, 2.4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBladeEye(STubes* psFirst, STubes* psSecond)
{
	AddGlyphs(psFirst, 1, 3.6, 0, -2.8, 1, 8, 5);
	AddArc(psFirst, 2, 6.7, 1.8, 2.9, 25, 155);
	AddArc(psFirst, 2, 10.5, 1.8, 2.9, 205, 335);
	AddArc(psSecond, 2, 8.6, .6, .6, 0, 360, 10);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBladeLong(STubes* psFirst, STubes* psSecond)
{
	AddGlyphs(psFirst, .6, 17.9, 0, -3.3, .9, 4, 1, 0, 6, 3, 8);
	AddLine(psSecond, .25, .4, 2.75, .4, 2.75, 20.6, .25, 20.6, .25, .4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBladeBars(STubes* psFirst, STubes* psSecond)
{
	const float64	afHeights[] = {15.2, 16.1, 17, 17.9, 18.8, 19.7};
	int32			i;

	AddGlyphs(psFirst, .6, 11.4, 0, -4.4, .9, 5, 2, 7);
	for (i = 0; i < 6; i++)
	{
		AddLine(psSecond, .4, afHeights[i], 2.6, afHeights[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBanner(STubes* psFirst, STubes* psSecond)
{
	AddGlyphs(psFirst, .7, 1.5, 2, 0, .95, 1, 5, 8);
	AddLine(psSecond, .3, .4, 6.7, .4, 6.7, 4.6, .3, 4.6, .3, .4);
}


//Those flat on a wall are 7 by 6 at the most.
const SSignDesign	gasSigns[] =
{
	{"bowl", false, 6, 6, MakeBowl},
	{"eye", false, 7, 5, MakeEye},
	{"dice", false, 6, 6, MakeDice},
	{"glass", false, 5, 6, MakeGlass},
	{"arrow", false, 7, 5, MakeArrow},
	{"bolt", false, 5, 6, MakeBolt},
	{"cross", false, 5, 5, MakeCross},
	{"words", false, 7, 4, MakeWords},
	{"more words", false, 7, 4, MakeMoreWords},
	{"blade words", true, 3, 12, MakeBladeWords},
	{"blade bowl", true, 4, 12, MakeBladeBowl},
	{"blade arrow", true, 4, 12, MakeBladeArrow},
	{"blade eye", true, 4, 12, MakeBladeEye},
	{"blade long", true, 3, 21, MakeBladeLong},
	{"blade bars", true, 3, 21, MakeBladeBars},
	{"banner", true, 7, 5, MakeBanner},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddFlatSign(CSolids* pcParts, const SSignDesign* psDesign, const STubes& sFirst, const STubes& sSecond, const SPaint& sColour, const SPaint& sOther, bool bLit)
{
	float64	x;

	x = (8 - psDesign->iWide) / 2.0;
	pcParts->Box(x, 0, 0, x + psDesign->iWide, .8, psDesign->iHigh, [=](const SPoint& p, const SPoint& n)
	{
		return (n.y > .5) ? GetTubes(p.x - x, p.z, sFirst, sSecond, sColour, sOther, gsBoard) : gsFrame;
	}, FK_NeonSign)->Keep(bLit);
}


//////////////////////////////////////////////////////////////////////////
//
// Out from the wall on two brackets.
//
//////////////////////////////////////////////////////////////////////////
static void AddBladeSign(CSolids* pcParts, const SSignDesign* psDesign, const STubes& sFirst, const STubes& sSecond, const SPaint& sColour, const SPaint& sOther, bool bLit)
{
	int32	iWide;
	int32	z;
	int32	i;

	iWide = psDesign->iWide;
	pcParts->Box(3.55, .9, 0, 4.45, .9 + iWide, psDesign->iHigh, [=](const SPoint& p, const SPoint& n)
	{
		if (fabs(n.x) > .5)
		{
			return GetTubes((n.x > 0) ? .9 + iWide - p.y : p.y - .9, p.z, sFirst, sSecond, sColour, sOther, gsBoard);
		}
		return (n.z > .5) ? gsFrame : Blend(gsDull, sColour, .25);
	}, FK_NeonSign)->Keep(bLit);
	for (i = 0; i < 2; i++)
	{
		z = (int32)(psDesign->iHigh * ((i == 0) ? .15 : .8));
		pcParts->Box(3.5, 0, z, 4.5, 1, z + 1, gsFrame, FK_SteelGirder);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddSign(CSolids* pcParts, const SSignDesign* psDesign, const SPaint& sColour, const SPaint& sOther, bool bLit)
{
	STubes	sFirst;
	STubes	sSecond;

	memset(&sFirst, 0, sizeof(STubes));
	memset(&sSecond, 0, sizeof(STubes));
	psDesign->Make(&sFirst, &sSecond);
	if (psDesign->bBlade)
	{
		AddBladeSign(pcParts, psDesign, sFirst, sSecond, sColour, sOther, bLit);
	}
	else
	{
		AddFlatSign(pcParts, psDesign, sFirst, sSecond, sColour, sOther, bLit);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddNeonSign(CSolids* pcParts, const char* szDesign, const SPaint& sColour, const SPaint& sOther, bool bLit)
{
	size	ui;

	for (ui = 0; ui < sizeof(gasSigns) / sizeof(gasSigns[0]); ui++)
	{
		if (strcmp(gasSigns[ui].szName, szDesign) == 0)
		{
			AddSign(pcParts, &gasSigns[ui], sColour, sOther, bLit);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A tube along a wall.
//
//////////////////////////////////////////////////////////////////////////
static void AddTubeAlong(CSolids* pcParts, const SPaint& sColour)
{
	pcParts->Box(0, 0, 0, 8, .5, .9, [=](const SPoint& p, const SPoint& n)
	{
		if ((n.z > .5) || (p.z < .25))
		{
			return gsDull;
		}
		return ((.45 < p.z) && (p.z < .68)) ? Blend(sColour, gsWhite, .55) : sColour;
	}, FK_NeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddDoorway(CSolids* pcParts, const SPaint& sColour)
{
	STubes	sFirst;
	STubes	sSecond;

	memset(&sFirst, 0, sizeof(STubes));
	memset(&sSecond, 0, sizeof(STubes));
	AddLine(&sFirst, .5, 0, .5, 10.6, 6.5, 10.6, 6.5, 0);
	pcParts->Picture(SPoint(.5, .25, 0), SPoint(7.5, .25, 0), SPoint(.5, .25, 11.4), [=](float64 u, float64 v) { return GetTubes(u, v, sFirst, sSecond, sColour, sColour, Open()); })->Keep();
	pcParts->Room(0, 0, 0, 1, 1, 12, FK_NeonTube);
	pcParts->Room(7, 0, 0, 8, 1, 12, FK_NeonTube);
	pcParts->Room(1, 0, 10, 7, 1, 12, FK_NeonTube);
}


//////////////////////////////////////////////////////////////////////////
//
// Up the corner of a building, a storey of it: a thin tube in clips, on a dark board.
//
//////////////////////////////////////////////////////////////////////////
static void AddUpright(CSolids* pcParts, const SPaint& sColour)
{
	pcParts->Box(6.9, 0, 0, 8, .2, 16, gsBoard, FK_NeonTube)->Keep();
	pcParts->Box(7.2, .2, 0, 7.75, .7, 16, [=](const SPoint& p, const SPoint& n)
	{
		if (PyMod(p.z, 8) < .6)
		{
			return gsFrame;
		}
		return ((n.y > .5) && (7.35 < p.x) && (p.x < 7.6)) ? Blend(sColour, gsWhite, .5) : sColour;
	}, FK_NeonTube)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static CModel* AddNeonModel(CModels* pcModels, const char* szDesign, const char* szColour)
{
	CModel*	pcModel;
	CChars	szName;

	szName.Init("neon ");
	szName.Append(szDesign);
	szName.Append(" ");
	szName.Append(szColour);
	pcModel = pcModels->Add(szName.Text(), 1, 1, 2);
	szName.Kill();
	return pcModel;
}


//////////////////////////////////////////////////////////////////////////
//
// Each design in every colour, one prop after another, so that a design's number and then a colour's says which.
//
//////////////////////////////////////////////////////////////////////////
void AddNeonModels(CModels* pcModels)
{
	const int32			iColours = sizeof(gasNeonColours) / sizeof(gasNeonColours[0]);
	const SNeonColour*	psColour;
	size				ui;
	int32				i;

	for (ui = 0; ui < sizeof(gasSigns) / sizeof(gasSigns[0]); ui++)
	{
		for (i = 0; i < iColours; i++)
		{
			psColour = &gasNeonColours[i];
			AddSign(AddNeonModel(pcModels, gasSigns[ui].szName, psColour->szName), &gasSigns[ui], psColour->sColour, psColour->sOther, true);
		}
	}
	for (i = 0; i < iColours; i++)
	{
		AddTubeAlong(AddNeonModel(pcModels, "tube", gasNeonColours[i].szName), gasNeonColours[i].sColour);
	}
	for (i = 0; i < iColours; i++)
	{
		AddDoorway(AddNeonModel(pcModels, "doorway", gasNeonColours[i].szName), gasNeonColours[i].sColour);
	}
	for (i = 0; i < iColours; i++)
	{
		AddUpright(AddNeonModel(pcModels, "upright", gasNeonColours[i].szName), gasNeonColours[i].sColour);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A car from its side: its body, and its wheels and window.
//
//////////////////////////////////////////////////////////////////////////
static void MakeCarTubes(STubes* psFirst, STubes* psSecond, STubes* psOut)
{
	memset(psFirst, 0, sizeof(STubes));
	memset(psSecond, 0, sizeof(STubes));
	memset(psOut, 0, sizeof(STubes));
	AddLine(psFirst, 2.1, 1.7, 1, 1.7, 1, 3.4, 3.1, 3.8, 4.6, 5.9, 8.2, 5.9, 10, 3.8, 12.7, 3.3, 13, 1.7, 11.8, 1.7);
	AddLine(psFirst, 5.1, 1.7, 8.8, 1.7);
	AddArc(psSecond, 3.6, 1.7, 1, 1, 0, 360);
	AddArc(psSecond, 10.3, 1.7, 1, 1, 0, 360);
	AddLine(psSecond, 4.5, 3.9, 5.2, 5.1, 7.8, 5.1, 8.8, 3.9, 4.5, 3.9);
}


//////////////////////////////////////////////////////////////////////////
//
// The same, with one wheel out, and some of its roof and its boot.
//
//////////////////////////////////////////////////////////////////////////
static void MakeOldCarTubes(STubes* psFirst, STubes* psSecond, STubes* psOut)
{
	memset(psFirst, 0, sizeof(STubes));
	memset(psSecond, 0, sizeof(STubes));
	memset(psOut, 0, sizeof(STubes));
	AddLine(psFirst, 8.2, 5.9, 10, 3.8, 12.7, 3.3, 13, 1.7, 11.8, 1.7);
	AddLine(psFirst, 5.1, 1.7, 8.8, 1.7);
	AddLine(psFirst, 1, 3.4, 3.1, 3.8, 4.6, 5.9);
	AddLine(psOut, 2.1, 1.7, 1, 1.7, 1, 3.4);
	AddLine(psOut, 4.6, 5.9, 8.2, 5.9);
	AddArc(psOut, 3.6, 1.7, 1, 1, 0, 360);
	AddArc(psSecond, 10.3, 1.7, 1, 1, 0, 360);
}


//////////////////////////////////////////////////////////////////////////
//
// Tubes that are out are dull glass.
//
//////////////////////////////////////////////////////////////////////////
static void AddCarSign(CModel* pcModel, const SPaint& sColour, const SPaint& sOther, void (*Make)(STubes*, STubes*, STubes*))
{
	STubes	sFirst;
	STubes	sSecond;
	STubes	sOut;

	Make(&sFirst, &sSecond, &sOut);
	pcModel->Box(1, 0, 0, 1 + CAR_SIGN_WIDE, .8, CAR_SIGN_HIGH, [=](const SPoint& p, const SPoint& n)
	{
		float64	fOut;

		if (n.y < .5)
		{
			return gsFrame;
		}
		fOut = GetDistance(sOut, p.x - 1, p.z);
		if ((fOut < .27) && (fOut < GetDistance(sFirst, p.x - 1, p.z)) && (fOut < GetDistance(sSecond, p.x - 1, p.z)))
		{
			return (fOut < .11) ? Times(gsFrame, 1.5) : gsFrame;
		}
		return GetTubes(p.x - 1, p.z, sFirst, sSecond, sColour, sOther, gsBoard);
	}, FK_NeonSign)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void AddCarSigns(CModels* pcModels)
{
	AddCarSign(pcModels->Add("neon car", 2, 1), gasNeonColours[1].sColour, gasNeonColours[1].sOther, MakeCarTubes);
	AddCarSign(pcModels->Add("neon old car", 2, 1), gasNeonColours[5].sColour, gasNeonColours[4].sColour, MakeOldCarTubes);
}

