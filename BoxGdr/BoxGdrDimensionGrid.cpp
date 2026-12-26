///////////////////////////////////////////////////////////////////////
// BEToolbox
// Copyright © 1999-2026  Washington State Department of Transportation
//                        Bridge and Structures Office
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the Alternate Route Open Source License as 
// published by the Washington State Department of Transportation, 
// Bridge and Structures Office.
//
// This program is distributed in the hope that it will be useful, but 
// distribution is AS IS, WITHOUT ANY WARRANTY; without even the implied 
// warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See 
// the Alternate Route Open Source License for more details.
//
// You should have received a copy of the Alternate Route Open Source 
// License along with this program; if not, write to the Washington 
// State Department of Transportation, Bridge and Structures Office, 
// P.O. Box  47340, Olympia, WA 98503, USA or e-mail 
// Bridge_Support@wsdot.wa.gov
///////////////////////////////////////////////////////////////////////

// BoxGdrDiaphramGrid.cpp : implementation file
//

#include "stdafx.h"
#include "BoxGdrDimensionGrid.h"
#include <EAF\EAFUtilities.h>
#include <EAF\EAFApp.h>

//GRID_IMPLEMENT_REGISTER(CBoxGdrDimensionGrid, CS_DBLCLKS, 0, 0, 0);

/////////////////////////////////////////////////////////////////////////////
// CBoxGdrDimensionGrid

CBoxGdrDimensionGrid::CBoxGdrDimensionGrid()
{
//   RegisterClass();
}

CBoxGdrDimensionGrid::~CBoxGdrDimensionGrid()
{
}

BEGIN_MESSAGE_MAP(CBoxGdrDimensionGrid, CGXGridWnd)
	//{{AFX_MSG_MAP(CBoxGdrDimensionGrid)
		// NOTE - the ClassWizard will add and remove mapping macros here.
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CBoxGdrDimensionGrid::DoDataExchange(CDataExchange* pDX)
{
   if (pDX->m_bSaveAndValidate)
   {
      std::vector<BoxGirderDimensions> girders;
      if (!ReadGirders(girders))
         pDX->Fail(); // the user has been told

      ((CBoxGdrDoc*)EAFGetDocument())->SetGirders(girders);
   }
   else
   {
      Fill();
   }
}

void CBoxGdrDimensionGrid::Fill()
{
   // The rows are replaced, so an edit that isn't finished and the undo list no longer have a meaning.
   // An undo would bring back values in the old units.
   TransferCurrentCell(FALSE);
   GetParam()->EnableUndo(FALSE);

   if (0 < GetRowCount())
      RemoveRows(1, GetRowCount());

   UpdateColumnHeaders();

   for (const auto& girder : ((CBoxGdrDoc*)EAFGetDocument())->GetGirders())
      InsertRow(girder);

   GetParam()->EmptyUndoList();
   GetParam()->EnableUndo(TRUE);
}

bool CBoxGdrDimensionGrid::ReadGirders(std::vector<BoxGirderDimensions>& girders)
{
   // Finish the edit in the current cell. If its value isn't right, OnValidateCell has said why and the grid shows it.
   if (!TransferCurrentCell())
      return false;

   const auto& units = *EAFGetApp()->GetDisplayUnits();

   // Check every cell. Cells that were pasted don't go through OnValidateCell.
   girders.clear();
   for (ROWCOL row = 1; row <= GetRowCount(); row++)
   {
      BoxGirderDimensions girder;
      for (std::size_t column = 0; column < BoxGirderGrid::Columns.size(); column++)
      {
         const ROWCOL col = (ROWCOL)column + 1; // column 0 has the row numbers
         std::_tstring error;
         if (!BoxGirderGrid::SetText(girder, column, GetCellValue(row, col), units, &error))
         {
            CString strMsg;
            strMsg.Format(_T("Problem %d: %s"), (int)row, error.c_str());
            AfxMessageBox(strMsg, MB_OK | MB_ICONEXCLAMATION);
            SetCurrentCell(row, col, GX_SCROLLINVIEW | GX_DISPLAYEDITWND);
            return false;
         }
      }
      girders.push_back(girder);
   }
   return true;
}

/////////////////////////////////////////////////////////////////////////////
// CBoxGdrDimensionGrid message handlers

void CBoxGdrDimensionGrid::RemoveSelectedProblems()
{
   if (!AreProblemsSelected())
      return;

   CGXRange range = GetParam()->GetRangeList()->GetHead();
   range.ExpandRange(1, 0, GetRowCount(), 0);

   // an edit in a row that is removed is lost with the row, right or wrong
   ROWCOL row, col;
   if (GetCurrentCell(row, col) && range.top <= row && row <= range.bottom)
      TransferCurrentCell(FALSE);

   RemoveRows(range.top, range.bottom);

   std::vector<BoxGirderDimensions> girders;
   if (ReadGirders(girders))
      ((CBoxGdrDoc*)EAFGetDocument())->SetGirders(girders);
}

