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
#ifndef __GROWN_TREE_H__
#define __GROWN_TREE_H__
#include "BaseLib/ArrayInt.h"
#include "ProceduralLib/MeshTree.h"
#include "TreeSettings.h"


#define TREE_NO_PART		-1
#define TREE_MOST_TO_SCALE	100


//How big a tree is drawn, in fine cells.
struct STreeSize
{
	float32	fFit;	//Fine cells to one of its mesh's units.
	float32	fHigh;
	float32	fWide;	//How far out it goes from its middle.
};


//How high a kind's mesh is with the kind's own settings, in its own units.
struct STreeOwnSize
{
	const STreeKind*	psKind;	//NULL for none yet.
	float32				fHigh;

	void	Init(void);
	bool	Find(const STreeKind* psOfKind, int32* piStop);		//False if another thread stopped it.  It's kept, so the same kind takes no time again.
};


//One tree with everything it could have, that its stages are made from by taking away.  It's grown once, so they're all the same tree.
//
//Its mesh is its generator's: y is up, and it stands at the origin.
//
//A coarse one is grown in less time and has fewer leaves, that are larger, to be looked at while the whole one's grown.
//
//Another thread can stop it while it's grown, by setting *piStop, and then it isn't whole (IsWhole) and nothing can be made from it.
class CGrownTree : public CObject
{
CONSTRUCTABLE(CGrownTree);
DESTRUCTABLE(CGrownTree);
protected:
	const STreeKind*	mpsKind;
	Ptr<CMeshGenerator>	mpTree;
	Ptr<CMeshTree>		mpWoody;	//The same one, or NULL for a plant that isn't grown.
	Ptr<CMesh>			mpMesh;
	CArrayLargeInt		maiParts;	//What each face is part of: a twig's stem, a leaf or a petal, each counted from 0.  TREE_NO_PART for thick wood,
								//and for the stems of a plant that isn't grown.
	STreeSettings		msSettings;
	bool				mbCoarse;
	bool				mbWhole;
	float32				mfHigh;
	float32				mfWide;		//How far out it goes from its middle.
	float32				mfPlantWide;	//The same, but for a row how far one of its plants goes from its own trunk.

public:
	void	Init(const STreeKind* psKind, const STreeSettings* psSettings, bool bCoarse = false, int32* piStop = NULL);
	void	Class(void) override;
	void	Free(void) override;

	const STreeKind*	GetKind(void) const;
	Ptr<CMeshGenerator>	GetTree(void);
	CStems*				GetStems(void);	//NULL for a plant that isn't grown.
	float32				GetClump(void);	//How big a clump of its leaves is that goes together, 0 for none.
	Ptr<CMesh>			GetMesh(void);
	int32				GetSeed(void) const;
	bool				IsCoarse(void) const;
	bool				IsWhole(void) const;
	bool				IsGrownFrom(const STreeKind* psKind, const STreeSettings* psSettings) const;
	int32				GetPart(int32 iFace);
	int32				GetSheet(int32 iFace);	//An EMeshGrownSheet, or MGH_NumSheets for thick wood.
	float32				GetHigh(void) const;	//In its mesh's units.
	float32				GetWide(void) const;

	//With iToScale 0 it fills its kind's room, whatever its settings.  In a row each plant does, and the row's as much longer.  Otherwise it's to scale with the city's plane tree.  With 100 that's truly, and
	//with less the differences are less: a giant sequoia's always higher than a plane, but more than twice as high only at 100.  A younger tree's as
	//much smaller than a grown one as it is.  psOwn is only read if iToScale isn't 0.
	void				GetSize(STreeSize* psDest, int32 iToScale, const STreeOwnSize* psOwn) const;

protected:
	void	Grow(int32* piStop);
	void	Measure(void);
	float32	GetOut(SFloat32Vec3* psPosition);	//From its middle, or in a row from the nearest trunk.
	void	FindParts(void);
	void	FindTubes(CArrayInt* paiStems);
	float32	GetLeastSolid(void);
};


#endif // __GROWN_TREE_H__
