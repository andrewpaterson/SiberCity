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
#ifndef __GUIDE_H__
#define __GUIDE_H__
#include "ColourPicture.h"
#include "FinePattern.h"
#include "PixelPicture.h"
#include "RoomParts.h"


class CFacades;
struct SFacade;
struct SFacadeLook;
struct SWallGlass;


//How the city is on the screen.  A game cell's ground is a diamond, east to the lower right and south to the lower
//left; a fine cell of it is 10 pixels by 5 and 6 high.
#define CELL_HALF_WIDTH		40
#define CELL_HALF_HEIGHT	20
#define FINE_HEIGHT			6
#define LEVEL_HEIGHT		48
#define PICTURE_WIDTH		80
#define PICTURE_HEIGHT		88
#define PICTURE_SLOPE		6		//How much higher the picture of a pattern on a slope is.
#define DEPTH_UNITS			64		//In a fine cell: how near what's seen is, as x + y.


//What can be seen of one kind in a pattern's picture.
struct SSeenKind
{
	uint16		uiKind;
	uint16		uiPad;
	uint32		uiPixels;
	uint32		uiTops;		//How many of the pixels are of the tops of its cells.
	SInt32Vec3	sLow;		//The first and last fine cells of it that are seen, as the pattern is turned.
	SInt32Vec3	sHigh;
};


//What a pixel of a wall or the ground was painted from.  Nothing of it if its colour's only its kind's.
struct SPaintedFrom
{
	const SFacade*	psWall;		//A wall's sheet, or NULL,
	uint16			uiInside;	//or the kind whose picture in the folder Insides it is, or air,
	bool			bGround;	//or the ground's or a floor's own, or its slab's.

	void	Init(void);
};


//The fine cell that's seen at one pixel of a pattern's picture, and which of its faces.
struct SSeenCell
{
	uint16		uiKind;
	bool		bTop;
	bool		bGlass;		//It's seen through a window's glass.
	ECitySide	eFace;		//CS_East or CS_South, if it isn't its top.
	SInt32Vec3	sCell;		//As the pattern is turned.  Its z is less than 0 in the earth under a slope.
	bool		bCut;		//It's where a wall's been cut off.
	SPaintedFrom	sPainted;
};


//How near what each pixel shows is, from the tile's northern corner in DEPTH_UNITS, and one more so that 0 is clear.  Along a
//line of sight what's nearer has more, whatever its height.
class CDepthPicture : public CPixelPicture<uint16, 0>
{
};


#define MOVER_DEPTH_MIDDLE	0x4000	//How near the place that something that moves is drawn at is in its own picture, so that none of it is less than 0.


SInt32Vec2	GetScreenPlace(int32 x, int32 y, int32 iFineHeight);
SInt32Vec2	GetFineScreenPlace(SInt32Vec3 sFine);
int32		GetPictureHeight(uint8 uiSlope);
void		DrawGuide(CColourPicture* pcDest, const SFinePattern* psPattern, uint8 uiTurn, uint8 uiSlope, CArrayTemplate<SSeenKind>* pasSeen, CDepthPicture* pcDepths = NULL, CFacades* pcFacades = NULL, const SFinePattern* psWalls = NULL, ERoomPart ePart = RP_Max, const SFacadeLook* psLook = NULL, SWallGlass* psGlass = NULL);
void		DrawTurnedGuides(CColourPicture* pacDest, int32 iTurns, const SFinePattern* psPattern, uint8 uiTurn, uint8 uiSlope, CFacades* pcFacades, const SFacadeLook* psLook);
bool		FindSeenCell(SSeenCell* psDest, const SFinePattern* psTurned, const SFinePattern* psWhole, ERoomPart ePart, uint8 uiSlope, CFacades* pcFacades, const SFacadeLook* psLook, SInt32Vec2 sPixel);
ARGB32		GetGuideColour(uint16 uiKind, int32 iPercent);
ARGB32		GetSideColour(uint16 uiKind, ECitySide eSide);
void		DescribeSeen(CChars* pszDest, CArrayTemplate<SSeenKind>* pasSeen, uint8 uiSlope);


#endif // __GUIDE_H__

