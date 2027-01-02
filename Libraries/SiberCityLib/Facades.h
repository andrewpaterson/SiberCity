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
#ifndef __FACADES_H__
#define __FACADES_H__
#include "BuildingLooks.h"
#include "BuildingPatterns.h"
#include "CliffPatterns.h"
#include "ColourPicture.h"
#include "FinePattern.h"
#include "WindowGlass.h"


#define FACADE_WIDTH			40		//A game cell of a wall seen from straight in front: 5 pixels to a fine cell,
#define FACADE_HEIGHT			48		//and 6 up it.
#define FACADE_SHEET_SIZE		256		//The most PixelLab takes, each way.
#define FACADE_SHEET_ACROSS		6		//Storeys, each of two game cells one on the other.
#define FACADE_SHEET_DOWN		2
#define FACADE_SHEET_LEFT		8
#define FACADE_SHEET_TOP		64		//Above it is a strip of the concept art, for PixelLab to match.


#define GROUND_WIDTH			80		//A game cell's ground as it is on the screen.
#define GROUND_HEIGHT			40


//The sheets of a style's walls.
enum EFacadeSheet
{
	FS_First,
	FS_More,
	FS_Doors,		//Double ones, and a single one of glass.

	FS_Max,
};


struct SFacadeStorey;


//One side of a pattern, all of it flat, and how it's painted.
struct SFacade
{
	uint16		auiKinds[PATTERN_SIZE * PATTERN_SIZE];		//From the left seen from outside, and from the bottom.
	ARGB32		aasPixels[LOOK_SHEETS][FACADE_WIDTH * FACADE_HEIGHT];		//From the top left.
	SGlazing	sGlazing;		//Where it isn't painted, but seen through.
	const char*	szSheet;		//Which sheet it's painted on: a style's name, a cliff's or a kind's words,
	const char*	szEnd;			//and what follows that in the sheet's.
	SInt32Vec2	sPlace;			//Its upper left there.
};


#define FAN_TURNS				16		//Pictures of a fan for one turn of it.


//A painted fan, which is on both levels of its storey.
struct SPaintedFan
{
	size		auiFacades[2];		//The lower and the upper.
	float		fX;					//Its middle, from the upper left of the upper one.
	float		fY;
	float		fRadius;
	ARGB32		aaasPixels[LOOK_SHEETS][2][FACADE_WIDTH * FACADE_HEIGHT];		//Both as they were painted.
};


//A shop's shutter when it's down, a storey of it from the top left.
struct SPaintedShutter
{
	uint8		uiStyle;
	ARGB32		aasPixels[LOOK_SHEETS][GLASS_WIDTH * GLASS_HEIGHT];
};


//How the top of a kind is painted, over a whole game cell.  The corners outside the cell are the next cells', so that a
//pixel is always there.
struct SPaintedGround
{
	uint16		uiKind;
	ARGB32		asPixels[GROUND_WIDTH * GROUND_HEIGHT];
};


//An inside wall of a kind, a game cell of it and a storey high.
struct SPaintedInside
{
	uint16		uiKind;
	ARGB32		asPixels[FACADE_WIDTH * FACADE_HEIGHT * 2];		//From the top left, seen from the room.
};


//Which of the ways that walls and ground can be painted a guide has.  It's given with each, so that more than one thread can
//draw them.
struct SFacadeLook
{
	uint8			uiLook;			//BuildingLooks.h's.
	int32			iFanTurn;		//How far fans' blades have turned clockwise from how they're painted, of FAN_TURNS.
	uint16			uiLaidKind;		//The kind that has other ground laid over its own,
	const ARGB32*	pasLaid;		//GROUND_WIDTH by GROUND_HEIGHT pixels of it, or NULL.

	void	Init(uint8 uiBuildingLook = LOOK_NONE);
};


