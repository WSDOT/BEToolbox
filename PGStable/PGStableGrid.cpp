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
#include "PGStableGrid.h"
#include "..\NoUndo.h"
#include <EAF\EAFApp.h>
#include <EAF\EAFUtilities.h>
#include <algorithm>

using namespace PGStableGridText;

namespace
{
   /// The program changes the cells, also the ones that are read only for the user
   class CProgramChange
   {
   public:
      explicit CProgramChange(CGXGridParam* pParam) : m_NoUndo(pParam), m_pParam(pParam) { m_pParam->SetLockReadOnly(FALSE); }
      ~CProgramChange() { m_pParam->SetLockReadOnly(TRUE); }
      CProgramChange(const CProgramChange&) = delete;
      CProgramChange& operator=(const CProgramChange&) = delete;

   private:
      CNoUndo m_NoUndo;
      CGXGridParam* m_pParam;
   };

   bool HasGroups(Columns columns)
   {
      return std::any_of(columns.begin(), columns.end(), [](const auto& column) { return column.Group != nullptr; });
   }

   const WBFL::Units::IndirectMeasure& GetUnits()
   {
      return *EAFGetApp()->GetDisplayUnits();
   }
}

CPGStableGrid::CPGStableGrid(Columns columns, ROWCOL nRowsPerItem) :
   m_Columns(columns), m_Shown(columns), m_RowsPerItem(nRowsPerItem), m_FirstRow(HasGroups(columns) ? 2 : 1), m_Enabled(columns.size(), true)
{
}

void CPGStableGrid::CustomInit()
{
   // Initialize the grid. For CWnd based grids this call is
   // essential. For view based grids this initialization is done
   // in OnInitialUpdate.
   Initialize();

   {
      CProgramChange change(GetParam());

      const ROWCOL nLastHeading = m_FirstRow - 1;
      SetRowCount(nLastHeading);
      SetColCount(GetColumnCount());
      if (0 < nLastHeading)
      {
         SetMergeCellsMode(gxnMergeEvalOnDisplay);
         SetFrozenRows(nLastHeading, nLastHeading);
      }

      // Turn off selecting whole columns when clicking on a column header
      GetParam()->EnableSelection((WORD)(GX_SELFULL & ~GX_SELCOL & ~GX_SELTABLE));
      GetParam()->EnableMoveRows(FALSE); // the exact values are remembered in the order of the rows

      UpdateHeadings();

      // make it so that text fits correctly in the last heading row, which has the longest headings
      ResizeRowHeightsToFit(CGXRange(nLastHeading, 0, nLastHeading, GetColumnCount()));
      ResizeColWidthsToFit(CGXRange(0, 0, nLastHeading, GetColumnCount()));

      // don't allow users to resize grids
      GetParam()->EnableTrackColWidth(0);
      GetParam()->EnableTrackRowHeight(0);
   }

   EnableIntelliMouse();
}

void CPGStableGrid::UpdateHeadings()
{
   CGXStyle heading;
   heading.SetWrapText(TRUE).SetEnabled(FALSE).SetHorizontalAlignment(DT_CENTER).SetVerticalAlignment(DT_VCENTER);

   const ROWCOL nLastHeading = m_FirstRow - 1;
   SetStyleRange(CGXRange(0, 0, nLastHeading, 0), CGXStyle(heading).SetControl(GX_IDS_CTRL_HEADER).SetMergeCell(GX_MERGE_VERTICAL | GX_MERGE_COMPVALUE).SetValue(_T(" ")));

   for (ROWCOL col = 1; col <= GetColumnCount(); col++)
   {
      const auto& column = m_Columns[col - 1];
      const auto strHeading = GetHeading(column, GetUnits());
      if (column.Group)
      {
         SetStyleRange(CGXRange(0, col), CGXStyle(heading).SetMergeCell(GX_MERGE_HORIZONTAL | GX_MERGE_COMPVALUE).SetValue(column.Group));
         SetStyleRange(CGXRange(nLastHeading, col), CGXStyle(heading).SetValue(strHeading.c_str()));
      }
      else
      {
         // the heading takes all of the heading rows
         SetStyleRange(CGXRange(0, col, nLastHeading, col), CGXStyle(heading).SetMergeCell(GX_MERGE_VERTICAL | GX_MERGE_COMPVALUE).SetValue(strHeading.c_str()));
      }
   }
}

void CPGStableGrid::UpdateRowHeadings()
{
   for (IndexType row = 0; row < GetDataRowCount(); row++)
      SetStyleRange(CGXRange(ToGridRow(row), 0), CGXStyle().SetControl(GX_IDS_CTRL_HEADER).SetEnabled(FALSE).SetValue(GetRowHeading(row).c_str()));
}

std::_tstring CPGStableGrid::GetRowHeading(IndexType row) const
{
   return std::to_wstring(row / m_RowsPerItem + 1);
}

std::_tstring CPGStableGrid::GetChoices(IndexType column) const
{
   return m_Columns[column].Kind == Kind::Face ? _T("Top\nBottom\n") : _T("");
}