BOOL CBoxGdrDimensionGrid::AreProblemsSelected()
{
	if (GetParam() == nullptr)
	{
      return FALSE;
	}

	CGXRangeList* pSelList = GetParam()->GetRangeList();
   return (pSelList->IsAnyCellFromCol(0) && pSelList->GetCount() == 1) ? TRUE : FALSE;
}

void CBoxGdrDimensionGrid::CustomInit()
{
   // Initialize the grid. For CWnd based grids this call is // 
   // essential. For view based grids this initialization is done 
   // in OnInitialUpdate.
	Initialize( );

	GetParam( )->EnableUndo(FALSE);

   const ROWCOL num_rows = 0;
   const ROWCOL num_cols = (ROWCOL)BoxGirderGrid::Columns.size();

	SetRowCount(num_rows);
	SetColCount(num_cols);

		// Turn off selecting whole columns when clicking on a column header
	GetParam()->EnableSelection((WORD) (GX_SELFULL & ~GX_SELCOL & ~GX_SELTABLE));

   // disable left side
	SetStyleRange(CGXRange(0,0,num_rows,0), CGXStyle()
			.SetControl(GX_IDS_CTRL_HEADER)
			.SetEnabled(FALSE)          // disables usage as current cell
		);

   UpdateColumnHeaders();

   // make it so that text fits correctly in header row
	ResizeRowHeightsToFit(CGXRange(0,0,0,num_cols));

   // don't allow users to resize grids
   GetParam( )->EnableTrackColWidth(0); 
   GetParam( )->EnableTrackRowHeight(0); 

	SetFocus();

	GetParam( )->EnableUndo(TRUE);

//   EnableIntelliMouse();
}

void CBoxGdrDimensionGrid::AddProblem()
{
   std::vector<BoxGirderDimensions> girders;
   if (!ReadGirders(girders))
      return;

   // the new girder is a copy of the last one
   girders.push_back(girders.empty() ? BoxGirderDimensions() : girders.back());

   const BOOL bUndo = GetParam()->IsEnableUndo();
   GetParam()->EnableUndo(FALSE);
   InsertRow(girders.back());
   GetParam()->EnableUndo(bUndo);

   ((CBoxGdrDoc*)EAFGetDocument())->SetGirders(girders);
}

void CBoxGdrDimensionGrid::InsertRow(const BoxGirderDimensions& girder)
{
   const auto& units = *EAFGetApp()->GetDisplayUnits();

   const ROWCOL nRow = GetRowCount() + 1;
   InsertRows(nRow, 1);

   SetStyleRange(CGXRange(nRow, 0), CGXStyle().SetHorizontalAlignment(DT_RIGHT)); // row number

   for (std::size_t column = 0; column < BoxGirderGrid::Columns.size(); column++)
   {
      SetStyleRange(CGXRange(nRow, (ROWCOL)column + 1), CGXStyle()
         .SetHorizontalAlignment(DT_RIGHT)
         .SetValue(BoxGirderGrid::GetText(girder, column, units).c_str())
         .SetValueType(GX_VT_NUMERIC));
   }

   SetCurrentCell(nRow, GetLeftCol(), GX_SCROLLINVIEW | GX_DISPLAYEDITWND);
   Invalidate();
}

CString CBoxGdrDimensionGrid::GetCellValue(ROWCOL nRow, ROWCOL nCol)
{
    if (IsCurrentCell(nRow, nCol) && IsActiveCurrentCell())
    {
        CString s;
        CGXControl* pControl = GetControl(nRow, nCol);
        pControl->GetValue(s);
        return s;
  }
    else
        return GetValueRowCol(nRow, nCol);
}

// validate input
BOOL CBoxGdrDimensionGrid::OnValidateCell(ROWCOL nRow, ROWCOL nCol)
{
	CString s;
	CGXControl* pControl = GetControl(nRow, nCol);
	pControl->GetCurrentText(s);

   if (0 < nCol)
   {
      BoxGirderDimensions girder; // only to check the text
      std::_tstring error;
      if (!BoxGirderGrid::SetText(girder, nCol - 1, s, *EAFGetApp()->GetDisplayUnits(), &error))
      {
         SetWarningText(error.c_str());
         return FALSE;
      }
   }

	return CGXGridWnd::OnValidateCell(nRow, nCol);
}
   
void CBoxGdrDimensionGrid::OnUnitsModeChanged()
{
   Fill();
}

void CBoxGdrDimensionGrid::UpdateColumnHeaders()
{
   const auto& units = *EAFGetApp()->GetDisplayUnits();

   for (ROWCOL col = 0; col <= (ROWCOL)BoxGirderGrid::Columns.size(); col++)
   {
      const std::_tstring heading = (col == 0 ? _T("Prob") : BoxGirderGrid::GetHeading(col - 1, units));
      SetStyleRange(CGXRange(0, col), CGXStyle()
         .SetWrapText(TRUE)
         .SetEnabled(FALSE)          // disables usage as current cell
         .SetHorizontalAlignment(DT_CENTER)
         .SetVerticalAlignment(DT_VCENTER)
         .SetValue(heading.c_str()));
   }
}

#if defined _DEBUG
void CBoxGdrDimensionGrid::AssertValid() const
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   CGXGridWnd::AssertValid();
}
#endif
