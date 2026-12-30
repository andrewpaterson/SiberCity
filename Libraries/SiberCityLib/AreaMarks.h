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
#ifndef __AREA_MARKS_H__
#define __AREA_MARKS_H__
#include "CityArea.h"
#include "CitySimulation.h"
#include "WindowGlass.h"


#define MARKS_SHEET		"shot marks"	//In Facades.
#define MARK_SIZE		9				//Pixels each way of a hole on the sheet: one kind of wall's in each row, with the cracks under them all.
#define MARK_KINDS		4
#define CRACK_WIDTH		35
#define CRACK_HEIGHT	27
#define SMASHED_SHEET	"smashed window"	//In Facades: a shop's.
#define SMASHED_WIDTH	30
#define SMASHED_HEIGHT	36
#define MARKS_WIDTH		(MARK_SIZE * MARK_KINDS)
#define MARKS_HEIGHT	(MARK_SIZE * MW_Max + CRACK_HEIGHT)


//What's been hit, by how a hole in it looks.
enum EMarkedWall
{
	MW_Concrete,	//And brick and plaster.
	MW_Steel,
	MW_Tile,		//And blocks.

	MW_Max,
	MW_None = MW_Max,
};


//A hole that a shot made in a wall that faces us.
struct SAreaMark
{
	SInt32Vec2	sPlace;		//The middle of it on the area,
	int32		iDepth;		//and how near it is.
	uint8		uiWall;		//EMarkedWall.
	uint8		uiKind;
	bool		bEast;		//The wall faces east, and not south.
};


//A shot that hit a window.
struct SAreaCrack
{
	uint16		uiX;		//The game cell whose wall it's in,
	uint16		uiY;
	uint16		uiStorey;	//over its building's ground,
	uint8		uiSide;		//and which of the cell's walls that is.
	uint8		uiKind;
	SInt32Vec2	sHit;		//Where on the storey, seen from outside, as SGlassPixel has it.
};


//What shots have left on the walls of an area.  Holes are drawn on whatever wall was hit, before whoever goes about in front of it.  Windows that are
//cracked are CAreaPanes' to draw, which asks what a crack looks like, and a shop's
//window that's been smashed.
class CAreaMarks : public CAreaOver
{
protected:
	CCityGrid*					mpcGrid;		//None of these is held.
	CAreaOver*					mpcOver;		//What's drawn after them, or NULL.
	CColourPicture				mcSheet;
	bool						mbLoaded;
	bool						mbSmashed;
	ARGB32						masSmashed[GLASS_WIDTH * GLASS_HEIGHT];		//A shop's window that a gang has smashed, as CPanePictures has them.
	CArrayTemplate<SAreaMark>	masMarks;
	CArrayTemplate<SAreaCrack>	masCracks;

public:
	void			Init(CCityGrid* pcGrid, const char* szDirectory, CChars* pszProblems = NULL);
	void			Kill(void);

	void			Find(Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, CAreaOver* pcOver);
	void			DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow) override;

	size			NumMarks(void) const;
	SAreaMark*		GetMark(size uiMark);
	size			NumCracks(void) const;
	SAreaCrack*		GetCrack(size uiCrack);
	ARGB32			GetCrackColour(uint8 uiKind, int32 x, int32 y);
	const ARGB32*	GetSmashed(void) const;

protected:
	void			MakeSmashed(const char* szDirectory, CChars* pszProblems);
	void			AddMark(Ptr<CCityArea> pArea, const SShotMark* psShot, uint8 uiKind);
	void			AddCrack(const SShotMark* psShot, uint8 uiKind);
	void			DrawMark(const SAreaRows* psRows, CAreaGlow* pcGlow, const SAreaMark* psMark);
};


EMarkedWall	GetMarkedWall(uint16 uiFineKind);


#endif // __AREA_MARKS_H__