void CPGStableGrid::SetColumnStyle(CGXStyle& style, IndexType row, IndexType column) const
{
   const bool bUsed = IsCellUsed(row, column);
   const bool bEnable = bUsed && m_Enabled[column];
   style.SetReadOnly(bEnable ? FALSE : TRUE).SetEnabled(bEnable ? TRUE : FALSE)
      .SetInterior(::GetSysColor(bEnable ? COLOR_WINDOW : COLOR_BTNFACE))
      .SetTextColor(::GetSysColor(bEnable ? COLOR_WINDOWTEXT : bUsed ? COLOR_GRAYTEXT : COLOR_BTNFACE)); // the text of an unused cell can't be seen

   const auto kind = m_Columns[column].Kind;
   if (kind == Kind::Face || kind == Kind::BarSize)
      style.SetControl(GX_IDS_CTRL_CBS_DROPDOWNLIST).SetChoiceList(GetChoices(column).c_str());
   else
      style.SetHorizontalAlignment(DT_RIGHT);
}

void CPGStableGrid::InsertItem(ROWCOL nRow, const Rows& item)
{
   CProgramChange change(GetParam());
   InsertRows(nRow, (ROWCOL)item.size());
   for (const auto& values : item)
   {
      const IndexType row = nRow - m_FirstRow;
      m_Shown.InsertRow(row, values);
      for (IndexType column = 0; column < m_Columns.size(); column++)
      {
         CGXStyle style;
         SetColumnStyle(style, row, column);
         SetStyleRange(CGXRange(nRow, (ROWCOL)column + 1), style.SetValue(ToText(m_Columns[column], values[column], GetUnits()).c_str()));
      }
      nRow++;
   }
}

void CPGStableGrid::SetRows(const Rows& rows)
{
   // The rows are replaced, so an edit that isn't finished and the undo list no longer have a meaning
   TransferCurrentCell(FALSE);

   {
      CProgramChange change(GetParam());
      if (m_FirstRow <= GetRowCount())
         RemoveRows(m_FirstRow, GetRowCount());
   }

   m_Shown.Clear();
   for (const auto& row : rows)
      InsertItem(GetRowCount() + 1, { row });

   {
      CProgramChange change(GetParam());
      UpdateHeadings(); // the units can be different
      UpdateRowHeadings();
   }
   ResizeColumns();
   GetParam()->EmptyUndoList();
   Invalidate();
}

void CPGStableGrid::SetCells(const Rows& rows, IndexType firstColumn, IndexType count)
{
   CProgramChange change(GetParam());
   const auto nRows = (std::min)(rows.size(), GetDataRowCount());
   for (IndexType row = 0; row < nRows; row++)
   {
      m_Shown.SetCells(row, rows[row], firstColumn, count);
      for (IndexType column = firstColumn; column < firstColumn + count; column++)
         SetValueRange(CGXRange(ToGridRow(row), (ROWCOL)column + 1), ToText(m_Columns[column], rows[row][column], GetUnits()).c_str());
   }
   ResizeColumns();
}

void CPGStableGrid::EnableColumns(IndexType firstColumn, IndexType count, bool bEnable)
{
   // finish an edit in a cell that becomes read only
   if (!bEnable && !TransferCurrentCell())
      TransferCurrentCell(FALSE);

   std::fill_n(m_Enabled.begin() + firstColumn, count, bEnable);

   CProgramChange change(GetParam());
   for (IndexType row = 0; row < GetDataRowCount(); row++)
   {
      for (IndexType column = firstColumn; column < firstColumn + count; column++)
      {
         CGXStyle style;
         SetColumnStyle(style, row, column);
         SetStyleRange(CGXRange(ToGridRow(row), (ROWCOL)column + 1), style);
      }
   }
}

void CPGStableGrid::AddItem()
{
   Rows rows;
   if (!GetRows(rows))
      return;

   Rows item = GetDefaultItem();
   if (m_RowsPerItem <= rows.size())
   {
      item.assign(rows.end() - m_RowsPerItem, rows.end());
      PrepareNewItem(item);
   }

   const ROWCOL nRow = GetRowCount() + 1;
   InsertItem(nRow, item);
   {
      CProgramChange change(GetParam());
      UpdateRowHeadings();
   }
   ResizeColumns();
   SetCurrentCell(nRow, GetLeftCol(), GX_SCROLLINVIEW | GX_DISPLAYEDITWND);
   Invalidate();
   OnRowsChanged();
}

bool CPGStableGrid::GetSelectedItems(ROWCOL& top, ROWCOL& bottom)
{
   if (GetParam() == nullptr)
      return false;

   CGXRangeList* pSelList = GetParam()->GetRangeList();
   if (!pSelList->IsAnyCellFromCol(0) || pSelList->GetCount() != 1)
      return false;

   CGXRange range = pSelList->GetHead();
   range.ExpandRange(m_FirstRow, 0, GetRowCount(), 0);
   if (range.bottom < m_FirstRow || range.bottom < range.top || GetRowCount() < range.bottom)
      return false;

   // all rows of the items
   top = (std::max)(range.top, m_FirstRow);
   top -= (top - m_FirstRow) % m_RowsPerItem;
   bottom = range.bottom - (range.bottom - m_FirstRow) % m_RowsPerItem + m_RowsPerItem - 1;
   bottom = (std::min)(bottom, GetRowCount());
   return true;
}

