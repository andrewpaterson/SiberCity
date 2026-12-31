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
#ifndef __PLANT_LAYERS_H__
#define __PLANT_LAYERS_H__
#include "SiberCityLib/SwayLayers.h"
#include "DrawnModels.h"
#include "Sheet.h"


//A tree's layers, which the wind moves: its trunk and groups of its branches.  "<name>.png" has them, and "<tree>.txt" says where they go ("PaintCity plants trees").
#define PLANT_LAYERS_FOLDER	"scripts/propmodels/plants/layers/"


//The layers of a tree as the city has them, in Pictures/Layers: in its dusk, with what the tree stands in as one more, and with where they go from the
//prop's corner.
class CPlantLayers
{
protected:
	CSwayPlaces	mcPainted;
	CSwayPlaces	mcPlaces;
	CSheet				mcSheet;
	bool				mbAll;		//Whether there's been room for all of it.
	bool				mbRepainted;	//Whether it's in other colours than TreeBuilder's, which the whole tree in its file still has.

public:
	bool	Load(const char* szName);	//False if it has none, and then it's not to be killed.
	void	Kill(void);

	void	PutTogether(CSheet* pcWhole);	//The whole tree, in its four turns, if its layers are repainted.
	void	LayTurn(int32 iTurn, SInt32Vec2 sCorner, CModelView* pcGround, CSheet* pcWhole, int32 iFrom);	//pcGround is the turn's view, with only what the tree stands in.  Its
																									//picture begins at iFrom in the whole tree's sheet.
	bool	Save(const char* szName);

protected:
	bool	Repaint(const char* szName, const char* szTree);
	void	LayGround(int32 iTurn, SInt32Vec2 sCorner, CModelView* pcGround);
	void	WidenSheet(void);
	bool	HasRoom(SSwayPlace* psPlace);
};


void	PutLayersTogether(CSheet* pcWhole, CSheet* pcSheet, CSwayPlaces* pcPlaces);	//The whole tree, in its four turns, with nothing moved.  pcWhole has its size.


#endif // __PLANT_LAYERS_H__

