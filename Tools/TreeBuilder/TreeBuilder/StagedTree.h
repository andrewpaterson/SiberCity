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


class CTreeLayers;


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

	CTreeLayers*		mpcLayers;	//Not held.  NULL when no layer's been chosen.
	int32				miLayer;
	Ptr<CMesh>			mpSeen;		//The layer's own faces, and all of the thick wood,
	CArrayLargeInt		maiSeen;	//and which of its mesh's each of them is.
	CMeshFaceTree		mcSeen;

public:
	void	Init(Ptr<CGrownTree> pGrown, const STreeStage* psStage);
	void	Class(void) override;
	void	Free(void) override;

	bool	Meet(SFloat32Ray* psRay, float32 fWidth, STreeMeeting* psMeeting);	//fWidth is how much of the bark a pixel sees across.
	void	ChooseLayer(CTreeLayers* pcLayers, int32 iLayer);	//For MeetLayer, before any thread asks it anything.
	bool	MeetLayer(SFloat32Ray* psRay, float32 fWidth, STreeMeeting* psMeeting);	//As if the other layers were clear.
	bool	IsBlocked(SFloat32Ray* psRay);

protected:
	void	TakeAway(void);
	void	FindBroken(CArrayInt* paiBroken);
	bool	IsKept(int32 iFace, CArrayInt* paiBroken);
	int32	GetSheetSize(void);
	void	BakeSheets(void);
	void	BakeFoliage(int32 iSheet, const SSolidLeaf* psLeaf, const SSolidShade* psSick);
	bool	Pick(CMeshFaceTree* pcFaces, CMesh* pcMesh, SFloat32Ray* psRay, SMeshFaceTreeHit* psHit);
	bool	IsFront(int32 iFace, SFloat32Vec3* psWay);
	void	Describe(SFloat32Ray* psRay, float32 fWidth, SMeshFaceTreeHit* psHit, STreeMeeting* psMeeting);
	void	GetColour(SMeshFaceTreeHit* psHit, float32 fWidth, STreeMeeting* psMeeting);
};


#endif // __STAGED_TREE_H__
