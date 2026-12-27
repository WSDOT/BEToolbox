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

/// The four stress points of a prismatic girder. The user can't add or remove rows.
class CPGStableStressPointGrid : public CPGStableValueGrid<PGStableGridText::StressPoints>
{
public:
   CPGStableStressPointGrid();

   void Enable(bool bEnable);

protected:
   virtual PGStableGridText::Rows GetDefaultItem() const override;
   virtual std::_tstring GetRowHeading(IndexType row) const override;
   virtual void FromRows(const PGStableGridText::Rows& rows, PGStableGridText::StressPoints& values) const override;
};
