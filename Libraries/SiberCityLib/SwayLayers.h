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
#ifndef __SWAY_LAYERS_H__
#define __SWAY_LAYERS_H__
#include "BaseLib/Float32Vec3.h"
#include "ColourPicture.h"
#include "Guide.h"


#define SWAY_LEAST_REACH	1.7f		//From a layer's joint to its middle, in fine cells: a nearer one would swing too wildly.
#define SWAY_TURNS		4
#define SWAY_LAYERS		24		//In a turn.
#define SWAY_SHEET		256		//Each turn's, both ways,
#define SWAY_SHEET_WIDEST	1024	//or as many times that across, up to this, as a larger tree needs.
#define SWAY_TRUNK		0		//Its number,
#define SWAY_STILL		SWAY_LAYERS		//and that of what never moves: a planter, or the grass at a tree's foot.
#define SWAY_EDGE		GetColour(0x0c1010)
#define SWAY_QUAD		8		//Pixels a side, of the quads that a layer's card is cut into.


//Where one of a tree's layers is on its turn's sheet, and where it goes, in pixels of the tree's picture in that turn.
struct SSwayPlace
{
	int32			iTurn;
	int32			iLayer;		//SWAY_TRUNK, or a few of its branches that are near each other, with their leaves.
	int32			iDepth;		//How much nearer than the trunk, along x + y in DEPTH_UNITS: never less than that of one that's drawn before it.
	SFloat32Vec2	sJoint;		//Where it leaves the trunk, and
	float32			fJointNear;	//how much nearer than the trunk's foot that is, in fine cells.
	SFloat32Vec2	sMiddle;	//Of its leaves, the same.
	float32			fMiddleNear;
	int32			iWeight;	//Its share of the leaves, in thousandths.
	SInt32Vec2		sSheet;
	SInt32Vec2		sSize;
	SInt32Vec2		sPlace;
	SInt32Vec2		sCorner;	//Where the turn's picture is from the prop's corner, as SPropPicture's is.
};


//A tree's layers in all its turns, as "PaintCity plants trees" writes them, where they're the same whatever its health, and as PaintCity does for the city.
class CSwayPlaces
{
protected:
	CArrayTemplate<SSwayPlace>	masPlaces;	//A turn's together, in the order they're drawn in: the farthest first.

public:
	void		Init(void);
	void		Kill(void);

	bool		Read(const char* szText);
	void		Write(CChars* pszDest);
	void		Add(SSwayPlace* psPlace);
	int32		NumLayers(int32 iTurn);
	int32		GetSheetWide(void);					//Each turn's part of its sheet: as many times SWAY_SHEET as has all of them.
	SSwayPlace*	Get(int32 iTurn, int32 iLayer);		//By its order.

protected:
	bool		IsRight(SSwayPlace* psPlace);
};


//How a layer's held, and so how it moves.
enum ESwayHold
{
	SWH_Still,
	SWH_Trunk,		//It leans, as what's held by it pulls it: a tree's trunk, or a line that washing's on.
	SWH_Branches,	//By one end, and it swings round that any way.
	SWH_Cloth,		//By its top, and it swings out to either side and ripples.
	SWH_Sheet,		//By two of its sides, and it lifts and drops between them.
	SWH_Plate,		//By its top, and it swings a little along its wall, all in one piece.
	SWH_Ball,		//By its top, on a wire, and it swings any way.
	SWH_Canopy,		//By its middle, on a pole, and it tips any way and its rim flutters: an umbrella.
	SWH_Whip,		//By its foot, and it bends any way: one upright wire.
	SWH_Mast,		//The same, but it's everything there is from the foot up.
	SWH_Plant,		//By its foot, and it bends any way: a small plant in one picture.
	SWH_Sapling,	//The same, but it's wood and stiffer.
	SWH_Flowers,	//A bed of them, which nod each by itself.
	SWH_Bags,		//A pile of full plastic bags: it hardly leans, and what's loose of it rustles.
	SWH_Hedge,		//All along its foot, and each end goes with the piece that it meets there.
	SWH_PlantPart,	//The upper part of the plant before it, or the other end of a hedge.  It has no picture of its own.
};


