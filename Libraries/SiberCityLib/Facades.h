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


#define FACADE_WIDTH			40		//A game cell of a wall seen from straight in front: 5 pixels to a fine cell,
#define FACADE_HEIGHT			48		//and 6 up it.
#define FACADE_SHEET_SIZE		256		//The most PixelLab takes, each way.
#define FACADE_SHEET_ACROSS		6		//Storeys, each of two game cells one on the other.
#define FACADE_SHEET_DOWN		2
#define FACADE_SHEET_LEFT		8
#define FACADE_SHEET_TOP		64		//Above it is a strip of the concept art, for PixelLab to match.


#define FACADE_WINDOWS			(LOOK_SHEETS * 2)	//Ways a lit window is painted: each sheet's, and the other way round.


#define GROUND_WIDTH			80		//A game cell's ground as it is on the screen.
#define GROUND_HEIGHT			40


//The sheets of a style's walls.
enum EFacadeSheet
{
	FS_First,
	FS_More,
	FS_Doors,		//Double ones.

	FS_Max,
};


struct SFacadeStorey;


//One side of a pattern, all of it flat, and how it's painted.
struct SFacade
{
	uint16		auiKinds[PATTERN_SIZE * PATTERN_SIZE];		//From the left seen from outside, and from the bottom.
	ARGB32		aasPixels[LOOK_SHEETS][FACADE_WIDTH * FACADE_HEIGHT];		//From the top left.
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


//A window of a style, or its shop's, with a light behind it, with a blind down before that, and without: which walls each
//is, and how they were painted.
struct SPaintedWindow
{
	size		uiLit;				//SIZE_MAX for any that's painted as another style's.
	size		uiBlind;
	size		uiDark;
	bool		bShop;
	ARGB32		aasLit[LOOK_SHEETS][FACADE_WIDTH * FACADE_HEIGHT];
	ARGB32		aasBlind[LOOK_SHEETS][FACADE_WIDTH * FACADE_HEIGHT];
	ARGB32		aasDark[LOOK_SHEETS][FACADE_WIDTH * FACADE_HEIGHT];
};


enum EWindowLight
{
	WL_None,		//There isn't a window.
	WL_Lit,
	WL_Dark,
	WL_ShopLit,
	WL_ShopDark,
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


//The painted walls of the buildings.  They are painted flat, a sheet to each style of building, because a wall on the
//screen is that flat picture with its columns slid down or up: no pixel is lost or stretched.  So one sheet paints
//every wall of its style in the city, facing either way, and guides that have painted walls need only the rest painted.
//
//A painted sheet is <style>.png in the folder Facades, as large as its guide.  What isn't painted stays plain.  Each kind of
//cliff has one there as well.  A style may have others that are the same but for how they're painted, <style> 2.png and on, for
//its buildings to differ by: SetLook has every wall drawn after it be of a building's sheet and in its colour.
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
	CArrayTemplate<SPaintedFan>		masFans;
	CArrayTemplate<SPaintedWindow>	masWindows;		//A level of a storey each.
	const ARGB32*					mpasLaid;		//Ground that's laid over muiLaidKind's own, or NULL.
	uint16							muiLaidKind;
	uint8							muiLook;		//BuildingLooks.h's.
	uint8							muiWindows;		//Of FACADE_WINDOWS.

public:
	void			Init(const char* szDirectory);
	void			Kill(void);

	size			NumFacades(void) const;
	const SFacade*	Find(const uint16* puiKinds);
	const SFacade*	FindWall(uint16 uiKind);
	size			NumGrounds(void) const;
	bool			HasFan(const uint16* puiKinds);
	void			TurnFans(int32 iTurn);
	EWindowLight	GetWindowLight(const uint16* puiKinds);
	void			SwitchWindows(bool bSwitched);
	bool			GetGround(uint16 uiKind, int32 x, int32 y, ARGB32* psDest);
	size			NumInsides(void) const;
	bool			GetInside(uint16 uiKind, bool bUpper, int32 x, int32 y, ARGB32* psDest);
	void			LayGround(uint16 uiKind, const ARGB32* pasPixels);
	void			SetLook(uint8 uiLook, uint8 uiWindows);
	ARGB32			GetWallColour(const SFacade* psFacade, int32 iAcross, int32 iDown);

protected:
	void			AddSheets(const char* szDirectory);
	void			AddSheet(uint8 uiStyle, CColourPicture* pacPainted, const SFacadeStorey* pasStoreys);
	void			AddCliffSheet(ECliffKind eKind, CColourPicture* pacPainted);
	size			AddFacade(const SFinePattern* psPattern, CColourPicture* pacPainted, SInt32Vec2 sPlace);
	void			AddFan(uint8 uiStyle, size uiLower, size uiUpper);
	SPaintedWindow*	AddWindow(size uiLit, size uiBlind, size uiDark, bool bShop);
	void			AddWarmShop(size uiLit, const SFinePattern* psDark);
	void			PaintWall(size uiFacade, const ARGB32* pasPixels);
	void			AddGrounds(const char* szDirectory);
	void			AddInsides(const char* szDirectory);
};


bool	IsLitGlass(uint16 uiKind);
uint8	GetWindowsAt(int32 x, int32 y, int32 iStorey);
size	NumBuildingStyles(void);
void	GetFacadeKinds(const SFinePattern* psPattern, ECitySide eSide, uint16* puiDest);
void	DrawFacadeSheet(CColourPicture* pcDest, uint8 uiStyle, EFacadeSheet eSheet = FS_First);
void	DrawCliffSheet(CColourPicture* pcDest, ECliffKind eKind);
bool	WriteFacadeSheets(const char* szPictures);


#endif // __FACADES_H__

