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
#ifndef __PROP_ORDER_H__
#define __PROP_ORDER_H__
#include "CityFormat.h"
#include "Guide.h"
#include "Props.h"


//How near what's seen of one prop in one turn is.
struct SPropDepths
{
	uint16			uiProp;
	uint8			uiTurn;
	SInt32Vec2		sCorner;	//As SPropPicture's.
	CDepthPicture	cDepths;
};


//Which of the props on one level of a game cell are drawn first, so that nothing's drawn over what's nearer than it is.
//
//If a side of one's box is past all of the other's then the boxes say.  Two that are in one another's boxes, as the pot of a
//plant and the end of a radiator are, go by what's seen of each where one's in front of the other: the guides' depths and not
//the painted pictures', so that a city is the same whichever of those there are.
class CPropOrder
{
protected:
	CPropTable*					mpcProps;
	CArrayTemplate<SPropDepths>	masDepths;		//Those that have been wanted.

public:
	void	Init(CPropTable* pcProps);
	void	Kill(void);

	bool	IsBehind(const SCityProp* psProp, const SCityProp* psOther);
	void	Sort(SCityProp* pasProps, size uiProps);

protected:
	bool	IsBoxBehind(const SCityProp* psProp, const SCityProp* psOther);
	size	FindDepths(uint16 uiProp, uint8 uiTurn);
	int32	CountNearer(const SCityProp* psProp, const SCityProp* psOther);
};


SInt32Vec3	GetPropFine(const SCityProp* psProp);
uint8		GetPropTurn(const SCityProp* psProp);


#endif // __PROP_ORDER_H__

