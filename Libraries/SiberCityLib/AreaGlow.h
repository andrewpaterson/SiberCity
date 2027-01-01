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
#ifndef __AREA_GLOW_H__
#define __AREA_GLOW_H__
#include "AreaDepths.h"
#include "ChangingPictures.h"
#include "Headlights.h"
#include "RunPicture.h"


#define GLOW_PIXELS		64	//The most that LightPixels lights at once.
#define GLOW_ROOM		8	//Game cells each way, from GLOW_ROOM_BEFORE less than its own,
#define GLOW_ROOM_BEFORE	4
#define GLOW_ROOM_BEAM		3	//or this many further the way a floodlight points.


//What a sign or a screen gives off, found once from its picture, and once from each frame of one that changes.
struct SSignLight
{
	bool		bLooked;
	bool		bLit;
	bool		bScreen;		//It lights only the room it's in, and isn't seen in the ground.
	bool		bLamp;			//It lights what's lower than it all round, but not the insides of buildings, and only in the dark hours.
	bool		bBeam;			//A lamp that shines one way, forwards and down, whether or not its face is seen.
	size		uiFront;		//The picture that shows what's lit.  A screen that's seen from behind isn't on its own.
	int64		iBright;		//How bright all of a screen's lit pixels are between them.
	int32		iFrames;		//How many frames it has been looked at in: 0 before it's first seen to change.
	size		uiFrames;		//Which of masFrames the first of those is.
	int32		iLit;			//Pixels.
	SInt32Vec2	sMiddle;		//Of what's lit, on its picture.
	SInt32Vec2	sHalf;			//How far that goes each way.
	int32		iDepth;			//The middle's, from the picture's corner in DEPTH_UNITS.
	int32		iReach;			//In fine cells, how far it's seen on what's round it.
	int32		iBehind;		//How far behind it it still lights things, in GLOW_PARTS of a fine cell.
	int32		iMost;			//The most it lights anything, of 255.
	int32		aiColour[3];	//Red, green and blue, the most of them 255.
	uint8		uiTurn;			//The side of its game cell that it shines away from is this one.
};


//One of them in an area.
struct SAreaLight
{
	size		uiPicture;
	SInt32Vec2	sPlace;			//Its picture's upper left on the area.
	int32		iDepth;
	int32		iGround;		//How far under the bottom of the picture's prop the ground is, in fine cells, or a screen's floor.
	SInt32Vec3	sFine;			//Where in the city the prop is.
	uint16		uiX;			//The game cell it's in, and how far from the ground, as SAreaPicture's.
	uint16		uiY;
	uint16		uiLevel;
	int32		iFrame;			//Which it shows, or -1 if that hasn't been said: it's as it was painted.
	uint8		uiBeforeX;		//How many game cells before its own the first of uiCells is, each way.
	uint8		uiBeforeY;
	uint64		uiCells;		//Of the GLOW_ROOM by GLOW_ROOM game cells round it, a bit for each that a screen lights, or for a lamp each that's outside.
	uint64		uiSouth;		//Those of them whose south side is an outside wall, or for a lamp of the others, and
	uint64		uiEast;			//whose east side is.
};


//Where a sign in an area lights things.  How far things are from it is in GLOW_PARTS of a fine cell.
struct SGlowReach
{
	SSignLight*	psSign;			//As it is now.
	SAreaLight*	psLight;
	SInt32Vec2	sMiddle;		//On the area.
	SInt32Vec2	sSize;			//Its picture's.
	int32		iSquare;		//How far it reaches, squared.
	bool		bGround;		//It's over ground that it's seen in,
	int32		iGround;		//which is this far up from its middle: less than 0.
	SInt32Vec2	sRoom;			//Where the middle is from the first of the light's uiCells, and
	int32		iFloor;			//how far up from it the floor is, less than 0, and
	int32		iCeiling;		//the ceiling.  All only for a screen.
	int32		iMirror;		//How far down the screen from the sign what's seen of it in the ground is.
	int32		iWide;			//Pixels to each side, and
	int32		iTop;			//from this row
	int32		iEnd;			//to before this one.
};


//What a lamp may light of a row.
struct SLampSpan
{
	SGlowReach*		psReach;
	int32			iFrom;
	int32			iTo;
};


