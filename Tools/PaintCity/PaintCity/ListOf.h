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
#ifndef __LIST_OF_H__
#define __LIST_OF_H__
#include <new>
#include <stdlib.h>
#include <utility>
#include "BaseLib/PrimitiveTypes.h"


//A list that's copied, handed back and forgotten as a number is, of anything that can be too: lists, sets of points and pictures.
template<class M>
class CListOf
{
protected:
	M*		mpt;
	size	muiNum;
	size	muiRoom;

public:
				CListOf() : mpt(NULL), muiNum(0), muiRoom(0) {}
				CListOf(const CListOf& cList) : mpt(NULL), muiNum(0), muiRoom(0) { AddAll(cList); }
				CListOf(CListOf&& cList) : mpt(cList.mpt), muiNum(cList.muiNum), muiRoom(cList.muiRoom) { cList.Forget(); }
				~CListOf() { Empty(); free(mpt); }
	CListOf&	operator=(const CListOf& cList);
	CListOf&	operator=(CListOf&& cList);

	void		Add(const M& t);
	void		AddAll(const CListOf& cList);
	void		Reserve(size uiRoom);
	void		Empty(void);
	void		RemoveTail(void) { muiNum--; mpt[muiNum].~M(); }

	size		Num(void) const { return muiNum; }
	bool		IsEmpty(void) const { return muiNum == 0; }
	M&			operator[](size ui) { return mpt[ui]; }
	const M&	operator[](size ui) const { return mpt[ui]; }
	M&			Tail(void) { return mpt[muiNum - 1]; }
	bool		Has(const M& t) const;
	CListOf		Slice(size uiFrom, size uiTo) const;			//Up to but not uiTo.

	M*			begin(void) { return mpt; }
	M*			end(void) { return mpt + muiNum; }
	const M*	begin(void) const { return mpt; }
	const M*	end(void) const { return mpt + muiNum; }

	template<class F> void	Sort(F fIsBefore);					//Those that neither's before the other of stay in the order they were in.

protected:
	void		Forget(void) { mpt = NULL; muiNum = 0; muiRoom = 0; }
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
CListOf<M>& CListOf<M>::operator=(const CListOf& cList)
{
	if (this != &cList)
	{
		Empty();
		AddAll(cList);
	}
	return *this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
CListOf<M>& CListOf<M>::operator=(CListOf&& cList)
{
	if (this != &cList)
	{
		Empty();
		free(mpt);
		mpt = cList.mpt;
		muiNum = cList.muiNum;
		muiRoom = cList.muiRoom;
		cList.Forget();
	}
	return *this;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CListOf<M>::Reserve(size uiRoom)
{
	M*		pt;
	size	ui;

	if (uiRoom <= muiRoom)
	{
		return;
	}
	pt = (M*)malloc(uiRoom * sizeof(M));
	for (ui = 0; ui < muiNum; ui++)
	{
		new(&pt[ui]) M(std::move(mpt[ui]));
		mpt[ui].~M();
	}
	free(mpt);
	mpt = pt;
	muiRoom = uiRoom;
}


//////////////////////////////////////////////////////////////////////////
//
// One that's in the list already may be given.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CListOf<M>::Add(const M& t)
{
	if (muiNum == muiRoom)
	{
		M	tKept(t);

		Reserve((muiRoom == 0) ? 8 : muiRoom * 2);
		new(&mpt[muiNum]) M(std::move(tKept));
	}
	else
	{
		new(&mpt[muiNum]) M(t);
	}
	muiNum++;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CListOf<M>::AddAll(const CListOf& cList)
{
	size	uiNum;
	size	ui;

	uiNum = cList.muiNum;
	Reserve(muiNum + uiNum);
	for (ui = 0; ui < uiNum; ui++)
	{
		Add(cList.mpt[ui]);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
void CListOf<M>::Empty(void)
{
	while (muiNum != 0)
	{
		RemoveTail();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
bool CListOf<M>::Has(const M& t) const
{
	size	ui;

	for (ui = 0; ui < muiNum; ui++)
	{
		if (mpt[ui] == t)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
CListOf<M> CListOf<M>::Slice(size uiFrom, size uiTo) const
{
	CListOf	cSlice;
	size	ui;

	for (ui = uiFrom; (ui < uiTo) && (ui < muiNum); ui++)
	{
		cSlice.Add(mpt[ui]);
	}
	return cSlice;
}


//////////////////////////////////////////////////////////////////////////
//
// Halves, each sorted, put together.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
template<class F>
void CListOf<M>::Sort(F fIsBefore)
{
	CListOf	cFirst;
	CListOf	cSecond;
	size	uiFirst;
	size	uiSecond;
	size	ui;

	if (muiNum < 2)
	{
		return;
	}
	cFirst = Slice(0, muiNum / 2);
	cSecond = Slice(muiNum / 2, muiNum);
	cFirst.Sort(fIsBefore);
	cSecond.Sort(fIsBefore);
	uiFirst = 0;
	uiSecond = 0;
	for (ui = 0; ui < muiNum; ui++)
	{
		if ((uiSecond == cSecond.Num()) || ((uiFirst < cFirst.Num()) && !fIsBefore(cSecond[uiSecond], cFirst[uiFirst])))
		{
			mpt[ui] = cFirst[uiFirst];
			uiFirst++;
		}
		else
		{
			mpt[ui] = cSecond[uiSecond];
			uiSecond++;
		}
	}
}


#endif // __LIST_OF_H__

