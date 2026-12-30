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

// GirCompDiaphramGrid.cpp : implementation file
//

#include "stdafx.h"
#include <System\Checks.h>
#include "GirCompDimensionGrid.h"
#include "..\NoUndo.h"
#include <EAF\EAFUtilities.h>
#include <EAF\EAFApp.h>
#include <algorithm>

//GRID_IMPLEMENT_REGISTER(CGirCompDimensionGrid, CS_DBLCLKS, 0, 0, 0);

// Posted when the beam type or rolled section changes. wParam is the grid row.
#define WM_GIRCOMP_SECTION_CHANGED (WM_APP + 1)

/////////////////////////////////////////////////////////////////////////////
// CGirCompDimensionGrid

CGirCompDimensionGrid::CGirCompDimensionGrid()
{
//   RegisterClass();
}

CGirCompDimensionGrid::~CGirCompDimensionGrid()
{
}

BEGIN_MESSAGE_MAP(CGirCompDimensionGrid, CGXGridWnd)
	//{{AFX_MSG_MAP(CGirCompDimensionGrid)
		// NOTE - the ClassWizard will add and remove mapping macros here.
	//}}AFX_MSG_MAP
   ON_MESSAGE(WM_GIRCOMP_SECTION_CHANGED, OnSectionChanged)
END_MESSAGE_MAP()

namespace
{
   constexpr ROWCOL FirstRow = 2; // rows 0 and 1 have the headings

   constexpr ROWCOL GetGridCol(std::size_t column) { return (ROWCOL)column + 1; } // the grid's column 0 has the row numbers
}

void CGirCompDimensionGrid::DoDataExchange(CDataExchange* pDX)
{
   if (pDX->m_bSaveAndValidate)
   {
      std::vector<CompositeGirder> girders;
      if (!ReadGirders(girders))
         pDX->Fail(); // the user has been told

      ((CGirCompDoc*)EAFGetDocument())->SetGirders(girders);
   }
   else
   {
      Fill();
   }
}

void CGirCompDimensionGrid::Fill()
{
   // The rows are replaced, so an edit that isn't finished and the undo list no longer have a meaning.
   // An undo would bring back values in the old units.
   TransferCurrentCell(FALSE);
   {
      CNoUndo noUndo(GetParam());

      if (FirstRow <= GetRowCount())
         RemoveRows(FirstRow, GetRowCount());

      UpdateColumnHeaders();

      for (const auto& girder : ((CGirCompDoc*)EAFGetDocument())->GetGirders())
         InsertRow(girder);

      GetParam()->EmptyUndoList();
   }
}

bool CGirCompDimensionGrid::ReadGirders(std::vector<CompositeGirder>& girders)
{
   // Finish the edit in the current cell. If its value isn't right, OnValidateCell has said why and the grid shows it.
   if (!TransferCurrentCell())
      return false;

   const auto& units = *EAFGetApp()->GetDisplayUnits();

   // Check every cell. Cells that were pasted don't go through OnValidateCell.
   girders.clear();
   for (ROWCOL row = FirstRow; row <= GetRowCount(); row++)
   {
      // The type or the shape can have changed without OnModifyCell, for example with paste or undo
      UpdateCells(row);

      CompositeGirder girder;
      for (std::size_t column = 0; column < GirCompGrid::Columns.size(); column++)
      {
         if (GirCompGrid::GetUse(girder.Type, column) != GirCompGrid::Use::Entered)
            continue; // the type and the shape come first

         std::_tstring error;
         if (!GirCompGrid::SetText(girder, column, GetCellValue(row, GetGridCol(column)), units, &error))
         {
            CString strMsg;
            strMsg.Format(_T("Problem %d: %s"), (int)(row - FirstRow + 1), error.c_str());
            AfxMessageBox(strMsg, MB_OK | MB_ICONEXCLAMATION);
            SetCurrentCell(row, GetGridCol(column), GX_SCROLLINVIEW | GX_DISPLAYEDITWND);
            return false;
         }
      }
      girder.ClearUnusedValues();
      girders.push_back(girder);
   }
   return true;
}

