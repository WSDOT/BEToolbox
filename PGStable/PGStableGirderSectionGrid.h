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

#include "PGStableGrid.h"

/// The sections of a nonprismatic girder. A section has two rows: its start and its end.
class CPGStableGirderSectionGrid : public CPGStableValueGrid<WBFL::Stability::Girder>
{
public:
   CPGStableGirderSectionGrid();

   /// If true, the user enters the stress points. If false, the grid shows the ones that the stability library computes. The
   /// user's points come back when the user changes the choice again, if the girder still has the same number of sections.
   void DefineStressPoints(bool bDefine);

protected:
   virtual PGStableGridText::Rows GetDefaultItem() const override;
   virtual void PrepareNewItem(PGStableGridText::Rows& item) const override;
   virtual std::optional<PGStableGridText::RowError> FindError(const PGStableGridText::Rows& rows) const override;
   virtual std::_tstring GetRowHeading(IndexType row) const override;
   virtual bool IsCellUsed(IndexType row, IndexType column) const override;
   virtual void OnRowsChanged() override;
   virtual BOOL OnEndEditing(ROWCOL nRow, ROWCOL nCol) override;
   virtual BOOL OnLButtonClickedRowCol(ROWCOL nRow, ROWCOL nCol, UINT nFlags, CPoint pt) override;
   virtual void FromRows(const PGStableGridText::Rows& rows, WBFL::Stability::Girder& girder) const override;

private:
   bool m_bDefineStressPoints = false;
   PGStableGridText::Rows m_UserStressPoints; ///< rows with the stress points that the user entered

   void ShowComputedStressPoints();
};
