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
#ifndef __PAINT_H__
#define __PAINT_H__
#include <new>
#include <stdlib.h>
#include "BaseLib/Float64Vec3.h"


//What a point of a model is painted, or that it's open there and what's behind it is seen.
struct SPaint
{
	int32	r;
	int32	g;
	int32	b;
	bool	bOpen;
};


SPaint	Rgb(int32 r, int32 g, int32 b);
SPaint	Open(void);
SPaint	Times(const SPaint& sPaint, float64 f);						//Lighter or darker.
SPaint	Else(const SPaint& sPaint, const SPaint& sElse);			//The second where the first is open.
SPaint	Blend(const SPaint& sFrom, const SPaint& sTo, float64 f);	//f of the way from one to the other.
bool	IsSame(const SPaint& a, const SPaint& b);					//In colour, whether they're open or not.


//How a solid's painted by place: p is where on it, and n is the way it faces there.
class CPaintFunction
{
public:
	int32	miHolders;

			CPaintFunction() : miHolders(0) {}
	virtual	~CPaintFunction() {}
	virtual SPaint	Get(const SFloat64Vec3& p, const SFloat64Vec3& n) = 0;
};


template<class F>
class CPaintFunctionOf : public CPaintFunction
{
protected:
	F	mtFunction;

public:
			CPaintFunctionOf(const F& tFunction) : mtFunction(tFunction) {}
	SPaint	Get(const SFloat64Vec3& p, const SFloat64Vec3& n) override { return mtFunction(p, n); }
};


//One colour, or a function of the place: a lambda taking (const SFloat64Vec3& p, const SFloat64Vec3& n).  It's copied freely, as
//one function paints several solids, but only on one thread; any number may call Get at once.
class CPaint
{
protected:
	SPaint			msColour;
	CPaintFunction*	mpcFunction;

public:
			CPaint();
			CPaint(const SPaint& sColour);
			CPaint(const CPaint& cPaint);
			template<class F>
			CPaint(F tFunction);
			~CPaint();
	CPaint&	operator = (const CPaint& cPaint);

	SPaint	Get(const SFloat64Vec3& p, const SFloat64Vec3& n) const;
	bool	IsSet(void) const;		//Whether it's anything but open everywhere.

protected:
	void	Hold(CPaintFunction* pcFunction);
	void	Release(void);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class F>
CPaint::CPaint(F tFunction)
{
	msColour = Open();
	Hold(new(malloc(sizeof(CPaintFunctionOf<F>))) CPaintFunctionOf<F>(tFunction));
}


//What's on a flat face by how far along it and up it: a lambda taking (float64 u, float64 v), or one colour.
class CTexture
{
protected:
	CPaint	mcPaint;

public:
			CTexture(const SPaint& sColour) : mcPaint(sColour) {}
			template<class F>
			CTexture(F tFunction) : mcPaint([tFunction](const SFloat64Vec3& p, const SFloat64Vec3& n) { return tFunction(p.x, p.y); }) {}

	SPaint	Get(float64 u, float64 v) const { return mcPaint.Get(SFloat64Vec3(u, v, 0), SFloat64Vec3(0, 0, 0)); }
};


#endif // __PAINT_H__
