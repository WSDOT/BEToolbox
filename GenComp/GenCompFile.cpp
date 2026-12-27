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

// This file doesn't use the precompiled header (stdafx.h), because the unit test project compiles it too

#include <WBFLTypes.h>
#include "GenCompFile.h"
#include <GenComp.h>
#include <System\XStructuredLoad.h>
#include <Units\UnitsXML.h>
#include <cmath>

namespace
{
   Float64 CheckValue(Float64 value)
   {
      if (!std::isfinite(value)) // XML has INF and NaN
         THROW_LOAD(BadValue, nullptr);
      return value;
   }

   std::vector<GenCompPoint> ReadShape(const ShapeType& shape)
   {
      std::vector<GenCompPoint> points;
      for (const auto& point : shape.Point())
         points.push_back({ CheckValue(point.X()), CheckValue(point.Y()) });
      return points;
   }

   void WriteShape(const std::vector<GenCompPoint>& points, ShapeType& shape)
   {
      for (const auto& point : points)
         shape.Point().push_back(PointType(point.X, point.Y));
   }
}

WBFL::EAF::UnitMode LoadGenCompFile(const std::filesystem::path& file, GenCompModel& model)
{
   // the coordinates are converted from the file's units to system units
   const auto genComp = CreateGenCompModel(file.c_str(), WBFL::Units::UnitsXML::CreateSystemUnitManager());

   GenCompModel loaded;
   loaded.ModularRatio = CheckValue(genComp->ModularRatio());
   loaded.BasicSection = ReadShape(genComp->PrimaryShape());
   loaded.CompositePiece = ReadShape(genComp->SecondaryShape());

   model = std::move(loaded);
   return genComp->Units() == ::UnitMode::SI ? WBFL::EAF::UnitMode::SI : WBFL::EAF::UnitMode::US;
}

void SaveGenCompFile(const std::filesystem::path& file, const GenCompModel& model, WBFL::EAF::UnitMode unitMode)
{
   // A new object every time. One that was read can have a declaration of units that no longer fits its values.
   const auto genComp = CreateGenCompModel();
   genComp->Units(unitMode == WBFL::EAF::UnitMode::SI ? ::UnitMode::SI : ::UnitMode::US);
   genComp->ModularRatio(model.ModularRatio);
   WriteShape(model.BasicSection, genComp->PrimaryShape());
   WriteShape(model.CompositePiece, genComp->SecondaryShape());
   SaveGenCompModel(file.c_str(), *genComp);
}
