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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "BaseLib/NativeThread.h"
#include "SiberCityLib/CityLayout.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "Models.h"
#include "PropCommands.h"


#define PROP_THREADS	32


//How a prop's made to look, in all its turns.
struct SDrawnModel
{
	uint16*		auiKinds;
	CModelView	acViews[MODEL_TURNS];
};


//One thread's share of them: every uiEvery'th from uiFirst.
struct SDrawJob
{
	CModels*		pcModels;
	SDrawnModel*	asDrawn;
	size			uiFirst;
	size			uiEvery;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void RunDrawJob(void* pvJob)
{
	SDrawJob*	psJob;
	CModel*		pcModel;
	size		ui;
	int32		iTurn;

	psJob = (SDrawJob*)pvJob;
	for (ui = psJob->uiFirst; ui < psJob->pcModels->NumModels(); ui += psJob->uiEvery)
	{
		pcModel = psJob->pcModels->Get(ui);
		psJob->asDrawn[ui].auiKinds = (uint16*)malloc(pcModel->NumCells() * sizeof(uint16));
		pcModel->FillCells(psJob->asDrawn[ui].auiKinds);
		for (iTurn = 0; iTurn < MODEL_TURNS; iTurn++)
		{
			pcModel->Draw(&psJob->asDrawn[ui].acViews[iTurn], iTurn);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each prop's cells and views, on every thread there is.
//
//////////////////////////////////////////////////////////////////////////
static SDrawnModel* DrawModels(CModels* pcModels)
{
	CWorkerThreadJobs	cJobs;
	SDrawJob			asJobs[PROP_THREADS];
	SDrawnModel*		asDrawn;
	int32				iJobs;
	int32				i;

	asDrawn = (SDrawnModel*)calloc(pcModels->NumModels(), sizeof(SDrawnModel));
	iJobs = Greater(Lesser(NumHardwareThreads(), PROP_THREADS), 1);
	cJobs.Init(iJobs);
	for (i = 0; i < iJobs; i++)
	{
		asJobs[i].pcModels = pcModels;
		asJobs[i].asDrawn = asDrawn;
		asJobs[i].uiFirst = (size)i;
		asJobs[i].uiEvery = (size)iJobs;
		cJobs.Run(RunDrawJob, &asJobs[i]);
	}
	cJobs.Kill();
	return asDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void KillDrawn(CModels* pcModels, SDrawnModel* asDrawn)
{
	size	ui;
	int32	iTurn;

	for (ui = 0; ui < pcModels->NumModels(); ui++)
	{
		free(asDrawn[ui].auiKinds);
		for (iTurn = 0; iTurn < MODEL_TURNS; iTurn++)
		{
			asDrawn[ui].acViews[iTurn].Kill();
		}
	}
	free(asDrawn);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void SaveCells(FILE* pf, CModel* pcModel, uint16* auiKinds)
{
	int32	x;
	int32	y;
	int32	z;
	uint16	uiKind;

	for (z = 0; z < MODEL_HIGHEST; z++)
	{
		for (y = 0; y < pcModel->miDeep * MODEL_CELLS; y++)
		{
			for (x = 0; x < pcModel->miWide * MODEL_CELLS; x++)
			{
				uiKind = auiKinds[pcModel->GetCellIndex(x, y, z)];
				if (uiKind != MODEL_NO_KIND)
				{
					fprintf(pf, "c %d %d %d %d\n", (int)x, (int)y, (int)z, (int)uiKind);
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void SaveView(FILE* pf, CModelView* pcView, int32 iTurn)
{
	SViewPixel*	psPixel;
	int32		x;
	int32		y;

	for (y = pcView->GetTop(); y < pcView->GetBottom(); y++)
	{
		for (x = pcView->GetLeft(); x < pcView->GetRight(); x++)
		{
			psPixel = pcView->Get(x, y);
			if (psPixel->bSeen)
			{
				fprintf(pf, "p %d %d %d %d %d %d %d %d %d %d\n", (int)iTurn, (int)x, (int)y, (int)psPixel->sColour.r, (int)psPixel->sColour.g, (int)psPixel->sColour.b,
					(int)psPixel->uiPart, (int)psPixel->bKeep, (int)psPixel->bWire, (int)psPixel->bTurned);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One line for each prop, each of its cells that has something and each pixel seen of it, to compare with another's.
//
//////////////////////////////////////////////////////////////////////////
static bool SaveModels(CModels* pcModels, const char* szFile)
{
	SDrawnModel*	asDrawn;
	CModel*			pcModel;
	FILE*			pf;
	size			ui;
	int32			iTurn;

	pf = fopen(szFile, "wb");
	if (pf == NULL)
	{
		printf("%s: can't be written\n", szFile);
		return false;
	}
	asDrawn = DrawModels(pcModels);
	for (ui = 0; ui < pcModels->NumModels(); ui++)
	{
		pcModel = pcModels->Get(ui);
		fprintf(pf, "prop %s;%d %d\n", pcModel->mszName.Text(), (int)pcModel->miWide, (int)pcModel->miDeep);
		SaveCells(pf, pcModel, asDrawn[ui].auiKinds);
		for (iTurn = 0; iTurn < MODEL_TURNS; iTurn++)
		{
			SaveView(pf, &asDrawn[ui].acViews[iTurn], iTurn);
		}
	}
	fclose(pf);
	KillDrawn(pcModels, asDrawn);
	printf("%s has %d props\n", szFile, (int)pcModels->NumModels());
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool RunPropCommand(int iArguments, char** aszArguments)
{
	CModels	cModels;
	bool	bResult;

	if ((iArguments != 2) || (strcmp(aszArguments[0], "save") != 0))
	{
		printf("PaintCity props save <file>	: every prop's cells and pixels as text, to compare with another's\n");
		return false;
	}
	cModels.Init();
	AddEveryModel(&cModels);
	bResult = SaveModels(&cModels, aszArguments[1]);
	cModels.Kill();
	return bResult;
}
