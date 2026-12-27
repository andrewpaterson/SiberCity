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
#ifndef __MODELS_H__
#define __MODELS_H__
#include "Model.h"


//Every prop that's made of solids, in the order the city numbers them.
class CModels
{
protected:
	CArrayTemplatePtr<CModel>	mapcModels;

public:
	void		Init(void);
	void		Kill(void);

	CModel*		Add(const char* szName, int32 iWide = 1, int32 iDeep = 1, int32 iSides = MODEL_TURNS);

	size		NumModels(void) const;
	CModel*		Get(size ui);
	CModel*		Get(const char* szName);		//NULL if none is called that.
};


void	AddRoofModels(CModels* pcModels);
void	AddTurningModels(CModels* pcModels, int32 iTurns);


#endif // __MODELS_H__