/////////////////////////////////////////////////////////////////////////////
// CGirCompDimensionGrid message handlers

bool CGirCompDimensionGrid::GetSelectedProblems(ROWCOL& top, ROWCOL& bottom)
{
   if (GetParam() == nullptr)
      return false;

   CGXRangeList* pSelList = GetParam()->GetRangeList();
   if (!pSelList->IsAnyCellFromCol(0) || pSelList->GetCount() != 1)
      return false;

   CGXRange range = pSelList->GetHead();
   range.ExpandRange(1, 0, GetRowCount(), 0);
   top = (std::max)(range.top, FirstRow); // row 1 has headings, and can be selected too
   bottom = range.bottom;
   return top <= bottom;
}

void CGirCompDimensionGrid::RemoveSelectedProblems()
{
   ROWCOL top, bottom;
   if (!GetSelectedProblems(top, bottom))
      return;

   // an edit in a row that is removed is lost with the row, right or wrong
   ROWCOL row, col;
   if (GetCurrentCell(row, col) && top <= row && row <= bottom)
      TransferCurrentCell(FALSE);

   RemoveRows(top, bottom);
   {
      CNoUndo noUndo(GetParam());
      for (row = top; row <= GetRowCount(); row++)
         SetRowNumber(row);
   }

   std::vector<CompositeGirder> girders;
   if (ReadGirders(girders))
      ((CGirCompDoc*)EAFGetDocument())->SetGirders(girders);
}

BOOL CGirCompDimensionGrid::AreProblemsSelected()
{
   ROWCOL top, bottom;
   return GetSelectedProblems(top, bottom) ? TRUE : FALSE;
}

void CGirCompDimensionGrid::CustomInit()
{
   // Initialize the grid. For CWnd based grids this call is // 
   // essential. For view based grids this initialization is done 
   // in OnInitialUpdate.
	Initialize( );

	GetParam( )->EnableUndo(FALSE);

   const ROWCOL num_rows = FirstRow - 1; // the headings
   const ROWCOL num_cols = (ROWCOL)GirCompGrid::Columns.size();

	SetRowCount(num_rows);
	SetColCount(num_cols);


   SetFrozenRows(1,1); // use one extra row as column headers

   // Turn off selecting whole columns when clicking on a column header
	GetParam()->EnableSelection((WORD) (GX_SELFULL & ~GX_SELCOL & ~GX_SELTABLE));

   // disable left side
	SetStyleRange(CGXRange(0,0,num_rows,0), CGXStyle()
			.SetControl(GX_IDS_CTRL_HEADER)
			.SetEnabled(FALSE)          // disables usage as current cell
		);

   UpdateColumnHeaders();

   // make it so that text fits correctly in header row
	ResizeRowHeightsToFit(CGXRange(0,0,num_rows,num_cols));

   // don't allow users to resize grids
   GetParam( )->EnableTrackColWidth(0); 
   GetParam( )->EnableTrackRowHeight(0); 

	SetFocus();

	GetParam( )->EnableUndo(TRUE);

   PRECONDITION(num_rows == GetRowCount());

//   EnableIntelliMouse();
}

void CGirCompDimensionGrid::AddProblem()
{
   std::vector<CompositeGirder> girders;
   if (!ReadGirders(girders))
      return;

   // the new girder is a copy of the last one
   girders.push_back(girders.empty() ? CompositeGirder() : girders.back());
   {
      CNoUndo noUndo(GetParam());
      InsertRow(girders.back());
   }

   ((CGirCompDoc*)EAFGetDocument())->SetGirders(girders);
}

void CGirCompDimensionGrid::SetRowNumber(ROWCOL nRow)
{
   SetStyleRange(CGXRange(nRow, 0), CGXStyle().SetValue((long)(nRow - FirstRow + 1)));
}

