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
#include "PGStableGirderSectionGrid.h"
#include "PGStableModel.h"
#include "..\resource.h"
#include "PGStableNonprismaticGirder.h"

using namespace PGStableGridText;

namespace
{
   constexpr ROWCOL RowsPerSection = 2;
   constexpr IndexType StressPointColumnCount = 8;
}

CPGStableGirderSectionGrid::CPGStableGirderSectionGrid() : CPGStableValueGrid(GetSectionColumns(), RowsPerSection)
{
}

Rows CPGStableGirderSectionGrid::GetDefaultItem() const
{
   // the section of a new document
   return ToRows(CPGStableModel().GetGirder(GirderType::Nonprismatic));
}

void CPGStableGirderSectionGrid::PrepareNewItem(Rows& item) const
{
   // the new section goes on from the end of the last one, with the same length
   const auto length = item[0][SectionLengthColumn];
   item[0] = item[1];
   item[0][SectionLengthColumn] = length;
   item[1][SectionLengthColumn] = length;
}

std::optional<RowError> CPGStableGirderSectionGrid::FindError(const Rows& rows) const
{
   return FindSectionError(rows);
}

std::_tstring CPGStableGirderSectionGrid::GetRowHeading(IndexType row) const
{
   return CPGStableGrid::GetRowHeading(row) + (row % RowsPerSection == 0 ? _T(" Start") : _T(" End"));
}

bool CPGStableGirderSectionGrid::IsCellUsed(IndexType row, IndexType column) const
{
   return column != SectionLengthColumn || row % RowsPerSection == 0; // the length is in the first row
}

void CPGStableGirderSectionGrid::FromRows(const Rows& rows, WBFL::Stability::Girder& girder) const
{
   SetSections(rows, m_bDefineStressPoints, girder);
}

void CPGStableGirderSectionGrid::OnRowsChanged()
{
   // MFC knows the parent in the application's module state
   AFX_MANAGE_STATE(AfxGetAppModuleState());
   if (auto* pParent = dynamic_cast<CPGStableNonprismaticGirder*>(GetParent()))
      pParent->OnSectionsChanged();
}

BOOL CPGStableGirderSectionGrid::OnEndEditing(ROWCOL nRow, ROWCOL nCol)
{
   if (!m_bDefineStressPoints)
      ShowComputedStressPoints();
   return CPGStableGrid::OnEndEditing(nRow, nCol);
}

BOOL CPGStableGirderSectionGrid::OnLButtonClickedRowCol(ROWCOL nRow, ROWCOL nCol, UINT nFlags, CPoint pt)
{
   // select both rows of the section
   if (nCol == 0 && ToGridRow(0) <= nRow)
   {
      const ROWCOL top = nRow - (nRow - ToGridRow(0)) % RowsPerSection;
      SelectRange(CGXRange().SetTable(), FALSE);
      SelectRange(CGXRange().SetRows(top, top + RowsPerSection - 1), TRUE);
      return TRUE;
   }
   return CPGStableGrid::OnLButtonClickedRowCol(nRow, nCol, nFlags, pt);
}

void CPGStableGirderSectionGrid::ShowComputedStressPoints()
{
   if (const auto rows = TryGetRows())
   {
      WBFL::Stability::Girder girder;
      SetSections(*rows, false, girder);
      SetCells(ToRows(girder), SectionStressPointColumn, StressPointColumnCount);
   }
}

void CPGStableGirderSectionGrid::DefineStressPoints(bool bDefine)
{
   if (bDefine != m_bDefineStressPoints)
   {
      m_bDefineStressPoints = bDefine;
      const auto rows = TryGetRows();
      if (!bDefine)
      {
         m_UserStressPoints = rows.value_or(Rows());
         ShowComputedStressPoints();
      }
      else if (rows && rows->size() == m_UserStressPoints.size())
      {
         SetCells(m_UserStressPoints, SectionStressPointColumn, StressPointColumnCount);
      }
   }
   EnableColumns(SectionStressPointColumn, StressPointColumnCount, bDefine);
}
