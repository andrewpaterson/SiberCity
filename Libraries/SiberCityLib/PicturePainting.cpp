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
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "PictureStore.h"
#include "PicturePainting.h"
#include "TableRows.h"


//In the store's own.  All but the first are for a picture that isn't finished.
static const char* const	gaszPaintingFolders[] = {"Finished", "Guides", "Sheets", "Masks"};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPicturePainting::Init(CPictureStore* pcStore)
{
	mpcStore = pcStore;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CPicturePainting::NumToPaint(void) { return mpcStore->GetFirstMade(); }


//////////////////////////////////////////////////////////////////////////
//
// What's made from the list's isn't counted: it was never a guide to paint.
//
//////////////////////////////////////////////////////////////////////////
size CPicturePainting::NumFinished(void)
{
	size	ui;
	size	uiFinished;

	uiFinished = 0;
	for (ui = 0; ui < mpcStore->GetFirstMade(); ui++)
	{
		uiFinished += mpcStore->IsFinished(ui) ? 1 : 0;
	}
	return uiFinished;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPicturePainting::GetFileName(CChars* pszDest, const char* szFolder, size uiPicture, const char* szEnd)
{
	pszDest->Init(mpcStore->GetDirectory());
	pszDest->Append(_FS_)->Append(szFolder)->Append(_FS_);
	AppendName(pszDest, uiPicture);
	pszDest->Append(szEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// The name of a picture's files, without the folder and the end.
//
//////////////////////////////////////////////////////////////////////////
void CPicturePainting::AppendName(CChars* pszDest, size uiPicture)
{
	pszDest->AppendHexLower(mpcStore->GetList()->Get(uiPicture)->uiHash, 16);
}


//////////////////////////////////////////////////////////////////////////
//
// A picture into the folder of the finished ones, where the next store
// finds it.  One that's there already isn't written over.
//
//////////////////////////////////////////////////////////////////////////
bool CPicturePainting::SaveFinished(size uiPicture, CColourPicture* pcColours)
{
	CFileUtil	cFileUtil;
	CChars		szFileName;
	bool		bResult;

	GetFileName(&szFileName, "Finished", uiPicture, ".png");
	bResult = !cFileUtil.Exists(szFileName.Text()) && pcColours->Save(szFileName.Text());
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A picture with all that's round it at its place in the city, finished
// where it is.  Ground is as the city shows it, the ground in front over
// its sides and nothing standing on it, as with its sides seen it would be
// painted as a block.  Anything else is on top of all that's round it, so
// that the whole of it can be painted.
//
//////////////////////////////////////////////////////////////////////////
void CPicturePainting::DrawSheet(CColourPicture* pcDest, size uiPicture)
{
	SInt32Vec3	sPlace;
	SInt32Vec3	sAround;
	SInt32Vec2	sScreen;
	int32		iLeft;
	int32		iTop;
	int32		i;
	bool		bGround;

	pcDest->Kill();
	pcDest->Init(SHEET_WIDTH, SHEET_HEIGHT);
	bGround = mpcStore->IsGround(uiPicture);
	sPlace = mpcStore->GetList()->Get(uiPicture)->sPlace;
	sScreen = mpcStore->GetPlace(sPlace);
	iLeft = SHEET_CORNER_X - sScreen.x;
	iTop = SHEET_CORNER_Y - sScreen.y;
	for (i = 0; i < CELLS_ROUND; i++)
	{
		sAround = GetCellRound(sPlace, i);
		if (!bGround || (sAround.z <= mpcStore->GetGrid()->GetGroundLevel(sAround.x, sAround.y)))
		{
			mpcStore->DrawCell(pcDest, iLeft, iTop, sAround.x, sAround.y, sAround.z);
		}
	}
	if (!bGround)
	{
		mpcStore->DrawCell(pcDest, iLeft, iTop, sPlace.x, sPlace.y, sPlace.z);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// White where a picture's sheet is to be painted: all that's seen of it
// there.  It's made from guides, so it's the same whichever of the
// pictures round it are finished.
//
//////////////////////////////////////////////////////////////////////////
void CPicturePainting::DrawMask(CColourPicture* pcDest, size uiPicture)
{
	CColourPicture	cGuide;
	SInt32Vec3		sPlace;
	SInt32Vec3		sAround;
	SInt32Vec2		sTile;
	SInt32Vec2		sMiddle;
	SInt32Vec2		sScreen;
	size			uiFront;
	int32			i;
	bool			bGround;

	pcDest->Kill();
	pcDest->Init(SHEET_WIDTH, SHEET_HEIGHT);
	pcDest->Fill(COLOUR_BLACK);
	cGuide.Init();
	mpcStore->DrawGuideOf(&cGuide, uiPicture);
	cGuide.Recolour(COLOUR_WHITE);
	sTile = GetTileOnSheet(&cGuide);
	pcDest->Draw(&cGuide, sTile.x, sTile.y);

	//Those that are drawn after it are in front of it.
	bGround = mpcStore->IsGround(uiPicture);
	sPlace = mpcStore->GetList()->Get(uiPicture)->sPlace;
	sMiddle = mpcStore->GetPlace(sPlace);
	for (i = CELL_MIDDLE + 1; bGround && (i < CELLS_ROUND); i++)
	{
		sAround = GetCellRound(sPlace, i);
		if ((sAround.z <= mpcStore->GetGrid()->GetGroundLevel(sAround.x, sAround.y)) && mpcStore->FindCell(sAround.x, sAround.y, sAround.z, &uiFront, &sScreen))
		{
			mpcStore->DrawGuideOf(&cGuide, uiFront);
			cGuide.Recolour(COLOUR_BLACK);
			pcDest->Draw(&cGuide, SHEET_CORNER_X + sScreen.x - sMiddle.x, SHEET_CORNER_Y + sScreen.y - sMiddle.y);
		}
	}
	cGuide.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPicturePainting::WriteText(const char* szName, CChars* psz)
{
	CTextFile	cFile;
	CChars		szFileName;
	bool		bResult;

	szFileName.Init(mpcStore->GetDirectory());
	szFileName.Append(_FS_)->Append(szName);
	cFile.Init(psz->Text());
	bResult = cFile.Write(szFileName.Text());
	cFile.Kill();
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What there is for each picture that's to be painted, and first of all where it's put once it is.
//
//////////////////////////////////////////////////////////////////////////
bool CPicturePainting::MakeFolders(void)
{
	CFileUtil	cFileUtil;
	CChars		szFolder;
	bool		bResult;
	size		ui;

	bResult = true;
	for (ui = 0; ui < NUM_ROWS(gaszPaintingFolders); ui++)
	{
		szFolder.Init(mpcStore->GetDirectory());
		szFolder.Append(_FS_)->Append(gaszPaintingFolders[ui]);
		cFileUtil.TouchDir(szFolder.Text());
		bResult = cFileUtil.IsDirectory(szFolder.Text()) && bResult;
		szFolder.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Its guide, sheet and mask, once it has been painted from them.
//
//////////////////////////////////////////////////////////////////////////
bool CPicturePainting::DeletePainting(size uiPicture)
{
	CFileUtil	cFileUtil;
	CChars		szFileName;
	bool		bResult;
	size		ui;

	bResult = true;
	for (ui = 1; ui < NUM_ROWS(gaszPaintingFolders); ui++)
	{
		GetFileName(&szFileName, gaszPaintingFolders[ui], uiPicture, ".png");
		if (cFileUtil.Exists(szFileName.Text()))
		{
			bResult = cFileUtil.Delete(szFileName.Text()) && bResult;
		}
		szFileName.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPicturePainting::SavePainting(const char* szFolder, size uiPicture, CColourPicture* pcPicture)
{
	CChars	szFileName;
	bool	bResult;

	GetFileName(&szFileName, szFolder, uiPicture, ".png");
	bResult = pcPicture->Save(szFileName.Text());
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What's needed to paint the pictures, into the store's folder: for the
// first uiMost that aren't finished, in Guides the guide, in Sheets it
// among its neighbours, and in Masks white where the sheet is to be
// painted; Pictures.txt, every picture in the order to make them, with
// what PixelLab is told, and every prop; and the props' sheets in
// PropGuides.  A finished picture's guide, sheet and mask are taken away,
// and no other file is, as someone may have work in the folders.
//
//////////////////////////////////////////////////////////////////////////
bool CPicturePainting::WriteForPainting(size uiMost)
{
	CArrayTemplate<SSeenKind>	asSeen;
	CColourPicture				cGuide;
	CColourPicture				cSheet;
	CColourPicture				cMask;
	SCityPicture*				psPicture;
	CChars						szList;
	bool						bResult;
	size						ui;
	size						uiWritten;

	bResult = MakeFolders();
	szList.Init();
	uiWritten = 0;
	cGuide.Init();
	cSheet.Init();
	cMask.Init();
	for (ui = 0; bResult && (ui < mpcStore->GetList()->NumPictures()); ui++)
	{
		psPicture = mpcStore->GetList()->Get(ui);
		asSeen.Init();
		mpcStore->DrawGuideOf(&cGuide, ui, &asSeen);
		AppendName(&szList, ui);
		szList.Append(mpcStore->IsFinished(ui) ? " finished " : " to make ")->Append(psPicture->uiUses)->Append(" times: ");
		DescribeSeen(&szList, &asSeen, psPicture->uiSlope);
		szList.Append("\n");
		asSeen.Kill();

		if (mpcStore->IsFinished(ui))
		{
			bResult = DeletePainting(ui);
		}
		else if (uiWritten < uiMost)
		{
			uiWritten++;
			DrawSheet(&cSheet, ui);
			DrawMask(&cMask, ui);
			bResult = SavePainting("Guides", ui, &cGuide);
			bResult = SavePainting("Sheets", ui, &cSheet) && bResult;
			bResult = SavePainting("Masks", ui, &cMask) && bResult;
		}
	}
	cMask.Kill();
	cSheet.Kill();
	cGuide.Kill();

	bResult = bResult && mpcStore->GetPropPictures()->WriteForPainting(mpcStore->GetGrid(), &szList) && WriteText("Pictures.txt", &szList);
	szList.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Where a tile's picture is on the sheet it's painted in.
//
//////////////////////////////////////////////////////////////////////////
SInt32Vec2 GetTileOnSheet(CColourPicture* pcTile)
{
	return SInt32Vec2(SHEET_CORNER_X - CELL_HALF_WIDTH, SHEET_CORNER_Y + 2 * CELL_HALF_HEIGHT - pcTile->GetHeight());
}

