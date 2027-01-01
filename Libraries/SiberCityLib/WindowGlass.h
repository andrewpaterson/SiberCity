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
#ifndef __WINDOW_GLASS_H__
#define __WINDOW_GLASS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BuildingPatterns.h"


#define GLASS_WIDTH		40		//A storey of a wall, a game cell of it, seen from straight in front.
#define GLASS_HEIGHT	96
#define GLASS_BOXES		2		//The most windows there are side by side in that.
#define BAND_FRAME		5		//How wide a band of windows' frame is between two game cells.


//The sorts of window, by what their panes are like.
enum EGlazing
{
	GZ_None,
	GZ_Small,
	GZ_Band,		//It goes on into the next game cell.
	GZ_Tall,
	GZ_Office,		//A wall of glass.
	GZ_Works,		//The same, of wired glass.
	GZ_Shop,
	GZ_Roof,		//Down the side of a saw-toothed roof.

	GZ_Max
};


//Some of a storey, from its upper left.
struct SGlassBox
{
	uint8	uiLeft;
	uint8	uiTop;
	uint8	uiRight;	//Past the last column,
	uint8	uiEnd;		//and row.
};


//Where the glass is in one level of a wall.
struct SGlazing
{
	EGlazing	eGlazing;
	uint8		uiStyle;
	bool		bLit;		//It's one that's lit where nobody's known to be behind it,
	bool		bBlind;		//and that has its blind down there.
	uint8		uiFirst;	//Which of the storey's rows is the level's first.
	uint8		uiBoxes;
	SGlassBox	asBoxes[GLASS_BOXES];

	void	Init(void);
	bool	IsGlass(int32 iAcross, int32 iDown) const;
};


//A pixel of a wall's picture that something's seen through.
struct SGlassPixel
{
	uint8	uiX;
	uint8	uiY;
	uint8	uiSide;		//ECitySide, of the game cell.
	uint8	uiAcross;	//Where on the storey it is, seen from outside.
	uint8	uiDown;
	uint16	uiDepth;	//As CDepthPicture's.
};


//All of a picture's glass.
struct SWallGlass
{
	SGlazing						asGlazing[CS_Max];
	CArrayTemplate<SGlassPixel>		asPixels;		//A row's after those of the row above.

	void	Init(void);
	void	Kill(void);
};


void	FindGlazing(SGlazing* psDest, uint8 uiStyle, EWallOpening eOpening, EWallFront eFront, bool bUpper, bool bBandEnd = false);
bool	FindRoofGlazing(SGlazing* psDest, const uint16* puiKinds);


#endif // __WINDOW_GLASS_H__

