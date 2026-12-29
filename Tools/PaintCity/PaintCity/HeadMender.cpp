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
#include "HeadMender.h"
#include "PartMender.h"
#include "PersonFace.h"
#include "PythonMath.h"
#include "SiberCityLib/CityLayout.h"


#define FACE_ROWS		6
#define HEAD_ROWS		15
#define FACE_CELL		64
#define USUAL_DOWN		17
#define EYES_APART		3			//In a face that was painted again.


//A face that was lost under a peak or came out muddled, row by row from a place: l is its skin's light, m and b are darker, e is an eye,
//and . as it was.  Y, O and D are goggles' lens, and k their frame.
struct SDrawnFace
{
	EPaintedPerson	ePerson;
	SPoint			sAt;
	const char*		aszRows[FACE_ROWS];		//NULL after the last.
};


//A grown face that was painted again: in which picture, how many faces along, where its near eye is, and how far down its head joint is.
struct SPaintedFace
{
	EPaintedPerson	ePerson;
	const char*		szPicture;
	int32			iFace;
	SPoint			sEye;
	int32			iDown;
};


//Which pixels of a row of a picture are the head.
struct SHeadRow
{
	int32	y;
	int32	xFrom;
	int32	xTo;
};


//A whole head that was painted again: in which picture, where its joint is, its near eye, and what of it is head.
struct SPaintedHead
{
	EPaintedPerson	ePerson;
	const char*		szPicture;
	SPoint			sJoint;
	SPoint			sEye;
	int32			iRows;
	SHeadRow		asRows[HEAD_ROWS];
};


