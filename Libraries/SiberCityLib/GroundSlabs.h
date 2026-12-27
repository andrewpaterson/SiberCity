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
#ifndef __GROUND_SLABS_H__
#define __GROUND_SLABS_H__
#include "Facades.h"


#define SLAB_CELLS		3		//How many game cells a slab is each way.
#define SLAB_PARTS		(SLAB_CELLS * SLAB_CELLS)
#define SLAB_WIDTH		(GROUND_WIDTH * SLAB_CELLS)
#define SLAB_HEIGHT		(GROUND_HEIGHT * SLAB_CELLS)
#define SLAB_NONE		SIZE_MAX


//A way that ground of a kind is painted, and how often it's laid.
struct SGroundSlab
{
	uint16			uiKind;
	const char*		szName;		//Its file in the folder Grounds.
	int32			iWeight;	//Of 100: each kind's add up to that.
};


//One game cell of a slab.
struct SSlabPart
{
	ARGB32		asPixels[GROUND_WIDTH * GROUND_HEIGHT];
};


//Ground and roofs painted over 3 by 3 game cells at once, several ways for a kind, so that a road isn't one tile repeated.  Which a
//game cell shows is by its place alone: the city's patterns say only what kind the ground is, and need be no more of them.
//
//A kind that not every one of its slabs is painted for has none, and is one tile as CFacades has it.
class CGroundSlabs
{
protected:
	CArrayTemplate<SSlabPart>	masParts;		//SLAB_PARTS for each of gasGroundSlabs and as many of it mirrored, or none for any.

public:
	void			Init(const char* szDirectory);
	void			Kill(void);

	bool			HasSlabs(uint16 uiKind);
	bool			IsRoof(uint16 uiKind);
	size			Find(uint16 uiKind, int32 x, int32 y);
	const ARGB32*	Get(size uiPart);
	size			NumParts(void) const;

protected:
	bool			Load(const char* szDirectory, const char* szName);
};


size	NumGroundSlabs(void);


extern const SGroundSlab	gasGroundSlabs[];


#endif // __GROUND_SLABS_H__

