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
#ifndef __HANGING_THINGS_H__
#define __HANGING_THINGS_H__
#include "Guide.h"
#include "PropPictures.h"
#include "SwayLayers.h"


//A part of a prop that hangs, or what it hangs from.  It's in a plane that goes along the prop's x and up, in fine cells from its game cell's corner in the
//first turn.
struct SHangingPart
{
	uint16		uiProp;
	ESwayHold	eHold;		//SWH_Trunk is the line that the prop's cloths are on, and SWH_Still a pole that some of them may be over.
	float32		fFrom;		//Along x, and
	float32		fTo;
	float32		fY;			//how far along y that is.  A plate stands out from its wall, so it's the other way: its sides are along y, and this is its x.
	float32		fTop;		//Up from the lowest of its fine cells.  A cloth's on its prop's line, wherever that is, if it has one.
	float32		fBottom;
	float32		fSag;		//How much lower a line is in its middle.
	float32		fOut;		//How much further along y a sheet's foot is than its top.
	bool		bPlain;		//It's painted with no dark edge.
};


//Shares out a prop's own picture among what stays still and what hangs, so that at rest they're the picture itself.
//
//A pixel's place in a part's plane says which it's of, and a ball's is a circle on the picture.  What's behind something that hangs isn't on the picture: it's filled in from what's seen to both
//sides of it, where there's something, and is clear where there isn't.
class CHangingCutter
{
protected:
	uint16					muiProp;
	uint8					muiTurn;
	CColourPicture*			mpcPicture;		//Neither's held.
	CDepthPicture*			mpcDepths;
	CSwayView*				mpcView;
	SInt32Vec2				msHome;			//The prop's corner in its game cell, in fine cells.
	SInt32Vec2				msCorner;		//The picture's from the game cell's, on the screen.
	CArrayTemplate<int32>	maiParts;		//Which each pixel is of, HANGING_STILL, or HANGING_CLEAR.
	const SHangingPart*		mpsParts;		//The prop's.
	size					muiParts;

public:
	void	Cut(CSwayView* pcDest, SPropPicture* psPicture, CDepthPicture* pcDepths, SInt32Vec2 sHome);

protected:
	SFloat32Vec2	GetUpright(float32 fY, bool bAcross, float32 x, float32 y);
	SFloat32Vec2	GetInPlane(const SHangingPart* psPart, float32 x, float32 y);
	SFloat32Vec2	GetTurned(float32 fAlong, float32 fY);
	SFloat32Vec2	GetOnPicture(float32 fAlong, float32 fY, float32 fHigh);
	float32			GetTop(size uiPart, float32 fAlong);
	float32			GetLineMiddle(float32 fAlong);
	int32			FindPart(int32 x, int32 y);
	bool			IsBefore(const SHangingPart* psPart, SFloat32Vec2 sPlace, int32 x, int32 y);
	bool			IsPole(int32 x, int32 y);
	bool			IsBall(const SHangingPart* psPart, int32 x, int32 y);
	bool			IsUpright(const SHangingPart* psPart);
	bool			IsAbove(size uiPart, int32 x, int32 y);
	bool			IsCanopy(const SHangingPart* psPart, int32 x, int32 y);
	bool			IsSheet(int32 iPart);
	void			AddStill(void);
	void			FillBehind(SSwayLayer* psStill, int32 x);
	int32			FindStillTop(int32 x, int32* piOver);
	int32			FindBeside(int32 x, int32 iStep, int32 iOver, int32* piTop);
	void			FillUnder(SSwayLayer* psStill, int32 x);
	void			FillBeside(SSwayLayer* psStill, int32 x);
	void			AddPart(size uiPart);
	void			CloseBall(SSwayLayer* psLayer, size uiPart);
	void			SetCorners(SSwayLayer* psLayer, size uiPart);
	void			SetCanopyCorners(SSwayLayer* psLayer, size uiPart);
	void			SetUprightCorners(SSwayLayer* psLayer, size uiPart);
};


size	NumHangingParts(void);
const SHangingPart*	GetHangingPart(size uiPart);		//A prop's are together.


#endif // __HANGING_THINGS_H__