void CGirCompDimensionGrid::InsertRow(const CompositeGirder& girder)
{
   const auto& units = *EAFGetApp()->GetDisplayUnits();

   const ROWCOL nRow = GetRowCount() + 1;
   InsertRows(nRow, 1);
   SetRowNumber(nRow);

   for (std::size_t column = 0; column < GirCompGrid::Columns.size(); column++)
   {
      CGXStyle style;
      if (GirCompGrid::Columns[column].pGetValue == nullptr)
         style.SetControl(GX_IDS_CTRL_ZEROBASED_EX).SetChoiceList(GirCompGrid::GetChoices(column).c_str());
      else
         style.SetHorizontalAlignment(DT_RIGHT).SetValueType(GX_VT_NUMERIC);

      SetStyleRange(CGXRange(nRow, GetGridCol(column)), style.SetValue(GirCompGrid::GetText(girder, column, units).c_str()));
   }

   UpdateCells(nRow);

   SetCurrentCell(nRow, GetLeftCol(), GX_SCROLLINVIEW | GX_DISPLAYEDITWND);
   Invalidate();
}

CString CGirCompDimensionGrid::GetCellValue(ROWCOL nRow, ROWCOL nCol)
{
    if (IsCurrentCell(nRow, nCol) && IsActiveCurrentCell())
    {
        CString s;
        CGXControl* pControl = GetControl(nRow, nCol);
        pControl->GetValue(s);
        return s;
    }

    return GetValueRowCol(nRow, nCol);
}

// validate input
BOOL CGirCompDimensionGrid::OnValidateCell(ROWCOL nRow, ROWCOL nCol)
{
   // the lists only accept their own choices
   if (FirstRow <= nRow && 0 < nCol && GirCompGrid::Columns[nCol - 1].pGetValue != nullptr)
   {
      CString s;
      GetControl(nRow, nCol)->GetCurrentText(s);

      CompositeGirder girder; // only to check the text
      std::_tstring error;
      if (!GirCompGrid::SetText(girder, nCol - 1, s, *EAFGetApp()->GetDisplayUnits(), &error))
      {
         SetWarningText(error.c_str());
         return FALSE;
      }
   }

	return CGXGridWnd::OnValidateCell(nRow, nCol);
}
   
void CGirCompDimensionGrid::OnModifyCell(ROWCOL nRow,ROWCOL nCol)
{
   CGXGridWnd::OnModifyCell(nRow,nCol);

   // This method can be called from the edit control's EN_CHANGE notification. Restyling or
   // resizing cells here can cause Objective Grid to destroy and recreate the edit control
   // while Windows is still using it, which causes a crash. The type and section cells also
   // use edit controls, so update the row after this notification is finished.
   if ( nCol == GetGridCol(GirCompGrid::TypeColumn) || nCol == GetGridCol(GirCompGrid::ShapeColumn) )
   {
      PostMessage(WM_GIRCOMP_SECTION_CHANGED,(WPARAM)nRow);
   }
}

BOOL CGirCompDimensionGrid::OnEndEditing(ROWCOL nRow,ROWCOL nCol)
{
   ResizeColumns();
   return CGXGridWnd::OnEndEditing(nRow,nCol);
}

void CGirCompDimensionGrid::ResizeColumns()
{
   CNoUndo noUndo(GetParam());
   AFX_MANAGE_STATE(AfxGetStaticModuleState()); // needed for the fonts used in ResizeColWidthsToFit
   ResizeColWidthsToFit(CGXRange(0,0,GetRowCount(),GetColCount()));
}

LRESULT CGirCompDimensionGrid::OnSectionChanged(WPARAM wParam,LPARAM lParam)
{
   ROWCOL nRow = (ROWCOL)wParam;
   if ( FirstRow <= nRow && nRow <= GetRowCount() ) // otherwise the row was removed before this message was processed
      UpdateCells(nRow);

   return 0;
}

