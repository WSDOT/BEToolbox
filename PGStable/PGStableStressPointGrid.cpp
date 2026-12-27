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
#include "PGStableStressPointGrid.h"

using namespace PGStableGridText;

CPGStableStressPointGrid::CPGStableStressPointGrid() : CPGStableValueGrid(GetStressPointColumns())
{
}

void CPGStableStressPointGrid::Enable(bool bEnable)
{
   EnableColumns(0, GetStressPointColumns().size(), bEnable);
}

Rows CPGStableStressPointGrid::GetDefaultItem() const
{
   return { { 0, 0 } };
}

std::_tstring CPGStableStressPointGrid::GetRowHeading(IndexType row) const
{
   constexpr LPCTSTR headings[] = { _T("Top Left"), _T("Top Right"), _T("Bottom Left"), _T("Bottom Right") };
   return row < std::size(headings) ? headings[row] : _T("");
}

void CPGStableStressPointGrid::FromRows(const Rows& rows, StressPoints& values) const
{
   values = ToStressPoints(rows);
}
