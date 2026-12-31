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
#include <math.h>
#include "BaseLib/Logger.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshEditor.h"
#include "ProceduralLib/Leaf.h"
#include "ProceduralLib/MeshPlant.h"
#include "SiberCityLib/CityNumbers.h"
#include "GrownTree.h"


#define TREE_CLUMP		9.0f	//How big a clump of leaves that goes together is, in joints.
#define TREE_SCALE_KIND	0		//The plane, whose size in the city the others are to scale with.
#define TREE_LEAST_SIZE	0.01f	//One that's no size at all would have no fit.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGrownTree::Init(const STreeKind* psKind, const STreeSettings* psSettings, bool bCoarse, int32* piStop)
{
	PreInit();
	mpsKind = psKind;
	msSettings = *psSettings;
	mbCoarse = bCoarse;
	maiParts.Init();
	Grow(piStop);
	mbWhole = !mpTree->IsStopped();
	Measure();
	if (mbWhole)
	{
		FindParts();
	}
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGrownTree::Class(void)
{
	Transient();
	U_Pointer(mpsKind);
	M_Pointer(mpTree);
	M_Pointer(mpWoody);
	M_Pointer(mpMesh);
	U_Unknown(CArrayLargeInt, maiParts);
	U_Data(STreeSettings, msSettings);
	U_Bool(mbCoarse);
	U_Bool(mbWhole);
	U_Float32(mfHigh);
	U_Float32(mfWide);
	U_Float32(mfPlantWide);
}


void CGrownTree::Free(void) { maiParts.Kill(); }
const STreeKind* CGrownTree::GetKind(void) const { return mpsKind; }
Ptr<CMeshGenerator> CGrownTree::GetTree(void) { return mpTree; }
CStems* CGrownTree::GetStems(void) { return mpWoody.IsNull() ? NULL : mpWoody->GetStems(); }
Ptr<CMesh> CGrownTree::GetMesh(void) { return mpMesh; }
int32 CGrownTree::GetSeed(void) const { return (int32)msSettings.afValues[mpsKind->GetSetting(MTS_Seed, MPS_Seed)]; }
bool CGrownTree::IsCoarse(void) const { return mbCoarse; }
bool CGrownTree::IsWhole(void) const { return mbWhole; }
bool CGrownTree::IsGrownFrom(const STreeKind* psKind, const STreeSettings* psSettings) const { return (psKind == mpsKind) && psSettings->Equals(&msSettings); }
int32 CGrownTree::GetPart(int32 iFace) { return maiParts.GetValue(iFace); }
float32 CGrownTree::GetHigh(void) const { return mfHigh; }
float32 CGrownTree::GetWide(void) const { return mfWide; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float32 CGrownTree::GetClump(void)
{
	if (mpWoody.IsNull())
	{
		return 0.0f;
	}
	return (float32)mpWoody->GetParameterValue(MTS_Joint) * ((mpsKind->fClump != 0.0f) ? mpsKind->fClump : TREE_CLUMP);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void STreeOwnSize::Init(void)
{
	psKind = NULL;
	fHigh = TREE_LEAST_SIZE;
}


//////////////////////////////////////////////////////////////////////////
//
// A coarse one has the same stems and is nearly the same size.
//
//////////////////////////////////////////////////////////////////////////
bool STreeOwnSize::Find(const STreeKind* psOfKind, int32* piStop)
{
	Ptr<CGrownTree>	pGrown;
	STreeSettings	sSettings;

	if (psKind == psOfKind)
	{
		return true;
	}
	sSettings.Init(psOfKind);
	pGrown = OTMalloc<CGrownTree>(psOfKind, &sSettings, true, piStop);
	if (!pGrown->IsWhole())
	{
		return false;
	}
	psKind = psOfKind;
	fHigh = pGrown->GetHigh();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A power of how many times as high as a plane it is, so that whichever's higher stays higher.
//
//////////////////////////////////////////////////////////////////////////
void CGrownTree::GetSize(STreeSize* psDest, int32 iToScale, const STreeOwnSize* psOwn) const
{
	const STreeKind*	psPlane;
	float32				fTimes;		//How many times as high as a plane.

	if (iToScale == 0)
	{
		psDest->fFit = fminf(mpsKind->fHigh / mfHigh, mpsKind->fWide / mfPlantWide);
	}
	else
	{
		psPlane = GetTreeKind(TREE_SCALE_KIND);
		fTimes = GetTreeKindPlant(mpsKind)->fHigh / GetTreeKindPlant(psPlane)->fHigh;
		psDest->fFit = psPlane->fHigh * powf(fTimes, iToScale / (float32)TREE_MOST_TO_SCALE) / psOwn->fHigh;
	}
	psDest->fHigh = mfHigh * psDest->fFit;
	psDest->fWide = mfWide * psDest->fFit;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CGrownTree::GetSheet(int32 iFace)
{
	int32	iSlot;

	iSlot = mpMesh->mcMaterials.mcFaces.GetValue(iFace);
	return (iSlot < PSL_NumSlots) ? (int32)MGH_NumSheets : iSlot - PSL_NumSlots;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGrownTree::Grow(int32* piStop)
{
	Ptr<CMeshEditor>	pEditor;

	mpWoody = NULL;
	if (mpsKind->eGenerator == PGN_Tree)
	{
		mpWoody = OTMalloc<CMeshTree>();
		mpTree = mpWoody;
	}
	else
	{
		mpTree = OTMalloc<CMeshPlant>();
	}
	msSettings.GiveTo(&mpTree);
	mpTree->SetCoarse(mbCoarse);
	mpTree->SetStop(piStop);

	pEditor = OTMalloc<CMeshEditor>(OTMalloc<CMesh>());
	pEditor->mcModifiers.InsertModifier(0, mpTree);
	mpMesh = pEditor->GetOutput();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CGrownTree::Measure(void)
{
	SFloat32Vec3*	psPosition;
	int				i;

	mfHigh = TREE_LEAST_SIZE;
	mfWide = TREE_LEAST_SIZE;
	mfPlantWide = TREE_LEAST_SIZE;
	for (i = 0; i < mpMesh->NumCorners(); i++)
	{
		psPosition = mpMesh->GetPosition(i);
		mfHigh = fmaxf(mfHigh, psPosition->y);
		mfWide = fmaxf(mfWide, hypotf(psPosition->x, psPosition->z));
		mfPlantWide = fmaxf(mfPlantWide, GetOut(psPosition));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The trunk it's from may not be the nearest in a row, but then it's among the next plant's branches and makes the row no wider.
//
//////////////////////////////////////////////////////////////////////////
float32 CGrownTree::GetOut(SFloat32Vec3* psPosition)
{
	SFloat32Vec3*	psTrunk;
	CGrowth*		pcGrowth;
	float32			fOut;
	lsize			u;

	fOut = hypotf(psPosition->x, psPosition->z);
	if (mpWoody.IsNull() || (mpWoody->GetParameterValue(MTS_Row) == 0.0))
	{
		return fOut;
	}
	pcGrowth = mpWoody->GetGrowth();
	fOut = FLOAT32_BOUNDS_LARGEST;
	for (u = 0; (u < pcGrowth->NumPoints()) && (pcGrowth->GetPoint(u)->iParent == -1); u++)
	{
		psTrunk = &pcGrowth->GetPoint(u)->sPosition;
		fOut = fminf(fOut, hypotf(psPosition->x - psTrunk->x, psPosition->z - psTrunk->z));
	}
	return fOut;
}


//////////////////////////////////////////////////////////////////////////
//
// How thick a stem is that CMeshTree makes solid and not a tube, or 0 if none is.  It's a share of the thickest trunk, when there's more than one
// tree.
//
//////////////////////////////////////////////////////////////////////////
float32 CGrownTree::GetLeastSolid(void)
{
	CGrowth*	pcGrowth;
	float32		fThickest;
	lsize		u;
	int32		i;

	for (i = 0; (i < mpMesh->NumFaces()) && (GetSheet(i) != MGH_NumSheets); i++)
	{
	}
	if (i == mpMesh->NumFaces())
	{
		return 0.0f;
	}
	pcGrowth = mpWoody->GetGrowth();
	fThickest = 0.0f;
	for (u = 0; (u < pcGrowth->NumPoints()) && (pcGrowth->GetPoint(u)->iParent == -1); u++)
	{
		fThickest = fmaxf(fThickest, pcGrowth->GetPoint(u)->fRadius);
	}
	return (float32)mpWoody->GetParameterValue(MTS_Solid) * fThickest;
}


//////////////////////////////////////////////////////////////////////////
//
// The stems that have a tube, in the order CMeshWood adds them.
//
//////////////////////////////////////////////////////////////////////////
void CGrownTree::FindTubes(CArrayInt* paiStems)
{
	CStems*	pcStems;
	SStem*	psStem;
	float32	fLeast;
	int32	iSolid;
	lsize	u;

	pcStems = mpWoody->GetStems();
	fLeast = GetLeastSolid();
	for (u = 0; u < pcStems->NumStems(); u++)
	{
		psStem = pcStems->GetStem(u);
		iSolid = (fLeast > 0.0f) ? pcStems->NumThicker(psStem, fLeast) : 0;
		if (psStem->iNum - ((iSolid < 2) ? 0 : iSolid - 1) >= 2)
		{
			paiStems->Add((int)u);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every leaf has as many faces as any other, one after another, and so has every petal.  A tube shares no corner with the one before, so one
// starts at each face whose corners are all new.
//
//////////////////////////////////////////////////////////////////////////
void CGrownTree::FindParts(void)
{
	CArrayInt	aiStems;
	CLeaf		acLeaves[2];
	SLeaf		sLeaf;
	SFlower		sFlower;
	int*		piCorners;
	int32		aiFaces[MGH_NumSheets];
	int32		iSheet;
	int32		iTubes;
	int			iLast;
	int			i;

	GetMeshLeafSettings(&sLeaf, &mpTree, mpsKind->GetSetting(MTS_LeafWidth, MPS_LeafWidth));
	GetMeshFlowerSettings(&sFlower, &mpTree, mpsKind->GetSetting(MTS_FlowerSize, MPS_FlowerSize));
	acLeaves[0].Init(&sLeaf, 1, 0);
	acLeaves[1].Init(&sFlower.sPetal, 1, 0);
	aiStems.Init();
	if (mpWoody.IsNotNull())
	{
		FindTubes(&aiStems);
	}
	memset(aiFaces, 0, sizeof(aiFaces));
	iTubes = 0;
	iLast = -1;
	for (i = 0; i < mpMesh->NumFaces(); i++)
	{
		iSheet = GetSheet(i);
		if ((iSheet == MGH_Twigs) && mpWoody.IsNotNull())
		{
			piCorners = mpMesh->GetFaceCorners(i);
			iTubes += ((piCorners[0] > iLast) && (piCorners[1] > iLast) && (piCorners[2] > iLast)) ? 1 : 0;
			iLast = Greater(iLast, Greater(piCorners[0], Greater(piCorners[1], piCorners[2])));
			maiParts.Add((iTubes <= (int32)aiStems.NumElements()) ? aiStems.GetValue(iTubes - 1) : TREE_NO_PART);
		}
		else if ((iSheet == MGH_Leaves) || (iSheet == MGH_Petals))
		{
			maiParts.Add(aiFaces[iSheet] / (int32)acLeaves[(iSheet == MGH_Leaves) ? 0 : 1].NumFaces());
			aiFaces[iSheet]++;
		}
		else
		{
			maiParts.Add(TREE_NO_PART);
		}
	}
	if (mpWoody.IsNotNull() && (iTubes != (int32)aiStems.NumElements()))
	{
		gcLogger.Error2(__METHOD__, " A ", mpsKind->szName, " has ", IntToString(iTubes), " twigs and should have ", IntToString((int32)aiStems.NumElements()), ".", NULL);
	}
	aiStems.Kill();
	acLeaves[1].Kill();
	acLeaves[0].Kill();
}
