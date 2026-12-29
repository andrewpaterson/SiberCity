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
#ifndef __TREE_LAYERS_H__
#define __TREE_LAYERS_H__
#include "GrownTree.h"


#define TREE_LEAST_LAYERS	2
#define TREE_MOST_LAYERS	24
#define TREE_TRUNK_LAYER	0


//The trunk, or some of the branches that leave it with everything that grows on them.
struct STreeLayer
{
	SFloat32Vec3	sJoint;		//Where it leaves the trunk, in the mesh's units: the mean of its branches' places, by how much is on each.
	SFloat32Vec3	sMiddle;	//Of what's on it.
	int32			iWeight;	//The faces of its leaves and petals.
};


//The nearest of the tree's stems is looked for among these.
struct STreeStemPlace
{
	SFloat32Vec3	sPosition;
	float32			fRadius;
	int32			iStem;
	int32			iNext;		//Another in the same cell, -1 for the last.
};


typedef CArrayTemplate<STreeLayer>			CArrayTreeLayer;
typedef CArrayLargeTemplate<STreeStemPlace>	CArrayTreeStemPlace;


//A grown tree shared out into layers, each to be drawn by itself and to move by itself in the wind.
//
//The first is the trunk.  A bough with much more than a layer's share of the leaves is trunk too, so a tree that forks low still has as many layers as
//one that doesn't.  Each of the others is a few branches that are near each other.  A branch and all that's on it are in one layer, and in the same one
//whatever the tree's turn or stage.
class CTreeLayers
{
protected:
	CArrayTreeLayer		masLayers;
	CArrayLargeInt		maiFaces;	//Each face's stem, and then its layer.
	CArrayInt			maiStems;	//Each stem's layer.
	CArrayInt			maiWeights;	//The faces of the leaves and petals on each stem.
	CArrayTreeStemPlace	masPlaces;
	CArrayInt			maiCells;	//The first place in each, -1 for none.
	float32				mfCell;
	float32				mfOut;		//From the tree's middle to the cells' edge.

public:
	void		Init(void);
	void		Kill(void);

	bool		Share(CGrownTree* pcGrown, int32 iLayers);	//At most that many, with the trunk.  False for a plant that isn't grown.

	int32		NumLayers(void) const;
	STreeLayer*	GetLayer(int32 iLayer);
	int32		GetFaceLayer(int32 iFace);	//Of the grown tree's.
	int32		GetWeight(void);			//All of them together.

protected:
	int32		GetCell(float32 fPosition);
	int32*		GetCellPlaces(int32 x, int32 y, int32 z);
	void		AddPlaces(CGrownTree* pcGrown);
	void		AddStemPlaces(CStems* pcStems, int32 iStem);
	bool		IsInParent(CStems* pcStems, SStem* psStem, SFloat32Vec3* psPosition);
	int32		FindStem(SFloat32Vec3* psPosition);
	void		FindFaceStems(CGrownTree* pcGrown);
	void		FindMiddles(CGrownTree* pcGrown, CArrayTreeLayer* pasBranches);
	void		FindBranches(CStems* pcStems, int32 iLayers, CArrayTreeLayer* pasBranches);
	void		Gather(CArrayTreeLayer* pasBranches, int32 iLayers);
};


#endif // __TREE_LAYERS_H__
