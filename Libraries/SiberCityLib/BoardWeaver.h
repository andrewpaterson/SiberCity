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
#ifndef __BOARD_WEAVER_H__
#define __BOARD_WEAVER_H__
#include "BaseLib/ArrayTemplate.h"
#include "BoardPalette.h"


#define WEAVES_KEPT_BITS		18
#define WEAVES_KEPT				(1 << WEAVES_KEPT_BITS)	//Of the colours lately asked for: a city's pictures have about half as many.


//How a colour is shown by the board's: a square of 2 by 2 pixels has uiQuarters of them, 2 at most, of one colour and the
//rest of another.
struct SBoardWeave
{
	uint8		uiMain;
	uint8		uiOther;
	uint8		uiQuarters;		//0 if it's solid.
	uint8		uiSolid;		//The nearest of the board's by itself, for where there's no room for a pattern.
	int32		iLight;			//How light the colour asked for looks, of WEAVE_LIGHTEST.
};


#define WEAVE_LIGHTEST			8192
#define WEAVE_TINT_WEIGHT		5		//A difference in tint counts for this many halves of one in lightness.


//How light a colour looks and its tint, as the eye tells colours apart (Oklab), in whole numbers so that a picture comes
//out the same on any machine.
struct SEyeColour
{
	int32		iLight;
	int32		iRedGreen;
	int32		iYellowBlue;
};


//A weave of two of the board's colours, and how much it shows as one.
struct SWeaveChoice
{
	SEyeColour	sColour;		//What it looks like from far enough away.
	int64		iShows;
	uint8		uiMain;
	uint8		uiOther;
	uint8		uiQuarters;
	uint32		uiOrder;		//How many were made before it.
};


struct SKeptWeave
{
	ARGB32		sColour;		//0, which is never asked for, if there's none.
	SBoardWeave	sWeave;
};


//Turns any colour into a board's, the SFT65's or those of a palette.  One that the board nearly has is that colour, solid; another is a weave of two,
//as near to it as any is, but for how much the weave shows.
class CBoardWeaver
{
protected:
	SEyeColour						masBoard[BOARD_COLOURS];
	CArrayTemplate<SWeaveChoice>	masChoices;		//From dark to light.
	CArrayTemplate<SKeptWeave>		masKept;

public:
	void				Init(const SBoardPalette* psPalette = NULL);
	void				Kill(void);

	const SBoardWeave*	Get(ARGB32 sColour);

protected:
	size				FindLight(int32 iLight);
	void				Find(ARGB32 sColour, SBoardWeave* psDest);
};


void		GetEyeColour(ARGB32 sColour, SEyeColour* psDest);
int64		GetDifference(const SEyeColour* ps1, const SEyeColour* ps2, int32 iTintWeight);
int64		GetCubeRoot(int64 i);
bool		IsWovenPixel(const SBoardWeave* psWeave, int32 x, int32 y);


#endif // __BOARD_WEAVER_H__

