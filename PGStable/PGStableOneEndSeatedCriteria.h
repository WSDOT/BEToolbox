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
#include "..\BEToolboxLib.h"
#include <WBFLTypes.h>
#include <Stability\Stability.h>
#include <System\IStructuredLoad.h>
#include <System\IStructuredSave.h>

/// The one end seated criteria. The tension stress limit is always for conventional concrete.
///
/// The criteria in the Stability library share their tension stress limit when they are copied. Here every copy has its own,
/// so changing a copy doesn't change the document.
class BETCLASS CPGStableOneEndSeatedCriteria : public WBFL::Stability::OneEndSeatedCriteria
{
public:
   using TensionLimit = WBFL::Stability::CCOneEndSeatedTensionStressLimit;

   CPGStableOneEndSeatedCriteria();
   CPGStableOneEndSeatedCriteria(const CPGStableOneEndSeatedCriteria& other);
   CPGStableOneEndSeatedCriteria& operator=(const CPGStableOneEndSeatedCriteria& other);

   /// The tension stress limit of other must be for conventional concrete
   CPGStableOneEndSeatedCriteria& operator=(const WBFL::Stability::OneEndSeatedCriteria& other);

   /// Compares the values that the user enters
   bool operator==(const CPGStableOneEndSeatedCriteria& other) const;

   TensionLimit& GetTensionLimit();
   const TensionLimit& GetTensionLimit() const;

   void Save(WBFL::System::IStructuredSave* pSave) const;

   /// Throws WBFL::System::XStructuredLoad if the data isn't right. The criteria are then unchanged.
   void Load(WBFL::System::IStructuredLoad* pLoad);
};