//The painted walls of the buildings.  They are painted flat, a sheet to each style of building, because a wall on the
//screen is that flat picture with its columns slid down or up: no pixel is lost or stretched.  So one sheet paints
//every wall of its style in the city, facing either way, and guides that have painted walls need only the rest painted.
//
//A painted sheet is <style>.png in the folder Facades, as large as its guide.  What isn't painted stays plain.  Each kind of
//cliff has one there as well.  A style may have others that are the same but for how they're painted, <style> 2.png and on, for
//its buildings to differ by: SFacadeLook has a building's sheet and its colour.
//
//Windows are painted on the sheets, but their glass is seen through: where it is in each wall is its SGlazing, and only what's
//round it is taken from the sheet.  A shop's shutter is kept apart, as it goes up and down over the glass.
//
//The walls of rooms, and their doors, are <kind>.png in the folder Insides, a storey high.
//
//What's walked and driven on is painted once as well, <kind>.png in the folder Grounds, and is on every top of its kind.
class CFacades
{
protected:
	CArrayTemplate<SFacade>			masFacades;
	CArrayTemplate<SPaintedGround>	masGrounds;
	CArrayTemplate<SPaintedInside>	masInsides;
	CArrayTemplate<SFacade>			masPlains;		//All of one kind, painted wherever in a game cell they are and not only at its edge.
	CArrayTemplate<SPaintedFan>		masFans;
	CArrayTemplate<SPaintedShutter>	masShutters;
	float							mafCos[FAN_TURNS];	//Of each of a fan's turns.
	float							mafSin[FAN_TURNS];

public:
	void			Init(const char* szDirectory);
	void			Kill(void);

	size			NumFacades(void) const;
	const SFacade*	Find(const uint16* puiKinds);
	const SFacade*	FindWall(uint16 uiKind);
	const SFacade*	FindPlain(uint16 uiKind);
	size			NumGrounds(void) const;
	bool			HasFan(const uint16* puiKinds);
	bool			IsFan(const SFacade* psFacade);
	bool			GetGlazing(SGlazing* psDest, const uint16* puiKinds);
	const ARGB32*	GetShutter(uint8 uiStyle, int32 iSheet);
	bool			GetGround(uint16 uiKind, int32 x, int32 y, const SFacadeLook* psLook, ARGB32* psDest);
	size			NumInsides(void) const;
	bool			GetInside(uint16 uiKind, bool bUpper, int32 x, int32 y, ARGB32* psDest);
	ARGB32			GetWallColour(const SFacade* psFacade, int32 iAcross, int32 iDown, const SFacadeLook* psLook);

protected:
	void			AddSheets(const char* szDirectory);
	void			AddSheet(uint8 uiStyle, CColourPicture* pacPainted, EFacadeSheet eSheet);
	void			AddWarmShops(void);
	void			AddCliffSheet(ECliffKind eKind, CColourPicture* pacPainted);
	size			AddFacade(const SFinePattern* psPattern, CColourPicture* pacPainted, SInt32Vec2 sPlace, const char* szSheet, const char* szEnd);
	void			AddFan(uint8 uiStyle, size uiLower, size uiUpper);
	void			AddShutter(uint8 uiStyle, CColourPicture* pacPainted, size uiStorey);
	void			PaintAs(size uiFacade, size uiOther);
	void			PaintShopFront(size uiFacade);
	void			AddBandEnd(uint8 uiStyle, EWallFront eFront, bool bUpper, size uiFacade);
	ARGB32			GetPixel(const SFacade* psFacade, int32 iSheet, int32 iAcross, int32 iDown, const SFacadeLook* psLook);
	bool			GetFanPixel(size uiFacade, int32 iSheet, int32 iAcross, int32 iDown, int32 iTurn, ARGB32* psDest);
	void			AddGrounds(const char* szDirectory);
	void			AddPlains(const char* szDirectory);
	void			AddInsides(const char* szDirectory);
};


bool	IsLitGlass(uint16 uiKind);
size	NumBuildingStyles(void);
void	GetFacadeKinds(const SFinePattern* psPattern, ECitySide eSide, uint16* puiDest);
void	DrawFacadeSheet(CColourPicture* pcDest, uint8 uiStyle, EFacadeSheet eSheet = FS_First);
void	DrawCliffSheet(CColourPicture* pcDest, ECliffKind eKind);
bool	WriteFacadeSheets(const char* szPictures);


#endif // __FACADES_H__

