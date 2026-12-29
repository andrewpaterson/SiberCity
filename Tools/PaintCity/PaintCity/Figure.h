/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __FIGURE_H__
#define __FIGURE_H__
#include "BaseLib/ArrayTemplate.h"
#include "FigureMath.h"


//What a pixel of someone is of.
enum EBodyTag
{
	BT_None,
	BT_Skin,
	BT_Hair,
	BT_Cloth,
	BT_Trim,
	BT_Dark,
	BT_Metal,
	BT_Light,
	BT_Shin,		//Whatever the middle over it has there.
	BT_Under,

	BT_MaxInSheets,

	//Only on people who are painted whole.
	BT_Steel = BT_MaxInSheets,
	BT_Gun,
	BT_Gap,
	BT_Bag,
	BT_Mesh,		//Every other pixel of it is what's under it, and the rest's BT_Net.
	BT_Net,

	BT_Max,
};


//What a ball's strung along.  A bone's one of these, and RIGHT_BONE or LEFT_BONE with it if there's one on each side.
enum EBodyBone
{
	BB_None,

	BB_Neck, BB_Head, BB_Jaw, BB_Nose, BB_Hair, BB_Knot, BB_Locks, BB_Crest, BB_Hood, BB_Cape, BB_Crown, BB_Peak, BB_Brim, BB_Lamp, BB_Ridge, BB_Mask, BB_Canister, BB_Lens,
	BB_Wrap, BB_Scarf, BB_Visor, BB_Strap, BB_Cup, BB_Band, BB_Microphone,

	BB_Trunk, BB_Collar, BB_Upper, BB_Sleeve, BB_Fore, BB_Hand, BB_Spike, BB_Pad, BB_ArmJoint, BB_Arm, BB_ArmElbow, BB_ArmFore, BB_ArmHand,

	BB_Seat, BB_Thigh, BB_Leg, BB_Knee, BB_Skirt, BB_Pocket, BB_Plate, BB_KneeCap,

	BB_Shin, BB_Boot, BB_Foot,

	BB_Pack, BB_Roll, BB_Aerial, BB_Spanner, BB_Blanket, BB_Sling, BB_Baby,

	BB_Rope,
	BB_LastRope = BB_Rope + 10,

	BB_Max,
};


#define RIGHT_BONE	0x100
#define LEFT_BONE	0x200
#define WORN_BONE	0x400		//EWornBone, not EBodyBone: something over what's worn, which no garment marks or cuts away.


#define FIGURE_SCALE	sqrt(50.0)				//Pixels to a fine cell: a ball is a circle this much bigger than it is.
#define FIGURE_VIEW		Vec(.6124, .6124, .5)	//To whoever is looking.
#define FIGURE_LIGHT	Vec(.26, .52, .81)		//To the light: over their right shoulder, on the left of the screen.


struct SBall
{
	SFloat64Vec3	sAt;
	float64			fRadius;
	float64			fAlong;		//How far along its bone it is.
	uint16			uiBone;
	uint8			uiTag;		//EBodyTag.
};


//One level of a trunk.
struct SSlab
{
	SFloat64Vec3	sMiddle;
	float64			fHalf;		//Half its width.
	float64			fRadius;
};


//Balls strung along a figure's bones.  Lengths are in fine cells, and someone is 8 high: x is the way they face, y is to their right
//and z is up from their feet.
class CFigure
{
protected:
	CArrayTemplate<SBall>	masBalls;

public:
	void			Init(void);
	void			Kill(void);

	void			Ball(const SFloat64Vec3& sAt, float64 fRadius, uint8 uiTag, uint16 uiBone = BB_None, float64 fAlong = 0);
	void			Limb(const SFloat64Vec3& a, const SFloat64Vec3& b, float64 fRadiusA, float64 fRadiusB, uint8 uiTag, uint16 uiBone = BB_None);
	void			Slabs(const SSlab* asSlabs, int32 iSlabs, uint8 uiTag, uint16 uiBone = BB_None);	//A trunk, from the bottom up, joined.
	void			LayDown(void);					//A head as it is on someone lying on their back.

	size			NumBalls(void);
	SBall*			GetBall(size ui);
};


uint8			GetBonePart(uint16 uiBone);							//EBodyBone: without which side it's on.
SFloat64Vec3	TurnRound(const SFloat64Vec3& v, float64 fTurn);	//By so many degrees, clockwise from above.
SFloat64Vec3	GetOnScreen(const SFloat64Vec3& sAt, bool bBack);	//Where a point is, in pixels from the feet's, and in z how near it is.
SFloat64Vec3	HangBone(float64 fLength, float64 fForward, float64 fOut);		//From its joint, swung that many degrees forward and out to y.
SFloat64Vec3	BendBones(const SFloat64Vec3& a, const SFloat64Vec3& b, float64 fFirst, float64 fSecond, const SFloat64Vec3& sWay);	//The joint between two that go from a to b.


#endif // __FIGURE_H__

