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
#include <string.h>
#include "BaseLib/Atomic.h"
#include "BaseLib/Timer.h"
#include "StandardLib/Objects.h"
#include "StandardLib/ObjectsLock.h"
#include "SiberCityLib/CityNumbers.h"
#include "TreeDrawer.h"


#define TREE_COARSE_RAYS	2
#define TREE_COARSE_LONG	1000	//Milliseconds.  A coarse tree that has taken longer is stopped for a newer picture.
#define TREE_MOST_ADDED		8		//Rays to a pixel between one look at a picture and the next.


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeDrawer::Init(void)
{
	mcThread.Init();
	mcMutex.Init();
	mcWake.Init();
	memset(&msAsked, 0, sizeof(msAsked));
	mbAsked = false;
	mbDrawing = false;
	mbEnd = false;
	miCoarse = -1;
	mcDrawn.Init();
	mbDrawn = false;
	memset(&msDrawn, 0, sizeof(msDrawn));
	miStop = 0;
	mcTracer.Init();
	msOwn.Init();
	memset(&msSize, 0, sizeof(msSize));
	mcDrawing.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeDrawer::Kill(void)
{
	mcDrawing.Kill();
	mcTracer.Kill();
	mcDrawn.Kill();
	mcWake.Kill();
	mcMutex.Kill();
	mcThread.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void TreeDrawerThread(void* pvDrawer)
{
	((CTreeDrawer*)pvDrawer)->Run();
}


bool CTreeDrawer::Start(void) { return mcThread.Start(TreeDrawerThread, this); }


//////////////////////////////////////////////////////////////////////////
//
// Whatever's being drawn is given up.
//
//////////////////////////////////////////////////////////////////////////
void CTreeDrawer::Stop(void)
{
	if (!mcThread.IsStarted())
	{
		return;
	}
	mcMutex.Lock();
	mbEnd = true;
	AtomicStore(&miStop, 1);
	mcWake.WakeAll();
	mcMutex.Unlock();
	mcThread.Join();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeDrawer::Ask(STreePicture* psPicture)
{
	mcMutex.Lock();
	msAsked = *psPicture;
	mbAsked = true;
	if ((miCoarse == -1) || (GetDebugTickCount() - miCoarse > TREE_COARSE_LONG))
	{
		AtomicStore(&miStop, 1);
	}
	mcWake.WakeAll();
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTreeDrawer::IsBusy(void)
{
	bool	bBusy;

	mcMutex.Lock();
	bBusy = mbAsked || mbDrawing;
	mcMutex.Unlock();
	return bBusy;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CTreeDrawer::TakeDrawn(CColourPicture* pcDest, STreeDrawn* psDrawn)
{
	bool	bDrawn;

	mcMutex.Lock();
	bDrawn = mbDrawn;
	if (bDrawn)
	{
		pcDest->Copy(&mcDrawn);
		*psDrawn = msDrawn;
		mbDrawn = false;
	}
	mcMutex.Unlock();
	return bDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
// The tree's let go of before its object system goes.
//
//////////////////////////////////////////////////////////////////////////
void CTreeDrawer::Run(void)
{
	ObjectsWorkerInit();
	{
		Ptr<CGrownTree>	pGrown;
		STreePicture	sPicture;

		while (TakeAsked(&sPicture))
		{
			Draw(&sPicture, pGrown);
		}
	}
	ObjectsThreadKill();
}


//////////////////////////////////////////////////////////////////////////
//
// Waits for a picture to draw.  False if there won't be another.
//
//////////////////////////////////////////////////////////////////////////
bool CTreeDrawer::TakeAsked(STreePicture* psPicture)
{
	bool	bEnd;

	mcMutex.Lock();
	mbDrawing = false;
	while (!mbAsked && !mbEnd)
	{
		mcWake.Wait(&mcMutex);
	}
	bEnd = mbEnd;
	if (!bEnd)
	{
		*psPicture = msAsked;
		mbAsked = false;
		mbDrawing = true;
		AtomicStore(&miStop, 0);
	}
	mcMutex.Unlock();
	return !bEnd;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeDrawer::SetCoarse(bool bCoarse)
{
	mcMutex.Lock();
	miCoarse = bCoarse ? GetDebugTickCount() : -1;
	if (!bCoarse && mbAsked)
	{
		AtomicStore(&miStop, 1);	//It was let finish.
	}
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// pGrown is the last picture's tree, and then this one's, or NULL if it was stopped before it was whole.
//
//////////////////////////////////////////////////////////////////////////
void CTreeDrawer::Draw(STreePicture* psPicture, Ptr<CGrownTree>& pGrown)
{
	const STreeKind*	psKind;
	Ptr<CGrownTree>		pCoarse;
	bool				bStopped;

	psKind = GetTreeKind(psPicture->iKind);
	if ((psPicture->sDrawing.iToScale != 0) && !msOwn.Find(psKind, &miStop))
	{
		return;
	}
	if (pGrown.IsNull() || !pGrown->IsGrownFrom(psKind, &psPicture->sSettings))
	{
		pGrown = NULL;
		SetCoarse(true);
		pCoarse = OTMalloc<CGrownTree>(psKind, &psPicture->sSettings, true, &miStop);
		bStopped = !pCoarse->IsWhole() || !DrawGrown(psPicture, pCoarse);
		SetCoarse(false);
		pCoarse = NULL;
		if (bStopped || (AtomicLoad(&miStop) != 0))
		{
			return;
		}
		pGrown = OTMalloc<CGrownTree>(psKind, &psPicture->sSettings, false, &miStop);
		if (!pGrown->IsWhole())
		{
			pGrown = NULL;
			return;
		}
	}
	DrawGrown(psPicture, pGrown);
}


//////////////////////////////////////////////////////////////////////////
//
// As many rays again each time as there have been, so there's soon something and it isn't looked at too often.  False if it was stopped.
//
//////////////////////////////////////////////////////////////////////////
bool CTreeDrawer::DrawGrown(STreePicture* psPicture, Ptr<CGrownTree> pGrown)
{
	Ptr<CStagedTree>	pStaged;
	int32				iRays;
	int32				iAdded;

	pStaged = OTMalloc<CStagedTree>(pGrown, GetTreeStage(psPicture->iStage));
	pGrown->GetSize(&msSize, psPicture->sDrawing.iToScale, &msOwn);
	mcTracer.Begin(&pStaged, &msSize, psPicture->iTurn, psPicture->sDrawing.iScale);
	iRays = pGrown->IsCoarse() ? Lesser(TREE_COARSE_RAYS, psPicture->sDrawing.iRays) : psPicture->sDrawing.iRays;
	while (mcTracer.NumRays() < iRays)
	{
		iAdded = Lesser(Greater(Lesser(mcTracer.NumRays(), TREE_MOST_ADDED), 1), iRays - mcTracer.NumRays());
		if (!mcTracer.AddRays(&mcDrawing, iAdded, &miStop))
		{
			return false;
		}
		if (!pGrown->IsCoarse() || (mcTracer.NumRays() == iRays))
		{
			GiveDrawn(&pGrown);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CTreeDrawer::GiveDrawn(CGrownTree* pcGrown)
{
	mcMutex.Lock();
	mcDrawn.Copy(&mcDrawing);
	msDrawn.iRays = mcTracer.NumRays();
	msDrawn.iFaces = pcGrown->GetMesh()->NumFaces();
	msDrawn.fHigh = msSize.fHigh;
	msDrawn.fWide = msSize.fWide;
	msDrawn.bCoarse = pcGrown->IsCoarse();
	mbDrawn = true;
	mcMutex.Unlock();
}
