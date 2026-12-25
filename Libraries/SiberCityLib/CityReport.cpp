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
		uiBytes = sizeof(SCityRegionColumns) + psRegion->asRuns.NumElements() * sizeof(SCityRun);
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

