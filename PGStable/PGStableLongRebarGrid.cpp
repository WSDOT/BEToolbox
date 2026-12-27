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
#include "PGStableLongRebarGrid.h"
#include <Units\Convert.h>

using namespace PGStableGridText;

CPGStableLongRebarGrid::CPGStableLongRebarGrid() : CPGStableValueGrid(GetRebarColumns())
{
}

void CPGStableLongRebarGrid::SetMaterial(WBFL::Materials::Rebar::Type type, WBFL::Materials::Rebar::Grade grade)
{
   m_Type = type;
   m_Grade = grade;
   EnableColumns(RebarSizeColumn, 1, true); // updates the lists
}

void CPGStableLongRebarGrid::InsertRebarRow()
{
   Rows rows;
   if (!GetRows(rows))
      return;

   ROWCOL nRow = GetRowCount() + 1;
   CGXRangeList selList;
   if (CopyRangeList(selList, TRUE) && ToGridRow(0) <= selList.GetHead()->top && selList.GetHead()->top <= GetRowCount())
      nRow = selList.GetHead()->top;

   rows.insert(rows.begin() + (nRow - ToGridRow(0)), GetDefaultItem().front());
   SetRows(rows);
   SetCurrentCell(nRow, GetLeftCol(), GX_SCROLLINVIEW | GX_DISPLAYEDITWND);
}

Rows CPGStableLongRebarGrid::GetDefaultItem() const
{
   auto inches = [](Float64 value) { return WBFL::Units::ConvertToSysUnits(value, WBFL::Units::Measure::Inch); };
   return { { inches(2), static_cast<Float64>(WBFL::Materials::Rebar::Size::bs4), 5, inches(4) } };
}

std::optional<RowError> CPGStableLongRebarGrid::FindError(const Rows& rows) const
{
   return FindRebarError(rows, m_Type, m_Grade);
}

std::_tstring CPGStableLongRebarGrid::GetChoices(IndexType column) const
{
   return column == RebarSizeColumn ? GetBarSizes(m_Type, m_Grade) : CPGStableGrid::GetChoices(column);
}

void CPGStableLongRebarGrid::FromRows(const Rows& rows, std::vector<CPGStableLongitudinalRebarData::RebarRow>& values) const
{
   values = ToRebar(rows);
}