void CGirCompDimensionGrid::UpdateCells(ROWCOL nRow)
{
   const auto& units = *EAFGetApp()->GetDisplayUnits();

   CompositeGirder girder;
   std::_tstring error;
   if (!GirCompGrid::SetText(girder, GirCompGrid::TypeColumn, GetCellValue(nRow, GetGridCol(GirCompGrid::TypeColumn)), units, &error))
      return; // the user is told when the grid is read

   const bool bShape = girder.Type == CompositeGirder::BeamType::Rolled
      && GirCompGrid::SetText(girder, GirCompGrid::ShapeColumn, GetCellValue(nRow, GetGridCol(GirCompGrid::ShapeColumn)), units, &error);

   {
      CNoUndo noUndo(GetParam());
      for (std::size_t column = GirCompGrid::ShapeColumn; column < GirCompGrid::Columns.size(); column++)
      {
         const ROWCOL nCol = GetGridCol(column);
         if (IsCurrentCell(nRow, nCol) && IsActiveCurrentCell())
            continue; // changing the style would end the user's edit

         const auto use = GirCompGrid::GetUse(girder.Type, column);
         EnableCell(nRow, nCol, use);
         if (use == GirCompGrid::Use::Shown && bShape)
            SetStyleRange(CGXRange(nRow, nCol), CGXStyle().SetValue(GirCompGrid::GetText(girder, column, units).c_str()));
      }
   }

   ResizeColumns();
}

void CGirCompDimensionGrid::EnableCell(ROWCOL nRow, ROWCOL nCol, GirCompGrid::Use use)
{
   const bool bEnable = (use == GirCompGrid::Use::Entered);
   CGXStyle style;
   style.SetEnabled(bEnable)
      .SetFormat(use == GirCompGrid::Use::Hidden ? GX_FMT_HIDDEN : GX_FMT_GEN)
      .SetInterior(::GetSysColor(bEnable ? COLOR_WINDOW : COLOR_BTNFACE));
   if (bEnable)
      style.SetReadOnly(FALSE);
   SetStyleRange(CGXRange(nRow, nCol), style);
}

void CGirCompDimensionGrid::OnUnitsModeChanged()
{
   Fill();
}

void CGirCompDimensionGrid::UpdateColumnHeaders()
{
   const auto& units = *EAFGetApp()->GetDisplayUnits();

   const auto heading = CGXStyle()
      .SetWrapText(TRUE)
      .SetEnabled(FALSE)          // disables usage as current cell
      .SetHorizontalAlignment(DT_CENTER)
      .SetVerticalAlignment(DT_VCENTER);

   SetCoveredCellsRowCol(0, 0, 1, 0);
   SetStyleRange(CGXRange(0, 0), CGXStyle(heading).SetValue(_T("Prob")));

   const auto& columns = GirCompGrid::Columns;
   for (std::size_t column = 0; column < columns.size(); column++)
   {
      const ROWCOL col = GetGridCol(column);
      if (columns[column].pGetValue == nullptr) // type and shape: one heading in both rows
      {
         SetCoveredCellsRowCol(0, col, 1, col);
         SetStyleRange(CGXRange(0, col), CGXStyle(heading).SetValue(columns[column].Name));
         continue;
      }

      if (*columns[column].Group != _T('\0'))
      {
         std::size_t last = column;
         while (last + 1 < columns.size() && *columns[last + 1].Group == _T('\0')) last++;
         SetCoveredCellsRowCol(0, col, 0, GetGridCol(last));
         SetStyleRange(CGXRange(0, col), CGXStyle().SetValue(columns[column].Group));
      }
      SetStyleRange(CGXRange(1, col), CGXStyle(heading).SetValue(GirCompGrid::GetHeading(column, units).c_str()));
   }
}

#if defined _DEBUG
void CGirCompDimensionGrid::AssertValid() const
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   CGXGridWnd::AssertValid();
}
#endif
