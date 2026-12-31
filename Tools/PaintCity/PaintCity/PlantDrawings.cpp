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
#include "BaseLib/ArrayChars.h"
#include "BaseLib/FileUtil.h"
#include "BaseLib/NativeThread.h"
#include "SiberCityLib/CityNumbers.h"
#include "StandardLib/ObjectsLock.h"
#include "ThreadLib/Process.h"
#include "ThreadLib/WorkerThreadJobs.h"
#include "PlantDrawings.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void AddNumber(CArrayChars* paszArguments, const char* szOption, int32 iNumber)
{
	paszArguments->Add(szOption);
	paszArguments->Add()->Append(iNumber);
}


//////////////////////////////////////////////////////////////////////////
//
// What it says is only shown if it went wrong.
//
//////////////////////////////////////////////////////////////////////////
static bool RunTreeBuilder(const char* szBuilder, CArrayChars* paszArguments, const char* szTo)
{
	CProcess	cProcess;
	CArrayChars	aszLines;
	bool		bResult;
	size		ui;

	aszLines.Init();
	cProcess.Init();
	bResult = cProcess.Start(szBuilder, paszArguments);
	if (bResult)
	{
		cProcess.Wait(&aszLines);
		bResult = cProcess.GetExitCode() == 0;
	}
	if (!bResult)
	{
		printf("%s: %s couldn't draw it\n", szTo, szBuilder);
		for (ui = 0; ui < aszLines.NumElements(); ui++)
		{
			printf("    %s\n", aszLines.GetText(ui));
		}
	}
	cProcess.Kill();
	aszLines.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// "<name>.png", and with layers "<name> layers.txt" and "<name> layer 0.png" and on.  "<name>.drawn" is written last, and says that it's all there.
//
//////////////////////////////////////////////////////////////////////////
static void DrawPlantJob(void* pvDrawing)
{
	SPlantDrawing*	psDrawing;
	CFileUtil		cFileUtil;
	CArrayChars		aszArguments;
	CChars			szDrawn;

	psDrawing = (SPlantDrawing*)pvDrawing;
	szDrawn.Init(psDrawing->szTo.Text());
	szDrawn.Append(".drawn");
	psDrawing->bDrawn = cFileUtil.Exists(szDrawn.Text());
	if (!psDrawing->bDrawn)
	{
		aszArguments.Init();
		aszArguments.Split(psDrawing->szOptions.Text(), ' ');
		aszArguments.AddList("--turn", "all", NULL);
		AddNumber(&aszArguments, "--scale", psDrawing->iScale);
		AddNumber(&aszArguments, "--rays", psDrawing->iRays);
		if (psDrawing->iLayers != 0)
		{
			AddNumber(&aszArguments, "--layers", psDrawing->iLayers);
		}
		aszArguments.Add("--to");
		aszArguments.Add(psDrawing->szTo.Text())->Append(".png");
		psDrawing->bDrawn = RunTreeBuilder(psDrawing->szBuilder, &aszArguments, psDrawing->szTo.Text()) && cFileUtil.Touch(szDrawn.Text());
		aszArguments.Kill();
	}
	szDrawn.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool DrawPlants(CArrayTemplate<SPlantDrawing>* pasDrawings)
{
	CWorkerThreadJobs	cJobs;
	bool				bResult;
	size				ui;

	cJobs.Init(DRAWINGS_AT_ONCE);
	for (ui = 0; ui < pasDrawings->NumElements(); ui++)
	{
		cJobs.Run(DrawPlantJob, pasDrawings->Get(ui));
	}
	cJobs.Kill();
	bResult = true;
	for (ui = 0; ui < pasDrawings->NumElements(); ui++)
	{
		bResult = pasDrawings->Get(ui)->bDrawn && bResult;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillDrawings(CArrayTemplate<SPlantDrawing>* pasDrawings)
{
	size	ui;

	for (ui = 0; ui < pasDrawings->NumElements(); ui++)
	{
		pasDrawings->Get(ui)->szOptions.Kill();
		pasDrawings->Get(ui)->szTo.Kill();
	}
	pasDrawings->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A picture's an object as it's read, so each thread has objects of its own.
//
//////////////////////////////////////////////////////////////////////////
void RunPictureJobs(JobFunction fJob, void* pvJobs, size uiJobSize, int32 iJobs)
{
	CWorkerThreadJobs	cJobs;
	int32				i;

	if (!ObjectsLocking(true))
	{
		for (i = 0; i < iJobs; i++)
		{
			fJob((char*)pvJobs + i * uiJobSize);
		}
		return;
	}
	cJobs.Init(Greater(1, Lesser(iJobs, NumHardwareThreads() / 2)), ObjectsWorkerInit, ObjectsThreadKill);
	for (i = 0; i < iJobs; i++)
	{
		cJobs.Run(fJob, (char*)pvJobs + i * uiJobSize);
	}
	cJobs.Kill();
	ObjectsLocking(false);
}

