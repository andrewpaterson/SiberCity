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
#ifndef __SAVED_CITY_RECORD_H__
#define __SAVED_CITY_RECORD_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/IndexedGeneral.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "CitySimulation.h"
#include "SavedView.h"


#define SAVED_OBJECTS_MOST	64		//More than a simulation has.


class CCodabase;


//What one object of the saved city was as it was written.  A Codabase has no check of its own of what's in its records.
struct SSavedSum
{
	OIndex	oi;
	uint64	uiLength;
	uint64	uiHash;
};

DATA_OF_FIXED_WIDTH(SSavedSum, 24);


//What the root holds of the city that's saved (CSavedCity).
class CSavedCityRecord : public CObject
{
CONSTRUCTABLE(CSavedCityRecord);
DESTRUCTABLE(CSavedCityRecord);
protected:
	Ptr<CCitySimulation>		mpSimulation;
	CArrayTemplate<SSavedSum>	masSums;		//Of it and all that it has, itself first.
	SSavedView					msView;
	uint64						muiHash;		//Of those two.

public:
	void					Init(void);
	void					Class(void) override;
	void					Free(void) override;

	bool					Save(CObjectWriter* pcFile) override;
	bool					Load(CObjectReader* pcFile) override;

	void					SetSimulation(Ptr<CCitySimulation> pSimulation);
	Ptr<CCitySimulation>	GetSimulation(void);

	void					SetView(const SSavedView* psView);		//Before the sums are set.
	const SSavedView*		GetView(void) const;

	bool					SetSums(CCodabase* pcDatabase, CArrayOIndex* paoiObjects);
	bool					IsWhole(CCodabase* pcDatabase);
	size					NumSums(void) const;
	SSavedSum*				GetSum(size uiObject);

protected:
	uint64					FindHash(void);
	bool					FindSum(CCodabase* pcDatabase, OIndex oi, SSavedSum* psDest);
};


#endif // __SAVED_CITY_RECORD_H__

