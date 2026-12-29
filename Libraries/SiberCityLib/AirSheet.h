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
#ifndef __AIR_SHEET_H__
#define __AIR_SHEET_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Float32Vec2.h"


//What a sheet's air is like.
struct SAirKind
{
	float32	fSquare;	//How long a square's sides are, in metres.
	float32	fOver;		//Air that's in the way gets away upwards, and comes down again, within about this many metres.
	float32	fBack;		//How many seconds it takes to go back to what blows around it.
	int32	iRounds;	//How often the pressure's gone over in a step.
	bool	bGusts;		//What's around it is over it too, so its gusts come down everywhere and not only in at the edges.
};


//Air in a flat sheet that's seen from above, in squares, as a fluid: it's carried along by itself, goes round what's in its way and
//curls behind it.  How fast it goes through each side of a square is kept on that side, in metres a second, and so is how much of
//the side is open: a gap that's narrower than a square still lets some by.
//
//There's always other air around it, that comes in at its edges and that it goes back to when nothing stirs it.
class CAirSheet
{
protected:
	SAirKind				msKind;
	int32					miWidth;		//Squares.
	int32					miDepth;
	CArrayTemplate<float32>	mafX;			//Through each square's west side, and one more in each row: the last one's east side.
	CArrayTemplate<float32>	mafY;			//Through its north side, and one more row.
	CArrayTemplate<float32>	mafAroundX;		//What it goes back to, on the same sides.
	CArrayTemplate<float32>	mafAroundY;
	CArrayTemplate<float32>	mafOpenX;		//From 0, shut, to 1.
	CArrayTemplate<float32>	mafOpenY;
	CArrayTemplate<float32>	mafNextX;		//Room to work in.
	CArrayTemplate<float32>	mafNextY;
	CArrayTemplate<float32>	mafPressure;	//Of each square.  It's kept, as the next step's is much the same.
	CArrayTemplate<float32>	mafShare;		//One over all of the ways out of a square, or 0 if there are none.

public:
	void			Init(int32 iWidth, int32 iDepth, const SAirKind* psKind);
	void			Kill(void);

	void			SetOpenX(int32 x, int32 y, float32 fOpen);
	void			SetOpenY(int32 x, int32 y, float32 fOpen);
	void			FindShares(void);				//After any of those.
	void			SetAroundX(int32 x, int32 y, float32 fSpeed);
	void			SetAroundY(int32 x, int32 y, float32 fSpeed);
	void			Begin(void);					//It all goes as what's around it does.
	void			Shift(int32 x, int32 y);		//The sheet's moved over the ground by that many squares.

	void			Carry(float32 fSeconds);
	void			Push(SFloat32Vec2 sMiddle, SFloat32Vec2 sAhead, SFloat32Vec2 sHalf, SFloat32Vec2 sSpeed);
	void			Balance(void);

	SFloat32Vec2	GetAir(float32 x, float32 y) const;		//In squares from its north west corner.
	int32			GetWidth(void) const;
	int32			GetDepth(void) const;
	float32			GetOpenX(int32 x, int32 y) const;
	float32			GetOpenY(int32 x, int32 y) const;
	size			NumSides(void) const;			//In each of these two.
	const float32*	GetSidesX(void) const;
	const float32*	GetSidesY(void) const;

protected:
	size			GetSide(int32 x, int32 y) const;
	void			ShiftSides(CArrayTemplate<float32>* pafSides, const float32* pfAround, int32 x, int32 y);
	void			CarrySides(float32* pfNext, const float32* pfOpen, const float32* pfAround, bool bAlongX, float32 fSeconds);
	void			RoundPressure(const float32* pfOut, int32 iColour);
};


SFloat32Vec2	GetAirBetween(const float32* pfSidesX, const float32* pfSidesY, int32 iWidth, int32 iDepth, float32 x, float32 y);


#endif // __AIR_SHEET_H__

