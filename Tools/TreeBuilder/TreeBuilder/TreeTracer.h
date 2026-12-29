/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TreeBuilder

Codaphela TreeBuilder is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TreeBuilder is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TreeBuilder.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __TREE_TRACER_H__
#define __TREE_TRACER_H__
#include "BaseLib/ArrayTemplate.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "SiberCityLib/ColourPicture.h"
#include "StagedTree.h"


#define TREE_TURNS			4
#define TREE_ALL_TURNS		TREE_TURNS	//In place of one of them: all four, side by side.
#define TREE_VIEW_WIDTH		188		//The game's pixels, as PaintCity draws a prop of 2 by 2 game cells (CModel::Draw), so that the two lie over each other.
#define TREE_VIEW_HEIGHT	224
#define TREE_MOST_SCALE		16
#define TREE_MOST_RAYS		4096


//How a tree is drawn.
struct STreeDrawing
{
	int32	iScale;		//Pixels to one of the game's, each way.
	int32	iRays;		//To a pixel.
	int32	iToScale;	//CGrownTree::GetSize's.
};


//The light that a pixel's rays have found so far.
struct STreePixel
{
	SFloat32Vec3	sLight;		//Of all of them together,
	int32			iSeen;		//and how many of them met the tree.
};


typedef CArrayLargeTemplate<STreePixel>	CArrayTreePixel;


//Where something's seen in a turn.
struct STreeSeen
{
	float32	fX;		//The game's pixels from the turn's left and top.
	float32	fY;
	float32	fNear;	//How many fine cells nearer it is than the trunk's foot, along the ground's two ways together.
};


//Draws a tree in one of its turns, or in all of them, as the game sees it, on a clear ground.
//
//A path tracer: each ray goes on from what it meets, up to a few times, to find what light comes there from the sky, the sun and the rest of the
//tree.  The light is from above and the left of the picture whichever way the tree's turned, as it is on PaintCity's models.
//
//It's TREE_VIEW_WIDTH by TREE_VIEW_HEIGHT of the game's pixels for each turn.  One of a tree that's too big for that is as much bigger as it has to be, on
//both sides alike.
//
//One of its layers can be drawn by itself (BeginLayer).  It has the light it has in the whole tree, with the shadows of the rest, and all of it's seen, as if the rest
//were clear.
//
//The picture can be had after a few rays to a pixel and made smoother with more (AddRays).  How they're shared out makes no difference to it: it's the
//same with as many in all.
class CTreeTracer
{
protected:
	CWorkerThreadJobs	mcJobs;		//All but two of the computer's threads, so it can still be used for something else.
	CArrayTreePixel		masPixels;
	CStagedTree*		mpcTree;	//Not held.
	bool				mbLayer;	//Only the layer its tree has chosen.
	STreeSize			msSize;
	int32				miLeft;		//The game's pixels from its trunk's game cells' corner to the picture's edges,
	int32				miTop;
	int32				miWide;		//and how many of them a turn is.
	int32				miHigh;
	int32				miTurn;		//The first,
	int32				miTurns;	//and how many there are side by side.
	int32				miScale;
	int32				miRays;		//To each pixel so far.

public:
	void	Init(void);
	void	Kill(void);

	void	Begin(CStagedTree* pcTree, const STreeSize* psSize, int32 iTurn, int32 iScale);
	void	BeginLayer(CStagedTree* pcTree, const STreeSize* psSize, int32 iTurn, int32 iScale);	//The one that pcTree has chosen.
	bool	AddRays(CColourPicture* pcDest, int32 iRays, int32* piStop);	//False if another thread stopped it (it set *piStop), and then it's to begin again.  piStop may be NULL.
	int32	NumRays(void) const;
	void	GetSeen(STreeSeen* psDest, SFloat32Vec3* psPosition, int32 iTurn);	//Somewhere in the tree's mesh.

	void	AddRow(ARGB32* puiDest, int32 y, int32 iRays);	//For its own threads.

protected:
	int32	GetWidth(void) const;
	void	FitView(void);
	void	AddRay(STreePixel* psPixel, int32 x, int32 y, int32 iTurn, int32 iRay);
};


#endif // __TREE_TRACER_H__
