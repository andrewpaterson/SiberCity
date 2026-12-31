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
#ifndef __HEAD_MENDER_H__
#define __HEAD_MENDER_H__
#include "GameParts.h"
#include "PaintingFiles.h"


#define WORKER_RAISED	3		//How much higher than anybody else's his head is held.


//Everybody's face from in front put right by one rule: two near-black eyes that nobody's hair or skin changes, each right under its brow,
//and skin between them.  Whoever's head was painted well keeps it: the gangs' women and the second suit woman.  Places are from the head's
//joint.  What was cut out with the heads that isn't of them goes: scraps of a collar, a strap or a far shoulder.
class CHeadMender
{
protected:
	const CPaintings*	mpcPaintings;
	SGamePerson			(*maasGame)[FIGURE_SIDES];		//By EPaintedPerson, from in front and from behind.

public:
	void			Init(const CPaintings* pcPaintings, SGamePerson (*aasGame)[FIGURE_SIDES]);

	void			Mend(void);

protected:
	CGamePixels*	GetHead(EPaintedPerson ePerson, bool bBack) const;
	const CPixels&	GetPicture(const char* szName) const;

	CGamePixels		MakeFace(EPaintedPerson ePerson, const CGamePixels& cHead) const;
	void			PushGoggles(CGamePixels* pcHead, const SPaint& sLight) const;			//Over the eyes, no taller than two of them, with the strap level with them; and hair where they were pushed up to.
	CGamePixels		PaintSkinAgain(const CGamePixels& cHead, EPaintedPerson eLike, const SPaint& sLight) const;		//As it was painted again with two pixels between the eyes.  Its hair or hat is as it was.
	CGamePixels		PutPaintedHeadOn(const CGamePixels& cHead, EPaintedPerson eLike) const;							//The one that was painted again for them.
	CGamePixels		Tidy(EPaintedPerson ePerson, const CGamePixels& cHead, const SPaint& sLight) const;

	CGamePixels		TakeCollar(EPaintedPerson ePerson, const CGamePixels& cHead, CGamePixels* pcCollar) const;		//Theirs were cut out with their heads.  What's left is as somebody shaved has it.
	CGamePixels		MakeGangFace(EPaintedPerson ePerson, const CGamePixels& cHead, const CGamePixels& cPlain) const;	//The men's own faces were too rough to read, so they were painted again, over somebody's plain one in their skin; that one's neck is under it.
	void			PutCollarOn(EPaintedPerson ePerson, const CGamePixels& cWas, const CGamePixels& cCollar);		//On their jacket, where the head is in each picture.

	void			MendHats(void);				//The worker's hat a row lower on him, with his chin off his chest, and the same hat from behind; and the boiler woman's own head in a smaller one, where she had his.
	void			MendBacks(void);			//Hair that goes down to the nape, and the gangs' men's heads over their necks.
	void			OpenSuit(void);				//The boiler woman's was up to her chin.
	void			MendOnlyHeads(void);
	void			RaiseWorkersHead(bool bBack);		//Out from between his shoulders.
};


SPaint	GetEyePaint(void);		//What every eye's drawn in.
void	MendMohawk(CGamePixels* pcHead, EPaintedPerson ePerson, int32 iWay);		//Down to the nape of somebody who has one.  iWay's of gasTurnedWays, and those from in front have nothing to mend.
bool	IsLips(const SPixelOf<SGamePaint>& s);


#endif // __HEAD_MENDER_H__