//The light that the signs in an area shed on what's near them: the wall they hang on, whoever goes by, and the wet ground
//in front, which they're seen in upside down.  It isn't part of any picture, so a wall's is the same wherever it is.  A sign
//gives off what's lit of it in the frame that it shows, and none when it's out.
//
//A television, a terminal or a jukebox lights the room it stands in as well, up to its walls, whichever way it's turned.
//
//A lamp in a street or a park makes a pool of light under it, once it's dark.
class CAreaGlow
{
protected:
	CPictureStore*					mpcStore;
	CPropTable*						mpcProps;
	int32							miWidth;
	int32							miHeight;
	CArrayTemplate<SSignLight>		masSigns;		//By the store's pictures.
	CArrayTemplate<SSignLight>		masFrames;		//Of those that change, a sign's after another's.
	CArrayTemplate<SAreaLight>		masLights;
	CArrayTemplate<SGlowReach>		masReaches;		//Of those that are lit now.
	CHeadlights						mcHeadlights;
	CArrayTemplate<uint8>			mauiLight;		//Red, green and blue for every pixel.
	bool							mbLamps;		//Whether the lamps are on.
	CArrayTemplate<uint8>			mauiLamps;		//The lamps' light for every pixel, which stays the same, and
	CArrayTemplate<int32>			maiLampDepths;	//how near what's there was when it was found.
	CArrayTemplate<uint32>			mauiLampRows;	//The muiLamps that each row of them was found for.
	uint32							muiLamps;		//Goes by which lamps are lit and where.

public:
	void			Init(CPictureStore* pcStore, CPropTable* pcProps, int32 iWidth, int32 iHeight);
	void			Kill(void);

	void			Clear(void);
	void			Add(size uiPicture, SInt32Vec2 sPlace, SInt32Vec3 sFine, int32 iGround, SInt32Vec3 sCell);
	void			SetFrame(size uiLight, int32 iFrame, SChangingPicture* psChanging);
	void			SetLamps(bool bLamps);
	CHeadlights*	GetHeadlights(void);
	void			FindReaches(void);
	void			MakeRows(CAreaDepths* pcDepths, int32 iTop, int32 iEnd);
	void			LightRows(const SAreaRows* psRows);
	void			Light(int32 x, int32 y, ARGB32* psColour);
	void			LightPixels(ARGB32* psColours, const int32* piDepths, int32 x, int32 y, int32 iPixels);

	size			NumLights(void) const;
	SAreaLight*		GetLight(size uiLight);
	size			GetFront(SAreaLight* psLight);
	SSignLight*		GetSignNow(SAreaLight* psLight);

protected:
	SSignLight*		GetSign(size uiPicture);
	void			LookAt(SSignLight* psSign, size uiPicture, CColourPicture* pcColours);
	void			LookAtScreen(SSignLight* psSign, size uiFront, CColourPicture* pcColours);
	void			SumColour(SSignLight* psSign, CColourPicture* pcColours, CDepthPicture* pcDepths, CArrayTemplate<uint8>* pauiOn);
	void			TurnRound(SSignLight* psSign, size uiPicture);
	bool			IsInRoom(SGlowReach* psReach, int32 iNear, int32 iAside, int32 iHigh);
	bool			IsOutside(SGlowReach* psReach, int32 iNear, int32 iAside);
	void			LookAtFrames(size uiPicture, SChangingPicture* psChanging);
	void			SetReach(SGlowReach* psReach, SAreaLight* psLight, SSignLight* psSign);
	void			GetAcross(SGlowReach* psReach, int32 y, int32* piFrom, int32* piTo);
	int32			GetLightAt(SGlowReach* psReach, int32 iNear, int32 x, int32 y);
	int32			GetReflectionAt(SGlowReach* psReach, int32 iNear, int32 x, int32 y);
	bool			IsOwn(SGlowReach* psReach, CAreaDepths* pcDepths, int32 x, int32 y);
	void			Shed(SGlowReach* psReach, CAreaDepths* pcDepths, int32 iTop, int32 iEnd);
	void			ShedLamps(CAreaDepths* pcDepths, int32 y);
	void			FindLampLight(SLampSpan* pasSpans, size uiSpans, CAreaDepths* pcDepths, int32 x, int32 y);
	int32			GetReflection(SSignLight* psSign, int32 iAside, int32 iDown, int32 y);
};


#endif // __AREA_GLOW_H__

