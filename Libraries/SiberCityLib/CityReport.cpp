/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/HashSetTemplate.h"
#include "CityReport.h"
#include "FootPaths.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void GetCitySizes(CCityGrid* pcGrid, CPictureList* pcPictures, SCitySizes* psDest)
{
	CHashSetTemplate<SClassBlock>	cBlocks;
	SClassBlock						sBlock;
	const SFinePattern*				psPattern;
	SCityRegion*					psRegion;
	size							ui;
	size							uiRun;
	size							uiBytes;

	psDest->uiPatterns = pcGrid->GetPatterns()->NumPatterns();
	cBlocks.Init();
	for (ui = 0; ui < psDest->uiPatterns; ui++)
	{
		psPattern = pcGrid->GetPatterns()->Get((uint16)ui);
		if (GetOnlyClass(psPattern) == FC_Max)
		{
			MakeClassBlock(psPattern, &sBlock);
			cBlocks.Add(&sBlock);
		}
	}
	psDest->uiClassBlocks = cBlocks.NumElements();
	cBlocks.Kill();

	psDest->uiPictures = pcPictures->NumPictures();
	psDest->uiPictureGroundOnly = 0;
	for (ui = 0; ui < pcPictures->NumPictures(); ui++)
	{
		psDest->uiPictureGroundOnly += (pcPictures->Get(ui)->sPlace.z == pcGrid->GetGroundLevel(pcPictures->Get(ui)->sPlace.x, pcPictures->Get(ui)->sPlace.y)) ? 1 : 0;
	}

	psDest->uiCells = 0;
	psDest->uiRuns = 0;
	psDest->uiLargestRegion = 0;
	psDest->uiProps = pcGrid->NumProps();
	psDest->uiMostProps = 0;
	for (ui = 0; ui < pcGrid->NumRegions(); ui++)
	{
		psRegion = pcGrid->GetRegion(ui);
		psDest->uiRuns += psRegion->asRuns.NumElements();
		for (uiRun = 0; uiRun < psRegion->asRuns.NumElements(); uiRun++)
		{
			psDest->uiCells += (psRegion->asRuns.Get(uiRun)->uiPattern != PATTERN_AIR) ? psRegion->asRuns.Get(uiRun)->uiLevels : 0;
		}
		psDest->uiMostProps = (psRegion->asProps.NumElements() > psDest->uiMostProps) ? psRegion->asProps.NumElements() : psDest->uiMostProps;
		uiBytes = GetRegionBytes(psRegion->asRuns.NumElements());
		psDest->uiLargestRegion = (uiBytes > psDest->uiLargestRegion) ? uiBytes : psDest->uiLargestRegion;
	}
	psDest->uiColumnBytes = pcGrid->NumRegions() * sizeof(SCityRegionColumns);
	psDest->uiRunBytes = psDest->uiRuns * sizeof(SCityRun);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ReportCity(CCityGrid* pcGrid, CPictureList* pcPictures, CChars* pszDest)
{
	SCitySizes	sSizes;

	GetCitySizes(pcGrid, pcPictures, &sSizes);
	pszDest->Append((uint64)sSizes.uiPatterns)->Append(" patterns, ")->Append((uint64)sSizes.uiClassBlocks)->Append(" class blocks: ");
	pszDest->Append((uint64)(sSizes.uiClassBlocks * CLASS_BLOCK_BYTES))->Append(" bytes\n");
	pszDest->Append((uint64)sSizes.uiPictures)->Append(" pictures, ")->Append((uint64)sSizes.uiPictureGroundOnly)->Append(" of them of the ground\n");
	pszDest->Append((uint64)sSizes.uiCells)->Append(" game cells that aren't air, in ")->Append((uint64)sSizes.uiRuns)->Append(" runs\n");
	pszDest->Append((uint64)sSizes.uiColumnBytes)->Append(" bytes of columns, ")->Append((uint64)sSizes.uiRunBytes)->Append(" of runs\n");
	pszDest->Append((uint64)pcGrid->NumRegions())->Append(" regions, the largest ")->Append((uint64)sSizes.uiLargestRegion)->Append(" bytes\n");
	pszDest->Append((uint64)sSizes.uiProps)->Append(" props: ")->Append((uint64)(sSizes.uiProps * sizeof(SCityProp)))->Append(" bytes, and ")->Append((uint64)(sSizes.uiMostProps * sizeof(SCityProp)))->Append(" in the fullest region\n");
}


//////////////////////////////////////////////////////////////////////////
//
// A side is between the lower of the two corners it has in the higher cell
// and the higher of the two in the lower.  The way that's got to from the
// most doors is found by trying a few of them.
//
//////////////////////////////////////////////////////////////////////////
void GetCityHills(CCity* pcCity, SCityHills* psDest)
{
	CFootPaths		cPaths;
	SCityProp*		psProp;
	size			uiProps;
	SCityLot*		psLot;
	SInt32Vec2		sStep;
	SInt32Vec2		sFrom;
	size			ui;
	size			uiReached;
	size			uiMost;
	size			uiTry;
	int32			iSide;
	int32			iDrop;
	int32			x;
	int32			y;
	bool			bReached;

	memset(psDest, 0, sizeof(SCityHills));
	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			for (iSide = 0; iSide < CS_Max; iSide++)
			{
				sStep = GetSideStep((ECitySide)iSide);
				if (pcCity->GetGrid()->IsInside(x + sStep.x, y + sStep.y))
				{
					iDrop = pcCity->GetGrid()->GetGroundHeight(x, y) - pcCity->GetGrid()->GetGroundHeight(x + sStep.x, y + sStep.y) - 1;
					if (iDrop > 0)
					{
						psDest->auiWalls[Lesser((iDrop + PATTERN_SIZE - 1) / PATTERN_SIZE, CITY_WALLS_MOST - 1)]++;
						if (iDrop > psDest->iHighest)
						{
							psDest->iHighest = iDrop;
							psDest->sHighest.Init(x, y);
						}
					}
				}
			}
		}
	}

	for (y = 0; y < pcCity->GetGrid()->GetDepth(); y++)
	{
		for (x = 0; x < pcCity->GetGrid()->GetWidth(); x++)
		{
			for (uiProps = pcCity->GetGrid()->GetProps(x, y, &psProp); uiProps > 0; uiProps--)
			{
				psDest->uiSteps += IsSteps(psProp->uiProp) ? 1 : 0;
				psProp++;
			}
		}
	}

	cPaths.Init();
	cPaths.Make(pcCity->GetLayout(), pcCity->GetGrid());
	uiMost = 0;
	sFrom.Init(0, 0);
	for (uiTry = 0; uiTry < pcCity->GetRecords()->NumLots(); uiTry += pcCity->GetRecords()->NumLots() / 8 + 1)
	{
		psLot = pcCity->GetRecords()->GetLot(uiTry);
		cPaths.Reach(SInt32Vec2(psLot->uiDoorX, psLot->uiDoorY));
		uiReached = 0;
		for (ui = 0; ui < pcCity->GetRecords()->NumLots(); ui++)
		{
			uiReached += cPaths.IsReached(pcCity->GetRecords()->GetLot(ui)->uiDoorX, pcCity->GetRecords()->GetLot(ui)->uiDoorY) ? 1 : 0;
		}
		if (uiReached > uiMost)
		{
			uiMost = uiReached;
			sFrom.Init(psLot->uiDoorX, psLot->uiDoorY);
		}
	}
	cPaths.Reach(sFrom);
	for (ui = 0; ui < pcCity->GetRecords()->NumLots(); ui++)
	{
		psLot = pcCity->GetRecords()->GetLot(ui);
		if (psLot->uiUse == LU_Yard)
		{
			bReached = false;
			for (y = psLot->uiY; y < psLot->uiY + psLot->uiDepth; y++)
			{
				for (x = psLot->uiX; x < psLot->uiX + psLot->uiWidth; x++)
				{
					bReached = bReached || cPaths.IsReached(x, y);
				}
			}
			psDest->uiYards++;
			psDest->uiYardsCutOff += bReached ? 0 : 1;
		}
		else if (cPaths.IsWalkable(psLot->uiDoorX, psLot->uiDoorY))
		{
			psDest->uiDoors++;
			psDest->uiDoorsCutOff += cPaths.IsReached(psLot->uiDoorX, psLot->uiDoorY) ? 0 : 1;
		}
	}
	cPaths.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void ReportHills(CCity* pcCity, CChars* pszDest)
{
	SCityHills	sHills;
	int32		i;

	GetCityHills(pcCity, &sHills);
	pszDest->Append("the ground rises ")->Append(pcCity->GetRelief())->Append(" fine cells at most; walls of 1 level and on:");
	for (i = 1; i < CITY_WALLS_MOST; i++)
	{
		if (sHills.auiWalls[i] != 0)
		{
			pszDest->Append(" ")->Append((uint64)sHills.auiWalls[i]);
		}
	}
	pszDest->Append(", the highest at ")->Append(sHills.sHighest.x)->Append(", ")->Append(sHills.sHighest.y);
	pszDest->Append("\n")->Append((uint64)sHills.uiDoorsCutOff)->Append(" of ")->Append((uint64)sHills.uiDoors)->Append(" doors and ");
	pszDest->Append((uint64)sHills.uiYardsCutOff)->Append(" of ")->Append((uint64)sHills.uiYards)->Append(" yards can't be walked to; ");
	pszDest->Append((uint64)(sHills.uiSteps - pcCity->GetMade()->uiGateSteps))->Append(" doors have steps up to them and ")->Append((uint64)pcCity->GetMade()->uiDoorsCutOff)->Append(" need some and have none\n");
	pszDest->Append((uint64)pcCity->GetMade()->uiYardGates)->Append(" yards that a fire escape comes down in have a gate put in to let out of them\n");
}

