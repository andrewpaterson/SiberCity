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
#ifndef __HEDGE_PIECES_H__
#define __HEDGE_PIECES_H__
#include "PlantCard.h"
#include "Props.h"


//How high a hedge's springs are made for, in fine cells.  It's the same for every piece, as two next to each other must move by the same where they meet.
#define HEDGE_HIGH		6.0f


//Makes a layer of a piece of a hedge, which is a game cell long.
//
//It has a spring at each end, for the wind that's there, and what's between them goes by some of both.  Where it meets the next piece it goes only by the
//spring that they share, by how high up it is, and its leaves don't shake by themselves.  So they stay together, whatever kind of health each is in.
class CHedgeCutter : public CPlantCard
{
protected:
	bool	mbAlongX;
	float32	mfNear;		//Its side that's seen, across it from the game cell's corner, in fine cells.
	float32	mfTop;		//How high it is.
	bool	mbDead;

public:
	void	Cut(CSwayView* pcDest, const SPropShape* psShape, uint8 uiTurn, bool bDead, SPropPicture* psPicture, CDepthPicture* pcDepths);

protected:
	bool	IsIn(int32 x, int32 y, int32 iPart) override;
	void	FindPlace(float32 x, float32 y, float32* pfAlong, float32* pfHigh);
	void	SetCorners(SSwayLayer* psLayer);
};


void	GetHedgeEnds(const SPropShape* psShape, uint8 uiTurn, SInt32Vec2* psFirst, SInt32Vec2* psSecond);		//From its game cell's corner, in fine cells.


#endif // __HEDGE_PIECES_H__

