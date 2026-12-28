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
#ifndef __PIXEL_MAP_H__
#define __PIXEL_MAP_H__
#include <string.h>
#include "ListOf.h"
#include "PointSet.h"


#define LEAST_PIXEL_TABLE	16


template<class V>
struct SPixelOf
{
	int32	x;
	int32	y;
	bool	bThere;		//Not if it was removed.
	V		t;

	SPoint	At(void) const { return {x, y}; }
};


//A picture with nothing in it but the pixels it has, whichever places they're at, and something known of each.  They're gone over in the
//order that they were first put in, which is what's taken when two are as good as each other goes by.  It's copied freely, as a number is.
template<class V>
class CPixelMap
{
public:
	typedef SPixelOf<V>		SPixel;

protected:
	CListOf<SPixel>		mcPixels;
	CListOf<int32>		mciTable;		//Where each is in mcPixels, and 1 more, or 0 for nothing.  Its size is a power of two.
	size				muiNum;

public:
	template<class P>
	class CIterator
	{
	protected:
		P*	mps;
		P*	mpsEnd;

	public:
				CIterator(P* ps, P* psEnd) : mps(ps), mpsEnd(psEnd) { Skip(); }
		P&		operator*(void) const { return *mps; }
		void	operator++(void) { mps++; Skip(); }
		bool	operator!=(const CIterator& cOther) const { return mps != cOther.mps; }

	protected:
		void	Skip(void) { while ((mps != mpsEnd) && !mps->bThere) { mps++; } }
	};

					CPixelMap() : muiNum(0) {}

	void			Set(int32 x, int32 y, const V& t);
	void			Set(const SPoint& s, const V& t) { Set(s.x, s.y, t); }
	void			SetAll(const CPixelMap& cMap);
	bool			Remove(int32 x, int32 y);							//False if there was nothing there.
	bool			Remove(const SPoint& s) { return Remove(s.x, s.y); }
	template<class F> void	RemoveIf(F fIsGone);						//Each that fIsGone(const SPixel&) says, as things were before any was.

	V*				Get(int32 x, int32 y);								//NULL if there's nothing there.
	const V*		Get(int32 x, int32 y) const { return const_cast<CPixelMap*>(this)->Get(x, y); }
	V*				Get(const SPoint& s) { return Get(s.x, s.y); }
	const V*		Get(const SPoint& s) const { return Get(s.x, s.y); }
	bool			Has(int32 x, int32 y) const { return Get(x, y) != NULL; }
	bool			Has(const SPoint& s) const { return Get(s.x, s.y) != NULL; }
	size			Num(void) const { return muiNum; }
	bool			IsEmpty(void) const { return muiNum == 0; }

	CPointSet		GetPoints(void) const;
	CPixelMap		Move(int32 x, int32 y) const;
	CPixelMap		InRows(int32 iWide, int32 iHigh) const;				//As it is once it's been to a file that size and back.

	int32			GetLeft(void) const;								//Of the furthest of them each way.  There has to be one.
	int32			GetRight(void) const;
	int32			GetTop(void) const;
	int32			GetLow(void) const;

