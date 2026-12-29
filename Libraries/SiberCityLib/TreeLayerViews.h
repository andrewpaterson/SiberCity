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
#ifndef __TREE_LAYER_VIEWS_H__
#define __TREE_LAYER_VIEWS_H__
#include "BaseLib/Float32Vec2.h"
#include "ColourPicture.h"


#define TREE_LAYER_TURNS	4
#define TREE_LAYER_MOST		24		//In a turn.
#define TREE_LAYER_SHEET	256		//Each turn's, both ways.
#define TREE_LAYER_TRUNK	0		//Its number,
#define TREE_LAYER_GROUND	TREE_LAYER_MOST		//and that of what it stands in, which never moves: a planter, or the grass at its foot.
#define TREE_LAYER_EDGE		GetColour(0x0c1010)


//Where one of a tree's layers is on its turn's sheet, and where it goes, in pixels of the tree's picture in that turn.
struct STreeLayerPlace
{
	int32			iTurn;
	int32			iLayer;		//TREE_LAYER_TRUNK, or a few of its branches that are near each other, with their leaves.
	int32			iDepth;		//How much nearer than the trunk, along x + y in DEPTH_UNITS.
	SFloat32Vec2	sJoint;		//Where it leaves the trunk.
	SFloat32Vec2	sMiddle;	//Of its leaves.
	int32			iWeight;	//Its share of the leaves, in thousandths.
	SInt32Vec2		sSheet;
	SInt32Vec2		sSize;
	SInt32Vec2		sPlace;
	SInt32Vec2		sCorner;	//Where the turn's picture is from the prop's corner, as SPropPicture's is.
};


//A tree's layers in all its turns, as scripts/propmodels/trees.py writes them, where they're the same whatever its health, and as PaintCity does for the city.
class CTreeLayerPlaces
{
protected:
	CArrayTemplate<STreeLayerPlace>	masPlaces;	//A turn's together, in the order they're drawn in: the farthest first.

public:
	void				Init(void);
	void				Kill(void);

	bool				Read(const char* szText);
	void				Write(CChars* pszDest);
	void				Add(STreeLayerPlace* psPlace);
	int32				NumLayers(int32 iTurn);
	STreeLayerPlace*	Get(int32 iTurn, int32 iLayer);		//By its order.

protected:
	bool				IsRight(STreeLayerPlace* psPlace);
};


//One layer of a tree in one of its healths and turns.
struct STreeLayerPicture
{
	STreeLayerPlace			sPlace;
	CColourPicture			cColours;
	CColourPicture			cEdge;		//The dark edge round it, and so a pixel larger all round.
	CArrayTemplate<float32>	mafSways;	//For each of the tree's rows, how much of the layer's movement is seen there: more the farther it is from the joint.
};


//A tree in one of its healths and turns, as its layers.  All of their edges are drawn first, and then the layers, so that an edge is only seen round the
//outside of the tree.
class CTreeLayerView
{
protected:
	CArrayTemplate<STreeLayerPicture>	masLayers;
	SInt32Vec2							msSize;		//Of what all of them are in.

public:
	void				Init(CTreeLayerPlaces* pcPlaces, CColourPicture* pcSheet, int32 iTurn);	//The sheet's of all the turns.
	void				Kill(void);

	int32				NumLayers(void) const;
	STreeLayerPicture*	Get(int32 iLayer);
	SInt32Vec2			GetSize(void) const;
	void				Draw(CColourPicture* pcDest);	//As it is when there's no wind.

protected:
	void				Cut(STreeLayerPicture* psLayer, CColourPicture* pcSheet);
	void				FindSways(STreeLayerPicture* psLayer);
};


void	GetTreeLayersName(CChars* pszDest, const char* szProp);		//What its text's called: without its health, "birch 2" for "birch lush 2".


#endif // __TREE_LAYER_VIEWS_H__
