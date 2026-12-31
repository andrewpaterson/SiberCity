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
#ifndef __LAYER_SHEETS_H__
#define __LAYER_SHEETS_H__
#include "SiberCityLib/SwayLayers.h"
#include "PlantDrawings.h"
#include "PlantPixels.h"


//What TreeBuilder says of one of the lush tree's layers in one of its turns, in its own pixels.
struct SDrawnLayer
{
	int32	iTurn;
	int32	iLayer;
	float64	fDepth;
	float64	afPlaces[6];	//Across, down and near of its joint, and then of its middle.
	float64	fWeight;
};


//One stage's layers in the game's size and colours.
struct SLayerStage
{
	CListOf<CPixels>	acLayers[DRAWN_TURNS];
	CPixels				acWhole[DRAWN_TURNS];	//The tree as it's drawn whole, which has the right colours where branches grow through each other.
};


//How near a turn's layers are.
struct SLayerOrder
{
	CListOf<int32>	cOrder;		//From the back to the front.
	CListOf<int32>	cDepths;	//By layer.  They go up with the order.
};


//Makes a tree's sheets of layers and the text that says where they go from TreeBuilder's drawings, which stay in a work folder.
class CLayerSheets
{
protected:
	const SSizedTree*			mpsTree;
	const char*					mszWork;
	SPlantCut					msCut;
	CArrayTemplate<SDrawnLayer>	masDrawn;
	SLayerStage					masStages[PLANT_STAGES];
	SLayerOrder					masOrders[DRAWN_TURNS];
	CSwayPlaces					mcPlaces;
	int32						miSheetWide;		//Each turn's part of the sheet.

public:
	void	Init(const SSizedTree* psTree, const char* szWork);
	void	Kill(void);

	bool	Make(void);			//False if it couldn't be, and it says why.
	bool	MakeStage(int32 iStage);

protected:
	bool	ReadDrawn(void);
	bool	Fit(void);
	bool	LoadDrawing(CSheet* pcDest, int32 iStage, int32 iLayer);
	int32	NumLayers(void);
	void	SetOrder(int32 iTurn);
	bool	PlaceTurn(int32 iTurn);
	bool	PlaceTurns(void);
	bool	Save(int32 iStage);
	void	SayHowNear(void) const;
};


void	AddTreeDrawings(CArrayTemplate<SPlantDrawing>* pasDrawings, const SSizedTree* psTree, const char* szBuilder, const char* szWork);
void	GetPlantPropName(CChars* pszDest, const char* szTree, int32 iStage);		//What the city calls a tree in a stage: birch lush 2.  Initialises it.


#endif // __LAYER_SHEETS_H__

