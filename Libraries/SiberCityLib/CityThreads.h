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
#ifndef __CITY_THREADS_H__
#define __CITY_THREADS_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ConditionVariable.h"
#include "BaseLib/Mutex.h"
#include "BaseLib/NativeThread.h"


#define CITY_THREADS_MOST	8


//Does some of a piece of work: its parts from uiFrom up to uiEnd.
typedef void (*CityShareFunction)(void* pvData, size uiFrom, size uiEnd);


class CCityThreads;
struct SCityThread
{
	CNativeThread	cThread;
	CCityThreads*	pcThreads;
	int32			iThread;		//From 1, as whoever shares the work out is 0.
};


//Threads that are kept for a city, to share work out among whose parts don't depend on one another: whatever order they're
//done in and however many threads there are, it comes to the same.  They sleep in between.
//They may only read objects, through plain pointers and Ptr's ->, and never copy or let go of a Ptr (ObjectsLock.h).
class CCityThreads
{
protected:
	CMutex							mcMutex;		//Of all of these but miNext.
	CConditionVariable				mcBegun;
	CConditionVariable				mcDone;
	CArrayTemplate<SCityThread>		masThreads;
	CityShareFunction				mfShare;		//What's being done, or NULL.
	void*							mpvData;
	size							muiParts;
	size							muiEach;		//Parts that are taken at a time.
	int32							miNext;			//The first that nobody has taken.
	int32							miWork;			//How many pieces of work there have been.
	int32							miBusy;			//Threads that are at it.
	bool							mbStop;

public:
	void			Init(int32 iThreads);
	void			Kill(void);

	void			Share(CityShareFunction fShare, void* pvData, size uiParts, size uiEach);
	int32			NumThreads(void) const;

	void			Work(void);

protected:
	void			TakeParts(void);
};


int32	GetCityThread(void);
void	ShareAmong(CCityThreads* pcThreads, CityShareFunction fShare, void* pvData, size uiParts, size uiEach);


#endif // __CITY_THREADS_H__