bool CPGStableGrid::AreItemsSelected()
{
   ROWCOL top, bottom;
   return GetSelectedItems(top, bottom);
}

void CPGStableGrid::RemoveSelectedItems()
{
   ROWCOL top, bottom;
   if (!GetSelectedItems(top, bottom))
      return;

   // an edit in a row that is removed is lost with the row, right or wrong
   ROWCOL row, col;
   if (GetCurrentCell(row, col) && top <= row && row <= bottom)
      TransferCurrentCell(FALSE);

   RemoveRows(top, bottom);
   m_Shown.RemoveRows(top - m_FirstRow, bottom - top + 1);
   {
      CProgramChange change(GetParam());
      UpdateRowHeadings();
   }
   OnRowsChanged();
}

CString CPGStableGrid::GetText(ROWCOL nRow, ROWCOL nCol)
{
   CString strText;
   if (IsCurrentCell(nRow, nCol) && IsActiveCurrentCell())
      GetControl(nRow, nCol)->GetCurrentText(strText);
   else
      strText = GetValueRowCol(nRow, nCol);
   return strText;
}

std::optional<Rows> CPGStableGrid::TryGetRows()
{
   Rows rows;
   for (IndexType row = 0; row < GetDataRowCount(); row++)
   {
      auto& values = rows.emplace_back();
      for (IndexType column = 0; column < m_Columns.size(); column++)
      {
         // the value of an unused cell is the one it was filled with
         const auto value = m_Shown.Read(row, column, GetText(ToGridRow(row), (ROWCOL)column + 1).GetString(), GetUnits());
         if (!value)
            return std::nullopt;
         values.push_back(*value);
      }
   }
   return FindError(rows) ? std::nullopt : std::make_optional(rows);
}

bool CPGStableGrid::GetRows(Rows& rows)
{
   // Finish the edit in the current cell. If its value isn't right, OnValidateCell has said why and the grid shows it.
   if (!TransferCurrentCell())
      return false;

   // Check every cell. Cells that were pasted don't go through OnValidateCell.
   Rows newRows;
   for (IndexType row = 0; row < GetDataRowCount(); row++)
   {
      auto& values = newRows.emplace_back();
      for (IndexType column = 0; column < m_Columns.size(); column++)
      {
         const ROWCOL nRow = ToGridRow(row);
         const ROWCOL nCol = (ROWCOL)column + 1;
         const auto value = m_Shown.Read(row, column, GetValueRowCol(nRow, nCol).GetString(), GetUnits());
         if (!value)
         {
            ShowError(nRow, nCol, GetRequirement(m_Columns[column]));
            return false;
         }
         values.push_back(*value);
      }
   }

   if (const auto error = FindError(newRows))
   {
      ShowError(ToGridRow(error->Row), (ROWCOL)error->Column + 1, error->Text);
      return false;
   }

   rows = std::move(newRows);
   return true;
}

void CPGStableGrid::ShowError(ROWCOL nRow, ROWCOL nCol, const std::_tstring& error)
{
   const bool bRow = nRow <= GetRowCount(); // false if the grid is empty
   CString strMsg = error.c_str();
   if (bRow)
      strMsg.Format(_T("Row %s: %s"), GetRowHeading(nRow - m_FirstRow).c_str(), error.c_str());

   AfxMessageBox(strMsg, MB_OK | MB_ICONEXCLAMATION);
   if (bRow)
      SetCurrentCell(nRow, nCol, GX_SCROLLINVIEW | GX_DISPLAYEDITWND);
}

BOOL CPGStableGrid::OnValidateCell(ROWCOL nRow, ROWCOL nCol)
{
   if (m_FirstRow <= nRow && 0 < nCol)
   {
      CString strText;
      GetControl(nRow, nCol)->GetCurrentText(strText);
      if (!m_Shown.Read(nRow - m_FirstRow, nCol - 1, strText.GetString(), GetUnits()))
      {
         SetWarningText(GetRequirement(m_Columns[nCol - 1]).c_str());
         return FALSE;
      }
   }

   return CGXGridWnd::OnValidateCell(nRow, nCol);
}

BOOL CPGStableGrid::OnEndEditing(ROWCOL nRow, ROWCOL nCol)
{
   ResizeColumns();
   return CGXGridWnd::OnEndEditing(nRow, nCol);
}

void CPGStableGrid::OnModifyCell(ROWCOL nRow, ROWCOL nCol)
{
   CGXGridWnd::OnModifyCell(nRow, nCol);
   OnRowsChanged();
}

void CPGStableGrid::ResizeColumns()
{
   CNoUndo noUndo(GetParam());
   ResizeColWidthsToFit(CGXRange(0, 0, GetRowCount(), GetColCount()));
}

#if defined _DEBUG
void CPGStableGrid::AssertValid() const
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   CGXGridWnd::AssertValid();
}
#endif
