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
#ifndef __PEOPLE_PICTURES_H__
#define __PEOPLE_PICTURES_H__
#include "CitySimulation.h"
#include "ColourPicture.h"
#include "Guide.h"
#include "PersonPaintings.h"
#include "PersonParts.h"
#include "PersonThings.h"
#include "PersonWear.h"


#define PERSON_FRAMES			8		//Of a walk, two steps.
#define PERSON_FRAME_UNITS		54		//How far someone walks in one, in WALK_UNITS,
#define PERSON_RUN_UNITS		72		//or runs: as far as the foot that's on the ground goes back in it.
#define PERSON_PICTURE_WIDTH	68
#define PERSON_PICTURE_HEIGHT	72
#define PERSON_FEET_X			34		//Where on a picture the place they're at is, on the ground.
#define PERSON_FEET_Y			56

#define PEOPLE_PICTURES_MOST	2048	//At once.
#define FLASHES_MOST			16		//Of what's seen at guns' muzzles.
#define FLASH_LEAST				8		//How many pixels of one have to be seen past whoever fires.

#define PERSON_OUTLINE_COLOUR	GetColour(0x08090c)	//Nearly black, and nothing else of anyone's is just this.


//Someone put together, and how near each of their pixels is, from their feet's MOVER_DEPTH_MIDDLE and in DEPTH_UNITS.
struct SPersonPicture
{
	CColourPicture	cColours;
	CDepthPicture	cDepths;
	SPersonJoint	sHead;		//From their feet, before it's mirrored.
	SPersonJoint	sHands;
	int32			iWeaponFace;	//Which of WEAPON_FACES what's in their hands is seen from, if it's a weapon.
	bool			bMirror;
};


//What's seen at a gun's muzzle as it's fired.
struct SFlashPicture
{
	CColourPicture	cColours;
	CDepthPicture	cDepths;	//As theirs who fires it.
	SInt32Vec2		sCorner;	//Where its upper left is from their feet.
};


//Which frames of their sheets somebody who's painted is drawn from.
struct SPaintedFrames
{
	uint8	uiLegs;
	uint8	uiTop;			//And the pack's.
	uint8	uiHead;
	uint8	uiTurned;		//Which of TURNED_FACES of the turned sheets, or TURNED_NONE for the others.
	bool	bPackTurned;	//The pack's from its turned sheet too.
};


//Pictures of people, each put together from their parts in a pose when it's wanted: whichever of two parts is nearer at a
//pixel is the one that's seen, so a hand, a collar or a pack is in front or behind as it should be.  The parts are seen
//from the front facing east and from behind facing west, and are mirrored for south and north.
//
//Whoever has on only what's been painted is put together from the paintings' parts, and anyone else from the models'.
class CPeoplePictures
{
protected:
	CPersonParts					mcParts;
	CPersonPaintings				mcPaintings;
	CPersonThings					mcThings;
	CArrayTemplate<SPersonPicture>	masPictures;
	size							muiPictures;	//How many are being used.
	SFlashPicture					masFlashes[FLASHES_MOST];
	size							muiFlashes;		//The same.
	CChars							mszProblems;	//The things'.

public:
	void				Init(const char* szDirectory);
	void				Kill(void);

	void				Restart(void);
	SPersonPicture*		Draw(const SPersonWear* psWear, EPersonPose ePose, uint8 uiFacing, uint32 uiFrame, EPersonThing eCarried = TH_None, int32 iTwist = 0);
	SFlashPicture*		DrawFlash(SPersonPicture* psWho, EPersonThing eWeapon);		//NULL if none of it's to be seen.
	SPersonPicture*		DrawThing(EPersonThing eThing, uint8 uiFacing);
	void				CutAtWater(SPersonPicture* psDest, int32 iRows);
	void				DrawTouches(SPersonPicture* psDest, const SPersonShown* psShown, uint32 uiTick);
	const char*			GetProblems(void);
	const char*			GetThingProblems(void);
	const char*			GetPaintingProblems(void);
	CPersonPaintings*	GetPaintings(void);
	SPaintedFrames		FindFrames(const SPaintedWear* psPainted, EPersonPose ePose, uint8 uiFacing, uint32 uiFrame, int32 iTwist);

protected:
	SPersonPicture*		Clear(void);
	void				DrawThingAt(SPersonPicture* psDest, EPersonThing eThing, uint8 uiFace, SPersonJoint sJoint, bool bMirror);
	void				DrawCarried(SPersonPicture* psDest, EPersonThing eCarried, uint8 uiFace, uint8 uiTurned, bool bMirror);
	void				DrawWeapon(SPersonPicture* psDest, EPersonThing eWeapon, int32 iFace, bool bMirror);
	void				DrawModelled(SPersonPicture* psDest, const SPersonWear* psWear, EPersonPose ePose, uint8 uiFace, uint32 uiFrame, EPersonThing eCarried, bool bMirror);
	void				DrawPainted(SPersonPicture* psDest, const SPersonWear* psWear, const SPaintedWear* psPainted, const SPaintedFrames* psFrames, EPersonPose ePose, uint8 uiFace, EPersonThing eCarried, bool bMirror);
	void				DrawPaintedPart(SPersonPicture* psDest, const SPersonWear* psWear, SPersonPart* psPart, SPersonJoint sJoint, bool bMirror);
	SPersonPart*		GetPaintedPart(const SPaintedWear* psPainted, EPaintingPart ePart, uint8 uiFace, uint8 uiTurned, uint8 uiFrame);
	void				DrawPart(SPersonPicture* psDest, const SPersonWear* psWear, EPersonSlot eSlot, uint8 uiFace, uint8 uiFrame, SPersonJoint sJoint, bool bMirror);
	void				DrawOutline(SPersonPicture* psDest);
	void				DrawArc(SPersonPicture* psDest, EPersonThing eTorch, uint8 uiFace, bool bMirror);
	void				LightFrom(SPersonPicture* psDest, SInt32Vec2 sArc, int32 iFar);
	void				DrawSmoke(SPersonPicture* psDest, uint8 uiSmoke, uint8 uiFacing, uint32 uiTick);
	void				DrawHeldHand(SPersonPicture* psDest, const SPersonWear* psWear, SInt32Vec2 sFrom);
	void				PutNearer(SPersonPicture* psDest, int32 x, int32 y, bool bMirror, int32 iNear, ARGB32 sColour);
	void				PutOver(SPersonPicture* psDest, int32 x, int32 y, ARGB32 sColour);
};


SPersonJoint	AddPersonJoints(SPersonJoint sOne, SPersonJoint sOther);
uint32			GetFrameUnits(EPersonPose ePose);


#endif // __PEOPLE_PICTURES_H__
