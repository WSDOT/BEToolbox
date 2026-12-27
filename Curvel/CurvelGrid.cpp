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

#include "stdafx.h"
#include <EAF\EAFUtilities.h>
#include <EAF\EAFApp.h>
#include "CurvelGrid.h"
#include "..\NoUndo.h"
#include <algorithm>

namespace
{
   constexpr ROWCOL FirstRow = 1; // row 0 has the headings
}

CCurvelGrid::CCurvelGrid(std::span<const CurvelText::Column> columns) : m_Columns(columns)
{
}

void CCurvelGrid::CustomInit()
{
   // Initialize the grid. For CWnd based grids this call is
   // essential. For view based grids this initialization is done
   // in OnInitialUpdate.
   Initialize();

   {
      CNoUndo noUndo(GetParam());

      SetRowCount(0);
      SetColCount(GetColumnCount());

      // Turn off selecting whole columns when clicking on a column header
      GetParam()->EnableSelection((WORD)(GX_SELFULL & ~GX_SELCOL & ~GX_SELTABLE));

      // disable left side
      SetStyleRange(CGXRange(0, 0, 0, 0), CGXStyle()
         .SetControl(GX_IDS_CTRL_HEADER)
         .SetEnabled(FALSE)          // disables usage as current cell
      );

      UpdateColumnHeaders();

      // make it so that text fits correctly in header row
      ResizeRowHeightsToFit(CGXRange(0, 0, 0, GetColumnCount()));
      ResizeColWidthsToFit(CGXRange(0, 0, 0, GetColumnCount()));

      // don't allow users to resize grids
      GetParam()->EnableTrackColWidth(0);
      GetParam()->EnableTrackRowHeight(0);
   }

   SetFocus();
   EnableIntelliMouse();
}

void CCurvelGrid::UpdateColumnHeaders()
{
   const auto& units = *EAFGetApp()->GetDisplayUnits();
   for (ROWCOL col = 1; col <= GetColumnCount(); col++)
   {
      SetStyleRange(CGXRange(0, col), CGXStyle()
         .SetWrapText(TRUE)
         .SetEnabled(FALSE)          // disables usage as current cell
         .SetHorizontalAlignment(DT_CENTER)
         .SetVerticalAlignment(DT_VCENTER)
         .SetValue(CurvelText::GetHeading(GetColumn(col), units).c_str())
      );
   }
}

void CCurvelGrid::ShowColumn(ROWCOL nCol, bool bShow)
{
   // the cell being edited can be in the column
   CNoUndo noUndo(GetParam());
   HideCols(nCol, nCol, bShow ? FALSE : TRUE);
}

void CCurvelGrid::AddLocation()
{
   // Finish the edit in the current cell. If its value isn't right, the grid has told the user.
   if (!TransferCurrentCell())
      return;

   auto row = GetDefaultRow();
   if (FirstRow <= GetRowCount())
   {
      for (ROWCOL col = 1; col <= GetColumnCount(); col++)
         row[col - 1] = GetValueRowCol(GetRowCount(), col).GetString();
   }

   CNoUndo noUndo(GetParam());
   InsertRow(row);
}

bool CCurvelGrid::GetSelectedRows(ROWCOL& top, ROWCOL& bottom)
{
   if (GetParam() == nullptr)
      return false;

   CGXRangeList* pSelList = GetParam()->GetRangeList();
   if (!pSelList->IsAnyCellFromCol(0) || pSelList->GetCount() != 1)
      return false;

   CGXRange range = pSelList->GetHead();
   range.ExpandRange(FirstRow, 0, GetRowCount(), 0);
   top = (std::max)(range.top, FirstRow);
   bottom = range.bottom;
   return top <= bottom && bottom <= GetRowCount();
}

bool CCurvelGrid::AreLocationsSelected()
{
   ROWCOL top, bottom;
   return GetSelectedRows(top, bottom);
}

