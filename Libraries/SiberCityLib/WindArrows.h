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
#ifndef __WIND_ARROWS_H__
#define __WIND_ARROWS_H__
#include "BaseLib/StdRandom.h"
#include "CityArea.h"
#include "CityAir.h"


//One that goes along with the air for a while, and then is somewhere else.
struct SWindArrow
{
	SFloat32Vec2	sPlace;		//Game cells.
	int32			iLeft;		//Milliseconds until it goes elsewhere.
	bool			bShown;		//It's in a street.  The rest are only so if it is:
	SInt32Vec2		sFrom;		//Its ends on the area,
	SInt32Vec2		sTo;
	int32			iDepthFrom;	//and how near they are.
	int32			iDepthTo;
	uint32			uiColour;	//In the area's own order.
};


//The air over an area, shown as arrows that drift along with it at about somebody's waist: longer where it's faster, and of another
//colour where the traffic has stirred it.  They're drawn over the area with whatever else goes over it, and behind what's nearer.
//
//It has some of the city's air of its own, which has no traffic: what differs from that is what's stirred.
class CWindArrows : public CAreaOver
{
protected:
	CCityGrid*					mpcGrid;		//Not held.
	CAreaOver*					mpcUnder;		//What else goes over the area, and is drawn before them.  Not held, and may be NULL.
	CCityAir*					mpcAir;			//Nor's this.
	CCityAir					mcCalm;
	CRandom						mcRandom;
	CArrayTemplate<SWindArrow>	masArrows;
	uint32						muiEdge;		//The colour under each of them, so that they're seen on anything.
	int64						miShown;		//When Find was last asked, or -1.

public:
	void	Init(CCityGrid* pcGrid, CCityAir* pcAir);
	void	Kill(void);

	void	Find(CCityArea* pcArea, int64 iMilliseconds, CAreaOver* pcUnder);
	void	DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow) override;

	size		NumArrows(void) const;
	SWindArrow*	GetArrow(size uiArrow);

protected:
	void	KeepNear(float32* pfPlace, int32 iMiddle, int32 iReach);
	void	PlaceArrow(SWindArrow* psArrow, SInt32Vec2 sMiddle, int32 iReach);
	bool	IsInStreet(SFloat32Vec2 sPlace);
	void	AimArrow(SWindArrow* psArrow, CCityArea* pcArea, SFloat32Vec2 sAir, float32 fStirred);
	void	DrawArrow(const SAreaRows* psRows, SWindArrow* psArrow, uint32 uiColour, int32 iDown);
	void	DrawLine(const SAreaRows* psRows, SInt32Vec2 sFrom, SInt32Vec2 sTo, int32 iDepthFrom, int32 iDepthTo, uint32 uiColour);
};


#endif // __WIND_ARROWS_H__

