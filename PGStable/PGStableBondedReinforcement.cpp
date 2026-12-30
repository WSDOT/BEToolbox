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

#include "PGStableBondedReinforcement.h"
#include <GeomModel/Primitives.h>
#include <LRFD/RebarPool.h>
#include <System/Checks.h>

CPGStableBondedReinforcement::CPGStableBondedReinforcement(const WBFL::Geometry::Shape& shape, const CPGStableLongitudinalRebarData& rebar) :
   m_Shape(shape.CreateClone())
{
   using WBFL::GenericBridge::HookType;
   constexpr Float64 extension = 1000.0; // long enough to develop any bar
   const Float64 height = shape.GetBoundingBox().Height();
   for (const auto& row : rebar.RebarRows)
   {
      const auto* pBar = WBFL::LRFD::RebarPool::GetInstance()->GetRebar(rebar.BarType, rebar.BarGrade, row.BarSize);
      PRECONDITION_FOUND(pBar, (int)row.BarSize);
      const auto bar = std::make_shared<WBFL::GenericBridge::Rebar>(*pBar, 0);

      // The analysis wants the center of the bar, down from the top of the girder. The bars must be on their own side of the girder,
      // because the higher tension stress limit is for the face in tension, with the bars on that side.
      const Float64 distance = row.Cover + pBar->GetNominalDimension() / 2;
      const Float64 y = row.Face == CPGStableLongitudinalRebarData::RebarFace::Top ? -distance : distance - height;
      const Float64 left = -(static_cast<Float64>(row.NumberOfBars) - 1.0) * row.BarSpacing / 2.0;
      for (IndexType i = 0; i < row.NumberOfBars; i++)
      {
         m_Bars.push_back({ { left + i * row.BarSpacing, y }, extension, extension, HookType::None, HookType::None, bar });
      }
   }
}

std::shared_ptr<const WBFL::Geometry::Shape> CPGStableBondedReinforcement::GetGirderShape(Float64 /*Xs*/) const
{
   return m_Shape;
}

WBFL::GenericBridge::RebarSection CPGStableBondedReinforcement::GetRebarSection(Float64 /*Xs*/) const
{
   return m_Bars;
}
