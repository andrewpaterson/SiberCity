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
#ifndef __PYTHON_MATH_H__
#define __PYTHON_MATH_H__
#include "BaseLib/Float64Vec3.h"
#include "BaseLib/MersenneTwister.h"


//The sums that Python does in its own way, to the last bit: the pictures were made with them, and a prop's file is named after
//its cells, so one that comes out a cell different isn't found.
float64	PyMod(float64 f, float64 fBy);		//As its % is: the sign of what it's divided by.
int32	PyRemainder(int32 i, int32 iBy);			//The same of whole numbers: never below 0 if iBy isn't.
int32	PyFloor(int32 i, int32 iBy);				//Its i // iBy: down to a whole number, below 0 too.
float64	PySquare(float64 f);				//Its f ** 2, which isn't always f * f.
float64	PyHypot(float64 x, float64 y);
float64	PyDist(const SFloat64Vec3& a, const SFloat64Vec3& b);
float64	PyRadians(float64 fDegrees);
float64	PyLesser(float64 f1, float64 f2);	//Lesser and Greater are for whole numbers.
float64	PyGreater(float64 f1, float64 f2);
int32	PyRound(float64 f);					//A half goes to the even number.


//Its sum() of numbers that aren't whole: what's lost of each is kept, and added at the end (Python 3.12).
struct SPySum
{
	float64	fSum;
	float64	fLost;

	void	Init(void);

	void	Add(float64 f);
	float64	Get(void) const;
};


//The numbers that random.Random gives for a seed, a whole number or text, one for one.
class CPythonRandom
{
protected:
	CMersenneTwister	mcTwister;

public:
	void	Init(uint32 uiSeed);
	void	Init(const char* szSeed);
	void	Kill(void);

	float64	Random(void);
	float64	Uniform(float64 fFrom, float64 fTo);
	int32	Below(int32 iMost);						//randrange(iMost), and which one choice takes of so many.
	int32	Range(int32 iFrom, int32 iTo);			//randrange(iFrom, iTo).
};


#endif // __PYTHON_MATH_H__
