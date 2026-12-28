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
#ifndef __DRAWN_MODELS_H__
#define __DRAWN_MODELS_H__
#include "Models.h"


//A prop's fine cells, and how it's seen in all its turns.
struct SDrawnModel
{
	CModel*		pcModel;
	uint16*		auiKinds;		//EFineKind, as CModel::FillCells has them.
	CModelView	acViews[MODEL_TURNS];
	bool		bSided;			//It looks different in turns that its cells are the same in, as what has a front and a back does.
};


//Those of some props, drawn on every thread there is.
class CDrawnModels
{
protected:
	SDrawnModel*	masDrawn;
	size			muiDrawn;

public:
	void			Init(CModels* pcModels, int32 iNames = 0, char** aszNames = NULL);		//Only those named, or all of them if none is.
	void			Kill(void);

	size			NumDrawn(void) const;
	SDrawnModel*	Get(size ui);
	SDrawnModel*	Get(const char* szName);		//NULL if none is called that.
};


#endif // __DRAWN_MODELS_H__

