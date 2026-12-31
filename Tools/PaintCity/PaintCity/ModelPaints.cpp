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
#include "SiberCityLib/CityNumbers.h"
#include "BaseLib/StringHelper.h"
#include "ModelPaints.h"


#define GLYPH_ROWS		6
#define GLYPH_COLUMNS	5


//Letters of nowhere, a to f.
static const char* const	gaaszGlyphs[][GLYPH_ROWS] =
{
	{"11111", "00001", "01101", "01010", "01000", "10000"},
	{"01010", "11111", "01010", "01010", "00100", "11000"},
	{"11111", "10001", "10101", "10001", "10001", "11111"},
	{"00100", "11111", "10101", "10101", "00100", "00100"},
	{"11110", "00010", "11110", "00010", "00100", "11000"},
	{"10001", "11111", "00100", "01110", "10101", "00100"},
};


//////////////////////////////////////////////////////////////////////////
//
// The top of something with a round fan in it.
//
//////////////////////////////////////////////////////////////////////////
CPaint FanPaint(float64 x, float64 y, float64 fRadius, const SPaint& sElse)
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		float64	fAcross;
		float64	fDown;
		float64	d;
		float64	a;

		if (n.z < .9)
		{
			return sElse;
		}
		fAcross = p.x - x;
		fDown = p.y - y;
		d = PyHypot(fAcross, fDown);
		if (d > fRadius)
		{
			return sElse;
		}
		if ((d > fRadius - .35) || (d < .5))
		{
			return Rgb(118, 134, 126);
		}
		a = PyMod(atan2(fDown, fAcross) / (2 * PI_MODEL) * 5 + d * .16, 1);
		return (a < .42) ? Rgb(84, 102, 98) : Rgb(24, 32, 36);
	});
}


//////////////////////////////////////////////////////////////////////////
//
// Dark slots on the upright sides.
//
//////////////////////////////////////////////////////////////////////////
CPaint GrillePaint(const SPaint& sBase, float64 fStep, float64 fLow, float64 fHigh, float64 fMargin, float64 fFrom, float64 fTo)
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		float64	q;

		if ((fabs(n.z) > .5) || !((fLow < p.z) && (p.z < fHigh)))
		{
			return sBase;
		}
		q = (fabs(n.y) > .5) ? p.x : p.y;
		if ((fTo > fFrom) && !((fFrom + fMargin < q) && (q < fTo - fMargin)))
		{
			return sBase;
		}
		return (PyMod(p.z / fStep, 1) < .5) ? Rgb(26, 34, 38) : sBase;
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CPaint PanelPaint(const SPaint& sBase, float64 fStep, const SPaint& sSeam)
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		float64	q;

		if (fabs(n.z) > .5)
		{
			return sBase;
		}
		q = (fabs(n.y) > .5) ? p.x : p.y;
		return ((fabs(PyMod(q, fStep)) < .14) || (fabs(PyMod(p.z, fStep)) < .14)) ? sSeam : sBase;
	});
}


