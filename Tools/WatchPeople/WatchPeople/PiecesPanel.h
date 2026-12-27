/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCity

Codaphela SiberCity is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCity is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SiberCity.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __PIECES_PANEL_H__
#define __PIECES_PANEL_H__
#include "BaseLib/ArrayTemplate.h"
#include "SupportLib/FontColours.h"
#include "WindowLib/ComboBox.h"
#include "WindowLib/ComponentEvent.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/TreeContainer.h"
#include "WindowLib/WindowTheme.h"
#include "PersonPieces.h"


//What there's a drop down for.
enum EPiecesRow
{
	PIR_Type,
	PIR_Build,
	PIR_Head,
	PIR_Top,
	PIR_Legs,
	PIR_Pack,

	PIR_Max,
};


//Drop downs for how somebody's put together and for whose pieces they're to have, only those that make sense for the type
//that's chosen, and under them a list of everyone who comes out as that.  Whoever's selected in it is the one that's
//chosen, or somebody made for it if the city has nobody.  The event is called when who's chosen changes.
class CPiecesPanel : public CGridContainer
{
CONSTRUCTABLE(CPiecesPanel);
DESTRUCTABLE(CPiecesPanel);
protected:
	CPersonPaintings*				mpcPaintings;		//Not held.
	Ptr<CGridContainer>				mapRows[PIR_Max];
	Ptr<CLabel>						mapNames[PIR_Max];
	Ptr<CComboBox>					mapCombos[PIR_Max];
	Ptr<CLabel>						mpFound;
	Ptr<CTreeContainer>				mpPeople;
	CComponentEvent<CPiecesPanel>	mcChosen;
	SPiecesChoice					msChoice;
	CArrayTemplate<SStagePerson>	masPeople;			//The list's.
	SStagePerson					msChosen;
	uint8							maauiItems[PIR_Max][PERSON_PAINTINGS + 2];	//What each drop down's items are.
	bool							mbFilling;			//The list's selection isn't anybody's choice.

public:
	void				Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontColours> pFont, CPersonPaintings* pcPaintings);
	void				Class(void) override;
	void				Free(void) override;

	void				Choose(const SPiecesChoice* psChoice);
	void				ChooseAnyone(void);
	bool				IsChoosing(void);
	const SStagePerson*	GetChosen(void);
	void				Step(int32 iBy);
	void				Pick(CRandom* pcRandom);
	CComponentEvent<CPiecesPanel>*	GetChosenEvent(void);

	void				TypeSelected(void);
	void				BuildSelected(void);
	void				PieceSelected(void);
	void				PersonSelected(void);

protected:
	void				AddRow(int32 iRow, Ptr<CWindowTheme> pTheme, Ptr<CFont> pFont, const char* szName);
	void				Arrange(void);
	void				FillBuilds(void);
	void				FillPieces(int32 iRow);
	void				FillPeople(void);
	void				ShowFound(void);
};


EPaintingPart	GetPieceOfRow(int32 iRow);
bool			HasPieces(EBodyType eType, uint8 uiBuild);


#endif // __PIECES_PANEL_H__

