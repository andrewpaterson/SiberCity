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
#ifndef __POINT_SET_H__
#define __POINT_SET_H__
#include "BaseLib/ArrayTemplate.h"


struct SPoint
{
	int32	x;
	int32	y;

	bool	operator==(const SPoint& s) const { return (x == s.x) && (y == s.y); }
	SPoint	operator+(const SPoint& s) const { return {x + s.x, y + s.y}; }
	SPoint	operator-(const SPoint& s) const { return {x - s.x, y - s.y}; }
};


enum EPointSlot
{
	PS_Empty,
	PS_Removed,
	PS_Used,
};


//A place in a CPointSet's table.
struct SPointSlot
{
	uint64	uiHash;
	SPoint	sPoint;
	uint8	uiState;		//EPointSlot.
};


//Points, each once.  They come out in the order that Python's set has them in, as which of two pieces of a picture that are as big as
//each other is kept goes by it, and the pictures were first made that way.  It's copied freely, as a number is.
class CPointSet
{
protected:
	CArrayTemplate<SPointSlot>	masSlots;
	size						muiFilled;		//Used or removed.
	size						muiUsed;
	size						muiFinger;		//Where TakeOne looks next.

public:
	//Goes over what's in the set, which mustn't be changed meanwhile.
	class CIterator
	{
	protected:
		SPointSlot*	mpsSlot;
		SPointSlot*	mpsEnd;

	public:
				CIterator(SPointSlot* psSlot, SPointSlot* psEnd) : mpsSlot(psSlot), mpsEnd(psEnd) { Skip(); }
		SPoint	operator*(void) const { return mpsSlot->sPoint; }
		void	operator++(void) { mpsSlot++; Skip(); }
		bool	operator!=(const CIterator& cOther) const { return mpsSlot != cOther.mpsSlot; }

	protected:
		void	Skip(void) { while ((mpsSlot != mpsEnd) && (mpsSlot->uiState != PS_Used)) { mpsSlot++; } }
	};

				CPointSet();
				CPointSet(const CPointSet& cSet);
				~CPointSet();
	CPointSet&	operator=(const CPointSet& cSet);

	void		Add(const SPoint& sPoint);
	void		Add(int32 x, int32 y);
	void		AddAll(const CPointSet& cSet);			//To an empty one it's what Python's set(...) of that has, which may be in another order.
	void		Reserve(size uiMore);					//Room for that many more, as Python makes before it adds all of a dictionary.
	bool		Remove(const SPoint& sPoint);			//False if it wasn't in.
	void		RemoveAll(const CPointSet& cSet);
	SPoint		TakeOne(void);							//And removes it.  There has to be one.

	bool		Has(const SPoint& sPoint) const;
	bool		Has(int32 x, int32 y) const;
	size		Num(void) const;
	bool		IsEmpty(void) const;

	CPointSet	Both(const CPointSet& cSet) const;		//What's in this and in that.
	CPointSet	Without(const CPointSet& cSet) const;	//What's in this and not in that.
	CPointSet	Either(const CPointSet& cSet) const;	//What's in this or in that.
	size		NumBoth(const CPointSet& cSet) const;

	CIterator	begin(void) const;
	CIterator	end(void) const;

protected:
	void		Start(size uiSlots);
	void		Duplicate(const CPointSet& cSet);
	void		Resize(size uiLeast);
	void		AddClean(uint64 uiHash, const SPoint& sPoint);
	SPointSlot*	Find(const SPoint& sPoint) const;
};


//Puts whole numbers in the order that Python's set has them in when they're added in the order they're in.  None's below 0 or there twice.
void	OrderAsSet(CArrayTemplate<int32>* paiNumbers);


#endif // __POINT_SET_H__