//////////////////////////////////////////////////////////////////////////
//
// What a wide mesh dish is of: wires, and between them darker.
//
//////////////////////////////////////////////////////////////////////////
CPaint MeshPaint(const SPaint& sWire, const SPaint& sBack)
{
	return CPaint([=](const SPoint& p, const SPoint& n)
	{
		return ((PyMod(p.z * 1.5, 1) < .34) || (PyMod(p.x * 1.2 + p.y * .7, 1) < .3)) ? sWire : sBack;
	});
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* AddPole(CSolids* pcParts, float64 x, float64 y, float64 fFrom, float64 fTo, float64 fRadius, const CPaint& cPaint, uint16 uiKind)
{
	return pcParts->Cylinder(2, x, y, fRadius, fFrom, fTo, cPaint, uiKind);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CSolid* AddLamp(CSolids* pcParts, float64 x, float64 y, float64 z, float64 fRadius, const SPaint& sColour, uint16 uiKind)
{
	return pcParts->Ball(SPoint(x, y, z), fRadius, sColour, uiKind)->Keep();
}


//////////////////////////////////////////////////////////////////////////
//
// A four legged mast of angle iron.
//
//////////////////////////////////////////////////////////////////////////
void AddLattice(CSolids* pcParts, float64 x, float64 y, float64 fWideBelow, float64 fWideAbove, float64 fFrom, float64 fTo, float64 fStep)
{
	const int32	aaiLegs[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
	const int32	aaiSides[3][4] = {{-1, 1, 1, 1}, {1, 1, 1, -1}, {-1, -1, 1, -1}};		//From one leg to another.
	const SPaint	sFront = Rgb(104, 122, 116);
	const SPaint	sBack = Rgb(56, 72, 74);
	const int32*	piSide;
	SPaint			sColour;
	float64			a;
	float64			b;
	int32			i;
	int32			j;

	auto GetLeg = [=](int32 iX, int32 iY, float64 z)
	{
		return SPoint(x + iX * (fWideBelow + (fWideAbove - fWideBelow) * (z - fFrom) / (fTo - fFrom)), y + iY * (fWideBelow + (fWideAbove - fWideBelow) * (z - fFrom) / (fTo - fFrom)), z);
	};

	for (i = 0; i < 4; i++)
	{
		pcParts->Wire(GetLeg(aaiLegs[i][0], aaiLegs[i][1], fFrom), GetLeg(aaiLegs[i][0], aaiLegs[i][1], fTo), (i != 0) ? sFront : sBack, FK_SteelGirder);
	}
	for (i = 0; i < PyRound((fTo - fFrom) / fStep); i++)
	{
		a = fFrom + i * fStep;
		b = fFrom + (i + 1) * fStep;
		for (j = 0; j < 3; j++)
		{
			piSide = aaiSides[j];
			sColour = (j == 0) ? sFront : sBack;
			pcParts->ThinWire(GetLeg(piSide[0], piSide[1], a), GetLeg(piSide[2], piSide[3], b), sColour);
			pcParts->ThinWire(GetLeg(piSide[2], piSide[3], a), GetLeg(piSide[0], piSide[1], b), sColour);
			pcParts->ThinWire(GetLeg(piSide[0], piSide[1], b), GetLeg(piSide[2], piSide[3], b), sColour);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A comb: a boom along x with rods across it.
//
//////////////////////////////////////////////////////////////////////////
void AddYagi(CSolids* pcParts, float64 x, float64 y, float64 z, float64 fLength, int32 iRods, float64 fRod, const SPaint& sColour, float64 fDegrees, bool bTall)
{
	float64	c;
	float64	s;
	float64	k;
	float64	r;
	float64	fX;
	float64	fY;
	int32	i;

	c = cos(PyRadians(fDegrees));
	s = sin(PyRadians(fDegrees));
	pcParts->Wire(SPoint(x - c * fLength / 2, y - s * fLength / 2, z), SPoint(x + c * fLength / 2, y + s * fLength / 2, z), sColour, FK_Aerial);
	for (i = 0; i < iRods; i++)
	{
		k = -fLength / 2 + fLength * i / (iRods - 1);
		r = fRod * (1 - .4 * i / iRods);
		fX = x + c * k;
		fY = y + s * k;
		if (bTall)
		{
			pcParts->ThinWire(SPoint(fX, fY, z - r), SPoint(fX, fY, z + r), sColour, FK_Aerial);
		}
		else
		{
			pcParts->ThinWire(SPoint(fX + s * r, fY - c * r, z), SPoint(fX - s * r, fY + c * r, z), sColour, FK_Aerial);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Glyphs across a face so many fine cells wide and high: u along it and v up from its bottom.
//
//////////////////////////////////////////////////////////////////////////
SPaint GetLetters(const char* szText, const SPaint& sColour, float64 fWide, float64 fHigh, float64 u, float64 v, float64 fGap)
{
	const char*	szRow;
	float64		fGlyph;
	float64		x;
	int32		iLetters;
	int32		iLetter;
	int32		iRow;

	iLetters = (int32)StrLen(szText);
	fGlyph = (fWide - fGap * (iLetters - 1)) / iLetters;
	iLetter = (int32)(u / (fGlyph + fGap));
	x = u - iLetter * (fGlyph + fGap);
	if ((iLetter >= iLetters) || (x >= fGlyph))
	{
		return Open();
	}
	iRow = (int32)((1 - v / fHigh) * GLYPH_ROWS);
	if ((iRow < 0) || (iRow >= GLYPH_ROWS))
	{
		return Open();
	}
	szRow = gaaszGlyphs[szText[iLetter] - 'a'][iRow];
	return (szRow[Lesser(GLYPH_COLUMNS - 1, (int32)(x / fGlyph * GLYPH_COLUMNS))] == '1') ? sColour : Open();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CTexture LettersTexture(const char* szText, const SPaint& sColour, float64 fWide, float64 fHigh, float64 fGap)
{
	return CTexture([=](float64 u, float64 v) { return GetLetters(szText, sColour, fWide, fHigh, u, v, fGap); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const SPaint& Choice(CPythonRandom* pcRandom, const SPaints& sPaints)
{
	return sPaints.as[pcRandom->Below(sPaints.iNum)];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 SNumbers::Nearest(float64 f) const
{
	float64	fNearest;
	int32	i;

	fNearest = fabs(f - af[0]);
	for (i = 1; i < iNum; i++)
	{
		fNearest = PyLesser(fNearest, fabs(f - af[i]));
	}
	return fNearest;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SNumbers::IsPast(float64 f, float64 fFrom, float64 fTo) const
{
	int32	i;

	for (i = 0; i < iNum; i++)
	{
		if ((fFrom < f - af[i]) && (f - af[i] < fTo))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Metal: light from above, dark under it.
//
//////////////////////////////////////////////////////////////////////////
CPaint MetalPaint(const SPaint& sColour)
{
	return CPaint([=](const SPoint& p, const SPoint& n) { return Times(sColour, (n.z > .55) ? 1.3 : ((n.z < -.2) ? .6 : 1 + .2 * n.y - .15 * n.x)); });
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint PaintGrate(const SPoint& p, const SPoint& n)
{
	if (n.z > .5)
	{
		return ((PyMod(p.x, 1) < .3) || (PyMod(p.y, 1) < .2)) ? Rgb(62, 76, 78) : Rgb(108, 122, 118);
	}
	return Rgb(74, 90, 92);
}

