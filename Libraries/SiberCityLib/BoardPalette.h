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
#ifndef __BOARD_PALETTE_H__
#define __BOARD_PALETTE_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayTemplate.h"
#include "ColourPicture.h"


#define BOARD_COLOURS			256


//Which board's screen something is in the colours of.
enum EBoard
{
	BD_SFT65,		//A byte is a colour: red in bits 0 to 2, green in 3 to 5, blue in 6 and 7.
	BD_HCP65,		//A byte is one of a palette of 256, each any colour at all, that's loaded with the pictures.

	BD_Max,
};


struct SBoardPalette
{
	ARGB32		asColours[BOARD_COLOURS];
};


struct SCountedColour
{
	ARGB32		sColour;		//The first seen of those that are nearly it.
	int32		iPixels;
};


//Chooses the HCP65's palette from everything it's to show.  Each colour chosen is one that's used: the commonest first,
//and then again and again the one that's worst served by those there are, one there's a lot of counting for more.
class CPaletteChooser
{
protected:
	CArrayTemplate<SCountedColour>	masColours;		//By the upper 6 bits of red, green and blue.

public:
	void	Init(void);
	void	Kill(void);

	void	Add(CColourPicture* pcPicture);
	void	Choose(SBoardPalette* psDest);
};


ARGB32		GetBoardColour(uint8 uiColour);
void		GetSFT65Palette(SBoardPalette* psDest);
void		WriteBoardPalette(CChars* pszDest);


#endif // __BOARD_PALETTE_H__

