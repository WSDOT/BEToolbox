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

#include "PGStableNumbers.h"

/// Shows or reads a grid (see CPGStableValueGrid). If a cell isn't right, reading stops as in CPGStableNumbers.
template <class Grid, class T>
void DDX_PGStableGrid(CDataExchange* pDX, int nIDC, Grid& grid, T& values, const CPGStableNumbers& numbers)
{
   if (!pDX->m_bSaveAndValidate)
   {
      grid.SetValues(values);
   }
   else if (!grid.GetValues(values, numbers.IsQuiet()))
   {
      if (numbers.IsQuiet())
         AfxThrowUserException();

      // the grid has told the user
      pDX->PrepareCtrl(nIDC);
      pDX->Fail();
   }
}
