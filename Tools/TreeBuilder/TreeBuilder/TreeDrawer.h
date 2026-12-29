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
#ifndef __TREE_DRAWER_H__
#define __TREE_DRAWER_H__
#include "BaseLib/ConditionVariable.h"
#include "BaseLib/Mutex.h"
#include "BaseLib/NativeThread.h"
#include "BaseLib/ThreadRole.h"
#include "TreePicture.h"


THREAD_NAME(TreeDrawer);	//CTreeDrawer's.


//What there is to say about a picture that's been drawn.
struct STreeDrawn
{
	int32	iRays;		//To a pixel so far.
	int32	iFaces;
	float32	fHigh;		//In fine cells, as it's drawn.
	float32	fWide;
	bool	bCoarse;	//It's of a coarse tree, and the whole one's still to come.
};


//Draws trees on a thread of its own, for a window that goes on while it does.
//
//The last picture asked for is the only one that matters.  It's drawn a few rays at a time, and each time there's more of it whoever asked can take
//what there is.  If its tree isn't the one that the last picture had, a coarse one's drawn first.  A newer picture stops the one that's being
//drawn, unless that's a coarse tree that hasn't taken long: as a setting's dragged there's always something new to see.
//
//The trees are in an object system of the thread's own (ObjectsWorkerInit), so the objects' locking has to be on from before Start until after Stop.
class CTreeDrawer
{
protected:
	THREAD_ROLE(TreeDrawer);
	CNativeThread		mcThread;
	CMutex				mcMutex;	//Over everything down to msDrawn.
	CConditionVariable	mcWake;
	STreePicture		msAsked;
	bool				mbAsked;	//msAsked hasn't been begun.
	bool				mbDrawing;
	bool				mbEnd;
	int64				miCoarse;	//When the coarse tree that's being drawn was begun, or -1.
	CColourPicture		mcDrawn;	//As much of it as there is,
	bool				mbDrawn;	//which hasn't been taken yet,
	STreeDrawn			msDrawn;	//and what it is.
	int32				miStop;		//Not 0 to stop what's being drawn.  Read by all of the threads that draw it.
	CTreeTracer			mcTracer;	//These are the thread's.
	STreeOwnSize		msOwn;
	STreeSize			msSize;		//Of the tree that's being drawn.
	CColourPicture		mcDrawing;

public:
	void	Init(void);
	void	Kill(void);

	bool	Start(void);
	void	Stop(void);

	void	Ask(STreePicture* psPicture);
	bool	IsBusy(void);
	bool	TakeDrawn(CColourPicture* pcDest, STreeDrawn* psDrawn);		//False if there's nothing more than the last time.

	void	Run(void);	//The thread's.

protected:
	bool	TakeAsked(STreePicture* psPicture);
	void	Draw(STreePicture* psPicture, Ptr<CGrownTree>& pGrown);
	bool	DrawGrown(STreePicture* psPicture, Ptr<CGrownTree> pGrown);
	void	GiveDrawn(CGrownTree* pcGrown);
	void	SetCoarse(bool bCoarse);
};


#endif // __TREE_DRAWER_H__
