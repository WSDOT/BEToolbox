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

#pragma once

#include "PGStableGridText.h"

/// The base of PGStable's grids. It works with the text in the cells; PGStableGridText has the columns and the meaning of
/// the text.
///
/// An item is what the user adds and removes. It has one row, or two for a girder section. Each change that the program makes
/// goes through SetRows, SetCells and AddItem, so the exact values are remembered (see PGStableGridText::ShownValues).
class CPGStableGrid : public CGXGridWnd
{
public:
   explicit CPGStableGrid(PGStableGridText::Columns columns, ROWCOL nRowsPerItem = 1);
   virtual ~CPGStableGrid() = default;

   void CustomInit();

   /// Adds a copy of the last item at the end. If a cell isn't right, the user is told and nothing is added.
   void AddItem();

   void RemoveSelectedItems();
   bool AreItemsSelected();

   /// Reads the rows without telling the user if a cell isn't right, for a picture or a total that changes while the user is
   /// typing. A cell that is being edited stays so.
   std::optional<PGStableGridText::Rows> TryGetRows();

#if defined _DEBUG
   virtual void AssertValid() const override;
#endif

protected:
   /// Replaces the rows, and updates the headings to the display units
   void SetRows(const PGStableGridText::Rows& rows);

   /// Reads every row, including a cell that is being edited. If a cell isn't right, tells the user which one, makes it the
   /// current cell, and returns false.
   [[nodiscard]] bool GetRows(PGStableGridText::Rows& rows);

   /// Replaces the values in some of the columns
   void SetCells(const PGStableGridText::Rows& rows, IndexType firstColumn, IndexType count);

   /// Makes columns read only, or the user's to change again
   void EnableColumns(IndexType firstColumn, IndexType count, bool bEnable);

   void InsertItem(ROWCOL nRow, const PGStableGridText::Rows& item);

   IndexType GetDataRowCount() { return GetRowCount() < m_FirstRow ? 0 : GetRowCount() - m_FirstRow + 1; }
   ROWCOL ToGridRow(IndexType row) const { return m_FirstRow + (ROWCOL)row; }

   /// Gets the grid's rows of the selected items. Returns false if none are selected.
   bool GetSelectedItems(ROWCOL& top, ROWCOL& bottom);

   /// The item that is added to an empty grid
   virtual PGStableGridText::Rows GetDefaultItem() const = 0;

   /// Changes the copy of the last item before it is added
   virtual void PrepareNewItem(PGStableGridText::Rows& item) const {}

   /// Looks for an error that isn't in one cell alone
   virtual std::optional<PGStableGridText::RowError> FindError(const PGStableGridText::Rows& rows) const { return std::nullopt; }

   virtual std::_tstring GetRowHeading(IndexType row) const;

   /// The choices of a list, separated with new lines
   virtual std::_tstring GetChoices(IndexType column) const;

   /// False if a cell doesn't have a value of its own
   virtual bool IsCellUsed(IndexType row, IndexType column) const { return true; }

   /// Called when the user changed something, also while the user is typing
   virtual void OnRowsChanged() {}

   virtual BOOL OnValidateCell(ROWCOL nRow, ROWCOL nCol) override;
   virtual BOOL OnEndEditing(ROWCOL nRow, ROWCOL nCol) override;
   virtual void OnModifyCell(ROWCOL nRow, ROWCOL nCol) override;

private:
   PGStableGridText::Columns m_Columns;
   PGStableGridText::ShownValues m_Shown;
   ROWCOL m_RowsPerItem;
   ROWCOL m_FirstRow; ///< first row that isn't a heading
   std::vector<bool> m_Enabled; ///< for each column

   ROWCOL GetColumnCount() const { return (ROWCOL)m_Columns.size(); }
   void UpdateHeadings();
   void UpdateRowHeadings();
   void SetColumnStyle(CGXStyle& style, IndexType row, IndexType column) const;
   CString GetText(ROWCOL nRow, ROWCOL nCol);
   void ResizeColumns();
   void ShowError(ROWCOL nRow, ROWCOL nCol, const std::_tstring& error);
};

/// A grid with values of type T, for example the point loads of a girder
template <class T>
class CPGStableValueGrid : public CPGStableGrid
{
public:
   using CPGStableGrid::CPGStableGrid;

   void SetValues(const T& values) { SetRows(PGStableGridText::ToRows(values)); }

   /// Returns false if a cell isn't right; values is then unchanged. The user has been told, unless bQuiet is true.
   [[nodiscard]] bool GetValues(T& values, bool bQuiet = false)
   {
      PGStableGridText::Rows rows;
      if (bQuiet)
      {
         const auto readRows = TryGetRows();
         if (!readRows)
            return false;
         rows = *readRows;
      }
      else if (!GetRows(rows))
      {
         return false;
      }

      FromRows(rows, values);
      return true;
   }

protected:
   virtual void FromRows(const PGStableGridText::Rows& rows, T& values) const = 0;
};
