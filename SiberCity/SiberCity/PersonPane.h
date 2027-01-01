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
#ifndef __PERSON_PANE_H__
#define __PERSON_PANE_H__
#include "SiberCityLib/AreaMovers.h"
#include "SiberCityLib/PersonCard.h"
#include "SiberCityLib/SubjectCard.h"
#include "SiberCityLib/WorkCard.h"
#include "WindowLib/Button.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/FlowContainer.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/ProgressBar.h"
#include "WindowLib/ScrollPane.h"
#include "WindowLib/TabbedContainer.h"
#include "WindowLib/WindowTheme.h"
#include "AreaCanvasDraw.h"
#include "CardPage.h"
#include "LinkText.h"


#define PERSON_PANE_TIMES			3		//How many times their size someone's shown.
#define PERSON_PANE_NEEDS_HEIGHT	108		//Of the bars under them.
#define PERSON_PANE_HEIGHT			(PERSON_PICTURE_HEIGHT * PERSON_PANE_TIMES + PERSON_PANE_NEEDS_HEIGHT)


//Whoever's chosen, or whichever parked vehicle.
//
//Someone has a picture of them with a bar for each of their needs under it, and for their stamina, safety and health, full for one
//that's met and amber and then red as it runs low.  Beside them are a button that follows them and one for what they know and own; what they're doing, why, and what's
//bothering them; and under that a page each for who they are, their work, their home and their money.  A vehicle has only what it's doing
//and whose it is.
//
//Whoever and wherever can be gone to is a link (GetGoToEvent).  Showing the same again changes nothing, so the page that's shown
//and where it's scrolled to stay as they are, and nothing changes while a button's down on the pane, as what's pressed would go.
class CPersonPane : public CGridContainer
{
CONSTRUCTABLE(CPersonPane);
DESTRUCTABLE(CPersonPane);
protected:
	Ptr<CWindowTheme>		mpTheme;
	Ptr<CFontFamily>		mpFamily;
	ARGB32					msBackground;
	Ptr<CGridContainer>		mpPersonPart;		//One of these two is in the pane at a time.
	Ptr<CGridContainer>		mpVehiclePart;
	Ptr<CCanvas>			mpPicture;
	Ptr<CAreaCanvasDraw>	mpPictureDraw;
	Ptr<CImage>				mpImage;			//Drawn on, with its colours in the window's order.
	CArray<CProgressBar>	mapNeeds;			//CARD_NEEDS of them, and then CMT_Num.
	Ptr<CButton>			mpFollow;
	Ptr<CButton>			mpBelongings;
	Ptr<CLinkText>			mpDoing;
	Ptr<CLinkText>			mpReason;
	Ptr<CLinkText>			mpMood;
	Ptr<CTabbedContainer>	mpTabs;
	Ptr<CLinkText>			mpAge;
	Ptr<CFlowContainer>		mpTraits;
	CChars					mszTraits;			//Those that there are labels for.
	Ptr<CLinkText>			mpJob;
	Ptr<CCardPage>			mpWork;
	Ptr<CCardPage>			mpHome;
	Ptr<CCardPage>			mpMoney;
	Ptr<CLinkText>			mpVehicleDoing;
	Ptr<CLinkText>			mpVehicleOwner;
	CReportLinkEvent		mcGoTo;

public:
	void				Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily);
	void				Class(void) override;
	void				Free(void) override;

	void				ShowPicture(CAreaMovers* pcMovers, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, uint16 uiWho);
	void				ShowPerson(CPersonCard* pcCard, CCityBehaviour* pcPeople, bool bFollowed, bool bBelongings);
	void				ShowSubject(CSubjectCard* pcCard);

	CReportLinkEvent*		GetGoToEvent(void);
	Ptr<CButton>			GetFollowButton(void) const;
	Ptr<CButton>			GetBelongingsButton(void) const;
	Ptr<CTabbedContainer>	GetTabs(void) const;

protected:
	void				AddPersonPart(void);
	void				AddVehiclePart(void);
	Ptr<CGridContainer>	MakeNeeds(void);
	Ptr<CGridContainer>	MakeButtons(void);
	Ptr<CScrollPane>	MakeAbout(void);
	Ptr<CLinkText>		MakeText(float32 fPixelSize, bool bBold, EThemeColour eColour);
	void				ShowPart(Ptr<CGridContainer> pPart);
	void				ShowNeeds(CPersonCard* pcCard);
	void				ShowAbout(CPersonCard* pcCard);
	void				ShowTraits(CPersonCard* pcCard);
	void				ShowWork(CPersonCard* pcCard, CCityBehaviour* pcPeople);
	void				AddPerson(Ptr<CCardPage> pPage, CRichBlock* pcBlock, CCityBehaviour* pcPeople, uint16 uiWho, const char* szWhat);
	void				ShowHome(CPersonCard* pcCard, CCityBehaviour* pcPeople);
	void				ShowMoney(CPersonCard* pcCard);
	void				AddMoneyRow(CRichBlock* pcTable, const char* szWhat, int32 iRands, bool bBold);
	bool				IsPressed(void);
	void				LinkPressed(CComponent* pcFrom, const SReportLink* psLink);
};


#endif // __PERSON_PANE_H__
