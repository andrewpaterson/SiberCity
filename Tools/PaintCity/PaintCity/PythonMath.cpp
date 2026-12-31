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
#include <math.h>
#include <string.h>
#include "BaseLib/Numbers.h"
#include "BaseLib/Sha512.h"
#include "BaseLib/StringHelper.h"
#include "PythonMath.h"


#define PYTHON_SEED_LETTERS		128		//The longest text a seed can be.
#define PYTHON_PI				3.141592653589793238462643383279502884197


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 PyMod(float64 f, float64 fBy)
{
	float64	fLeft;

	fLeft = fmod(f, fBy);
	if (fLeft == 0.0)
	{
		return copysign(0.0, fBy);
	}
	if ((fBy < 0.0) != (fLeft < 0.0))
	{
		fLeft += fBy;
	}
	return fLeft;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 PyRemainder(int32 i, int32 iBy)
{
	int32	iLeft;

	iLeft = i % iBy;
	return ((iLeft != 0) && ((iLeft < 0) != (iBy < 0))) ? iLeft + iBy : iLeft;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 PyFloor(int32 i, int32 iBy)
{
	return (i - PyRemainder(i, iBy)) / iBy;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 PySquare(float64 f)
{
	return pow(f, 2.0);
}


//////////////////////////////////////////////////////////////////////////
//
// Python 3.9's: each divided by the greatest, and what's lost of their sum added at the end.
//
//////////////////////////////////////////////////////////////////////////
static float64 PyNorm(const float64* af, int32 iNum)
{
	float64	fMost;
	float64	fSum;
	float64	fLost;
	float64	fOld;
	float64	f;
	int32	i;

	fMost = 0.0;
	for (i = 0; i < iNum; i++)
	{
		if (fabs(af[i]) > fMost)
		{
			fMost = fabs(af[i]);
		}
	}
	if (fMost == 0.0)
	{
		return 0.0;
	}

	fSum = 1.0;
	fLost = 0.0;
	for (i = 0; i < iNum; i++)
	{
		f = fabs(af[i]) / fMost;
		f = f * f;
		fOld = fSum;
		fSum += f;
		fLost += (fOld - fSum) + f;
	}
	return fMost * sqrt(fSum - 1.0 + fLost);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 PyHypot(float64 x, float64 y)
{
	float64	af[2];

	af[0] = x;
	af[1] = y;
	return PyNorm(af, 2);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 PyDist(const SFloat64Vec3& a, const SFloat64Vec3& b)
{
	float64	af[3];

	af[0] = a.x - b.x;
	af[1] = a.y - b.y;
	af[2] = a.z - b.z;
	return PyNorm(af, 3);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 PyRadians(float64 fDegrees)
{
	return fDegrees * (PYTHON_PI / 180.0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 PyLesser(float64 f1, float64 f2)
{
	return (f2 < f1) ? f2 : f1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 PyGreater(float64 f1, float64 f2)
{
	return (f2 > f1) ? f2 : f1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 PyRound(float64 f)
{
	float64	fRounded;

	fRounded = round(f);
	if (fabs(f - fRounded) == 0.5)
	{
		fRounded = 2.0 * round(f / 2.0);
	}
	return (int32)fRounded;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SPySum::Init(void)
{
	fSum = 0.0;
	fLost = 0.0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SPySum::Add(float64 f)
{
	float64	fNew;

	fNew = fSum + f;
	fLost += (fabs(fSum) >= fabs(f)) ? (fSum - fNew) + f : (f - fNew) + fSum;
	fSum = fNew;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 SPySum::Get(void) const
{
	return fSum + fLost;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPythonRandom::Init(uint32 uiSeed)
{
	mcTwister.Init(&uiSeed, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// The text and its SHA-512 after it are one long number, its first letter the highest, and the generator's words are that number's
// from the lowest.
//
//////////////////////////////////////////////////////////////////////////
void CPythonRandom::Init(const char* szSeed)
{
	uint8	auiBytes[PYTHON_SEED_LETTERS + SHA_512_DIGEST_SIZE];
	uint32	auiWords[(PYTHON_SEED_LETTERS + SHA_512_DIGEST_SIZE) / 4];
	size	uiLength;
	size	uiWords;
	size	ui;

	uiLength = StrLen(szSeed);
	if (uiLength > PYTHON_SEED_LETTERS)
	{
		uiLength = PYTHON_SEED_LETTERS;
	}
	memcpy(auiBytes, szSeed, uiLength);
	Sha512(szSeed, uiLength, &auiBytes[uiLength]);
	uiLength += SHA_512_DIGEST_SIZE;

	memset(auiWords, 0, sizeof(auiWords));
	for (ui = 0; ui < uiLength; ui++)
	{
		auiWords[ui / 4] |= (uint32)auiBytes[uiLength - 1 - ui] << ((ui % 4) * 8);
	}
	uiWords = (uiLength + 3) / 4;
	while ((uiWords > 1) && (auiWords[uiWords - 1] == 0))
	{
		uiWords--;
	}
	mcTwister.Init(auiWords, uiWords);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPythonRandom::Kill(void)
{
	mcTwister.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CPythonRandom::Random(void)
{
	return mcTwister.NextUnit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
float64 CPythonRandom::Uniform(float64 fFrom, float64 fTo)
{
	return fFrom + (fTo - fFrom) * mcTwister.NextUnit();
}


//////////////////////////////////////////////////////////////////////////
//
// As few bits as hold iMost, again until they're below it.
//
//////////////////////////////////////////////////////////////////////////
int32 CPythonRandom::Below(int32 iMost)
{
	uint16	uiBits;
	int32	iValue;

	if (iMost <= 0)
	{
		return 0;
	}
	uiBits = 0;
	while ((iMost >> uiBits) != 0)
	{
		uiBits++;
	}
	do
	{
		iValue = (int32)mcTwister.NextBits(uiBits);
	}
	while (iValue >= iMost);
	return iValue;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
int32 CPythonRandom::Range(int32 iFrom, int32 iTo)
{
	return iFrom + Below(iTo - iFrom);
}