void CCurvelGrid::RemoveSelectedLocations()
{
   ROWCOL top, bottom;
   if (!GetSelectedRows(top, bottom))
      return;

   // an edit in a row that is removed is lost with the row, right or wrong
   ROWCOL row, col;
   if (GetCurrentCell(row, col) && top <= row && row <= bottom)
      TransferCurrentCell(FALSE);

   RemoveRows(top, bottom);
}

void CCurvelGrid::InsertRow(const CurvelText::Row& row)
{
   const ROWCOL nRow = GetRowCount() + 1;
   InsertRows(nRow, 1);

   for (ROWCOL col = 1; col <= GetColumnCount(); col++)
   {
      CGXStyle style;
      if (GetColumn(col).Kind == CurvelText::Kind::OffsetMeasure)
         style.SetControl(GX_IDS_CTRL_ZEROBASED_EX).SetChoiceList(CurvelText::GetOffsetMeasures());
      else
         style.SetHorizontalAlignment(DT_RIGHT);

      SetStyleRange(CGXRange(nRow, col), style.SetValue(row[col - 1].c_str()));
   }

   ResizeColumns();
   SetCurrentCell(nRow, GetLeftCol(), GX_SCROLLINVIEW | GX_DISPLAYEDITWND);
   Invalidate();
}

void CCurvelGrid::SetRows(const std::vector<CurvelText::Row>& rows)
{
   // The rows are replaced, so an edit that isn't finished and the undo list no longer have a meaning
   TransferCurrentCell(FALSE);

   CNoUndo noUndo(GetParam());
   if (FirstRow <= GetRowCount())
      RemoveRows(FirstRow, GetRowCount());

   for (const auto& row : rows)
      InsertRow(row);

   GetParam()->EmptyUndoList();
}

bool CCurvelGrid::GetRows(std::vector<CurvelText::Row>& rows)
{
   // Finish the edit in the current cell. If its value isn't right, OnValidateCell has said why and the grid shows it.
   if (!TransferCurrentCell())
      return false;

   // Check every cell. Cells that were pasted don't go through OnValidateCell.
   const auto& units = *EAFGetApp()->GetDisplayUnits();
   for (ROWCOL row = FirstRow; row <= GetRowCount(); row++)
   {
      auto& texts = rows.emplace_back();
      for (ROWCOL col = 1; col <= GetColumnCount(); col++)
      {
         texts.push_back(GetValueRowCol(row, col).GetString());

         std::_tstring error;
         if (!CurvelText::Check(GetColumn(col).Kind, texts.back(), units, &error))
         {
            CString strMsg;
            strMsg.Format(_T("Row %d: %s"), (int)row, error.c_str());
            AfxMessageBox(strMsg, MB_OK | MB_ICONEXCLAMATION);
            SetCurrentCell(row, col, GX_SCROLLINVIEW | GX_DISPLAYEDITWND);
            return false;
         }
      }
   }
   return true;
}

BOOL CCurvelGrid::OnValidateCell(ROWCOL nRow, ROWCOL nCol)
{
   // the list only accepts its own choices
   if (FirstRow <= nRow && 0 < nCol && GetColumn(nCol).Kind != CurvelText::Kind::OffsetMeasure)
   {
      CString strText;
      GetControl(nRow, nCol)->GetCurrentText(strText);

      std::_tstring error;
      if (!CurvelText::Check(GetColumn(nCol).Kind, strText.GetString(), *EAFGetApp()->GetDisplayUnits(), &error))
      {
         SetWarningText(error.c_str());
         return FALSE;
      }
   }

   return CGXGridWnd::OnValidateCell(nRow, nCol);
}

BOOL CCurvelGrid::OnEndEditing(ROWCOL nRow, ROWCOL nCol)
{
   ResizeColumns();
   return CGXGridWnd::OnEndEditing(nRow, nCol);
}

void CCurvelGrid::ResizeColumns()
{
   CNoUndo noUndo(GetParam());
   ResizeColWidthsToFit(CGXRange(0, 0, GetRowCount(), GetColCount()));
}

#if defined _DEBUG
void CCurvelGrid::AssertValid() const
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   CGXGridWnd::AssertValid();
}
#endif
