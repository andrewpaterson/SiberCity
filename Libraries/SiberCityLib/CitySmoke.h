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
#ifndef __CITY_SMOKE_H__
#define __CITY_SMOKE_H__
#include "CityArea.h"
#include "CityAir.h"
#include "LiveFlames.h"


#define SMOKE_PUFFS			100		//The most that a plume has.
#define SMOKE_TONES			257
#define SMOKE_SOURCE_NONE	UINT32_MAX


enum ESmokeKind
{
	SO_Steam,		//Of vents.
	SO_White,		//Of chimneys.
	SO_Wood,		//Of wood that burns in an oil drum: soft and grey.
	SO_Oil,			//Of oil that does: thick and black.
	SO_Wisp,		//Of a fire in a room, which has a chimney's worth of draught of its own: thin and short.
	SO_Cooking,		//What rises from a wok or a cooker with somebody at it.
	SO_Airing,		//What comes out of a smoky room into the street, by an open window or a fan.
	SO_Max
};


//How one kind goes.
struct SSmokeKind
{
	int32		iLife;		//Milliseconds until a puff's gone,
	int32		iEvery;		//and until the next leaves: no more than SMOKE_PUFFS in a life.
	float32		fNarrow;	//Metres from a puff's middle to its edge as it leaves,
	float32		fWidens;	//and what's added in each second.
	float32		fRises;		//Metres a second as it leaves,
	float32		fDrifts;	//and in the end.
	float32		fThick;		//As it leaves,
	float32		fThins;		//and how soon it thins as it widens: at 2 there's as much of it all the way.
	float32		fOver;		//Metres over the top of what it comes out of that it's first seen.
	float32		fSmallest;	//Of all that, how large the smallest source's is,
	float32		fLargest;	//and the largest's.  Most are nearer the smallest.
	float32		fUneven;	//How much each comes and goes, and its puffs differ: 0 is hardly.
	int32		iTone;		//Of SMOKE_TONES: 0 is black, SMOKE_STEAM_TONE is steam's and the last is white,
	int32		iTonesApart;	//and how many lighter than that a puff may be, so that it billows.
	float32		fInFlame;	//How thick it is in the air of its flame (CFlameField), if it begins there: its puffs are only seen as they leave that.
};


//A way out of a room for its smoke.
enum ERoomExit
{
	RE_None,
	RE_Window,		//While it's open.
	RE_Fan,			//In a wall, while it's on.
};


//How far smoke may be from the middle of an opening as it goes through it, in metres.  Nothing at all for what's no opening.
struct SSmokeSpread
{
	SFloat32Vec3	sAcross;	//From the middle to one side,
	SFloat32Vec3	sUp;		//and to its top.
	bool			bRound;

	void			Init(void);
	SFloat32Vec3	GetAt(uint32 uiOwn) const;		//Anywhere in it, by a puff's number.
};


//What it comes out of.
struct SSmokeSource
{
	SFloat32Vec3	sPlace;		//Metres from the city's northern corner.
	SSmokeSpread	sSpread;	//If it's an opening, that's its middle.
	uint16			uiX;		//Its prop's game cell,
	uint16			uiY;
	uint8			uiLevel;	//and level there.
	uint8			uiKind;		//ESmokeKind.
	uint16			uiPad;
	uint32			uiOwn;		//A number of its own, so that no two go together.
	uint32			uiFire;		//Its flame's (GetFireNumber), if it has one.
	float32			fSize;		//Of its kind's: how wide its puffs are,
	float32			fRises;		//how fast they rise,
	float32			fThick;		//how thick they are,
	float32			fLasts;		//and how much of their life they're seen for.
	uint16			uiRoom;		//That it's in or comes out of, or CITY_NONE for all that's out of doors.
	uint8			uiExit;		//ERoomExit, if it comes out of one.
	uint32			uiWhich;	//Of its room's heats, or of the city's windows or fans.
	uint32			uiNext;		//The next in the same block of the city, or SMOKE_SOURCE_NONE.  Only for a room's.
	float32			fNow;		//How much of it there is now, from 0 to 1.
	int64			iOff;		//When it was last seen to have none, or INT64_MIN.
	int64			iOn;		//The same for some, or -1.
};


struct SSmokePuff
{
	SFloat32Vec3	sPlace;
	SFloat32Vec3	sSpeed;		//Metres a second, from when it last asked the air.
	int32			iAge;		//Milliseconds.
	int32			iAsks;		//At what age it asks again.
	float32			fSize;		//Of its source's, and
	float32			fThick;		//the same.
	uint32			uiOwn;
};


//All of the puffs from one source, by their numbers and round again.
struct SSmokePlume
{
	size		uiSource;
	int64		iNewest;		//Its number.
	bool		bWanted;
	SSmokePuff	asPuffs[SMOKE_PUFFS];
};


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


class CCityBehaviour;
struct SCityFan;
struct SCityWindow;


