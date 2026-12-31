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
#include "BaseLib/Noise.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/MeshBake.h"
#include "ProceduralLib/MeshPlant.h"
#include "SiberCityLib/CityNumbers.h"
#include "SiberCityLib/ColourPicture.h"
#include "TreeBarks.h"
#include "TreeLayers.h"
#include "StagedTree.h"


#define TREE_FAR			1.0e18f
#define TREE_PAST			0.0002f		//How far past what it goes through a ray goes on from.
#define TREE_SHEET_SIZE		512			//Texels, each way,
#define TREE_COARSE_SHEET	128			//and a coarse tree's.
#define TREE_GAMMA			2.2f
#define TREE_CLUMPED		0.85f		//How much a clump of leaves goes together: 1 for all of it.
#define TREE_LEAF_THROUGH	0.4f
#define TREE_TURNING		0.8f		//How unlike each other leaves are when half of them have turned.


//What a random number is for (GeneratorRandom).
enum EStagedTreeRandom
{
	STR_Kept = 5000,
	STR_Turned,
	STR_Broken,
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void GetLinear(SFloat32Vec3* psDest, float32 fRed, float32 fGreen, float32 fBlue)
{
	psDest->Init(powf(fmaxf(fRed, 0.0f), TREE_GAMMA), powf(fmaxf(fGreen, 0.0f), TREE_GAMMA), powf(fmaxf(fBlue, 0.0f), TREE_GAMMA));
}


void CTreeSheet::Init(void)
{
	masColours.Init();
	miSize = 0;
}



void CTreeSheet::Kill(void) { masColours.Kill(); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeSheet::Bake(Ptr<CMeshSheet> pSheet, Ptr<CSolidTexture> pTexture, int32 iSize)
{
	CColourPicture	cPicture;
	ARGB32			uiColour;
	int32			x;
	int32			y;

	miSize = iSize;
	cPicture.Init();
	cPicture.SetFromImage(BakeMeshTexture(LT_Transient, &pSheet->mpMesh, 0, &pTexture, miSize, miSize));
	masColours.Resize(miSize * miSize);
	for (y = 0; y < miSize; y++)
	{
		for (x = 0; x < miSize; x++)
		{
			uiColour = cPicture.Get(x, y);
			GetLinear(masColours.Get(y * miSize + x), Get8BitRedColour(uiColour) / 255.0f, Get8BitGreenColour(uiColour) / 255.0f, Get8BitBlueColour(uiColour) / 255.0f);
		}
	}
	cPicture.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SFloat32Vec3 CTreeSheet::Get(float32 u, float32 v)
{
	int32	x;
	int32	y;

	x = Greater(Lesser((int32)(u * miSize), miSize - 1), 0);
	y = Greater(Lesser((int32)(v * miSize), miSize - 1), 0);
	return *masColours.Get(y * miSize + x);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStagedTree::Init(Ptr<CGrownTree> pGrown, const STreeStage* psStage)
{
	int32	i;

	PreInit();
	mpGrown = pGrown;
	mpsStage = psStage;
	maiFaces.Init();
	mcFaces.Init();
	mpcLayers = NULL;
	miLayer = 0;
	maiSeen.Init();
	mcSeen.Init();
	for (i = 0; i < MGH_NumSheets; i++)
	{
		macSheets[i].Init();
		macSick[i].Init();
	}
	TakeAway();
	mcFaces.Build(&mpMesh, NULL);
	BakeSheets();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStagedTree::Class(void)
{
	Transient();
	M_Pointer(mpGrown);
	M_Pointer(mpMesh);
	M_Pointer(mpBark);
	U_Pointer(mpsStage);
	U_Unknown(CArrayLargeInt, maiFaces);
	U_Unknown(CMeshFaceTree, mcFaces);
	U_Unknown(CTreeSheet, macSheets);
	U_Unknown(CTreeSheet, macSick);
	U_Unknown(CTreeLayers*, mpcLayers);
	U_Int32(miLayer);
	M_Pointer(mpSeen);
	U_Unknown(CArrayLargeInt, maiSeen);
	U_Unknown(CMeshFaceTree, mcSeen);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStagedTree::Free(void)
{
	int32	i;

	for (i = 0; i < MGH_NumSheets; i++)
	{
		macSick[i].Kill();
		macSheets[i].Kill();
	}
	mcSeen.Kill();
	maiSeen.Kill();
	mcFaces.Kill();
	maiFaces.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A 1 for each stem that has broken off, with every stem that's on it.  A trunk never does, nor a plant that isn't grown.
//
//////////////////////////////////////////////////////////////////////////
void CStagedTree::FindBroken(CArrayInt* paiBroken)
{
	CStems*	pcStems;
	SStem*	psStem;
	bool	bBroken;
	lsize	u;

	pcStems = mpGrown->GetStems();
	for (u = 0; (pcStems != NULL) && (u < pcStems->NumStems()); u++)
	{
		psStem = pcStems->GetStem(u);
		bBroken = (psStem->iParent != -1) && ((paiBroken->GetValue(psStem->iParent) != 0) || (GeneratorRandom((uint32)mpGrown->GetSeed(), STR_Broken, psStem->iNumber) < mpsStage->fBroken));
		paiBroken->Add(bBroken ? 1 : 0);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Leaves go a clump at a time, so that there are bare branches among those that have some.  In all the share that's kept is the stage's.  A
// leaf's faces all have the same number and are looked for at its foot, so it goes whole.
//
//////////////////////////////////////////////////////////////////////////
bool CStagedTree::IsKept(int32 iFace, CArrayInt* paiBroken)
{
	SCellularNoise	sClump;
	SFloat32Vec3	sFoot;
	float32			fKeep;
	int32			iSheet;
	int32			iPart;
	int32			iFirst;

	iSheet = mpGrown->GetSheet(iFace);
	iPart = mpGrown->GetPart(iFace);
	if (iPart == TREE_NO_PART)
	{
		return true;
	}
	if (iSheet == MGH_Twigs)
	{
		return paiBroken->GetValue(iPart) == 0;
	}

	fKeep = mpsStage->fKeep;
	if (mpGrown->GetClump() == 0.0f)
	{
		return GeneratorRandom((uint32)mpGrown->GetSeed(), STR_Kept, iPart, iSheet) < fKeep;
	}
	for (iFirst = iFace; (iFirst > 0) && (mpGrown->GetPart(iFirst - 1) == iPart) && (mpGrown->GetSheet(iFirst - 1) == iSheet); iFirst--)
	{
	}
	sFoot = *mpGrown->GetMesh()->GetPosition(mpGrown->GetMesh()->GetFaceCorners(iFirst)[0]);
	sFoot /= mpGrown->GetClump();
	CellularNoise(&sClump, &sFoot, (uint32)mpGrown->GetSeed(), 0.0f);
	fKeep += (sClump.fCell < fKeep) ? (1.0f - fKeep) * TREE_CLUMPED : -fKeep * TREE_CLUMPED;
	return GeneratorRandom((uint32)mpGrown->GetSeed(), STR_Kept, iPart, iSheet) < fKeep;
}


//////////////////////////////////////////////////////////////////////////
//
// A flower's middle comes after its petals, and goes when they've all gone.
//
//////////////////////////////////////////////////////////////////////////
void CStagedTree::TakeAway(void)
{
	CArrayInt	aiBroken;
	CArrayInt	aiGone;
	bool		bKept;
	bool		bPetals;
	int32		iSheet;
	int32		iLast;
	int32		i;

	aiBroken.Init();
	aiGone.Init();
	FindBroken(&aiBroken);
	bPetals = false;
	iLast = MGH_NumSheets;
	for (i = 0; i < mpGrown->GetMesh()->NumFaces(); i++)
	{
		iSheet = mpGrown->GetSheet(i);
		bKept = IsKept(i, &aiBroken);
		if (iSheet == MGH_Petals)
		{
			bPetals = bKept || (bPetals && (iLast == MGH_Petals));
		}
		else if (iSheet == MGH_Centres)
		{
			bKept = bPetals;
		}
		iLast = iSheet;
		if (bKept)
		{
			maiFaces.Add(i);
		}
		else
		{
			aiGone.Add(i);
		}
	}
	mpMesh = OTMalloc<CMesh>();
	mpMesh->CopyFrom(&mpGrown->GetMesh());
	mpMesh->RemoveFaces(&aiGone);
	aiGone.Kill();
	aiBroken.Kill();
}


int32 CStagedTree::GetSheetSize(void) { return mpGrown->IsCoarse() ? TREE_COARSE_SHEET : TREE_SHEET_SIZE; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStagedTree::BakeFoliage(int32 iSheet, const SSolidLeaf* psLeaf, const SSolidShade* psSick)
{
	Ptr<CMeshSheet>	pSheet;
	SSolidLeaf		sSick;

	pSheet = mpGrown->GetTree()->MakeSheet(LT_Transient, iSheet);
	macSheets[iSheet].Bake(pSheet, MakeSolidLeaf(LT_Transient, psLeaf, 1), GetSheetSize());
	sSick = *psLeaf;
	sSick.sBlade = *psSick;
	sSick.sVein = BlendShades(psSick, &psLeaf->sVein, 0.3f);
	macSick[iSheet].Bake(pSheet, MakeSolidLeaf(LT_Transient, &sSick, 1), GetSheetSize());
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStagedTree::BakeSheets(void)
{
	const STreeKind*	psKind;
	STreeColours		sColours;
	Ptr<CSolidTexture>	pBark;

	psKind = mpGrown->GetKind();
	GetTreeKindColours(psKind, &sColours);
	pBark = MakeTreeBark(psKind, mpsStage->fGrey);
	mpBark = mpGrown->GetTree()->PlaceTexture(LT_Transient, PSL_Stem, pBark);
	macSheets[MGH_Twigs].Bake(mpGrown->GetTree()->MakeSheet(LT_Transient, MGH_Twigs), pBark, GetSheetSize());
	BakeFoliage(MGH_Leaves, &sColours.sLeaf, &sColours.sSick);
	if (mpGrown->GetTree()->GetParameterValue(psKind->GetSetting(MTS_Flowers, MPS_Flowers)) > 0)
	{
		BakeFoliage(MGH_Petals, &sColours.sPetal, &sColours.sFaded);
		macSheets[MGH_Centres].Bake(mpGrown->GetTree()->MakeSheet(LT_Transient, MGH_Centres), MakeTreeFlowerCentre(psKind), GetSheetSize());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// When half of the leaves have turned some are still green, but when none or all have they're alike.
//
//////////////////////////////////////////////////////////////////////////
void CStagedTree::GetColour(SMeshFaceTreeHit* psHit, float32 fWidth, STreeMeeting* psMeeting)
{
	SSolidSample	sSample;
	SFloat32Vec3	sSick;
	SMeshUVFace*	psUVs;
	SFloat32Vec2*	apsUV[NUM_FACE_CORNERS];
	CMeshUVLayer*	pcLayer;
	float32			fTurned;
	float32			fFirst;
	float32			u;
	float32			v;
	int32			iSheet;
	int32			iFace;
	int32			i;

	iFace = maiFaces.GetValue(psHit->iFace);
	iSheet = mpGrown->GetSheet(iFace);
	psMeeting->fThrough = 0.0f;
	if (iSheet == MGH_NumSheets)
	{
		sSample.Init();
		mpBark->Sample(&psMeeting->sPosition, &psMeeting->sNormal, fWidth, &sSample);
		GetLinear(&psMeeting->sColour, sSample.sColour.x, sSample.sColour.y, sSample.sColour.z);
		return;
	}

	pcLayer = mpMesh->mcUVs.mcLayers.Get(0);
	psUVs = pcLayer->mcFaces.Get(psHit->iFace);
	for (i = 0; i < NUM_FACE_CORNERS; i++)
	{
		apsUV[i] = pcLayer->mcUVs.Get(psUVs->aiUVs[i]);
	}
	fFirst = 1.0f - psHit->sHit.fU - psHit->sHit.fV;
	u = apsUV[0]->x * fFirst + apsUV[1]->x * psHit->sHit.fU + apsUV[2]->x * psHit->sHit.fV;
	v = apsUV[0]->y * fFirst + apsUV[1]->y * psHit->sHit.fU + apsUV[2]->y * psHit->sHit.fV;
	psMeeting->sColour = macSheets[iSheet].Get(u, v);
	if ((iSheet == MGH_Leaves) || (iSheet == MGH_Petals))
	{
		psMeeting->fThrough = TREE_LEAF_THROUGH;
		sSick = macSick[iSheet].Get(u, v);
		fTurned = GeneratorRandom((uint32)mpGrown->GetSeed(), STR_Turned, mpGrown->GetPart(iFace), iSheet) - 0.5f;
		fTurned = mpsStage->fSick + fTurned * 2.0f * TREE_TURNING * fminf(mpsStage->fSick, 1.0f - mpsStage->fSick);
		Float32Vec3Lerp(&psMeeting->sColour, &psMeeting->sColour, &sSick, fTurned);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CStagedTree::Pick(CMeshFaceTree* pcFaces, CMesh* pcMesh, SFloat32Ray* psRay, SMeshFaceTreeHit* psHit)
{
	SMeshFaceTreeQuery	sQuery;

	sQuery.psRay = psRay;
	sQuery.fFar = TREE_FAR;
	sQuery.bBackFaces = true;
	sQuery.paiTwoSided = NULL;
	return pcFaces->Pick(&sQuery, pcMesh, NULL, psHit, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CStagedTree::Describe(SFloat32Ray* psRay, float32 fWidth, SMeshFaceTreeHit* psHit, STreeMeeting* psMeeting)
{
	SMeshNormalFace*	psNormals;
	CMesh*				pcMesh;

	pcMesh = &mpMesh;
	psRay->GetPoint(&psMeeting->sPosition, psHit->sHit.fDistance);
	psNormals = pcMesh->mcNormals.mcFaces.Get(psHit->iFace);
	psMeeting->sNormal = *pcMesh->mcNormals.mcNormals.Get(psNormals->aiCornerNormals[0]) * (1.0f - psHit->sHit.fU - psHit->sHit.fV);
	psMeeting->sNormal += *pcMesh->mcNormals.mcNormals.Get(psNormals->aiCornerNormals[1]) * psHit->sHit.fU;
	psMeeting->sNormal += *pcMesh->mcNormals.mcNormals.Get(psNormals->aiCornerNormals[2]) * psHit->sHit.fV;
	psMeeting->sNormal.Normalize();
	if (Float32Vec3Dot(&psMeeting->sNormal, &psRay->sDirection) > 0.0f)
	{
		psMeeting->sNormal *= -1.0f;
	}
	GetColour(psHit, fWidth, psMeeting);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CStagedTree::Meet(SFloat32Ray* psRay, float32 fWidth, STreeMeeting* psMeeting)
{
	SMeshFaceTreeHit	sHit;

	if (!Pick(&mcFaces, &mpMesh, psRay, &sHit))
	{
		return false;
	}
	Describe(psRay, fWidth, &sHit, psMeeting);
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// By its corners, whichever way round they go, and the way their normals point.
//
//////////////////////////////////////////////////////////////////////////
bool CStagedTree::IsFront(int32 iFace, SFloat32Vec3* psWay)
{
	SMeshNormalFace*	psNormals;
	SFloat32Vec3		sAcross;
	SFloat32Vec3		sUp;
	SFloat32Vec3		sFace;
	SFloat32Vec3		sOut;
	CMesh*				pcMesh;
	int*				piCorners;

	pcMesh = &mpMesh;
	piCorners = pcMesh->GetFaceCorners(iFace);
	sAcross = *pcMesh->GetPosition(piCorners[1]) - *pcMesh->GetPosition(piCorners[0]);
	sUp = *pcMesh->GetPosition(piCorners[2]) - *pcMesh->GetPosition(piCorners[0]);
	Float32Vec3Cross(&sFace, &sAcross, &sUp);
	psNormals = pcMesh->mcNormals.mcFaces.Get(iFace);
	sOut = *pcMesh->mcNormals.mcNormals.Get(psNormals->aiCornerNormals[0]);
	sOut += *pcMesh->mcNormals.mcNormals.Get(psNormals->aiCornerNormals[1]);
	sOut += *pcMesh->mcNormals.mcNormals.Get(psNormals->aiCornerNormals[2]);
	return (Float32Vec3Dot(&sFace, &sOut) > 0.0f) != (Float32Vec3Dot(&sFace, psWay) > 0.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// All the thick wood stays, as MeetLayer has to know when it's inside it.
//
//////////////////////////////////////////////////////////////////////////
void CStagedTree::ChooseLayer(CTreeLayers* pcLayers, int32 iLayer)
{
	CArrayInt	aiGone;
	int32		iFace;
	int32		i;

	mpcLayers = pcLayers;
	miLayer = iLayer;
	maiSeen.ReInit();
	aiGone.Init();
	for (i = 0; i < (int32)maiFaces.NumElements(); i++)
	{
		iFace = maiFaces.GetValue(i);
		if ((pcLayers->GetFaceLayer(iFace) == iLayer) || (mpGrown->GetSheet(iFace) == MGH_NumSheets))
		{
			maiSeen.Add(i);
		}
		else
		{
			aiGone.Add(i);
		}
	}
	mpSeen = OTMalloc<CMesh>();
	mpSeen->CopyFrom(&mpMesh);
	mpSeen->RemoveFaces(&aiGone);
	mcSeen.Build(&mpSeen, NULL);
	aiGone.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// It goes on through the thick wood of the other layers.  That's one closed solid that all the layers have some of, so where another layer's was taken
// away its inside would be seen, and so would a twig's foot that's inside it.  Neither is.
//
//////////////////////////////////////////////////////////////////////////
bool CStagedTree::MeetLayer(SFloat32Ray* psRay, float32 fWidth, STreeMeeting* psMeeting)
{
	SMeshFaceTreeHit	sHit;
	SFloat32Ray			sRay;
	SFloat32Vec3		sFrom;
	SFloat32Vec3		sWay;
	bool				bFront;
	bool				bWood;
	int32				iInside;	//How many times it's gone into the thick wood and not yet come out.
	int32				iFace;
	int32				iSheet;

	sRay = *psRay;
	sWay = psRay->sDirection;
	iInside = 0;
	while (Pick(&mcSeen, &mpSeen, &sRay, &sHit))
	{
		sHit.iFace = maiSeen.GetValue(sHit.iFace);
		iFace = maiFaces.GetValue(sHit.iFace);
		iSheet = mpGrown->GetSheet(iFace);
		bWood = (iSheet == MGH_Twigs) || (iSheet == MGH_NumSheets);
		bFront = !bWood || IsFront(sHit.iFace, &sWay);
		if ((mpcLayers->GetFaceLayer(iFace) == miLayer) && bFront && ((iInside <= 0) || (iSheet == MGH_NumSheets)))
		{
			Describe(&sRay, fWidth, &sHit, psMeeting);
			return true;
		}
		if (iSheet == MGH_NumSheets)
		{
			iInside += bFront ? 1 : -1;
		}
		sRay.GetPoint(&sFrom, sHit.sHit.fDistance + TREE_PAST);
		if ((sFrom.y < 0.0f) || !sRay.Init(&sFrom, &sWay))
		{
			return false;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CStagedTree::IsBlocked(SFloat32Ray* psRay)
{
	SMeshFaceTreeHit	sHit;

	return Pick(&mcFaces, &mpMesh, psRay, &sHit);
}
