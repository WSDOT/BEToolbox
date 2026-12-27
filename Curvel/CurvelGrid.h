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

#include "CurvelText.h"
#include <EAF\EAFApp.h>
#include <EAF\EAFUtilities.h>

/// The base of the wizard's grids, with one location in each row. It works with the text in the cells;
/// CurvelText has the meaning of the text.
class CCurvelGrid : public CGXGridWnd
{
public:
   explicit CCurvelGrid(std::span<const CurvelText::Column> columns);
   virtual ~CCurvelGrid() = default;

   void CustomInit();

   /// Adds a copy of the last row
   void AddLocation();

   void RemoveSelectedLocations();
   bool AreLocationsSelected();

   void ShowColumn(ROWCOL nCol, bool bShow);

#if defined _DEBUG
   virtual void AssertValid() const override;
#endif

protected:
   void SetRows(const std::vector<CurvelText::Row>& rows);

   /// Reads every row, including a cell that is being edited. If a cell isn't right, tells the user which one,
   /// makes it the current cell, and returns false.
   bool GetRows(std::vector<CurvelText::Row>& rows);

   /// The row that is added to an empty grid
   virtual CurvelText::Row GetDefaultRow() const = 0;

   virtual BOOL OnValidateCell(ROWCOL nRow, ROWCOL nCol) override;
   virtual BOOL OnEndEditing(ROWCOL nRow, ROWCOL nCol) override;

private:
   std::span<const CurvelText::Column> m_Columns;

   const CurvelText::Column& GetColumn(ROWCOL nCol) const { return m_Columns[nCol - 1]; } // the grid's column 0 has the row numbers
   ROWCOL GetColumnCount() const { return (ROWCOL)m_Columns.size(); }

   void UpdateColumnHeaders();
   void InsertRow(const CurvelText::Row& row);
   void ResizeColumns();

   /// Gets the selected rows. Returns false if none are selected.
   bool GetSelectedRows(ROWCOL& top, ROWCOL& bottom);
};

/// A grid of one kind of location: IndividualStation, StationRange or SkewLine
template <class T>
class CCurvelLocationGrid : public CCurvelGrid
{
public:
   CCurvelLocationGrid() : CCurvelGrid(CurvelText::GetColumns<T>()) {}

   void SetLocations(const std::vector<T>& locations)
   {
      std::vector<CurvelText::Row> rows;
      for (const auto& location : locations)
         rows.push_back(CurvelText::ToRow(location, *EAFGetApp()->GetDisplayUnits()));
      SetRows(rows);
   }

   /// Returns false if a cell isn't right. The user has then been told, and locations is unchanged.
   [[nodiscard]] bool GetLocations(std::vector<T>& locations)
   {
      std::vector<CurvelText::Row> rows;
      if (!GetRows(rows))
         return false;

      locations.clear();
      for (const auto& row : rows)
         CurvelText::FromRow(row, *EAFGetApp()->GetDisplayUnits(), locations.emplace_back());
      return true;
   }

protected:
   virtual CurvelText::Row GetDefaultRow() const override { return CurvelText::ToRow(T(), *EAFGetApp()->GetDisplayUnits()); }
};
