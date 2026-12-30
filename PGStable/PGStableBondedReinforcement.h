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

#include "PGStableLongitudinalRebarData.h"
#include <GenericBridgeModel/RebarLayout.h>
#include <Stability/StabilityProblem.h>

/// @brief Gives the stability analysis of a prismatic girder its section and its bars, for the higher tension stress limit
class CPGStableBondedReinforcement : public WBFL::Stability::IAlternateTensStressDataProvider
{
public:
   /// @param shape the girder section. It is the same along the girder.
   /// @param rebar the bars. They are developed everywhere. The cover of a row is measured from its own face.
   CPGStableBondedReinforcement(const WBFL::Geometry::Shape& shape, const CPGStableLongitudinalRebarData& rebar);

   std::shared_ptr<const WBFL::Geometry::Shape> GetGirderShape(Float64 Xs) const override;
   WBFL::GenericBridge::RebarSection GetRebarSection(Float64 Xs) const override;

private:
   std::shared_ptr<const WBFL::Geometry::Shape> m_Shape;
   WBFL::GenericBridge::RebarSection m_Bars;
};
