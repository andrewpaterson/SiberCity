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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/ImageColourConverter.h"
#include "SiberCityLib/PersonDescription.h"
#include "WindowLib/Label.h"
#include "WindowLib/TagLabel.h"
#include "WindowLib/Window.h"
#include "PersonPane.h"


#define PERSON_PANE_INSET		8		//Round what's beside the picture.
#define PERSON_PANE_GAP			6		//Between the lines and the buttons there.
#define PERSON_PANE_DOING_SIZE	17.0f	//Pixels, for what they're doing.
#define PERSON_PANE_NEED_SIZE	11.0f	//For what a bar's of.
#define PERSON_PANE_NEED_COLUMNS	3
#define PERSON_PANE_NEED_WIDTH	56		//A bar's,
#define PERSON_PANE_NEED_HEIGHT	5
#define PERSON_PANE_NEED_LOW	50		//and how much of 100 there is of a need when it turns amber,
#define PERSON_PANE_NEED_BAD	25		//and red.
#define PERSON_PANE_NEED_LEAST	6		//What's shown for none of it, so that its red's seen.


static const char* const	gaszNeeds[CARD_NEEDS + CMT_Num] = { "Food", "Sleep", "Toilet", "Wash", "Company", "Fun", "Stamina", "Safety", "Health" };


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, Ptr<CFontFamily> pFamily)
{
	PreInit();

	CGridContainer::Init(pWindow);
	SetAlignment(CSH_Stretch, CSV_Stretch);
	mpTheme = pTheme;
	mpFamily = pFamily;
	msBackground = pTheme->GetColour(TC_DockIsland);
	mapNeeds.Init();
	mszTraits.Init();
	mcGoTo.Init();
	AddPersonPart();
	AddVehiclePart();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::Class(void)
{
	CGridContainer::Class();

	M_Pointer(mpTheme);
	M_Pointer(mpFamily);
	U_UInt32(msBackground);
	M_Pointer(mpPersonPart);
	M_Pointer(mpVehiclePart);
	M_Pointer(mpPicture);
	M_Pointer(mpPictureDraw);
	M_Pointer(mpImage);
	M_Embedded(mapNeeds);
	M_Pointer(mpFollow);
	M_Pointer(mpBelongings);
	M_Pointer(mpDoing);
	M_Pointer(mpReason);
	M_Pointer(mpMood);
	M_Pointer(mpTabs);
	M_Pointer(mpAge);
	M_Pointer(mpTraits);
	U_String(mszTraits);
	M_Pointer(mpJob);
	M_Pointer(mpWork);
	M_Pointer(mpHome);
	M_Pointer(mpMoney);
	M_Pointer(mpVehicleDoing);
	M_Pointer(mpVehicleOwner);
	U_Unknown(CReportLinkEvent, mcGoTo);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::Free(void)
{
	mcGoTo.Kill();
	mszTraits.Kill();
	CGridContainer::Free();
}


CReportLinkEvent* CPersonPane::GetGoToEvent(void) { return &mcGoTo; }
Ptr<CButton> CPersonPane::GetFollowButton(void) const { return mpFollow; }
Ptr<CButton> CPersonPane::GetBelongingsButton(void) const { return mpBelongings; }
Ptr<CTabbedContainer> CPersonPane::GetTabs(void) const { return mpTabs; }


//////////////////////////////////////////////////////////////////////////
//
// The picture's cut short, above and below, in a pane that isn't high enough for it, and the bars never are.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::AddPersonPart(void)
{
	Ptr<CGridContainer>	pLeft;
	Ptr<CGridContainer>	pRight;

	mpImage = CImageColourConverter::ConvertColour(LT_Transient, MakePreviewImage(msBackground), mpWindow->GetColourOrder());
	OTMallocHeld<CAreaCanvasDraw>(mpPictureDraw, msBackground);
	mpPictureDraw->SetCel(OTMalloc<CImageCel>(mpImage));
	mpPictureDraw->SetTimes(PERSON_PANE_TIMES);
	OTMallocHeld<CCanvas>(mpPicture, mpWindow, mpPictureDraw);
	mpPicture->SetDesiredSize(PREVIEW_WIDTH * PERSON_PANE_TIMES, 0);
	mpPicture->SetAlignment(CSH_Left, CSV_Stretch);

	pLeft = OTMalloc<CGridContainer>(mpWindow);
	pLeft->AddComponent(mpPicture, 0, 0, 1, 1, 0, 1);
	pLeft->AddComponent(MakeNeeds(), 0, 1);

	mpDoing = MakeText(PERSON_PANE_DOING_SIZE, true, TC_BrightText);
	mpReason = MakeText(0.0f, false, TC_LineNumberActive);
	mpMood = MakeText(0.0f, false, TC_Warning);
	OTMallocHeld<CTabbedContainer>(mpTabs, mpWindow, mpTheme);
	mpTabs->SetAlignment(CSH_Stretch, CSV_Stretch);
	OTMallocHeld<CCardPage>(mpWork, mpWindow, mpTheme, mpFamily);
	mpWork->GetGoToEvent()->Add(this, &CPersonPane::LinkPressed);
	OTMallocHeld<CCardPage>(mpHome, mpWindow, mpTheme, mpFamily);
	mpHome->GetGoToEvent()->Add(this, &CPersonPane::LinkPressed);
	OTMallocHeld<CCardPage>(mpMoney, mpWindow, mpTheme, mpFamily);
	mpTabs->AddTab("About", MakeAbout());
	mpTabs->AddTab("Work", mpWork);
	mpTabs->AddTab("Home", mpHome);
	mpTabs->AddTab("Money", mpMoney);

	pRight = OTMalloc<CGridContainer>(mpWindow);
	pRight->SetInsets(PERSON_PANE_INSET, 0, 0, 0);
	pRight->AddComponent(MakeButtons(), 0, 0, 1, 1, 1, 0);
	pRight->AddGap(0, 1, 0, PERSON_PANE_GAP);
	pRight->AddComponent(mpDoing, 0, 2, 1, 1, 1, 0);
	pRight->AddComponent(mpReason, 0, 3, 1, 1, 1, 0);
	pRight->AddComponent(mpMood, 0, 4, 1, 1, 1, 0);
	pRight->AddGap(0, 5, 0, PERSON_PANE_GAP);
	pRight->AddComponent(mpTabs, 0, 6, 1, 1, 1, 1);

	OTMallocHeld<CGridContainer>(mpPersonPart, mpWindow);
	mpPersonPart->AddComponent(pLeft, 0, 0, 1, 1, 0, 1);
	mpPersonPart->AddComponent(pRight, 1, 0, 1, 1, 1, 1);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::AddVehiclePart(void)
{
	mpVehicleDoing = MakeText(PERSON_PANE_DOING_SIZE, true, TC_BrightText);
	mpVehicleOwner = MakeText(0.0f, false, TC_Text);
	OTMallocHeld<CGridContainer>(mpVehiclePart, mpWindow);
	mpVehiclePart->SetInsets(PERSON_PANE_INSET, PERSON_PANE_INSET, PERSON_PANE_INSET, PERSON_PANE_INSET);
	mpVehiclePart->AddComponent(mpVehicleDoing, 0, 0, 1, 1, 1, 0);
	mpVehiclePart->AddGap(0, 1, 0, PERSON_PANE_GAP);
	mpVehiclePart->AddComponent(mpVehicleOwner, 0, 2, 1, 1, 1, 1);
}


//////////////////////////////////////////////////////////////////////////
//
// Each a bar under what it's of, always in the same place.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CGridContainer> CPersonPane::MakeNeeds(void)
{
	Ptr<CGridContainer>	pNeeds;
	Ptr<CLabel>			pLabel;
	Ptr<CProgressBar>	pBar;
	STextStyle			sStyle;
	int					i;
	int					iColumn;
	int					iRow;

	sStyle.Init(false, false, PERSON_PANE_NEED_SIZE, mpTheme->GetColour(TC_Text));
	pNeeds = OTMalloc<CGridContainer>(mpWindow);
	pNeeds->SetDesiredSize(PREVIEW_WIDTH * PERSON_PANE_TIMES, PERSON_PANE_NEEDS_HEIGHT);
	for (i = 0; i < CARD_NEEDS + CMT_Num; i++)
	{
		iColumn = i % PERSON_PANE_NEED_COLUMNS;
		iRow = (i / PERSON_PANE_NEED_COLUMNS) * 2;
		pLabel = OTMalloc<CLabel>(mpWindow, mpFamily->GetFont(&sStyle), gaszNeeds[i]);
		pLabel->SetAlignment(CSH_Left, CSV_Bottom);
		pBar = OTMalloc<CProgressBar>(mpWindow, mpTheme->GetColour(TC_Separator), mpTheme->GetColour(TC_Success), PERSON_PANE_NEED_HEIGHT);
		pBar->SetDesiredSize(PERSON_PANE_NEED_WIDTH, PERSON_PANE_NEED_HEIGHT);
		pBar->SetAlignment(CSH_Left, CSV_Center);
		mapNeeds.Add(pBar);
		pNeeds->AddComponent(pLabel, iColumn * 2 + 1, iRow, 1, 1, 0, 1);
		pNeeds->AddComponent(pBar, iColumn * 2 + 1, iRow + 1, 1, 1, 0, 1);
	}
	for (i = 0; i <= PERSON_PANE_NEED_COLUMNS; i++)
	{
		pNeeds->AddGap(i * 2, 0, PERSON_PANE_INSET, 0);
	}
	return pNeeds;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CGridContainer> CPersonPane::MakeButtons(void)
{
	Ptr<CGridContainer>	pButtons;

	OTMallocHeld<CButton>(mpFollow, mpWindow, mpTheme, BL_Small, Ptr<CImageCel>(), "Follow");
	OTMallocHeld<CButton>(mpBelongings, mpWindow, mpTheme, BL_Small, Ptr<CImageCel>(), "Knows & owns");
	pButtons = OTMalloc<CGridContainer>(mpWindow);
	pButtons->SetSizedByContent(true);
	pButtons->SetAlignment(CSH_Left, CSV_Top);
	pButtons->AddComponent(mpFollow, 0, 0);
	pButtons->AddGap(1, 0, PERSON_PANE_GAP, 0);
	pButtons->AddComponent(mpBelongings, 2, 0);
	return pButtons;
}


//////////////////////////////////////////////////////////////////////////
//
// How old they are, what they're like and what they do.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CScrollPane> CPersonPane::MakeAbout(void)
{
	Ptr<CScrollPane>	pScroll;
	Ptr<CGridContainer>	pAbout;

	mpAge = MakeText(0.0f, false, TC_Text);
	mpJob = MakeText(0.0f, false, TC_Text);
	OTMallocHeld<CFlowContainer>(mpTraits, mpWindow);
	mpTraits->SetSizedByContent(true);
	mpTraits->SetAlignment(CSH_Stretch, CSV_Top);
	mpTraits->SetGrows(true);

	pAbout = OTMalloc<CGridContainer>(mpWindow);
	pAbout->SetInsets(CARD_PAGE_INSET, CARD_PAGE_INSET, CARD_PAGE_INSET, CARD_PAGE_INSET);
	pAbout->SetSizedByContent(true);
	pAbout->SetAlignment(CSH_Stretch, CSV_Top);
	pAbout->AddComponent(mpAge, 0, 0, 1, 1, 1, 0);
	pAbout->AddGap(0, 1, 0, PERSON_PANE_GAP);
	pAbout->AddComponent(mpTraits, 0, 2, 1, 1, 1, 0);
	pAbout->AddGap(0, 3, 0, PERSON_PANE_GAP);
	pAbout->AddComponent(mpJob, 0, 4, 1, 1, 1, 0);

	pScroll = OTMalloc<CScrollPane>(mpWindow, mpTheme);
	pScroll->SetContent(pAbout);
	pScroll->SetPolicy(SBO_Horizontal, SPP_Never);
	pScroll->SetAlignment(CSH_Stretch, CSV_Stretch);
	return pScroll;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CLinkText> CPersonPane::MakeText(float32 fPixelSize, bool bBold, EThemeColour eColour)
{
	Ptr<CLinkText>	pText;

	pText = OTMalloc<CLinkText>(mpWindow, mpTheme, mpFamily, fPixelSize, bBold, mpTheme->GetColour(eColour));
	pText->GetGoToEvent()->Add(this, &CPersonPane::LinkPressed);
	return pText;
}


//////////////////////////////////////////////////////////////////////////
//
// As they are now, or nobody for BEHAVIOUR_NONE.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::ShowPicture(CAreaMovers* pcMovers, Ptr<CCityArea> pArea, CCitySimulation* pcSimulation, uint16 uiWho)
{
	pcMovers->GetPeople()->DrawPreview(mpImage, pArea, pcSimulation, uiWho, msBackground);
	mpPicture->Invalidate();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a button's down that was pressed on the pane, to select some of it, or on a link or a button of its own.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonPane::IsPressed(void)
{
	Ptr<CComponent>	pDragged;

	pDragged = mpWindow->GetFocus()->GetDragComponent();
	return pDragged.IsNotNull() && pDragged->IsWithin(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::ShowPart(Ptr<CGridContainer> pPart)
{
	if ((maChildren.NumElements() != 1) || (&maChildren.Get(0) != &pPart))
	{
		RemoveAllComponents();
		AddComponent(pPart, 0, 0, 1, 1, 1, 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// bBelongings is whether what they know and own is shown too.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::ShowPerson(CPersonCard* pcCard, CCityBehaviour* pcPeople, bool bFollowed, bool bBelongings)
{
	if (IsPressed())
	{
		return;
	}
	ShowPart(mpPersonPart);
	mpFollow->SetCaption(bFollowed ? "Following" : "Follow");
	mpFollow->SetHighlighted(bFollowed);
	mpBelongings->SetHighlighted(bBelongings);
	mpDoing->Show(&pcCard->cDoing);
	mpReason->Show(&pcCard->cReason);
	mpMood->Show(&pcCard->cMood, mpTheme->GetColour((pcCard->eMood == CMD_Angry) ? TC_Failure : TC_Warning));
	ShowNeeds(pcCard);
	ShowAbout(pcCard);
	ShowWork(pcCard, pcPeople);
	ShowHome(pcCard, pcPeople);
	ShowMoney(pcCard);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::ShowSubject(CSubjectCard* pcCard)
{
	if (IsPressed())
	{
		return;
	}
	ShowPart(mpVehiclePart);
	mpVehicleDoing->Show(&pcCard->cDoing);
	mpVehicleOwner->Show(&pcCard->cOwner);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::ShowNeeds(CPersonCard* pcCard)
{
	Ptr<CProgressBar>	pBar;
	EThemeColour		eColour;
	int32				iMet;
	size				ui;

	for (ui = 0; ui < CARD_NEEDS + CMT_Num; ui++)
	{
		iMet = ((ui < CARD_NEEDS) ? pcCard->auiNeeds[ui] : pcCard->auiMeters[ui - CARD_NEEDS]) * 100 / NEED_MET;
		eColour = (iMet >= PERSON_PANE_NEED_LOW) ? TC_Success : ((iMet >= PERSON_PANE_NEED_BAD) ? TC_Warning : TC_Failure);
		pBar = mapNeeds.Get(ui);
		pBar->SetProgress(Greater(iMet, (int32)PERSON_PANE_NEED_LEAST), 100);
		pBar->SetBarColour(mpTheme->GetColour(eColour));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// There's more of their job on a page of its own.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::ShowAbout(CPersonCard* pcCard)
{
	CCardText	cText;

	cText.Init();
	if (pcCard->iAge > 0)
	{
		cText.szText.Append(pcCard->iAge)->Append((pcCard->iAge == 1) ? " year old" : " years old");
	}
	else
	{
		cText.Add("Under a year old");
	}
	mpAge->Show(&cText);
	cText.Kill();

	ShowTraits(pcCard);

	mpJob->Show(&pcCard->cJob);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::ShowTraits(CPersonCard* pcCard)
{
	CChars		szTraits;
	Ptr<CFont>	pFont;
	STextStyle	sStyle;
	int32		i;

	szTraits.Init();
	for (i = 0; i < pcCard->iTraits; i++)
	{
		szTraits.Append(pcCard->apszTraits[i])->Append("\n");
	}
	if (!szTraits.Equals(mszTraits))
	{
		mszTraits.Set(szTraits.Text());
		mpTraits->RemoveAllComponents();
		sStyle.Init(false, false, 0.0f, mpTheme->GetColour(TC_Text));
		pFont = mpFamily->GetFont(&sStyle);
		for (i = 0; i < pcCard->iTraits; i++)
		{
			mpTraits->AddComponent(OTMalloc<CTagLabel>(mpWindow, pFont, pcCard->apszTraits[i], mpTheme->GetColour(TC_Separator), (int32)PERSON_PANE_GAP));
		}
		mpTraits->InvalidateLayout();
	}
	szTraits.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::ShowWork(CPersonCard* pcCard, CCityBehaviour* pcPeople)
{
	CWorkCard		cWork;
	SCardColleague*	psColleague;
	SCardFact*		psFact;
	CRichBlock*		pcBlock;
	CChars			szMore;
	size			ui;

	cWork.Init();
	cWork.Make(pcPeople, pcCard);
	mpWork->Begin();
	if (!cWork.cWork.Empty())
	{
		mpWork->AddCard(mpWork->AddParagraph(), &cWork.cWork);
	}
	if (!cWork.cWhere.Empty())
	{
		mpWork->AddCard(mpWork->AddParagraph(), &cWork.cWhere, true);
	}
	pcBlock = (cWork.asFacts.NumElements() > 0) ? mpWork->AddTable() : NULL;
	for (ui = 0; ui < cWork.asFacts.NumElements(); ui++)
	{
		psFact = cWork.asFacts.Get(ui);
		mpWork->AddRow(pcBlock, psFact->szWhat, psFact->szValue.Text(), false);
	}
	if (!cWork.cMore.Empty())
	{
		mpWork->AddCard(mpWork->AddParagraph(), &cWork.cMore);
	}
	if (cWork.iColleagues > 0)
	{
		pcBlock = mpWork->AddParagraph();
		mpWork->AddDim(pcBlock, cWork.szColleagues);
		for (ui = 0; ui < cWork.asColleagues.NumElements(); ui++)
		{
			psColleague = cWork.asColleagues.Get(ui);
			AddPerson(mpWork, pcBlock, pcPeople, psColleague->uiWho, psColleague->szJob);
		}
		if (cWork.iColleagues > (int32)cWork.asColleagues.NumElements())
		{
			szMore.Init("\nand ");
			szMore.Append(cWork.iColleagues - (int32)cWork.asColleagues.NumElements())->Append(" more");
			mpWork->AddDim(pcBlock, szMore.Text());
			szMore.Kill();
		}
	}
	mpWork->End();
	cWork.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A line with a link to somebody, and what they are.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::AddPerson(Ptr<CCardPage> pPage, CRichBlock* pcBlock, CCityBehaviour* pcPeople, uint16 uiWho, const char* szWhat)
{
	CChars	szName;

	szName.Init();
	AppendPersonName(&szName, pcPeople, uiWho);
	pPage->AddText(pcBlock, "\n");
	pPage->AddLink(pcBlock, szName.Text(), RL_Person, uiWho);
	szName.Set("   ");
	szName.Append(szWhat);
	pPage->AddDim(pcBlock, szName.Text());
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::ShowHome(CPersonCard* pcCard, CCityBehaviour* pcPeople)
{
	SCardMember*	psMember;
	CRichBlock*		pcBlock;
	size			ui;

	mpHome->Begin();
	if (!pcCard->bHome)
	{
		mpHome->End();
		return;
	}
	mpHome->AddCard(mpHome->AddParagraph(), &pcCard->cHome);
	pcBlock = mpHome->AddParagraph();
	mpHome->AddDim(pcBlock, (pcCard->asMembers.NumElements() > 0) ? "Lives with" : "Lives alone");
	for (ui = 0; ui < pcCard->asMembers.NumElements(); ui++)
	{
		psMember = pcCard->asMembers.Get(ui);
		AddPerson(mpHome, pcBlock, pcPeople, psMember->uiWho, psMember->szTie);
	}
	if (!pcCard->cPartner.Empty())
	{
		mpHome->AddCard(mpHome->AddParagraph(), &pcCard->cPartner);
	}
	mpHome->End();
}


//////////////////////////////////////////////////////////////////////////
//
// Its four parts add up to the first of the rows, and what's on the others is left out for someone who lives alone.
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::ShowMoney(CPersonCard* pcCard)
{
	CRichBlock*	pcTable;
	CChars		szOwed;

	mpMoney->Begin();
	if (!pcCard->bHome)
	{
		mpMoney->End();
		return;
	}
	if (!pcCard->cShared.Empty())
	{
		mpMoney->AddCard(mpMoney->AddParagraph(), &pcCard->cShared, true);
	}
	pcTable = mpMoney->AddTable();
	AddMoneyRow(pcTable, "Altogether", pcCard->sMoney.iTotal, true);
	AddMoneyRow(pcTable, "On them", pcCard->sMoney.iOnThem, false);
	if (pcCard->asMembers.NumElements() > 0)
	{
		AddMoneyRow(pcTable, "On the others", pcCard->sMoney.iOnOthers, false);
	}
	AddMoneyRow(pcTable, "At home", pcCard->sMoney.iAtHome, false);
	AddMoneyRow(pcTable, "In the bank", pcCard->sMoney.iInBank, false);
	szOwed.Init();
	if (pcCard->sMoney.iRentOwed > 0)
	{
		szOwed.Append("Owes ");
		AppendRands(&szOwed, pcCard->sMoney.iRentOwed);
		szOwed.Append(" rent");
	}
	if (pcCard->sMoney.iDebt > 0)
	{
		szOwed.Append(szOwed.Empty() ? "Owes " : "\nOwes ");
		AppendRands(&szOwed, pcCard->sMoney.iDebt);
		szOwed.Append(" to a moneylender");
	}
	if (pcCard->sMoney.iCareOwed > 0)
	{
		szOwed.Append(szOwed.Empty() ? "Owes " : "\nOwes ");
		AppendRands(&szOwed, pcCard->sMoney.iCareOwed);
		szOwed.Append(" for being healed");
	}
	if (!szOwed.Empty())
	{
		mpMoney->AddBad(mpMoney->AddParagraph(), szOwed.Text());
	}
	szOwed.Kill();
	mpMoney->End();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::AddMoneyRow(CRichBlock* pcTable, const char* szWhat, int32 iRands, bool bBold)
{
	CChars	szRands;

	szRands.Init();
	AppendRands(&szRands, iRands);
	mpMoney->AddRow(pcTable, szWhat, szRands.Text(), bBold);
	szRands.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonPane::LinkPressed(CComponent* pcFrom, const SReportLink* psLink) { mcGoTo.Call(this, psLink); }

