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
#include "SiberCityLib/CityNumbers.h"
#include "TreeLayers.h"


#define TREE_LAYER_CELLS	48			//Each way, that a tree's stems are put in to be looked for.
#define TREE_LAYER_STEP		0.35f		//From one place on a stem to the next, in cells.
#define TREE_LAYER_BOUGH	2.0f		//More than so many layers' shares of the leaves and a branch is trunk too.
#define TREE_LAYER_ROUNDS	40
#define TREE_LAYER_UP		0.75f		//How much a difference in height counts, beside one across.
#define TREE_LAYER_LARGE	0.35f		//How much sooner a branch with more on it begins a layer.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayers::Init(void)
{
	masLayers.Init();
	maiFaces.Init();
	maiStems.Init();
	maiWeights.Init();
	masPlaces.Init();
	maiCells.Init();
	mfCell = 1.0f;
	mfOut = 0.0f;
}


void CTreeLayers::Kill(void)
{
	maiCells.Kill();
	masPlaces.Kill();
	maiWeights.Kill();
	maiStems.Kill();
	maiFaces.Kill();
	masLayers.Kill();
}


int32 CTreeLayers::NumLayers(void) const { return (int32)masLayers.NumElements(); }
STreeLayer* CTreeLayers::GetLayer(int32 iLayer) { return masLayers.Get(iLayer); }
int32 CTreeLayers::GetFaceLayer(int32 iFace) { return maiFaces.GetValue(iFace); }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CTreeLayers::GetWeight(void)
{
	int32	iWeight;
	int32	i;

	iWeight = 0;
	for (i = 0; i < NumLayers(); i++)
	{
		iWeight += masLayers.Get(i)->iWeight;
	}
	return iWeight;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CTreeLayers::GetCell(float32 fPosition) { return Greater(Lesser((int32)floorf((fPosition + mfOut) / mfCell), TREE_LAYER_CELLS - 1), 0); }
int32* CTreeLayers::GetCellPlaces(int32 x, int32 y, int32 z) { return maiCells.Get((z * TREE_LAYER_CELLS + y) * TREE_LAYER_CELLS + x); }


//////////////////////////////////////////////////////////////////////////
//
// Whether a branch is still inside the wood of what it grows from there, as it starts at that's axis.
//
//////////////////////////////////////////////////////////////////////////
bool CTreeLayers::IsInParent(CStems* pcStems, SStem* psStem, SFloat32Vec3* psPosition)
{
	SStem*			psParent;
	SStemJoint*		psJoint;
	SFloat32Vec3	sAway;
	float32			fNearest;
	float32			fRadius;
	int32			i;

	if (psStem->iParent == -1)
	{
		return false;
	}
	psParent = pcStems->GetStem(psStem->iParent);
	fNearest = 0.0f;
	fRadius = 0.0f;
	for (i = 0; i < psParent->iNum; i++)
	{
		psJoint = pcStems->GetJoint(psParent->iFirst + i);
		sAway = psJoint->sPosition - pcStems->GetJoint(psStem->iFirst)->sPosition;
		if ((i == 0) || ((float32)sAway.Magnitude() < fNearest))
		{
			fNearest = (float32)sAway.Magnitude();
			fRadius = psJoint->fRadius;
		}
	}
	sAway = *psPosition - pcStems->GetJoint(psStem->iFirst)->sPosition;
	return (float32)sAway.Magnitude() < fRadius;
}


//////////////////////////////////////////////////////////////////////////
//
// Close enough together that the nearest of them is on the nearest stem.
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayers::AddStemPlaces(CStems* pcStems, int32 iStem)
{
	STreeStemPlace	sPlace;
	SStem*			psStem;
	SStemJoint*		psFrom;
	SStemJoint*		psTo;
	SFloat32Vec3	sAlong;
	float32			fShare;
	int32*			piCell;
	int32			iSteps;
	int32			i;
	int32			j;

	psStem = pcStems->GetStem(iStem);
	for (i = 0; i < psStem->iNum; i++)
	{
		psFrom = pcStems->GetJoint(psStem->iFirst + i);
		psTo = pcStems->GetJoint(psStem->iFirst + Lesser(i + 1, psStem->iNum - 1));
		sAlong = psTo->sPosition - psFrom->sPosition;
		iSteps = 1 + (int32)((float32)sAlong.Magnitude() / (mfCell * TREE_LAYER_STEP));
		for (j = 0; j < iSteps; j++)
		{
			fShare = (float32)j / iSteps;
			sPlace.sPosition = psFrom->sPosition + sAlong * fShare;
			sPlace.fRadius = psFrom->fRadius + (psTo->fRadius - psFrom->fRadius) * fShare;
			sPlace.iStem = iStem;
			if (!IsInParent(pcStems, psStem, &sPlace.sPosition))
			{
				piCell = GetCellPlaces(GetCell(sPlace.sPosition.x), GetCell(sPlace.sPosition.y - mfOut), GetCell(sPlace.sPosition.z));
				sPlace.iNext = *piCell;
				*piCell = (int32)masPlaces.NumElements();
				masPlaces.Add(&sPlace);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayers::AddPlaces(CGrownTree* pcGrown)
{
	CStems*	pcStems;
	int32	i;

	mfOut = fmaxf(pcGrown->GetWide(), pcGrown->GetHigh() * 0.5f);
	mfCell = mfOut * 2.0f / TREE_LAYER_CELLS;
	maiCells.Resize(TREE_LAYER_CELLS * TREE_LAYER_CELLS * TREE_LAYER_CELLS);
	for (i = 0; i < (int32)maiCells.NumElements(); i++)
	{
		*maiCells.Get(i) = -1;
	}
	pcStems = pcGrown->GetStems();
	for (i = 0; i < (int32)pcStems->NumStems(); i++)
	{
		AddStemPlaces(pcStems, i);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its cell and those round it, and then farther out until there's one.
//
//////////////////////////////////////////////////////////////////////////
int32 CTreeLayers::FindStem(SFloat32Vec3* psPosition)
{
	STreeStemPlace*	psPlace;
	SFloat32Vec3	sAway;
	float32			fNearest;
	float32			fAway;
	int32			iStem;
	int32			iPlace;
	int32			iOut;
	int32			x;
	int32			y;
	int32			z;

	iStem = -1;
	fNearest = 0.0f;
	for (iOut = 1; (iStem == -1) && (iOut < TREE_LAYER_CELLS * 2); iOut *= 2)
	{
		for (z = Greater(GetCell(psPosition->z) - iOut, 0); z <= Lesser(GetCell(psPosition->z) + iOut, TREE_LAYER_CELLS - 1); z++)
		{
			for (y = Greater(GetCell(psPosition->y - mfOut) - iOut, 0); y <= Lesser(GetCell(psPosition->y - mfOut) + iOut, TREE_LAYER_CELLS - 1); y++)
			{
				for (x = Greater(GetCell(psPosition->x) - iOut, 0); x <= Lesser(GetCell(psPosition->x) + iOut, TREE_LAYER_CELLS - 1); x++)
				{
					for (iPlace = *GetCellPlaces(x, y, z); iPlace != -1; iPlace = psPlace->iNext)
					{
						psPlace = masPlaces.Get(iPlace);
						sAway = *psPosition - psPlace->sPosition;
						fAway = (float32)sAway.Magnitude() - psPlace->fRadius;
						if ((iStem == -1) || (fAway < fNearest))
						{
							fNearest = fAway;
							iStem = psPlace->iStem;
						}
					}
				}
			}
		}
	}
	return Greater(iStem, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A twig's face says which stem it's round.  A leaf or a petal goes whole, by its first corner, which is where it grows from, and a flower's middle
// goes by its own.
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayers::FindFaceStems(CGrownTree* pcGrown)
{
	CMesh*	pcMesh;
	int32	iSheet;
	int32	iPart;
	int32	iLastSheet;
	int32	iLastPart;
	int32	iStem;
	int32	i;

	pcMesh = &pcGrown->GetMesh();
	for (i = 0; i < (int32)pcGrown->GetStems()->NumStems(); i++)
	{
		maiWeights.Add(0);
	}
	iStem = 0;
	iLastSheet = MGH_NumSheets;
	iLastPart = TREE_NO_PART;
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		iSheet = pcGrown->GetSheet(i);
		iPart = pcGrown->GetPart(i);
		if ((iSheet == MGH_Twigs) && (iPart != TREE_NO_PART))
		{
			iStem = iPart;
		}
		else if ((iPart == TREE_NO_PART) || (iPart != iLastPart) || (iSheet != iLastSheet))
		{
			iStem = FindStem(pcMesh->GetPosition(pcMesh->GetFaceCorners(i)[0]));
		}
		if ((iSheet == MGH_Leaves) || (iSheet == MGH_Petals))
		{
			(*maiWeights.Get(iStem))++;
		}
		maiFaces.Add(iStem);
		iLastSheet = iSheet;
		iLastPart = iPart;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each branch that leaves the trunk begins as a layer of its own.  What's on a stem is on its parent too, and a parent's always before it.  A stem from the
// trunk with nothing on it, such as a root, is trunk.
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayers::FindBranches(CStems* pcStems, int32 iLayers, CArrayTreeLayer* pasBranches)
{
	CArrayInt	aiOn;	//The faces on each stem, with all that's on it.
	STreeLayer	sBranch;
	SStem*		psStem;
	bool		bTrunk;
	int32		iAll;
	int32		i;

	aiOn.Init();
	iAll = 0;
	for (i = 0; i < (int32)pcStems->NumStems(); i++)
	{
		aiOn.Add(maiWeights.GetValue(i));
		iAll += maiWeights.GetValue(i);
	}
	for (i = (int32)pcStems->NumStems() - 1; i >= 0; i--)
	{
		if (pcStems->GetStem(i)->iParent != -1)
		{
			*aiOn.Get(pcStems->GetStem(i)->iParent) += aiOn.GetValue(i);
		}
	}

	sBranch.sJoint.Zero();
	sBranch.sMiddle.Zero();
	sBranch.iWeight = 0;
	pasBranches->Add(&sBranch);
	for (i = 0; i < (int32)pcStems->NumStems(); i++)
	{
		psStem = pcStems->GetStem(i);
		if ((psStem->iParent != -1) && (maiStems.GetValue(psStem->iParent) != TREE_TRUNK_LAYER))
		{
			maiStems.Add(maiStems.GetValue(psStem->iParent));
			continue;
		}
		bTrunk = (psStem->iParent == -1) || (aiOn.GetValue(i) == 0) || (aiOn.GetValue(i) > iAll * TREE_LAYER_BOUGH / iLayers);
		if (bTrunk)
		{
			maiStems.Add(TREE_TRUNK_LAYER);
		}
		else
		{
			maiStems.Add((int32)pasBranches->NumElements());
			sBranch.sJoint = pcStems->GetJoint(psStem->iFirst)->sPosition;
			pasBranches->Add(&sBranch);
		}
	}
	aiOn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayers::FindMiddles(CGrownTree* pcGrown, CArrayTreeLayer* pasBranches)
{
	STreeLayer*	psBranch;
	CMesh*		pcMesh;
	int32		iSheet;
	int32		i;

	pcMesh = &pcGrown->GetMesh();
	for (i = 0; i < pcMesh->NumFaces(); i++)
	{
		iSheet = pcGrown->GetSheet(i);
		if ((iSheet == MGH_Leaves) || (iSheet == MGH_Petals))
		{
			psBranch = pasBranches->Get(maiStems.GetValue(maiFaces.GetValue(i)));
			psBranch->sMiddle += *pcMesh->GetPosition(pcMesh->GetFaceCorners(i)[0]);
			psBranch->iWeight++;
		}
	}
	for (i = 0; i < (int32)pasBranches->NumElements(); i++)
	{
		psBranch = pasBranches->Get(i);
		if (psBranch->iWeight > 0)
		{
			psBranch->sMiddle *= 1.0f / psBranch->iWeight;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How far apart two are, for whether they go together.
//
//////////////////////////////////////////////////////////////////////////
static float32 GetApart(SFloat32Vec3* psOne, SFloat32Vec3* psOther)
{
	SFloat32Vec3	sApart;

	sApart = *psOne - *psOther;
	sApart.y *= TREE_LAYER_UP;
	return (float32)sApart.Magnitude();
}


//////////////////////////////////////////////////////////////////////////
//
// Branches that are near each other go together (k-means).  The first layer begins at the branch with the most on it, and each of the others at the one
// that's farthest from those there are.  After that each branch goes to the nearest, and each layer to the middle of what's in it, until nothing changes.
//
//////////////////////////////////////////////////////////////////////////
void CTreeLayers::Gather(CArrayTreeLayer* pasBranches, int32 iLayers)
{
	CArrayInt	aiLayers;	//Each branch's.
	STreeLayer	sLayer;
	STreeLayer*	psBranch;
	STreeLayer*	psLayer;
	float32		fMost;
	float32		fNearest;
	float32		fApart;
	bool		bChanged;
	int32		iFarthest;
	int32		iNearest;
	int32		iRound;
	int32		i;
	int32		j;

	aiLayers.Init();
	for (i = 0; i < (int32)pasBranches->NumElements(); i++)
	{
		aiLayers.Add(TREE_TRUNK_LAYER);
	}
	masLayers.Add(pasBranches->Get(TREE_TRUNK_LAYER));
	while ((NumLayers() < iLayers) && (NumLayers() < (int32)pasBranches->NumElements()))
	{
		iFarthest = TREE_TRUNK_LAYER;
		fMost = 0.0f;
		for (i = 1; i < (int32)pasBranches->NumElements(); i++)
		{
			psBranch = pasBranches->Get(i);
			fNearest = 1.0f;
			for (j = 1; j < NumLayers(); j++)
			{
				fApart = GetApart(&psBranch->sMiddle, &masLayers.Get(j)->sMiddle);
				fNearest = (j == 1) ? fApart : fminf(fNearest, fApart);
			}
			fNearest *= powf((float32)psBranch->iWeight, (NumLayers() == 1) ? 1.0f : TREE_LAYER_LARGE);
			if (fNearest > fMost)
			{
				fMost = fNearest;
				iFarthest = i;
			}
		}
		if (iFarthest == TREE_TRUNK_LAYER)
		{
			break;
		}
		sLayer = *pasBranches->Get(iFarthest);
		masLayers.Add(&sLayer);
	}

	bChanged = true;
	for (iRound = 0; bChanged && (iRound < TREE_LAYER_ROUNDS); iRound++)
	{
		bChanged = false;
		for (i = 1; i < (int32)pasBranches->NumElements(); i++)
		{
			iNearest = 1;
			for (j = 2; j < NumLayers(); j++)
			{
				if (GetApart(&pasBranches->Get(i)->sMiddle, &masLayers.Get(j)->sMiddle) < GetApart(&pasBranches->Get(i)->sMiddle, &masLayers.Get(iNearest)->sMiddle))
				{
					iNearest = j;
				}
			}
			bChanged = bChanged || (aiLayers.GetValue(i) != iNearest);
			*aiLayers.Get(i) = iNearest;
		}
		for (j = 1; j < NumLayers(); j++)
		{
			psLayer = masLayers.Get(j);
			sLayer.sJoint.Zero();
			sLayer.sMiddle.Zero();
			sLayer.iWeight = 0;
			for (i = 1; i < (int32)pasBranches->NumElements(); i++)
			{
				if (aiLayers.GetValue(i) == j)
				{
					psBranch = pasBranches->Get(i);
					sLayer.sJoint += psBranch->sJoint * (float32)psBranch->iWeight;
					sLayer.sMiddle += psBranch->sMiddle * (float32)psBranch->iWeight;
					sLayer.iWeight += psBranch->iWeight;
				}
			}
			if (sLayer.iWeight > 0)
			{
				sLayer.sJoint *= 1.0f / sLayer.iWeight;
				sLayer.sMiddle *= 1.0f / sLayer.iWeight;
				*psLayer = sLayer;
			}
		}
	}

	for (i = 0; i < (int32)maiStems.NumElements(); i++)
	{
		*maiStems.Get(i) = aiLayers.GetValue(maiStems.GetValue(i));
	}
	aiLayers.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTreeLayers::Share(CGrownTree* pcGrown, int32 iLayers)
{
	CArrayTreeLayer	asBranches;	//The trunk, and each branch that leaves it.
	int32			i;

	if (pcGrown->GetStems() == NULL)
	{
		return false;
	}
	asBranches.Init();
	AddPlaces(pcGrown);
	FindFaceStems(pcGrown);
	FindBranches(pcGrown->GetStems(), iLayers, &asBranches);
	FindMiddles(pcGrown, &asBranches);
	Gather(&asBranches, iLayers);
	for (i = 0; i < (int32)maiFaces.NumElements(); i++)
	{
		*maiFaces.Get(i) = maiStems.GetValue(maiFaces.GetValue(i));
	}
	asBranches.Kill();
	return true;
}
