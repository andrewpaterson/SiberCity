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
#ifndef __NEON_DESIGNS_H__
#define __NEON_DESIGNS_H__
#include "BaseLib/PrimitiveTypes.h"


#define NEON_COLOURS	6		//Pink, cyan, violet, green, red and amber.
#define STANDING_COLOURS	4		//Those of what isn't on a wall: pink, cyan, green and amber.
#define TUBE_LINES		24
#define TUBE_POINTS		64
#define TUBE_ARC		14


//The neon that's a prop in every one of its colours, in their order in Props.h.
enum ENeon
{
	NE_Bowl,			//Flat on a wall, the first of NEON_FLAT.
	NE_Eye,
	NE_Dice,
	NE_Glass,
	NE_Arrow,
	NE_Bolt,
	NE_Cross,
	NE_Words,
	NE_MoreWords,

	NE_BladeWords,		//Out over the pavement, the first of NEON_BLADES,
	NE_BladeBowl,
	NE_BladeArrow,
	NE_BladeEye,
	NE_BladeLong,		//and the first of NEON_LONG that are higher than a storey.
	NE_BladeBars,
	NE_Banner,			//Most of the way over an alley.

	NE_Designs,			//How many are words or a picture.
	NE_Tube = NE_Designs,	//Along a game cell of a wall.
	NE_Doorway,
	NE_Upright,			//A storey of a building's corner.

	NE_Max,
};


//Tubes of one colour, each a line from point to point across a sign, from its lower left.
struct STubes
{
	int32	iLines;
	int32	iPoints;
	int32	aiEnds[TUBE_LINES];		//The point after the last of each.
	float64	afX[TUBE_POINTS];
	float64	afY[TUBE_POINTS];

	void	Init(void);
	void	AddPoint(float64 x, float64 y);
	void	EndLine(void);
	void	AddArc(float64 x, float64 y, float64 fAcross, float64 fUp, float64 fFrom, float64 fTo, int32 iPieces = TUBE_ARC);
	void	AddGlyph(int32 iGlyph, float64 x, float64 y, float64 fScale);
	float64	GetDistance(float64 u, float64 v) const;

	template<class... Args>
	void	AddLine(Args... args);													//Through each point of a list: x, y, x, y...
	template<class... Args>
	void	AddGlyphs(float64 x, float64 y, float64 fAcross, float64 fDown, float64 fScale, Args... args);	//Each so far across and down from the last.
};


//A sign's words or picture, which are its tubes and those of its other colour.
struct SNeonDesign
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
	uint32		uiColour;
	uint32		uiOther;
};


extern const SNeonDesign	gasNeonDesigns[NE_Designs];
extern const SNeonColour	gasNeonColours[NEON_COLOURS];


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
template<class... Args>
void STubes::AddLine(Args... args)
{
	const float64	af[] = {(float64)args...};
	size			ui;

	for (ui = 0; ui < sizeof...(args); ui += 2)
	{
		AddPoint(af[ui], af[ui + 1]);
	}
	EndLine();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
template<class... Args>
void STubes::AddGlyphs(float64 x, float64 y, float64 fAcross, float64 fDown, float64 fScale, Args... args)
{
	const int32	ai[] = {args...};
	int32		i;

	for (i = 0; i < (int32)sizeof...(args); i++)
	{
		AddGlyph(ai[i], x + i * fAcross, y + i * fDown, fScale);
	}
}


#endif // __NEON_DESIGNS_H__

