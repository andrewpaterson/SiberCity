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
#ifndef __SMOKE_PAINTER_H__
#define __SMOKE_PAINTER_H__
#include "LiveFlames.h"
#include "SmokePlumes.h"


//Some smoke on the area: a puff, or part of the way from one to the next.
struct SSmokeDisc
{
	float32		x;			//Its middle, in pixels.
	float32		y;
	float32		fWide;		//Half as wide as it is.
	float32		fThick;
	int32		iDepth;
	int32		iTone;
};


//The smoke that's still in a flame's own air.
struct SSmokeFlame
{
	SFlameSeen*	psSeen;		//Not held.
	float32		fThick;		//Times what the flame's air has.
	int32		iTone;
};


//Draws plumes on an area.  All of the puffs over a pixel are added up and mixed into it once, in a few flat thicknesses so that their edges
//are as crisp as what's painted.
class CSmokePainter
{
protected:
	CArrayTemplate<SSmokeDisc>		masDiscs;
	CArrayTemplate<SSmokeFlame>		masFlames;
	CArrayTemplate<int32>			maiThick;		//For each of the area's pixels, and all 0 but while it's drawn.
	CArrayTemplate<int32>			maiTone;		//Each part of that times its tone.
	SInt32Vec2						msNorth;		//Where the city's northern corner is on the area.
	uint32							mauiColours[SMOKE_TONES];	//In the area's own order.

public:
	void			Init(void);
	void			Kill(void);

	void			Find(CCityArea* pcArea, CSmokePlumes* pcPlumes, CLiveFlames* pcFlames);		//Which may be NULL.
	void			DrawRows(const SAreaRows* psRows);
	size			NumDiscs(void) const;
	SSmokeDisc*		GetDisc(size uiDisc);

protected:
	void			AddDiscs(CSmokePlumes* pcPlumes, SSmokePlume* psPlume, SFlameSeen* psFlame);
	void			AddMouth(SSmokeSource* psSource, SSmokePuff* psNewest);
	void			AddDisc(SSmokeSource* psSource, SFloat32Vec3 sPlace, float32 fAge, float32 fSize, float32 fThick, int32 iTone, SFlameSeen* psFlame);
	void			MakeColours(bool bBlueFirst);
	void			AddUp(const SAreaRows* psRows, SSmokeDisc* psDisc, int32 iTop, int32 iEnd);
	void			AddFlame(const SAreaRows* psRows, SSmokeFlame* psFlame, int32 iTop, int32 iEnd);
	void			MixRow(const SAreaRows* psRows, int32 y);
};


#endif // __SMOKE_PAINTER_H__
