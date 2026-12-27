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

#include "GenCompModel.h"
#include <GeomModel\ElasticProperties.h>
#include <GeomModel\Polygon.h>
#include <GeomModel\Section.h>
#include <System\Checks.h>
#include <System\Tokenizer.h>
#include <Units\Convert.h>
#include <algorithm>
#include <cmath>

namespace
{
   constexpr Float64 MaxCoordinate = 1.0e6; // [m] more than any section, and small enough to compute with
   constexpr Float64 MinArea = 1.0e-9;      // [m2] points on a line have no area, but can have a rounding error

   bool IsCoordinate(Float64 value) { return std::fabs(value) <= MaxCoordinate; } // false for NaN

   WBFL::Geometry::Polygon CreatePolygon(const std::vector<GenCompPoint>& points)
   {
      WBFL::Geometry::Polygon polygon;
      for (const auto& point : points)
         polygon.AddPoint(point.X, point.Y);
      return polygon;
   }

   std::optional<std::_tstring> FindShapeError(const std::vector<GenCompPoint>& points, const std::_tstring& name)
   {
      if (points.size() < 3)
         return _T("The ") + name + _T(" must have three points or more.");

      if (!std::all_of(points.begin(), points.end(), [](const auto& point) { return IsCoordinate(point.X) && IsCoordinate(point.Y); }))
         return _T("A coordinate of the ") + name + _T(" is too large.");

      if (!(MinArea < std::fabs(CreatePolygon(points).GetProperties().GetArea())))
         return _T("The ") + name + _T(" has no area. Its points must go around the section in order.");

      return std::nullopt;
   }
}

std::optional<std::_tstring> GenCompModel::FindError() const
{
   if (!(0 <= ModularRatio && ModularRatio <= 1000))
      return _T("The modular ratio must be from 0 to 1000.");

   if (auto error = FindShapeError(BasicSection, _T("basic section")))
      return error;

   if (!CompositePiece.empty())
      return FindShapeError(CompositePiece, _T("composite piece"));

   return std::nullopt;
}

WBFL::Geometry::ShapeProperties GenCompModel::ComputeBasicProperties() const
{
   PRECONDITION(!FindError().has_value());
   return CreatePolygon(BasicSection).GetProperties();
}

WBFL::Geometry::ShapeProperties GenCompModel::ComputeCompositeProperties() const
{
   PRECONDITION(!FindError().has_value());
   using ComponentType = WBFL::Geometry::SectionComponent::ComponentType;

   // Stiffness relative to the basic section
   WBFL::Geometry::Section section;
   section.AddComponent(CreatePolygon(BasicSection), 1.0, 1.0, 0.0, 0.0, ComponentType::Structural);
   section.AddComponent(CreatePolygon(CompositePiece), ModularRatio, 1.0, 0.0, 0.0, ComponentType::Structural);
   return section.GetElasticProperties().TransformProperties(1.0);
}

namespace GenCompGrid
{
   std::_tstring GetText(Float64 value, const WBFL::Units::Length& unit)
   {
      TCHAR text[64];
      _stprintf_s(text, _T("%.13g"), WBFL::Units::ConvertFromSysUnits(value, unit));
      return text;
   }

   bool ParseText(LPCTSTR text, const WBFL::Units::Length& unit, Float64& value)
   {
      PRECONDITION_NOT_NULL(text);
      Float64 number;
      if (!WBFL::System::Tokenizer::ParseDouble(text, &number))
         return false;

      number = WBFL::Units::ConvertToSysUnits(number, unit);
      if (!IsCoordinate(number))
         return false;

      value = number;
      return true;
   }
}
