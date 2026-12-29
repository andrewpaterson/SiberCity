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
#ifndef __TREE_SPRINGS_H__
#define __TREE_SPRINGS_H__
#include "BaseLib/Int32Vec2.h"
#include "TreeLayerViews.h"


#define TREE_SPRING_STEP	16		//In milliseconds.  Steps begin at whole numbers of it, so a tree's the same however often it's drawn.
#define TREE_SPRING_BEFORE	6000	//How long a tree that comes into view has been in the wind.


//The wind, wherever and whenever it's asked for: the same place and time always have the same.
class CTreeWind
{
public:
	virtual float32	GetStrength(SInt32Vec2 sPlace, int64 iMilliseconds) = 0;	//0 is still, 0.75 light and 1.1 strong, and it's below 0 when it blows to the
																				//left on the screen.  sPlace is in the city's fine cells.
};


//One layer as a weight on a spring from the trunk.  The trunk and the ground weigh nothing here.
struct STreeSpring
{
	float32	fMass;
	float32	fSpring;	//What pulls it back, and
	float32	fDamping;	//what slows it.
	float32	fRiseSpring;
	float32	fRiseDamping;
	float32	fPush;		//How much of the wind it catches.
	float32	fTilt;		//How far it goes down for each pixel sideways.
	float32	fHeight;	//Of its joint, as how much of the trunk's lean is there.
	float32	fTurn;		//Where it is in its own small movements, so that no two are together.
	float32	fRiseTurn;	//How fast it bounces, in radians a second.
	int32	iLag;		//How much later than at the trunk a gust reaches it, in milliseconds.

	float32	fAcross;	//Where it is, in pixels,
	float32	fSpeed;		//and how fast it's going, in pixels a second.
	float32	fRise;
	float32	fRiseSpeed;
};


//A tree that the wind moves: its trunk is a spring from the ground, and each group of its branches is one from the trunk.
//
//Nothing's turned or made larger.  Each row of a layer goes sideways by whole pixels, and all of the layer up or down by the same.  A layer's rows go by how
//far they are from its joint, and the trunk's by how high they are.
class CTreeSprings
{
protected:
	CTreeLayerView*				mpcView;		//Not held.
	SInt32Vec2					msPlace;		//Of the trunk's foot, in the city's fine cells.
	CArrayTemplate<STreeSpring>	masSprings;		//The view's layers', and nothing in the trunk's.
	bool						mbBare;			//Dead: only its branches move, half as far as if they had leaves.
	bool						mbMoved;		//Whether miTime is when it is.
	int64						miTime;
	float32						mfMiddle;		//Where the trunk leaves the ground: how far across, and
	float32						mfFoot;			//its row, and
	float32						mfHigh;			//how high the tree is.
	float32						mfScale;		//Beside the tree that the springs were made for.
	float32						mfMass;
	float32						mfSpring;
	float32						mfDamping;
	float32						mfLean;			//How far the top of the trunk is to the side.
	float32						mfLeanSpeed;
	float32						mfWind;			//At the trunk.

public:
	void	Init(CTreeLayerView* pcView, SInt32Vec2 sPlace, bool bBare);
	void	Kill(void);

	void	MoveTo(CTreeWind* pcWind, int64 iMilliseconds);		//To the last step that has begun by then.
	int32	GetShift(int32 iLayer, int32 iRow);		//How far to the right a row of the tree's picture is drawn, for a layer by its order.
	int32	GetRise(int32 iLayer);					//How far down the whole layer is.

protected:
	bool	IsBranches(int32 iLayer);
	void	MakeSpring(STreeSpring* psSpring, STreeLayerPlace* psPlace, int32 iMiddle);
	void	Begin(CTreeWind* pcWind);
	void	Step(CTreeWind* pcWind);
	float32	GetLean(float32 fRow);
	float32	GetWind(CTreeWind* pcWind, int32 iLag);
};


#endif // __TREE_SPRINGS_H__