//The steam and smoke of a city over an area of it.
//
//Smoke has no cells.  A puff is a point that rises, widens and goes with the air where it is, so that it goes from the street's fine
//air into the city's coarse wind by itself.  Only the plumes that may be seen are kept.  One that comes to be is worked out from
//what the wind was, as if it had been there all along.
//
//All of the puffs over a pixel are added up and mixed into it once, in a few flat thicknesses so that their edges are as crisp as
//what's painted.  It's drawn after whatever else goes over the area, and behind what's nearer.
//
//In a room there's no wind.  Smoke goes up to the ceiling and along that to the nearest way out that there is, and what's in the air of
//a room comes out into the street there.
class CCitySmoke : public CAreaOver
{
protected:
	CCityGrid*						mpcGrid;		//Not held.
	CCityBehaviour*					mpcPeople;		//Who light what's in rooms.  Not held, and NULL if there's no smoke in them.
	CAreaOver*						mpcUnder;		//What's drawn before it.  Not held, and may be NULL.
	CArrayTemplate<SSmokeSource>	masSources;		//The street's, and then the rooms'.
	CArrayTemplate<uint32>			mauiFirst;		//For each block of the city the first of the rooms' that's in it, which leads to the others, or SMOKE_SOURCE_NONE.
	size							muiStreet;		//How many are the street's.
	CArrayTemplate<SSmokePlume>		masPlumes;
	CArrayTemplate<SSmokeDisc>		masDiscs;
	CArrayTemplate<SSmokeFlame>		masFlames;
	CArrayTemplate<int32>			maiThick;		//For each of the area's pixels, and all 0 but while it's drawn.
	CArrayTemplate<int32>			maiTone;		//Each part of that times its tone.
	uint32							mauiColours[SMOKE_TONES];	//In the area's own order.
	bool							mbBlack;
	int64							miShown;		//When Find was last asked, or -1.

public:
	void			Init(CCityGrid* pcGrid, bool bBlack = false);		//Whether oil smokes black, or grey as wood does.
	void			Kill(void);
	void			AddRooms(CCityBehaviour* pcPeople);			//What burns and what's cooked on in rooms smokes as well.

	void			Find(CCityArea* pcArea, CCityAir* pcAir, int64 iMilliseconds, CAreaOver* pcUnder, CLiveFlames* pcFlames = NULL);
	void			DrawRows(const SAreaRows* psRows, CAreaGlow* pcGlow) override;

	size			NumSources(void) const;
	SSmokeSource*	GetSource(size uiSource);
	size			NumPlumes(void) const;
	SSmokePlume*	GetPlume(size uiPlume);
	SSmokePuff*		GetPuff(SSmokePlume* psPlume, int32 iOlder);	//How many are newer than it.  NULL if it's gone.
	size			NumDiscs(void) const;
	SSmokeDisc*		GetDisc(size uiDisc);

protected:
	void			FindSources(int32 x, int32 y);
	ESmokeKind		FindKind(int32 x, int32 y, const SCityProp* psProp, uint32 uiOwn);
	void			SetSourceApart(SSmokeSource* psSource);
	void			AddRoomSource(uint32 uiHeat);
	void			AddInBlock(SSmokeSource* psSource);
	void			WantRooms(CCityArea* pcArea, int32 iReach, int64 iMilliseconds);
	void			AddRoomExit(ERoomExit eExit, uint32 uiWhich, int32 x, int32 y, int32 iStorey, uint16 uiRoom, uint8 uiSide, SFloat32Vec3 sPlace, const SSmokeSpread* psSpread);
	SFloat32Vec3	GetWindowPlace(SCityWindow* psWindow, float32 fOut, SSmokeSpread* psSpread);
	SFloat32Vec3	GetFanPlace(SCityFan* psFan, float32 fOut, SSmokeSpread* psSpread);
	void			AddRoomVent(uint32 uiFan);
	void			AddExitAt(ERoomExit eExit, uint32 uiWhich, uint16 uiRoom, SInt32Vec2 sCell, int32 iLevel, uint32 uiOwn, SFloat32Vec3 sPlace, const SSmokeSpread* psSpread);
	SFloat32Vec3	GetWallPlace(int32 x, int32 y, int32 iStorey, uint8 uiSide, float32 fAlong, float32 fUp, float32 fOut);
	void			SetNow(SSmokeSource* psSource, int64 iNow);
	float32			GetNow(SSmokeSource* psSource);
	ERoomExit		FindExit(uint16 uiRoom, SFloat32Vec3 sFrom, SFloat32Vec3* psExit, SSmokeSpread* psSpread);
	void			AskRoom(SSmokePuff* psPuff, SSmokeSource* psSource);
	bool			IsShown(CCityArea* pcArea, SSmokeSource* psSource, int32 iReach);
	SSmokePlume*	WantPlume(size uiSource);
	void			MovePlume(SSmokePlume* psPlume, CCityAir* pcAir, int64 iMilliseconds);
	void			BeginPuff(SSmokePuff* psPuff, SSmokeSource* psSource, int64 iNumber, int64 iBorn);
	void			MovePuff(SSmokePuff* psPuff, SSmokeSource* psSource, CCityAir* pcAir, int64 iBorn, int32 iAge, int64 iNow);
	void			LeanPuff(SSmokePuff* psPuff, SSmokeSource* psSource, CCityAir* pcAir, int64 iAt, int64 iNow);
	void			AskAir(SSmokePuff* psPuff, SSmokeSource* psSource, CCityAir* pcAir, int64 iAt, int64 iNow);
	float32			GetCeiling(int32 x, int32 y);
	bool			IsInBuilding(CCityAir* pcAir, SFloat32Vec3 sPlace);
	void			AddDiscs(SSmokePlume* psPlume, SInt32Vec2 sNorth, SFlameSeen* psFlame);
	void			AddDisc(SSmokeSource* psSource, SFloat32Vec3 sPlace, float32 fAge, float32 fSize, float32 fThick, int32 iTone, SInt32Vec2 sNorth, SFlameSeen* psFlame);
	void			MakeColours(bool bBlueFirst);
	void			AddUp(const SAreaRows* psRows, SSmokeDisc* psDisc, int32 iTop, int32 iEnd);
	void			AddFlame(const SAreaRows* psRows, SSmokeFlame* psFlame, int32 iTop, int32 iEnd);
	void			MixRow(const SAreaRows* psRows, int32 y);
};


const SSmokeKind*	GetSmokeKind(uint8 uiKind);
float32				GetSmokePart(uint32 uiOwn, uint32 uiWhich);


#endif // __CITY_SMOKE_H__

