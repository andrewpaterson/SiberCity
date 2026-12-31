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
#ifndef __SWAY_SPRINGS_H__
#define __SWAY_SPRINGS_H__
#include "BaseLib/Int32Vec3.h"
#include "SwayLayers.h"


#define SWAY_STEP	16		//In milliseconds.  Steps begin at whole numbers of it, so a tree's the same however often it's drawn.
#define SWAY_BEFORE	6000	//How long a tree that comes into view has been in the wind,
#define PLANT_BEFORE	2000	//and a small plant, which forgets sooner.
#define SWAY_FELT	2		//The most places that something feels the wind at.
#define SWAY_KEPT	64		//Steps of the wind that it keeps, for a gust to get from one side of it to the other in.


//The wind, wherever and whenever it's asked for: the same place and time always have the same.
class CSwayWind
{
public:
	virtual SFloat32Vec2	GetWind(SInt32Vec3 sPlace, int64 iMilliseconds) = 0;	//Along x and y in metres a second, at a place in the city's fine cells.
};


//Where something feels the wind.
struct SSwayFelt
{
	SInt32Vec3		sPlace;					//In the city's fine cells.
	SFloat32Vec2	asWinds[SWAY_KEPT];		//Of the last steps, by their number.  0.75 is light, and 1.1 strong.
};


//One layer as a weight on a spring from the trunk, that can go any way in 3D.  The trunk and what's still weigh nothing here.
struct SSwaySpring
{
	int32			iFelt;			//Which of the places the wind that it feels is at.
	float32			fMass;
	float32			fSpring;		//What pulls it back, and
	float32			fDamping;		//what slows it.
	float32			fRiseSpring;
	float32			fRiseDamping;
	float32			fPush;			//How much of the wind it catches.
	float32			fHeight;		//Of its joint, as how much of the trunk's lean is there.
	float32			fTurn;			//Where it is in its own small movements, so that no two are together.
	float32			fRiseTurn;		//How fast it bounces, in radians a second.
	float32			fBounce;		//How much of a push goes up and down.
	float32			fKeep;			//How much of one goes the way that it's stiff.
	float32			fFlutter;		//How far its own small movements go in a wind of 1, in fine cells,
	float32			fRipples;		//how many of them go by in a second, a whole number,
	float32			fRippleUp;		//and how much later they are for each fine cell up,
	float32			fRippleAcross;	//and across, in radians.
	SFloat32Vec3	sAlong;			//One long, from its joint to its middle: the way that it's stiff.

	SFloat32Vec3	sMoved;			//How far its middle is from where it is with no wind, in fine cells,
	SFloat32Vec3	sSpeed;			//and how fast it's going, in fine cells a second.
	float32			fRise;
	float32			fRiseSpeed;
	SFloat32Vec3	sFlutter;		//What the leaves' own shaking comes to at the most, now.
};


//A tree that the wind moves: its trunk is a spring from the ground, and each group of its branches is one from the trunk.
//
//A group swings round its joint and stays as long as it is, and the farther out along it something is the farther it goes.
//
//A piece of a hedge feels the wind at both of its ends, and all else at one place.
class CSwaySprings
{
protected:
	CSwayView*					mpcView;		//Not held.
	SSwayFelt					masFelt[SWAY_FELT];
	int32						miFelt;			//How many of those it has.
	CArrayTemplate<SSwaySpring>	masSprings;		//The view's layers', and nothing in the trunk's.
	bool						mbBare;			//Dead: only its branches move, half as far as if they had leaves.
	bool						mbMoved;		//Whether miTime is when it is.
	int64						miTime;
	int32						miBefore;		//How long it's been in the wind when it begins.
	float32						mfScale;		//Beside the tree that the springs were made for.
	float32						mfMass;
	float32						mfSpring;
	float32						mfDamping;
	float32						mfPull;			//How much of what's held by the trunk pulls it feels.
	float32						mfWide;			//How far from the trunk the farthest group's middle is, in fine cells.
	SFloat32Vec3				msLean;			//How far the top of the trunk is to the side.
	SFloat32Vec3				msLeanSpeed;

public:
	void			Init(CSwayView* pcView, SInt32Vec3 sPlace, bool bBare);
	void			Init(CSwayView* pcView, SInt32Vec3 sFirst, SInt32Vec3 sSecond);		//A piece of a hedge.
	void			Kill(void);

	void			MoveTo(CSwayWind* pcWind, int64 iMilliseconds, const SFloat32Vec2* psStirs = NULL);		//To the last step that has begun by then.  psStirs
																												//has what else blows at each place until then, in metres a second.
	SFloat32Vec3	GetMoved(int32 iLayer, SSwayCorner* psCorner);	//How far a corner of a layer's card is from where it is with no wind, in fine cells.
	int32			NumPlaces(void) const;
	SInt32Vec3		GetPlace(int32 iFelt = 0) const;

protected:
	void			MakeSpring(SSwaySpring* psSpring, SSwayLayer* psLayer, int32 iMiddle);
	void			MakeHanging(SSwaySpring* psSpring, SSwayLayer* psLayer);
	void			MakePlant(SSwaySpring* psSpring, SSwayLayer* psLayer, ESwayHold eHold);
	void			MakeHedge(SSwaySpring* psSpring);
	void			SetTrunk(float32 fMass, float32 fSwings, float32 fPull);
	float32			GetOwn(void);
	void			Begin(CSwayWind* pcWind);
	void			Step(void);
	void			KeepWinds(CSwayWind* pcWind, const SFloat32Vec2* psStirs);
	SFloat32Vec2	FeelWind(CSwayWind* pcWind, SInt32Vec3 sPlace, SFloat32Vec2 sStir);
	SFloat32Vec3	GetWind(SSwayLayer* psLayer, SSwaySpring* psSpring);
	SFloat32Vec3	GetPush(SSwayLayer* psLayer, SSwaySpring* psSpring, SFloat32Vec3 sWind);
	SFloat32Vec3	GetFlutter(SSwayLayer* psLayer, SSwaySpring* psSpring, SFloat32Vec3 sWind);
	SFloat32Vec3	GetShaken(SSwaySpring* psSpring, SSwayCorner* psCorner);
	SFloat32Vec3	GetTipped(SSwayLayer* psLayer, SSwaySpring* psSpring, SSwayCorner* psCorner);
	SFloat32Vec3	GetSwung(SSwaySpring* psSpring, SSwayCorner* psCorner);
};


#endif // __SWAY_SPRINGS_H__

