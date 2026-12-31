/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela PaintCity

Codaphela PaintCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela PaintCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela PaintCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <stdlib.h>
#include <string.h>
#include "BaseLib/NativeThread.h"
#include "SiberCityLib/CityNumbers.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "DrawnModels.h"
#include "PropSheets.h"


#define DRAW_THREADS	32


//One thread's share of them: every uiEvery'th from uiFirst.
struct SDrawJob
{
	SDrawnModel*	asDrawn;
	size			uiDrawn;
	size			uiFirst;
	size			uiEvery;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void RunDrawJob(void* pvJob)
{
	SDrawJob*		psJob;
	SDrawnModel*	psDrawn;
	size			ui;
	int32			iTurn;

	psJob = (SDrawJob*)pvJob;
	for (ui = psJob->uiFirst; ui < psJob->uiDrawn; ui += psJob->uiEvery)
	{
		psDrawn = &psJob->asDrawn[ui];
		psDrawn->auiKinds = (uint16*)malloc(psDrawn->pcModel->NumCells() * sizeof(uint16));
		psDrawn->pcModel->FillCells(psDrawn->auiKinds);
		for (iTurn = 0; iTurn < MODEL_TURNS; iTurn++)
		{
			psDrawn->pcModel->Draw(&psDrawn->acViews[iTurn], iTurn);
		}
		psDrawn->bSided = HasSides(psDrawn);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsNamed(const char* szName, int32 iNames, char** aszNames)
{
	int32	i;

	for (i = 0; i < iNames; i++)
	{
		if (strcmp(szName, aszNames[i]) == 0)
		{
			return true;
		}
	}
	return iNames == 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDrawnModels::Init(CModels* pcModels, int32 iNames, char** aszNames)
{
	CWorkerThreadJobs	cJobs;
	SDrawJob			asJobs[DRAW_THREADS];
	CModel*				pcModel;
	int32				iJobs;
	int32				i;
	size				ui;

	masDrawn = (SDrawnModel*)calloc(pcModels->NumModels(), sizeof(SDrawnModel));
	muiDrawn = 0;
	for (ui = 0; ui < pcModels->NumModels(); ui++)
	{
		pcModel = pcModels->Get(ui);
		if (IsNamed(pcModel->mszName.Text(), iNames, aszNames))
		{
			masDrawn[muiDrawn].pcModel = pcModel;
			muiDrawn++;
		}
	}

	iJobs = Greater(Lesser(NumHardwareThreads(), DRAW_THREADS), 1);
	cJobs.Init(iJobs);
	for (i = 0; i < iJobs; i++)
	{
		asJobs[i].asDrawn = masDrawn;
		asJobs[i].uiDrawn = muiDrawn;
		asJobs[i].uiFirst = (size)i;
		asJobs[i].uiEvery = (size)iJobs;
		cJobs.Run(RunDrawJob, &asJobs[i]);
	}
	cJobs.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CDrawnModels::Kill(void)
{
	size	ui;
	int32	iTurn;

	for (ui = 0; ui < muiDrawn; ui++)
	{
		free(masDrawn[ui].auiKinds);
		for (iTurn = 0; iTurn < MODEL_TURNS; iTurn++)
		{
			masDrawn[ui].acViews[iTurn].Kill();
		}
	}
	free(masDrawn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CDrawnModels::NumDrawn(void) const { return muiDrawn; }
SDrawnModel* CDrawnModels::Get(size ui) { return &masDrawn[ui]; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SDrawnModel* CDrawnModels::Get(const char* szName)
{
	size	ui;

	for (ui = 0; ui < muiDrawn; ui++)
	{
		if (masDrawn[ui].pcModel->mszName.Equals(szName))
		{
			return &masDrawn[ui];
		}
	}
	return NULL;
}