static const SPaint			gsEye = {20, 14, 20};
static const SPaint			gsMedicLight = {184, 122, 84};
static const SPaint			gsPilotHair = {76, 52, 44};
static const SPaint			gsStrap = {44, 52, 60};
static const SPaint			gsFrame = {38, 34, 36};
static const SPaint			gsNeck = {108, 72, 48};
static const SPaint			gsNeckShade = {70, 46, 32};
static const SDrawnFace		gsGoggles = {PN_Pilot, {-2, -2}, {"mlllmlm", "mmbbmbb", "kYOOkYO", "kODDkOD", "mlllmlm", "mmllbbm"}};
static const SDrawnFace		gasDrawnFaces[] =
{
	{PN_Mechanic,		{-1, 1}, {"mmmmm", "lellem", "lllllm", "mllmmm"}},
	{PN_Docker,			{-1, 1}, {"mmmmm", "lellem", "lllllm", "mllmmm"}},
	{PN_Teenager,		{-1, 2}, {"mellem", "mllllm", ".mllm"}},
	{PN_Child,			{-2, 1}, {"mmbbmbm", "mlellem", ".mllllm", ".bmllm"}},
	{PN_Schoolchild,	{-2, 1}, {"mlbbmb", "mlelem", ".llllm"}},
	{PN_Worker,			{-2, 3}, {".mbbmb", "mlelem", "mlllmb"}},
};
static const EPaintedPerson	gaePlain[] = {PN_Drifter, PN_Executive, PN_Singer, PN_Punk, PN_Bruiser, PN_Operator, PN_Grandmother, PN_Student, PN_Courier, PN_Loader, PN_Seer};	//Whose eyes only have to be one colour.
static const SPaintedFace	gasPaintedFaces[] =
{
	{PN_Drifter,		"faces a left strong",	0, {0, 1},	19},
	{PN_Executive,		"faces a right strong",	1, {0, 0},	17},
	{PN_Singer,			"faces a right",		2, {0, 0},	19},
	{PN_Punk,			"faces a left",			3, {-1, 0},	17},
	{PN_Courier,		"faces b left",			0, {0, 0},	17},
	{PN_Loader,			"faces b left",			1, {0, 0},	19},
	{PN_Operator,		"faces b right",		2, {0, 0},	19},
	{PN_Grandmother,	"faces b left",			3, {-1, 0},	19},
	{PN_Student,		"faces c left",			0, {0, 1},	17},
	{PN_Seer,			"faces c left",			1, {0, 0},	19},
	{PN_Mechanic,		"faces d right",		1, {0, 2},	17},
	{PN_Docker,			"faces d left strong",	1, {0, 2},	17},
};
static const SPaintedHead	gasPaintedHeads[] =
{
	{PN_Gangman,	"faces d left",			{224, USUAL_DOWN},	{0, 0},		13, {{-8, 0, 2}, {-7, -1, 3}, {-6, -2, 4}, {-5, -2, 3}, {-4, -3, 4}, {-3, -3, 4}, {-2, -3, 4}, {-1, -4, 4}, {0, -4, 4}, {1, -4, 4}, {2, -3, 4}, {3, -1, 4}, {4, -1, 3}}},
	{PN_Gangman2,	"faces d right",		{32, USUAL_DOWN},	{0, -2},	11, {{-6, -2, 2}, {-5, -3, 3}, {-4, -4, 4}, {-3, -4, 4}, {-2, -5, 4}, {-1, -5, 4}, {0, -4, 4}, {1, -3, 3}, {2, -3, 3}, {3, -1, 3}, {4, -1, 2}}},
	{PN_Worker,		"faces c right strong",	{160, USUAL_DOWN},	{1, 2},		15, {{-8, -2, 1}, {-7, -3, 2}, {-6, -5, 5}, {-5, -5, 5}, {-4, -6, 6}, {-3, -6, 6}, {-2, -6, 6}, {-1, -6, 6}, {0, -6, 7}, {1, -6, 4}, {2, -3, 4}, {3, -3, 4}, {4, -3, 4}, {5, -1, 4}, {6, 0, 3}}},
	{PN_Bruiser,	"bruiser head",			{160, USUAL_DOWN},	{-1, 0},	9, {{-4, -2, 1}, {-3, -3, 2}, {-2, -4, 3}, {-1, -4, 3}, {0, -5, 3}, {1, -5, 3}, {2, -4, 3}, {3, -3, 3}, {4, -3, 3}}},
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SPaint GetEyePaint(void)
{
	return gsEye;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsPlain(EPaintedPerson ePerson)
{
	for (EPaintedPerson e : gaePlain)
	{
		if (e == ePerson)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Theirs in one of the tables above, or NULL.
//
//////////////////////////////////////////////////////////////////////////
template<class S, size N>
static const S* FindTheirs(const S (&as)[N], EPaintedPerson ePerson)
{
	for (const S& s : as)
	{
		if (s.ePerson == ePerson)
		{
			return &s;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Only what's on the head already.
//
//////////////////////////////////////////////////////////////////////////
static void Recolour(CGamePixels* pcHead, const SPoint& sAt, const SPaint& sPaint, uint8 uiWhose)
{
	SGamePaint*	psPaint;

	psPaint = pcHead->Get(sAt);
	if (psPaint != NULL)
	{
		psPaint->sPaint = sPaint;
		psPaint->uiWhose = uiWhose;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawFacePixel(CGamePixels* pcHead, const SPoint& sAt, char c, const SPaint& sLight)
{
	switch (c)
	{
	case '.':	break;
	case 'Y':	Recolour(pcHead, sAt, Rgb(255, 204, 128), PW_Own);		break;
	case 'O':	Recolour(pcHead, sAt, Rgb(255, 146, 36), PW_Own);		break;
	case 'D':	Recolour(pcHead, sAt, Rgb(236, 100, 20), PW_Own);		break;
	case 'k':	Recolour(pcHead, sAt, gsFrame, PW_Own);					break;
	case 'e':	Recolour(pcHead, sAt, gsEye, PW_Own);					break;
	default:	Recolour(pcHead, sAt, ShadeFace(sLight, c), PW_Skin);	break;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void DrawFace(CGamePixels* pcHead, const SDrawnFace* psFace, const SPaint& sLight)
{
	int32	i;
	int32	j;

	for (j = 0; (j < FACE_ROWS) && (psFace->aszRows[j] != NULL); j++)
	{
		for (i = 0; psFace->aszRows[j][i] != 0; i++)
		{
			DrawFacePixel(pcHead, psFace->sAt + SPoint{i, j}, psFace->aszRows[j][i], sLight);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHeadMender::Init(const CPaintings* pcPaintings, SGamePerson (*aasGame)[FIGURE_SIDES])
{
	mpcPaintings = pcPaintings;
	maasGame = aasGame;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGamePixels* CHeadMender::GetHead(EPaintedPerson ePerson, bool bBack) const
{
	return &maasGame[ePerson][bBack ? 1 : 0].Get(FP_Standing)->ac[CP_Head];
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const CPixels& CHeadMender::GetPicture(const char* szName) const
{
	char	szPath[PAINTING_NAME];

	snprintf(szPath, sizeof(szPath), "painted/%s", szName);
	return mpcPaintings->Get(szPath);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHeadMender::PushGoggles(CGamePixels* pcHead, const SPaint& sLight) const
{
	int32	x;
	int32	y;

	DrawFace(pcHead, &gsGoggles, sLight);
	if (pcHead->Has(2, -4))
	{
		for (x = 2; x <= 4; x++)
		{
			Recolour(pcHead, {x, -3}, gsPilotHair, PW_Hair);
		}
	}
	for (x = -5; x <= -3; x++)
	{
		Recolour(pcHead, {x, -1}, gsPilotHair, PW_Hair);
		Recolour(pcHead, {x, 0}, gsStrap, PW_Own);
		Recolour(pcHead, {x, 1}, gsStrap, PW_Own);
	}
	for (y = -1; y <= 1; y++)
	{
		Recolour(pcHead, {5, y}, gsFrame, PW_Own);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// One colour each, and nothing between them that's dyed with the hair.
//
//////////////////////////////////////////////////////////////////////////
static void DarkenEyes(CGamePixels* pcHead, const SFaceEyes* psEyes, const SPaint& sLight)
{
	const SGamePaint*	psBetween;
	int32				x;

	Recolour(pcHead, {psEyes->xNear, psEyes->y}, gsEye, PW_Own);
	Recolour(pcHead, {psEyes->xFar, psEyes->y}, gsEye, PW_Own);
	for (x = psEyes->xNear + 1; x < psEyes->xFar; x++)
	{
		psBetween = pcHead->Get(x, psEyes->y);
		if ((psBetween != NULL) && (psBetween->uiWhose == PW_Hair))
		{
			Recolour(pcHead, {x, psEyes->y}, ShadeFace(sLight, 'l'), PW_Skin);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Olive in the shadow of a chin is skin.
//
//////////////////////////////////////////////////////////////////////////
static void MendChin(CGamePixels* pcHead, const SPaint& sLight)
{
	SPaint	sPaint;

	for (SPixelOf<SGamePaint>& s : *pcHead)
	{
		sPaint = s.t.sPaint;
		if ((s.y >= 2) && (s.t.uiWhose != PW_Hair) && (abs(s.x) < 5) && (sPaint.g > sPaint.b * 2) && (sPaint.r < sPaint.g * 1.7) && (90 < SumOf(sPaint)) && (SumOf(sPaint) < 260))
		{
			s.t.sPaint = ShadeFace(sLight, 'b');
			s.t.uiWhose = PW_Skin;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Red lips aren't skin, and stay red whatever skin they're on.
//
//////////////////////////////////////////////////////////////////////////
static void KeepLips(CGamePixels* pcHead)
{
	for (SPixelOf<SGamePaint>& s : *pcHead)
	{
		if ((s.t.uiWhose == PW_Skin) && (abs(s.x) < 5) && (s.y >= 1) && (s.t.sPaint.r > 100) && (s.t.sPaint.r > s.t.sPaint.g * 2.5))
		{
			s.t.uiWhose = PW_Own;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Their eyes are dark whatever hair they have, and aren't the colour of it.  What's over them was painted nearly black, and is only the
// darker for that whatever hair they have: black, it looked like dark glasses.  Those who're only a head all have them in the same place.
//
//////////////////////////////////////////////////////////////////////////
static void KeepEyes(CGamePixels* pcHead, const SPaint& sHair)
{
	for (SPixelOf<SGamePaint>& s : *pcHead)
	{
		if ((s.y == 0) && (-1 <= s.x) && (s.x <= 3) && (SumOf(s.t.sPaint) < 170))
		{
			s.t.sPaint = gsEye;
			s.t.uiWhose = PW_Own;
		}
		else if ((s.t.uiWhose == PW_Hair) && (-2 <= s.y) && (s.y < 0) && (-2 <= s.x) && (s.x <= 3) && (SumOf(s.t.sPaint) < 60))
		{
			s.t.sPaint = Rgb(sHair.r / 2, sHair.g / 2, sHair.b / 2);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGamePixels CHeadMender::MakeFace(EPaintedPerson ePerson, const CGamePixels& cHead) const
{
	CGamePixels		cFace;
	CPixels			cPixels;
	EPaintedPerson	eLike;
	SPaint			sLight;

	eLike = gasPaintedPeople[ePerson].eHeadOf;
	eLike = (eLike == PN_None) ? ePerson : eLike;
	for (const SPixelOf<SGamePaint>& s : cHead)
	{
		cPixels.Set(s.At(), s.t.sPaint);
	}
	sLight = (ePerson == PN_Medicoveralls) ? gsMedicLight : GetFaceLight(ePerson, cPixels);
	cFace = cHead;
	if ((eLike == PN_Streetmedicwoman) || IsOnlyHead(eLike))
	{
		KeepLips(&cFace);
	}
	if (IsOnlyHead(eLike))
	{
		KeepEyes(&cFace, gasHair[gasPaintedPeople[eLike].eHair]);
	}
	if (eLike == PN_Pilot)
	{
		PushGoggles(&cFace, sLight);
	}
	else if (FindTheirs(gasDrawnFaces, eLike) != NULL)
	{
		DrawFace(&cFace, FindTheirs(gasDrawnFaces, eLike), sLight);
	}
	else if (IsPlain(eLike))
	{
		DarkenEyes(&cFace, FindEyes(eLike), sLight);
	}
	MendChin(&cFace, sLight);
	cFace = Tidy(ePerson, cFace, sLight);
	if ((eLike == PN_Bruiser) || (eLike == PN_Worker))
	{
		return PutPaintedHeadOn(cFace, eLike);
	}
	return PaintSkinAgain(cFace, eLike, sLight);
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of a face as it was painted again there: psPainted's NULL if nothing was.
//
//////////////////////////////////////////////////////////////////////////
static void PaintAgain(SPixelOf<SGamePaint>* ps, const SPaint* psPainted, const SPoint& sEye, const SPaint& sLight)
{
	if ((psPainted != NULL) && (SumOf(*psPainted) > 105) && (psPainted->r > psPainted->b * 1.2))
	{
		ps->t.sPaint = *psPainted;
		ps->t.uiWhose = PW_Skin;
	}
	else if ((psPainted != NULL) && (ps->y == sEye.y - 1) && (sEye.x - 1 <= ps->x) && (ps->x <= sEye.x + 4) && (SumOf(*psPainted) < 150))
	{
		ps->t.sPaint = *psPainted;
		ps->t.uiWhose = PW_Own;
	}
	else if (IsSame(ps->t.sPaint, gsEye))
	{
		ps->t.sPaint = ShadeFace(sLight, 'm');
		ps->t.uiWhose = PW_Skin;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGamePixels CHeadMender::PaintSkinAgain(const CGamePixels& cHead, EPaintedPerson eLike, const SPaint& sLight) const
{
	const SPaintedFace*	psFace;
	const CPixels*		pcPicture;
	CGamePixels			cFace;
	SPoint				sEye;
	SPoint				sAt;
	int32				iUnder;
	int32				i;

	cFace = cHead;
	psFace = FindTheirs(gasPaintedFaces, eLike);
	if (psFace == NULL)
	{
		return cFace;
	}
	pcPicture = &GetPicture(psFace->szPicture);
	sEye = psFace->sEye;
	iUnder = ((eLike == PN_Executive) || (eLike == PN_Courier) || (eLike == PN_Punk)) ? 4 : 3;
	for (SPixelOf<SGamePaint>& s : cFace)
	{
		if (((s.t.uiWhose == PW_Skin) || IsSame(s.t.sPaint, gsEye)) && (sEye.y - 4 <= s.y) && (s.y <= sEye.y + iUnder))
		{
			PaintAgain(&s, pcPicture->Get(FACE_CELL / 2 + psFace->iFace * FACE_CELL + s.x, psFace->iDown + s.y), sEye, sLight);
		}
	}
	for (i = 1; i < EYES_APART; i++)
	{
		//No darker between them than the side of a nose.
		sAt = {sEye.x + i, sEye.y};
		if (cFace.Has(sAt) && (SumOf(cFace.Get(sAt)->sPaint) < .55 * SumOf(sLight)))
		{
			Recolour(&cFace, sAt, ShadeFace(sLight, (i == 1) ? 'b' : 'm'), PW_Skin);
		}
	}
	for (i = 0; i <= EYES_APART; i += EYES_APART)
	{
		sAt = {sEye.x + i, sEye.y};
		cFace.Set(sAt, {gsEye, PW_Own, cFace.Has(sAt) ? cFace.Get(sAt)->iNear : cFace.Get(sEye.x + 1, sEye.y)->iNear});
	}
	if (eLike == PN_Docker)
	{
		Recolour(&cFace, {-2, 2}, ShadeFace(sLight, 'b'), PW_Skin);
	}
	return cFace;
}


//////////////////////////////////////////////////////////////////////////
//
// His own skin's, where his face is now.
//
//////////////////////////////////////////////////////////////////////////
static void PutWorkersNeckOn(CGamePixels* pcHead, int32 yLow, int32 iNear)
{
	const SGamePaint*	psWas;
	int32				x;
	int32				y;

	pcHead->RemoveIf([&](const SPixelOf<SGamePaint>& s) { return s.y > yLow; });
	for (y = 6; y <= 8; y++)
	{
		for (x = -1; x <= 2; x++)
		{
			psWas = pcHead->Get(x, y);
			if ((psWas == NULL) || (psWas->uiWhose != PW_Skin))
			{
				pcHead->Set(x, y, {(x < 2) ? gsNeck : gsNeckShade, PW_Skin, iNear});
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whose a colour of a head that was painted again is.
//
//////////////////////////////////////////////////////////////////////////
static uint8 FindHeadWhose(const SPaint& s, int32 y, EPaintedPerson eLike)
{
	if ((s.b > s.g * 1.25) && (s.r > s.g * 1.5) && (y < -2))
	{
		return PW_Hair;
	}
	return ((SumOf(s) > 75) && (s.r > s.b * 1.3) && ((eLike != PN_Worker) || (y >= 2))) ? PW_Skin : PW_Own;
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of the head from the picture that it was painted in.
//
//////////////////////////////////////////////////////////////////////////
static SGamePaint TakeHeadPixel(const SPaintedHead* psHead, const CPixels& cPicture, const SPoint& sAt, int32 iNear)
{
	SPaint	sPaint;

	if ((sAt.y == psHead->sEye.y) && ((sAt.x == psHead->sEye.x) || (sAt.x == psHead->sEye.x + EYES_APART)))
	{
		return {gsEye, PW_Own, iNear};
	}
	sPaint = *cPicture.Get(psHead->sJoint + sAt);
	if ((psHead->ePerson == PN_Bruiser) && (sAt == SPoint{0, 0}))
	{
		//The bit of nose between his eyes was as dark as they are.
		return {*cPicture.Get(psHead->sJoint + SPoint{-2, -1}), FindHeadWhose(sPaint, sAt.y, psHead->ePerson), iNear};
	}
	return {sPaint, FindHeadWhose(sPaint, sAt.y, psHead->ePerson), iNear};
}


//////////////////////////////////////////////////////////////////////////
//
// None of the old one is left beside it.
//
//////////////////////////////////////////////////////////////////////////
CGamePixels CHeadMender::PutPaintedHeadOn(const CGamePixels& cHead, EPaintedPerson eLike) const
{
	const SPaintedHead*	psHead;
	const CPixels*		pcPicture;
	const SGamePaint*	psWas;
	CGamePixels			cNew;
	SPoint				sAt;
	int32				iNear;
	int32				yLow;
	int32				i;

	psHead = FindTheirs(gasPaintedHeads, eLike);
	pcPicture = &GetPicture(psHead->szPicture);
	yLow = psHead->asRows[psHead->iRows - 1].y;
	iNear = cHead.Has(0, 0) ? cHead.Get(0, 0)->iNear : 128;
	for (const SPixelOf<SGamePaint>& s : cHead)
	{
		if (s.y > yLow)
		{
			cNew.Set(s.At(), s.t);
		}
	}
	for (i = 0; i < psHead->iRows; i++)
	{
		sAt.y = psHead->asRows[i].y;
		for (sAt.x = psHead->asRows[i].xFrom; sAt.x <= psHead->asRows[i].xTo; sAt.x++)
		{
			psWas = cHead.Get(sAt);
			cNew.Set(sAt, TakeHeadPixel(psHead, *pcPicture, sAt, (psWas != NULL) ? psWas->iNear : iNear));
		}
	}
	if (eLike == PN_Worker)
	{
		PutWorkersNeckOn(&cNew, yLow, iNear);
	}
	return cNew;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsCollar(EPaintedPerson ePerson, const SPixelOf<SGamePaint>& s)
{
	SPaint	sPaint;
	bool	bSkin;

	sPaint = s.t.sPaint;
	bSkin = (SumOf(sPaint) > 110) && (sPaint.r > sPaint.b * 1.35);
	if (ePerson == PN_Gangman2)
	{
		return (s.y > -5) && (s.y < 6) && ((abs(s.x) > 3) || (!bSkin && (s.y > 1)));
	}
	if (ePerson == PN_Gangman)
	{
		return (s.x <= -2) && (-1 <= s.y) && (s.y < 6) && !bSkin && (sPaint.b >= sPaint.r);
	}
	return (((s.x < -5) || (s.x > 4)) && (s.y >= 0)) || ((s.x < -3) && (s.y >= 3) && (sPaint.b >= sPaint.r));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGamePixels CHeadMender::TakeCollar(EPaintedPerson ePerson, const CGamePixels& cHead, CGamePixels* pcCollar) const
{
	CGamePixels	cRest;

	for (const SPixelOf<SGamePaint>& s : cHead)
	{
		if (IsCollar(ePerson, s))
		{
			pcCollar->Set(s.At(), s.t);
		}
		else
		{
			cRest.Set(s.At(), s.t);
		}
	}
	return cRest;
}


//////////////////////////////////////////////////////////////////////////
//
// One of red, green and blue of somebody's skin, as it'd be if theirs was another's.
//
//////////////////////////////////////////////////////////////////////////
static int32 ToSkin(int32 iPaint, int32 iSkin, int32 iOf)
{
	return Lesser(255, PyRound((float64)(iPaint * iSkin) / iOf));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CGamePixels CHeadMender::MakeGangFace(EPaintedPerson ePerson, const CGamePixels& cHead, const CGamePixels& cPlain) const
{
	CGamePixels	cFace;
	SPaint		sSkin;
	SPaint		sOf;
	SPaint		sPaint;
	bool		bFirst;

	bFirst = ePerson == PN_Gangman;
	sSkin = gasSkins[gasPaintedPeople[ePerson].eSkin];
	sOf = gasSkins[gasPaintedPeople[bFirst ? PN_Punk : PN_Bruiser].eSkin];
	cFace.Set(0, 0, *cHead.Get(0, 0));
	for (const SPixelOf<SGamePaint>& s : cPlain)
	{
		if ((s.y >= (bFirst ? 5 : 4)) && (s.t.uiWhose == PW_Skin))
		{
			sPaint = Rgb(ToSkin(s.t.sPaint.r, sSkin.r, sOf.r), ToSkin(s.t.sPaint.g, sSkin.g, sOf.g), ToSkin(s.t.sPaint.b, sSkin.b, sOf.b));
			cFace.Set(s.x + bFirst, s.y, {sPaint, PW_Skin, s.t.iNear});
		}
	}
	return PutPaintedHeadOn(cFace, ePerson);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether any of it's at a place or beside that.
//
//////////////////////////////////////////////////////////////////////////
static bool IsBeside(const CGamePixels& cPixels, const SPoint& sAt)
{
	int32	i;

	for (i = 0; i < 9; i++)
	{
		if (cPixels.Has(sAt.x + i / 3 - 1, sAt.y + i % 3 - 1))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHeadMender::PutCollarOn(EPaintedPerson ePerson, const CGamePixels& cWas, const CGamePixels& cCollar)
{
	const SGamePaint*	psTop;
	SGameFrame*			psFrame;
	CGamePixels*		pcTop;
	SPoint				sHead;
	int32				iNear;
	int32				i;

	for (i = 0; i < PERSON_FRAMES; i++)
	{
		psFrame = &maasGame[ePerson][0].as[i];
		pcTop = &psFrame->ac[CP_Top];
		if ((GetFramePose(i) == FP_Lying) || pcTop->IsEmpty())
		{
			continue;
		}
		sHead = psFrame->sJoints.sHead;
		//What was left of the old head.
		pcTop->RemoveIf([&](const SPixelOf<SGamePaint>& s)
		{
			return ((s.t.uiWhose == PW_Skin) || ((s.t.sPaint.r > s.t.sPaint.b * 1.6) && (SumOf(s.t.sPaint) > 130))) && (s.y - sHead.y < 5) && IsBeside(cWas, s.At() - sHead);
		});
		for (const SPixelOf<SGamePaint>& s : cCollar)
		{
			iNear = ClampNear(s.t.iNear + psFrame->sJoints.iHead);
			psTop = pcTop->Get(s.At() + sHead);
			if ((psTop == NULL) || (iNear >= psTop->iNear))
			{
				pcTop->Set(s.At() + sHead, {s.t.sPaint, PW_Own, iNear});
			}
		}
		RemoveBits(pcTop, 3);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CHeadMender::Mend(void)
{
	static const EPaintedPerson	aeGangs[] = {PN_Gangwoman, PN_Gangman, PN_Gangwoman2, PN_Gangman2};
	CGamePixels					cWas;
	CGamePixels					cCollar;
	CGamePixels*				pcHead;
	int32						i;

	for (i = PN_None + 1; i < PN_Max; i++)
	{
		pcHead = GetHead((EPaintedPerson)i, false);
		*pcHead = MakeFace((EPaintedPerson)i, *pcHead);
	}
	for (EPaintedPerson e : aeGangs)
	{
		pcHead = GetHead(e, false);
		cWas = *pcHead;
		cCollar = CGamePixels();
		*pcHead = TakeCollar(e, cWas, &cCollar);
		if ((e == PN_Gangman) || (e == PN_Gangman2))
		{
			*pcHead = MakeGangFace(e, cWas, *GetHead((e == PN_Gangman) ? PN_Punk : PN_Bruiser, false));
			PutCollarOn(e, cWas, cCollar);
		}
	}
	MendHats();
	OpenSuit();
	RaiseWorkersHead(false);
	RaiseWorkersHead(true);
}

