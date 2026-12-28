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
#include "ProceduralLib/MeshTree.h"
#include "TreeSettings.h"


#define TREE_NO_PART	-1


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
	float32				GetFit(void) const;		//Fine cells to one of its units, for it to be in its kind's room.
	float32				GetHigh(void) const;
	float32				GetWide(void) const;

protected:
	void	Grow(int32* piStop);
	void	Measure(void);
	void	FindParts(void);
	void	FindTubes(CArrayInt* paiStems);
	float32	GetLeastSolid(void);
};


#endif // __GROWN_TREE_H__
