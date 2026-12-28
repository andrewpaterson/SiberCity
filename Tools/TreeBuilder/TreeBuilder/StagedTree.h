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
#ifndef __STAGED_TREE_H__
#define __STAGED_TREE_H__
#include "SupportLib/MeshFaceTree.h"
#include "GrownTree.h"


//What a ray met of a tree.
struct STreeMeeting
{
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sNormal;	//A unit, on the side the ray came from.
	SFloat32Vec3	sColour;	//The share of red, green and blue light it gives back: linear, not as a picture has them.
	float32			fThrough;	//The share of what it gives back that goes on through it, as light does through a leaf.
};


//The image of a sheet (CMeshSheet), linear.
class CTreeSheet
{
protected:
	CArrayLargeFloat32Vec3	masColours;
	int32					miSize;		//Texels, each way.

public:
	void			Init(void);
	void			Kill(void);

	void			Bake(Ptr<CMeshSheet> pSheet, Ptr<CSolidTexture> pTexture, int32 iSize);
	SFloat32Vec3	Get(float32 u, float32 v);
};


//A grown tree in one of its stages: what it has left, and what colour that is.
//
//Any number of threads may ask what a ray meets at once.
class CStagedTree : public CObject
{
CONSTRUCTABLE(CStagedTree);
DESTRUCTABLE(CStagedTree);
protected:
	Ptr<CGrownTree>		mpGrown;
	Ptr<CMesh>			mpMesh;
	Ptr<CSolidTexture>	mpBark;		//As it is on the thick wood.
	const STreeStage*	mpsStage;
	CArrayLargeInt		maiFaces;	//Which of the grown tree's faces each of its own is.
	CMeshFaceTree		mcFaces;
	CTreeSheet			macSheets[MGH_NumSheets];
	CTreeSheet			macSick[MGH_NumSheets];	//The leaves' and the petals' when they've turned.

public:
	void	Init(Ptr<CGrownTree> pGrown, const STreeStage* psStage);
	void	Class(void) override;
	void	Free(void) override;

	bool	Meet(SFloat32Ray* psRay, float32 fWidth, STreeMeeting* psMeeting);	//fWidth is how much of the bark a pixel sees across.
	bool	IsBlocked(SFloat32Ray* psRay);

protected:
	void	TakeAway(void);
	void	FindBroken(CArrayInt* paiBroken);
	bool	IsKept(int32 iFace, CArrayInt* paiBroken);
	int32	GetSheetSize(void);
	void	BakeSheets(void);
	void	BakeFoliage(int32 iSheet, const SSolidLeaf* psLeaf, const SSolidShade* psSick);
	void	GetColour(SMeshFaceTreeHit* psHit, float32 fWidth, STreeMeeting* psMeeting);
};


#endif // __STAGED_TREE_H__