//A corner of the quads that a layer's card is cut into, SWAY_QUAD pixels from the next, as it is with no wind.
struct SSwayCorner
{
	SFloat32Vec3	sFromJoint;		//In fine cells.
	float32			fWeight;		//How much of the layer's movement is seen there: more the farther it is from the joint.
	float32			fPartWeight;	//The same of the next layer's, if that's a SWH_PlantPart.
	float32			fLean;			//The same of the trunk's, which bends more the higher it is.
	float32			fHigh;			//Over the tree's foot, in fine cells.
	float32			fAcross;		//How far along what holds it, in fine cells, for what's held by a whole side.
	float32			fShake;			//How much of its leaves' own small movements is seen there, for a hedge.
};


//One layer of a tree in one of its healths and turns, on a card that stands up and goes from its joint's depth to its middle's.
struct SSwayLayer
{
	SSwayPlace					sPlace;
	ESwayHold					eHold;
	SFloat32Vec3				sStiff;			//One long: the way that it can't go, or hardly.  Branches have none, as theirs is along them.
	SInt32Vec2					sCard;			//The card's upper left on the tree's picture, and its size in pixels.  It's a pixel larger all round than
	SInt32Vec2					sSize;			//the layer, for the dark edge.
	CArrayTemplate<ARGB32>		masPixels;		//The card's.  What's edge has IsSwayEdge.
	CArrayTemplate<int32>		maiDepths;		//How near each pixel is from the prop's corner, for what's still or hangs.  Empty for a tree's that move.
	SInt32Vec2					sQuads;			//How many it's cut into.
	CArrayTemplate<SSwayCorner>	masCorners;		//One more than that each way.
	SFloat32Vec3				sJoint;			//From the tree's foot in fine cells, and
	SFloat32Vec3				sMiddle;		//its middle.

	bool	IsSwinging(void) const;		//On a spring of its own.
};


//A tree in one of its healths and turns, as its layers.  Their edges are behind all of them, so that an edge is only seen round the outside of the tree.
class CSwayView
{
protected:
	CArrayTemplate<SSwayLayer>	masLayers;
	SInt32Vec2					msSize;		//Of what all of them are in.
	SFloat32Vec2				msFoot;		//The trunk's, on the tree's picture.
	float32						mfHigh;		//How high the tree is from there, in fine cells.

public:
	void			Init(CSwayPlaces* pcPlaces, CColourPicture* pcSheet, int32 iTurn);	//The sheet's of all the turns.
	void			Init(SInt32Vec2 sSize, SFloat32Vec2 sFoot, float32 fHigh);	//With no layers yet.
	void			Kill(void);

	int32			NumLayers(void) const;
	SSwayLayer*		Get(int32 iLayer);
	SSwayLayer*		Add(ESwayHold eHold, SInt32Vec2 sPlace, SInt32Vec2 sSize, SInt32Vec2 sCorner);	//Clear, and its corners aren't set.
	SFloat32Vec3	GetFromFoot(float32 x, float32 y, float32 fNear);
	SInt32Vec2		GetSize(void) const;
	SInt32Vec2		GetCorner(void);			//Where its picture is from the prop's corner.
	int32			GetFootDepth(void);			//How near the trunk's foot is, from the prop's corner in DEPTH_UNITS.
	float32			GetHigh(void) const;
	void			SetDepth(int32 iLayer, int32 x, int32 y, int32 iDepth);		//For what's still, on the tree's picture.

protected:
	void			FindFoot(void);
	void			Cut(SSwayLayer* psLayer, CColourPicture* pcSheet);
	int32			FindRoots(SSwayLayer* psLayer);
	bool			IsUnderRoot(SSwayLayer* psLayer, int32 x, int32 y);
	void			CutQuads(SSwayLayer* psLayer);
};


bool	IsSwayEdge(ARGB32 sPixel);
bool	IsSwayPainted(ARGB32 sPixel);
float32	GetSwayLean(float32 fHigh, float32 fHighest);
void	GetSwayName(CChars* pszDest, const char* szProp);		//What its text's called: without its health, "birch 2" for "birch lush 2".


#endif // __SWAY_LAYERS_H__

