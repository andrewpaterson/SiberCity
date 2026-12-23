/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SiberCityLib

Codaphela SiberCityLib is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SiberCityLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Codaphela SiberCityLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/FileUtil.h"
#include "BaseLib/TextFile.h"
#include "PictureStore.h"


//////////////////////////////////////////////////////////////////////////
//
// The grid and the list outlive the store.  szDirectory may be NULL, and
// then everything is a guide.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::Init(CCityGrid* pcGrid, CPictureList* pcList, const char* szDirectory)
{
	SStoredPicture*	psStored;
	SCityPicture*	psPicture;
	size			ui;

	mpcGrid = pcGrid;
	mpcList = pcList;
	mszDirectory.Init((szDirectory != NULL) ? szDirectory : "");
	mszProblems.Init();
	masPictures.Init();
	masPictures.AddNum(pcList->NumPictures());
	for (ui = 0; ui < pcList->NumPictures(); ui++)
	{
		psPicture = pcList->Get(ui);
		psStored = masPictures.Get(ui);
		psStored->cPicture.Init();
		DrawGuide(&psStored->cPicture, pcGrid->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn, psPicture->uiSlope, NULL);
		psStored->bFinished = (szDirectory != NULL) && LoadFinished(ui);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::Kill(void)
{
	size	ui;

	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		masPictures.Get(ui)->cPicture.Kill();
	}
	masPictures.Kill();
	mszProblems.Kill();
	mszDirectory.Kill();
	mpcList = NULL;
	mpcGrid = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBoardPicture* CPictureStore::Get(size uiPicture) { return &masPictures.Get(uiPicture)->cPicture; }
bool CPictureStore::IsFinished(size uiPicture) { return masPictures.Get(uiPicture)->bFinished; }
size CPictureStore::NumPictures(void) const { return masPictures.NumElements(); }
SCityPicture* CPictureStore::FindPicture(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope) { return mpcList->Find(uiPattern, uiTurn, uiSlope); }
size CPictureStore::GetIndex(SCityPicture* psPicture) { return (size)(psPicture - mpcList->Get(0)); }
const char* CPictureStore::GetProblems(void) { return mszProblems.Text(); }


//////////////////////////////////////////////////////////////////////////
//
// NULL if the city has no such picture.
//
//////////////////////////////////////////////////////////////////////////
CBoardPicture* CPictureStore::Get(uint16 uiPattern, uint8 uiTurn, uint8 uiSlope)
{
	SCityPicture*	psPicture;

	psPicture = FindPicture(uiPattern, uiTurn, uiSlope);
	return (psPicture != NULL) ? Get(GetIndex(psPicture)) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CPictureStore::NumFinished(void)
{
	size	ui;
	size	uiFinished;

	uiFinished = 0;
	for (ui = 0; ui < masPictures.NumElements(); ui++)
	{
		uiFinished += IsFinished(ui) ? 1 : 0;
	}
	return uiFinished;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::GetFileName(CChars* pszDest, const char* szFolder, size uiPicture, const char* szEnd)
{
	pszDest->Init(mszDirectory.Text());
	pszDest->Append(_FS_)->Append(szFolder)->Append(_FS_);
	pszDest->AppendHexLower(mpcList->Get(uiPicture)->uiHash, 16);
	pszDest->Append(szEnd);
}


//////////////////////////////////////////////////////////////////////////
//
// Replaces the guide with the finished picture, if there is one and it's
// good: of the tile's size or a sheet's, in the board's colours only.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::LoadFinished(size uiPicture)
{
	CFileUtil		cFileUtil;
	CBoardPicture	cLoaded;
	CBoardPicture*	pcGuide;
	CChars			szFileName;
	const char*		szProblem;
	int32			iOthers;
	int32			iLeft;
	int32			iTop;
	int32			x;
	int32			y;

	GetFileName(&szFileName, "Finished", uiPicture, ".png");
	if (!cFileUtil.Exists(szFileName.Text()))
	{
		szFileName.Kill();
		return false;
	}

	pcGuide = Get(uiPicture);
	szProblem = NULL;
	iLeft = 0;
	iTop = 0;
	cLoaded.Init();
	if (!cLoaded.Load(szFileName.Text(), &iOthers))
	{
		szProblem = "can't be read";
	}
	else if (iOthers != 0)
	{
		szProblem = "has colours that aren't the board's";
	}
	else if ((cLoaded.GetWidth() == SHEET_WIDTH) && (cLoaded.GetHeight() == SHEET_HEIGHT))
	{
		iLeft = SHEET_CORNER_X - CELL_HALF_WIDTH;
		iTop = SHEET_CORNER_Y + 2 * CELL_HALF_HEIGHT - pcGuide->GetHeight();
	}
	else if ((cLoaded.GetWidth() != pcGuide->GetWidth()) || (cLoaded.GetHeight() != pcGuide->GetHeight()))
	{
		szProblem = "is neither the tile's size nor a sheet's";
	}

	if (szProblem != NULL)
	{
		mszProblems.Append(szFileName.Text())->Append(": ")->Append(szProblem)->Append("\n");
	}
	else
	{
		for (y = 0; y < pcGuide->GetHeight(); y++)
		{
			for (x = 0; x < pcGuide->GetWidth(); x++)
			{
				if ((cLoaded.GetWidth() != SHEET_WIDTH) || (pcGuide->Get(x, y) != PICTURE_CLEAR))
				{
					pcGuide->Set(x, y, cLoaded.Get(x + iLeft, y + iTop));
				}
			}
		}
	}
	cLoaded.Kill();
	szFileName.Kill();
	return szProblem == NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A game cell's picture onto one whose (iLeft, iTop) is where the city's
// northern corner is.  Cells are drawn from the farthest to the nearest,
// and each column from the ground up.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawCell(CBoardPicture* pcDest, int32 iLeft, int32 iTop, int32 x, int32 y, int32 iLevel)
{
	STurnedPattern	sPattern;
	CBoardPicture*	pcPicture;
	SInt32Vec2		sPlace;

	sPattern = mpcGrid->GetPattern(x, y, iLevel);
	if (sPattern.uiPattern != PATTERN_AIR)
	{
		pcPicture = Get(sPattern.uiPattern, sPattern.uiTurn, mpcGrid->GetSlope(x, y));
		sPlace = GetScreenPlace(x, y, mpcGrid->GetBase(x, y) + iLevel * PATTERN_SIZE);
		pcDest->Draw(pcPicture, iLeft + sPlace.x - CELL_HALF_WIDTH, iTop + sPlace.y + 2 * CELL_HALF_HEIGHT - pcPicture->GetHeight());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A picture with all that's round it at its place in the city, finished
// where it is, and the picture itself on top of them all so that the
// whole of it can be painted.
//
//////////////////////////////////////////////////////////////////////////
void CPictureStore::DrawSheet(CBoardPicture* pcDest, size uiPicture)
{
	SInt32Vec3	sPlace;
	SInt32Vec2	sScreen;
	int32		iLeft;
	int32		iTop;
	int32		i;

	pcDest->Kill();
	pcDest->Init(SHEET_WIDTH, SHEET_HEIGHT);
	sPlace = mpcList->Get(uiPicture)->sPlace;
	sScreen = GetScreenPlace(sPlace.x, sPlace.y, mpcGrid->GetBase(sPlace.x, sPlace.y) + sPlace.z * PATTERN_SIZE);
	iLeft = SHEET_CORNER_X - sScreen.x;
	iTop = SHEET_CORNER_Y - sScreen.y;
	for (i = 0; i < 27; i++)
	{
		DrawCell(pcDest, iLeft, iTop, sPlace.x + (i / 3) % 3 - 1, sPlace.y + i / 9 - 1, sPlace.z + i % 3 - 1);
	}
	DrawCell(pcDest, iLeft, iTop, sPlace.x, sPlace.y, sPlace.z);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::WriteText(const char* szName, CChars* psz)
{
	CTextFile	cFile;
	CChars		szFileName;
	bool		bResult;

	szFileName.Init(mszDirectory.Text());
	szFileName.Append(_FS_)->Append(szName);
	cFile.Init(psz->Text());
	bResult = cFile.Write(szFileName.Text());
	cFile.Kill();
	szFileName.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// What's needed to paint the pictures, into the store's folder: for the
// first uiMost that aren't finished, in Guides the guide, in Sheets it
// among its neighbours, and in Masks white where the sheet is to be
// painted; Pictures.txt, every picture in the order to make them, with
// what PixelLab is told; and Palette.gpl, the board's colours.  A
// finished picture's guide, sheet and mask are taken away, and no other
// file is, as someone may have work in the folders.
//
//////////////////////////////////////////////////////////////////////////
bool CPictureStore::WriteForPainting(size uiMost)
{
	CFileUtil					cFileUtil;
	CArrayTemplate<SSeenKind>	asSeen;
	CBoardPicture				cGuide;
	CBoardPicture				cSheet;
	CBoardPicture				cMask;
	SCityPicture*				psPicture;
	CChars						szFileName;
	CChars						szList;
	CChars						szPalette;
	const char*					aszFolders[4] = {"Finished", "Guides", "Sheets", "Masks"};
	bool						bResult;
	size						ui;
	size						uiWritten;
	int32						i;
	int32						x;
	int32						y;
	int32						iTop;

	bResult = true;
	for (i = 0; i < 4; i++)
	{
		szFileName.Init(mszDirectory.Text());
		szFileName.Append(_FS_)->Append(aszFolders[i]);
		cFileUtil.TouchDir(szFileName.Text());
		bResult = cFileUtil.IsDirectory(szFileName.Text()) && bResult;
		szFileName.Kill();
	}

	szList.Init();
	uiWritten = 0;
	cGuide.Init();
	cSheet.Init();
	cMask.Init();
	for (ui = 0; bResult && (ui < mpcList->NumPictures()); ui++)
	{
		psPicture = mpcList->Get(ui);
		asSeen.Init();
		DrawGuide(&cGuide, mpcGrid->GetPatterns()->Get(psPicture->uiPattern), psPicture->uiTurn, psPicture->uiSlope, &asSeen);
		szList.AppendHexLower(psPicture->uiHash, 16);
		szList.Append(IsFinished(ui) ? " finished " : " to make ")->Append(psPicture->uiUses)->Append(" times: ");
		DescribeSeen(&szList, &asSeen, psPicture->uiSlope);
		szList.Append("\n");
		asSeen.Kill();

		if (IsFinished(ui))
		{
			for (i = 1; i < 4; i++)
			{
				GetFileName(&szFileName, aszFolders[i], ui, ".png");
				if (cFileUtil.Exists(szFileName.Text()))
				{
					bResult = cFileUtil.Delete(szFileName.Text()) && bResult;
				}
				szFileName.Kill();
			}
		}
		else if (uiWritten < uiMost)
		{
			uiWritten++;
			GetFileName(&szFileName, "Guides", ui, ".png");
			bResult = cGuide.Save(szFileName.Text());
			szFileName.Kill();

			DrawSheet(&cSheet, ui);
			GetFileName(&szFileName, "Sheets", ui, ".png");
			bResult = cSheet.Save(szFileName.Text()) && bResult;
			szFileName.Kill();

			cMask.Kill();
			cMask.Init(SHEET_WIDTH, SHEET_HEIGHT);
			cMask.Fill(0);
			iTop = SHEET_CORNER_Y + 2 * CELL_HALF_HEIGHT - cGuide.GetHeight();
			for (y = 0; y < cGuide.GetHeight(); y++)
			{
				for (x = 0; x < cGuide.GetWidth(); x++)
				{
					if (cGuide.Get(x, y) != PICTURE_CLEAR)
					{
						cMask.Set(SHEET_CORNER_X - CELL_HALF_WIDTH + x, iTop + y, BOARD_COLOURS - 1);
					}
				}
			}
			GetFileName(&szFileName, "Masks", ui, ".png");
			bResult = cMask.Save(szFileName.Text()) && bResult;
			szFileName.Kill();
		}
	}
	cMask.Kill();
	cSheet.Kill();
	cGuide.Kill();

	bResult = bResult && WriteText("Pictures.txt", &szList);
	szList.Kill();
	szPalette.Init();
	WriteBoardPalette(&szPalette);
	bResult = bResult && WriteText("Palette.gpl", &szPalette);
	szPalette.Kill();
	return bResult;
}

