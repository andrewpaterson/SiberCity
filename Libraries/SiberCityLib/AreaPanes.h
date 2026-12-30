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
#ifndef __AREA_PANES_H__
#define __AREA_PANES_H__
#include "AreaMarks.h"
#include "CityArea.h"
#include "CityRooms.h"
#include "CitySimulation.h"
#include "PanePictures.h"
#include "SashDrawer.h"


//A picture's glass, once it's been looked for.
struct SPictureGlass
{
	bool					bLookedAt;
	SWallGlass				sGlass;
	CArrayTemplate<uint32>	auiRows;		//The first of each row's pixels, and then how many there are.
	SWallPlace				asWalls[CS_Max];	//Where each side's storey is from the picture's upper left, and how near from its corner.
};


//One of the pictures in the area that has windows.
struct SAreaPane
{
	size			uiPicture;		//The store's number of it.
	SInt32Vec2		sPlace;			//Its upper left on the area.
	int32			iDepth;			//Of the corner its depths are from.
	uint16			uiX;			//The game cell it's of,
	uint16			uiY;
	uint16			uiStorey;		//over its building's ground.
	uint16			uiRoom;			//The room they're windows of, or CITY_NONE.
	uint8			uiLook;			//Its building's.
	uint32			uiOwn;			//A number of its own, so that no two that are alike change together.
	uint32			uiPanes;		//Which panes, and advert, it has: see GetPanesNumber.
	const ARGB32*	apasPictures[CS_Max];		//How each side's windows are now, as CPanePictures has them,
	const ARGB32*	apasBlinds[CS_Max];			//and how they are with a blind down, for as many of a storey's rows as
	uint8			auiBlinds[CS_Max];			//it's down to now: 0 if it's up.
	bool			bLit;			//Its room is, now.
	bool			bFound;			//The next are known.
	uint32			auiWindows[CS_Max];			//The city's number of each side's window, or CITY_WINDOW_NONE.
	SWindowOpening	asOpenings[CS_Max];			//How each opens,
	uint8			auiOpen[CS_Max];			//how far it is now, of WINDOW_OPEN,
	ARGB32			asHoles[CS_Max];			//what's over the room where it has no glass, the room's light,
	bool			abBarred[CS_Max];			//and whether it has bars.
	size			uiFirstCrack;	//Which of the panes that have been shot are its,
	size			uiCracks;		//and how many.
};


//A pane that's been shot, whichever of its wall's windows it's in.
struct SPaneCrack
{
	uint8			uiSide;
	uint8			uiKind;
	SPaneBox		sPane;			//How far the crack can go,
	SInt32Vec2		sHit;			//and where it was hit.
};


//The windows of an area.  A wall's picture has holes where its glass is, and what's behind them is drawn as everything is; then the glass goes
//over whatever's further away than it is, whoever's in the room among that, in a colour that says whether the light's on.  What isn't seen
//through at all, as a shop's shutter, is as near from then on as it is.
//
//One that's open has no glass where it was, and that's drawn where it's gone.  Burglar bars are over all of it, and what opens behind them opens inwards.
class CAreaPanes : public CAreaOver
{
protected:
	CPictureStore*					mpcStore;		//None of these is held.
	CCityRooms*						mpcRooms;
	CAreaOver*						mpcUnder;		//What's drawn before them, or NULL.
	CPanePictures					mcPictures;
	CArrayTemplate<SPictureGlass>	masGlass;		//By the store's pictures.
	CArrayTemplate<SAreaPane>		masPanes;		//The farthest first.
	CAreaMarks*						mpcMarks;		//What broken glass looks like, or NULL.
	CArrayTemplate<SPaneCrack>		masCracks;		//One of the area's panes' after another's.

public:
	void			Init(CPictureStore* pcStore, CCityRooms* pcRooms);
	void			Kill(void);

	void			Find(Ptr<CCityArea> pArea, CCityThreads* pcThreads);
	void			Choose(CCitySimulation* pcSimulation, int32 iTick, CAreaOver* pcUnder, CAreaMarks* pcMarks = NULL);
	void			DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow) override;

	size			NumPanes(void) const;
	SAreaPane*		GetPane(size uiPane);
	SPictureGlass*	GetGlass(size uiPicture);
	size			NumCracks(void) const;
	void			LookAt(size uiPicture);

protected:
	void			Reach(size uiPictures);
	void			ChoosePicture(SAreaPane* psPane, const SGlazing* psGlazing, CCitySimulation* pcSimulation, int32 iTick, ECitySide eSide);
	void			FindWindows(SAreaPane* psPane, CCityWindows* pcWindows);
	void			ChooseOpen(SAreaPane* psPane, CCitySimulation* pcSimulation);
	void			ChooseCracks(SAreaPane* psPane);
	ARGB32			GetCrackAt(const SAreaPane* psPane, const SGlassPixel* psPixel);
	void			DrawPane(const SAreaRows* psRows, CAreaGlow* pcGlow, SAreaPane* psPane);
	void			DrawSashes(const SAreaRows* psRows, CAreaGlow* pcGlow, SAreaPane* psPane);
	ARGB32			GetOpenAt(const SAreaPane* psPane, const SGlassPixel* psPixel, ARGB32 sGlass);
	void			DrawPixels(const SAreaRows* psRows, CAreaGlow* pcGlow, SAreaPane* psPane, const SGlassPixel* psPixels, int32 iPixels, int32 iRow);
};


#endif // __AREA_PANES_H__