	CIterator<SPixel>		begin(void) { return CIterator<SPixel>(mcPixels.begin(), mcPixels.end()); }
	CIterator<SPixel>		end(void) { return CIterator<SPixel>(mcPixels.end(), mcPixels.end()); }
	CIterator<const SPixel>	begin(void) const { return CIterator<const SPixel>(mcPixels.begin(), mcPixels.end()); }
	CIterator<const SPixel>	end(void) const { return CIterator<const SPixel>(mcPixels.end(), mcPixels.end()); }

protected:
	size			Hash(int32 x, int32 y) const;
	SPixel*			Find(int32 x, int32 y);
	void			Enter(size uiPixel);
	void			GrowTable(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
size CPixelMap<V>::Hash(int32 x, int32 y) const
{
	uint32	uiHash;

	uiHash = ((uint32)y * 0x9e3779b1u) ^ ((uint32)x * 0x85ebca77u);
	uiHash ^= uiHash >> 15;
	return uiHash & (mciTable.Num() - 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
typename CPixelMap<V>::SPixel* CPixelMap<V>::Find(int32 x, int32 y)
{
	SPixel*	psPixel;
	size	ui;

	if (muiNum == 0)
	{
		return NULL;
	}
	for (ui = Hash(x, y); mciTable[ui] != 0; ui = (ui + 1) & (mciTable.Num() - 1))
	{
		psPixel = &mcPixels[mciTable[ui] - 1];
		if (psPixel->bThere && (psPixel->x == x) && (psPixel->y == y))
		{
			return psPixel;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
void CPixelMap<V>::Enter(size uiPixel)
{
	size	ui;

	ui = Hash(mcPixels[uiPixel].x, mcPixels[uiPixel].y);
	while (mciTable[ui] != 0)
	{
		ui = (ui + 1) & (mciTable.Num() - 1);
	}
	mciTable[ui] = (int32)uiPixel + 1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
void CPixelMap<V>::GrowTable(void)
{
	size	uiRoom;
	size	ui;

	uiRoom = LEAST_PIXEL_TABLE;
	while (uiRoom < mcPixels.Num() * 3)
	{
		uiRoom *= 2;
	}
	mciTable.Empty();
	mciTable.Reserve(uiRoom);
	for (ui = 0; ui < uiRoom; ui++)
	{
		mciTable.Add(0);
	}
	for (ui = 0; ui < mcPixels.Num(); ui++)
	{
		if (mcPixels[ui].bThere)
		{
			Enter(ui);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What's put where something was takes its turn; what was removed first has lost its own.
//
//////////////////////////////////////////////////////////////////////////
template<class V>
void CPixelMap<V>::Set(int32 x, int32 y, const V& t)
{
	SPixel*	psPixel;

	psPixel = Find(x, y);
	if (psPixel != NULL)
	{
		psPixel->t = t;
		return;
	}
	mcPixels.Add({x, y, true, t});
	muiNum++;
	if (mcPixels.Num() * 2 > mciTable.Num())
	{
		GrowTable();
	}
	else
	{
		Enter(mcPixels.Num() - 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
void CPixelMap<V>::SetAll(const CPixelMap& cMap)
{
	for (const SPixel& s : cMap)
	{
		Set(s.x, s.y, s.t);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
bool CPixelMap<V>::Remove(int32 x, int32 y)
{
	SPixel*	psPixel;

	psPixel = Find(x, y);
	if (psPixel == NULL)
	{
		return false;
	}
	psPixel->bThere = false;
	muiNum--;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
template<class F>
void CPixelMap<V>::RemoveIf(F fIsGone)
{
	CListOf<SPoint>	cGone;

	for (const SPixel& s : *this)
	{
		if (fIsGone(s))
		{
			cGone.Add(s.At());
		}
	}
	for (const SPoint& s : cGone)
	{
		Remove(s);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
V* CPixelMap<V>::Get(int32 x, int32 y)
{
	SPixel*	psPixel;

	psPixel = Find(x, y);
	return (psPixel == NULL) ? NULL : &psPixel->t;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
CPointSet CPixelMap<V>::GetPoints(void) const
{
	CPointSet	cPoints;

	cPoints.Reserve(muiNum);
	for (const SPixel& s : *this)
	{
		cPoints.Add(s.At());
	}
	return cPoints;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
CPixelMap<V> CPixelMap<V>::Move(int32 x, int32 y) const
{
	CPixelMap	cMoved;

	for (const SPixel& s : *this)
	{
		cMoved.Set(s.x + x, s.y + y, s.t);
	}
	return cMoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
CPixelMap<V> CPixelMap<V>::InRows(int32 iWide, int32 iHigh) const
{
	CPixelMap	cRows;
	const V*	pt;
	int32		x;
	int32		y;

	for (y = 0; y < iHigh; y++)
	{
		for (x = 0; x < iWide; x++)
		{
			pt = Get(x, y);
			if (pt != NULL)
			{
				cRows.Set(x, y, *pt);
			}
		}
	}
	return cRows;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
int32 CPixelMap<V>::GetLeft(void) const
{
	int32	i;

	i = 0x7fffffff;
	for (const SPixel& s : *this)
	{
		i = (s.x < i) ? s.x : i;
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
int32 CPixelMap<V>::GetRight(void) const
{
	int32	i;

	i = -0x7fffffff;
	for (const SPixel& s : *this)
	{
		i = (s.x > i) ? s.x : i;
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
int32 CPixelMap<V>::GetTop(void) const
{
	int32	i;

	i = 0x7fffffff;
	for (const SPixel& s : *this)
	{
		i = (s.y < i) ? s.y : i;
	}
	return i;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class V>
int32 CPixelMap<V>::GetLow(void) const
{
	int32	i;

	i = -0x7fffffff;
	for (const SPixel& s : *this)
	{
		i = (s.y > i) ? s.y : i;
	}
	return i;
}


#endif // __PIXEL_MAP_H__

