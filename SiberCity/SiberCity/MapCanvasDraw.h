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
#ifndef __MAP_CANVAS_DRAW_H__
#define __MAP_CANVAS_DRAW_H__
#include "SiberCityLib/WayLines.h"
#include "WindowLib/ImageCanvasDraw.h"


//Draws as much of the city's map as its canvas has room for, a game cell a pixel, with a white line round what the area
//shows of the ground, which is a rectangle on its corner.  What's marked is in the middle to begin with, but by the map's
//edges, and the map stays as it is until the mark's out of sight (StayMapScroll).  While the map's held (SetHeld), as it is
//while the pointer's dragged over it and past its edges, it only goes along as far as it has to for the mark to be seen.
//One that's been pulled along by hand (Pull) stays there, in sight of the mark or not, until the mark's put somewhere by hand.
//
//The way that whoever's chosen has still to go can be on it too (SetWay), under the mark.
//
//Neither's on the map's picture, so where the map doesn't go along only where they were and are is drawn again.
class CMapCanvasDraw : public CImageCanvasDraw
{
CONSTRUCTABLE(CMapCanvasDraw);
DESTRUCTABLE(CMapCanvasDraw);
protected:
	SInt32Vec2	msMark;		//Its middle, a game cell, or -1 if there's none yet,
	SInt32Vec2	msReach;	//and how far it goes from there (GetAreaReach).
	SInt32Vec2	msScroll;	//The game cell at the canvas's upper left.
	bool		mbHeld;
	bool		mbPulled;	//It stays where it is.
	bool		mbNew;		//Its mark hasn't been in the middle yet.
	CArrayTemplate<SMapWay>	masWay;

public:
	void	Init(ARGB32 sBackground);
	void	Class(void) override;
	void	Free(void) override;

	bool	Draw(Ptr<CCanvas> pCanvas) override;
	bool	CanDrawPart(Ptr<CCanvas> pCanvas) override;

	void		SetMark(Ptr<CCanvas> pCanvas, SInt32Vec2 sMark, SInt32Vec2 sReach, bool bByHand);
	void		SetWay(Ptr<CCanvas> pCanvas, CArrayTemplate<SMapWay>* pasWay);		//Empty for none.
	void		SetHeld(bool bHeld);
	void		Pull(Ptr<CCanvas> pCanvas, SInt32Vec2 sScroll);
	void		Forget(void);		//The next mark's in the middle, as the map's of somewhere else.
	SInt32Vec2	GetScroll(void) const;

protected:
	bool	Scroll(Ptr<CCanvas> pCanvas);
	void	InvalidateMark(Ptr<CCanvas> pCanvas);
	void	InvalidateWay(Ptr<CCanvas> pCanvas);
	void	DrawWay(Ptr<CCanvas> pCanvas);
	void	DrawMarkAt(Ptr<CCanvas> pCanvas, int32 iAcross, int32 iDown);
};


#endif // __MAP_CANVAS_DRAW_H__

