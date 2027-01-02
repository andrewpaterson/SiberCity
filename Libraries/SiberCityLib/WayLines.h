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
#ifndef __WAY_LINES_H__
#define __WAY_LINES_H__
#include "CityArea.h"
#include "WayPoints.h"


//From one point of a way to the next, as it's on the area.
struct SWayLine
{
	SInt32Vec2	sFrom;
	SInt32Vec2	sTo;
	int32		iDepthFrom;
	int32		iDepthTo;
	uint32		uiColour;
	bool		bHidden;		//It's over the storeys that are shown, so there's nothing that it'd be seen on.
};


//Something at a point of a way.
enum EWayMark
{
	WM_Next,		//A ring: where they're walking to now.
	WM_PartEnd,		//A diamond.
	WM_Goal,		//A cross.
};


struct SWayMark
{
	uint8		uiMark;			//EWayMark.
	SInt32Vec2	sPlace;
	uint32		uiColour;
};


//A game cell of a way, for a map that has one in a pixel.  They're in a straight line from the one before it.
struct SMapWay
{
	SInt32Vec2	sCell;
	ARGB32		sColour;
	bool		bAway;			//There's nothing between the two.
};


//The way that whoever's chosen has still to go (CWayPoints), or the vehicle that is, over an area, coloured by how they go it.  It's whole where it can be seen, and
//dotted where something's in front of it or the storey that it's on isn't shown.
class CWayLines : public CAreaOver
{
protected:
	CCityGrid*					mpcGrid;		//Not held.
	CAreaOver*					mpcUnder;		//What else goes over the area, and is drawn before them.  Not held, and may be NULL.
	CWayPoints					mcPoints;
	CArrayTemplate<SWayLine>	masLines;		//Those that are on the area.
	CArrayTemplate<SWayMark>	masMarks;
	uint32						muiEdge;
	uint16						muiWho;			//Whose it is, or BEHAVIOUR_NONE,
	uint16						muiVehicle;		//or which of the COwnedVehicles', or BEHAVIOUR_NONE,
	uint16						muiTraffic;		//or which of the traffic's, or BEHAVIOUR_NONE.

public:
	void		Init(CCitySimulation* pcSimulation);
	void		Kill(void);

	void		SetWhose(uint16 uiWho, uint16 uiVehicle, uint16 uiTraffic);
	void		Find(CCityArea* pcArea, CAreaOver* pcUnder);
	void		DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow) override;

	CWayPoints*	GetPoints(void);
	size		NumLines(void) const;
	SWayLine*	GetLine(size uiLine);

protected:
	void		FindPoints(void);
	bool		IsOverShown(CCityArea* pcArea, SWayPoint* psPoint);
	void		AddLine(CCityArea* pcArea, SWayPoint* psFrom, SWayPoint* psTo);
	void		AddMark(CCityArea* pcArea, SWayPoint* psPoint, EWayMark eMark);
	void		DrawLine(const SAreaRows* psRows, SWayLine* psLine, uint32 uiColour, int32 iDown, bool bDots);
	void		DrawMark(const SAreaRows* psRows, SWayMark* psMark, uint32 uiColour, SInt32Vec2 sOff);
	void		DrawFlat(const SAreaRows* psRows, SInt32Vec2 sFrom, SInt32Vec2 sTo, uint32 uiColour);
};


ARGB32	GetWayColour(uint8 uiKind);
void	FindMapWay(CArrayTemplate<SMapWay>* pasDest, CWayPoints* pcPoints);


#endif // __WAY_LINES_H__

