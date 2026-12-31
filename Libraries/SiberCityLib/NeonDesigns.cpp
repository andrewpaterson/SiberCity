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
#include "NeonDesigns.h"


#define TUBE_NONE		9.0		//How far away a tube is that a sign hasn't got.
#define DEGREES_IN		(3.141592653589793238462643383279502884197 / 180.0)


const SNeonColour	gasNeonColours[NEON_COLOURS] =
{
	{"pink",	0xff4aac, 0x54e8fa},
	{"cyan",	0x54e8fa, 0xff4aac},
	{"violet",	0xa860ff, 0xffac42},
	{"green",	0x88fa60, 0xff4aac},
	{"red",		0xff423e, 0xffac42},
	{"amber",	0xffac42, 0x54e8fa},
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void STubes::Init(void)
{
	memset(this, 0, sizeof(STubes));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void STubes::AddPoint(float64 x, float64 y)
{
	afX[iPoints] = x;
	afY[iPoints] = y;
	iPoints++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void STubes::EndLine(void)
{
	aiEnds[iLines] = iPoints;
	iLines++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void STubes::AddArc(float64 x, float64 y, float64 fAcross, float64 fUp, float64 fFrom, float64 fTo, int32 iPieces)
{
	float64	fRound;
	int32	i;

	for (i = 0; i <= iPieces; i++)
	{
		fRound = (fFrom + (fTo - fFrom) * i / iPieces) * DEGREES_IN;
		AddPoint(x + fAcross * cos(fRound), y + fUp * sin(fRound));
	}
	EndLine();
}


//////////////////////////////////////////////////////////////////////////
//
// How far a place is from the nearest tube.
//
//////////////////////////////////////////////////////////////////////////
float64 STubes::GetDistance(float64 u, float64 v) const
{
	float64	fNearest;
	float64	dx;
	float64	dy;
	float64	fLength;
	float64	k;
	float64	fFar;
	int32	iLine;
	int32	i;

	fNearest = (iLines == 0) ? TUBE_NONE : 1e9;
	i = 0;
	for (iLine = 0; iLine < iLines; iLine++)
	{
		for (; i + 1 < aiEnds[iLine]; i++)
		{
			dx = afX[i + 1] - afX[i];
			dy = afY[i + 1] - afY[i];
			fLength = dx * dx + dy * dy;
			k = (fLength != 0) ? ((u - afX[i]) * dx + (v - afY[i]) * dy) / fLength : 0;
			k = (k < 0) ? 0 : ((k > 1) ? 1 : k);
			dx = u - afX[i] - k * dx;
			dy = v - afY[i] - k * dy;
			fFar = sqrt(dx * dx + dy * dy);
			fNearest = (fFar < fNearest) ? fFar : fNearest;
		}
		i++;
	}
	return fNearest;
}


//////////////////////////////////////////////////////////////////////////
//
// The strokes of one of nine letters that nobody can read, each on 2 by 2.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: each letter is its own strokes, and only the numbers say what it looks like.
static void GetGlyph(STubes* psGlyph, int32 iGlyph)
{
	psGlyph->Init();
	switch (iGlyph)
	{
	case 0:
		psGlyph->AddLine(0, 2, 2, 2);
		psGlyph->AddLine(1, 2, 1, .8, .2, 0);
		psGlyph->AddLine(0, 1.1, 2, 1.1);
		break;
	case 1:
		psGlyph->AddLine(0, 1.9, 2, 1.9, 1.7, .8, .6, 0);
		psGlyph->AddLine(.9, 1.3, .9, .9);
		break;
	case 2:
		psGlyph->AddLine(.2, 2, 0, 1);
		psGlyph->AddLine(.2, 1.7, 1.9, 1.7, 1.5, .6, .6, 0);
		break;
	case 3:
		psGlyph->AddLine(0, 1.6, 2, 1.6);
		psGlyph->AddLine(.6, 2.1, .6, .8);
		psGlyph->AddLine(1.5, 2.1, 1.5, .9, .7, 0);
		break;
	case 4:
		psGlyph->AddLine(0, 2, 2, 2, 2, 0, 0, 0, 0, 2);
		psGlyph->AddLine(0, 1, 2, 1);
		break;
	case 5:
		psGlyph->AddLine(.1, 1.9, 1.9, 1.9);
		psGlyph->AddLine(1, 1.9, 1, 0);
		psGlyph->AddLine(.1, 0, 1.9, 0);
		break;
	case 6:
		psGlyph->AddLine(0, 0, 1, 2, 2, 0);
		psGlyph->AddLine(.5, .8, 1.5, .8);
		break;
	case 7:
		psGlyph->AddLine(1, 2.1, 1, 0);
		psGlyph->AddLine(0, 1.4, 2, 1.4);
		psGlyph->AddLine(.2, .2, .2, .8);
		psGlyph->AddLine(1.8, .2, 1.8, .8);
		break;
	default:
		psGlyph->AddLine(0, 2, .4, 1.3);
		psGlyph->AddLine(.9, 2, 1.2, 1.4);
		psGlyph->AddLine(2, 2, 1.6, .8, .4, 0);
		break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void STubes::AddGlyph(int32 iGlyph, float64 x, float64 y, float64 fScale)
{
	STubes	sGlyph;
	int32	iPoint;
	int32	iLine;

	GetGlyph(&sGlyph, iGlyph);
	iPoint = 0;
	for (iLine = 0; iLine < sGlyph.iLines; iLine++)
	{
		for (; iPoint < sGlyph.aiEnds[iLine]; iPoint++)
		{
			AddPoint(x + sGlyph.afX[iPoint] * fScale, y + sGlyph.afY[iPoint] * fScale);
		}
		EndLine();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBowl(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddLine(.6, 2.8, 5.4, 2.8);
	psFirst->AddArc(3, 2.8, 2.2, 2.2, 180, 360);
	psFirst->AddLine(2, .55, 4, .55);
	psSecond->AddLine(1.9, 3.5, 1.6, 4.2, 2, 4.7, 1.7, 5.4);
	psSecond->AddLine(3.2, 3.5, 2.9, 4.2, 3.3, 4.7, 3, 5.4);
	psSecond->AddLine(4, 3.1, 5.5, 5.4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeEye(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddArc(3.5, .6, 3.2, 3.6, 20, 160);
	psFirst->AddArc(3.5, 4.4, 3.2, 3.6, 200, 340);
	psSecond->AddArc(3.5, 2.5, 1, 1, 0, 360);
	psSecond->AddArc(3.5, 2.5, .25, .25, 0, 360);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeDice(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddLine(.6, .6, 3.6, .6, 3.6, 3.6, .6, 3.6, .6, .6);
	psFirst->AddLine(.6, 3.6, 2, 5.2, 5.2, 5.2, 3.6, 3.6);
	psFirst->AddLine(5.2, 5.2, 5.2, 2, 3.6, .6);
	psSecond->AddArc(1.3, 1.3, .2, .2, 0, 360, 6);
	psSecond->AddArc(2.1, 2.1, .2, .2, 0, 360, 6);
	psSecond->AddArc(2.9, 2.9, .2, .2, 0, 360, 6);
	psSecond->AddArc(4.4, 2.9, .2, .2, 0, 360, 6);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeGlass(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddLine(.5, 5.2, 4.5, 5.2, 2.5, 2.7, .5, 5.2);
	psFirst->AddLine(2.5, 2.7, 2.5, .6);
	psFirst->AddLine(1.4, .6, 3.6, .6);
	psSecond->AddLine(1.3, 4.3, 3.7, 4.3);
	psSecond->AddArc(3.3, 4.9, .4, .4, 0, 360, 8);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeArrow(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddLine(.6, 1.7, 4, 1.7, 4, .6, 6.5, 2.5, 4, 4.4, 4, 3.3, .6, 3.3, .6, 1.7);
	psSecond->AddLine(1.3, 2.5, 5, 2.5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBolt(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddLine(3.2, 5.5, 1, 2.7, 2.5, 2.7, 1.7, .5, 4.2, 3.4, 2.6, 3.4, 3.2, 5.5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeCross(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddLine(1.7, .5, 3.3, .5, 3.3, 1.7, 4.5, 1.7, 4.5, 3.3, 3.3, 3.3, 3.3, 4.5, 1.7, 4.5, 1.7, 3.3, .5, 3.3, .5, 1.7, 1.7, 1.7, 1.7, .5);
	psSecond->AddLine(2.5, 1.4, 2.5, 3.6);
	psSecond->AddLine(1.4, 2.5, 3.6, 2.5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeWords(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddGlyphs(.5, 1, 2.2, 0, .85, 0, 1, 4);
	psSecond->AddLine(.4, .5, 6.6, .5);
	psSecond->AddLine(.4, 3.5, 6.6, 3.5);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: MakeBanner's words in a frame are another sign, and only the numbers say what it looks like.
static void MakeMoreWords(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddGlyphs(.5, 1.1, 2.2, 0, .85, 3, 6, 2);
	psSecond->AddLine(.4, .4, 6.6, .4, 6.6, 3.6, .4, 3.6, .4, .4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBladeWords(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddGlyphs(.6, 9.2, 0, -2.8, .9, 0, 3, 5, 1);
	psSecond->AddLine(.25, .3, .25, 11.7);
	psSecond->AddLine(2.75, .3, 2.75, 11.7);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBladeBowl(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddGlyphs(1, 3.4, 0, -2.7, 1, 2, 7);
	psFirst->AddLine(.5, 8.4, 3.5, 8.4);
	psFirst->AddArc(2, 8.4, 1.4, 1.5, 180, 360);
	psSecond->AddLine(1.4, 9, 1.2, 9.8, 1.6, 10.4, 1.4, 11.2);
	psSecond->AddLine(2.5, 9, 2.3, 9.8, 2.7, 10.4, 2.5, 11.2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBladeArrow(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddLine(1.3, 11.3, 2.7, 11.3, 2.7, 4, 3.6, 4, 2, .7, .4, 4, 1.3, 4, 1.3, 11.3);
	psSecond->AddLine(2, 10.4, 2, 9.4);
	psSecond->AddLine(2, 8.6, 2, 7.6);
	psSecond->AddLine(2, 6.8, 2, 5.8);
	psSecond->AddLine(2, 5, 2, 2.4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBladeEye(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddGlyphs(1, 3.6, 0, -2.8, 1, 8, 5);
	psFirst->AddArc(2, 6.7, 1.8, 2.9, 25, 155);
	psFirst->AddArc(2, 10.5, 1.8, 2.9, 205, 335);
	psSecond->AddArc(2, 8.6, .6, .6, 0, 360, 10);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBladeLong(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddGlyphs(.6, 17.9, 0, -3.3, .9, 4, 1, 0, 6, 3, 8);
	psSecond->AddLine(.25, .4, 2.75, .4, 2.75, 20.6, .25, 20.6, .25, .4);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBladeBars(STubes* psFirst, STubes* psSecond)
{
	const float64	afHeights[] = {15.2, 16.1, 17, 17.9, 18.8, 19.7};
	int32			i;

	psFirst->AddGlyphs(.6, 11.4, 0, -4.4, .9, 5, 2, 7);
	for (i = 0; i < 6; i++)
	{
		psSecond->AddLine(.4, afHeights[i], 2.6, afHeights[i]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void MakeBanner(STubes* psFirst, STubes* psSecond)
{
	psFirst->AddGlyphs(.7, 1.5, 2, 0, .95, 1, 5, 8);
	psSecond->AddLine(.3, .4, 6.7, .4, 6.7, 4.6, .3, 4.6, .3, .4);
}


//In ENeon's order.  Those flat on a wall are 7 by 6 at the most.
const SNeonDesign	gasNeonDesigns[NE_Designs] =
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

