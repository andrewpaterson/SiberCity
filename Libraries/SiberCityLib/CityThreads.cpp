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
#include "BaseLib/Atomic.h"
#include "CityNumbers.h"
#include "CityThreads.h"


static thread_local int32	giCityThread = 0;


//////////////////////////////////////////////////////////////////////////
//
// Which of a city's threads is asking, for what each has its own of: 0 for
// whoever shares the work out, and for any thread that isn't a city's.
//
//////////////////////////////////////////////////////////////////////////
int32 GetCityThread(void) { return giCityThread; }


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void RunCityThread(void* pvThread)
{
	SCityThread*	psThread;

	psThread = (SCityThread*)pvThread;
	giCityThread = psThread->iThread;
	psThread->pcThreads->Work();
}


//////////////////////////////////////////////////////////////////////////
//
// iThreads counts whoever shares the work out, who does as much of it as
// the rest.  With 1 there are no others.
//
//////////////////////////////////////////////////////////////////////////
void CCityThreads::Init(int32 iThreads)
{
	SCityThread*	psThread;
	size			ui;

	mcMutex.Init();
	mcBegun.Init();
	mcDone.Init();
	masThreads.Init();
	mfShare = NULL;
	mpvData = NULL;
	muiParts = 0;
	muiEach = 0;
	miNext = 0;
	miWork = 0;
	miBusy = 0;
	mbStop = false;

	masThreads.Resize((size)(Greater(1, Lesser(iThreads, CITY_THREADS_MOST)) - 1));	//Once, as they keep pointers into it.
	for (ui = 0; ui < masThreads.NumElements(); ui++)
	{
		psThread = masThreads.Get(ui);
		psThread->pcThreads = this;
		psThread->iThread = (int32)ui + 1;
		psThread->cThread.Init();
		psThread->cThread.Start(RunCityThread, psThread);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCityThreads::Kill(void)
{
	size	ui;

	mcMutex.Lock();
	mbStop = true;
	mcBegun.WakeAll();
	mcMutex.Unlock();
	for (ui = 0; ui < masThreads.NumElements(); ui++)
	{
		masThreads.Get(ui)->cThread.Join();
		masThreads.Get(ui)->cThread.Kill();
	}
	masThreads.Kill();
	mcDone.Kill();
	mcBegun.Kill();
	mcMutex.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Returns when all of it's done.  Work of uiEach parts or fewer, or that's
// shared out in the middle of other work, is all done by whoever asks.
// Threads that wake too late to help aren't waited for.
//
//////////////////////////////////////////////////////////////////////////
void CCityThreads::Share(CityShareFunction fShare, void* pvData, size uiParts, size uiEach)
{
	if ((masThreads.NumElements() == 0) || (uiParts <= uiEach) || (GetCityThread() != 0) || (mfShare != NULL))
	{
		fShare(pvData, 0, uiParts);
		return;
	}

	mcMutex.Lock();
	mfShare = fShare;
	mpvData = pvData;
	muiParts = uiParts;
	muiEach = uiEach;
	miNext = 0;
	miWork++;
	mcBegun.WakeAll();
	mcMutex.Unlock();

	TakeParts();

	mcMutex.Lock();
	while (miBusy > 0)
	{
		mcDone.Wait(&mcMutex);
	}
	mfShare = NULL;
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// What each thread but whoever shares the work out does until Kill.
//
//////////////////////////////////////////////////////////////////////////
void CCityThreads::Work(void)
{
	int32	iWork;

	iWork = 0;
	mcMutex.Lock();
	while (!mbStop)
	{
		if ((mfShare == NULL) || (iWork == miWork))
		{
			mcBegun.Wait(&mcMutex);
			continue;
		}
		iWork = miWork;
		miBusy++;
		mcMutex.Unlock();
		TakeParts();
		mcMutex.Lock();
		miBusy--;
		if (miBusy == 0)
		{
			mcDone.WakeOne();
		}
	}
	mcMutex.Unlock();
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing that it reads but miNext changes while anybody's at it.
//
//////////////////////////////////////////////////////////////////////////
void CCityThreads::TakeParts(void)
{
	size	uiFrom;

	for (;;)
	{
		uiFrom = (size)(AtomicAdd(&miNext, (int32)muiEach) - (int32)muiEach);
		if (uiFrom >= muiParts)
		{
			return;
		}
		mfShare(mpvData, uiFrom, (size)Lesser((int32)(uiFrom + muiEach), (int32)muiParts));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// With whoever shares the work out.
//
//////////////////////////////////////////////////////////////////////////
int32 CCityThreads::NumThreads(void) const { return (int32)masThreads.NumElements() + 1; }


//////////////////////////////////////////////////////////////////////////
//
// Whoever asks does all of it if pcThreads is NULL.
//
//////////////////////////////////////////////////////////////////////////
void ShareAmong(CCityThreads* pcThreads, CityShareFunction fShare, void* pvData, size uiParts, size uiEach)
{
	if (pcThreads == NULL)
	{
		fShare(pvData, 0, uiParts);
		return;
	}
	pcThreads->Share(fShare, pvData, uiParts, uiEach);
}

