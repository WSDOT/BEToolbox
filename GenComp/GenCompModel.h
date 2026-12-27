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

/// \file GenCompModel.h
/// The GenComp tool's data and calculation, and the text in its grids. It doesn't use MFC, so the unit tests
/// can use it without the program.

#include <WBFLTypes.h>
#include <GeomModel\ShapeProperties.h>
#include <Units\Units.h>
#include <optional>
#include <string>
#include <vector>

/// A corner of a shape, in system units
struct GenCompPoint
{
   Float64 X = 0;
   Float64 Y = 0;
   bool operator==(const GenCompPoint&) const = default;
};

/// A basic section and a composite piece. A new model has no points.
struct GenCompModel
{
   Float64 ModularRatio = 1.0;             ///< Ecomposite/Ebasic
   std::vector<GenCompPoint> BasicSection;
   std::vector<GenCompPoint> CompositePiece; ///< Can be empty

   /// Says for the user what is wrong if the properties can't be computed. No value if everything is all right.
   std::optional<std::_tstring> FindError() const;

   /// The properties can only be computed if FindError returns no value
   [[nodiscard]] WBFL::Geometry::ShapeProperties ComputeBasicProperties() const;
   [[nodiscard]] WBFL::Geometry::ShapeProperties ComputeCompositeProperties() const;

   bool operator==(const GenCompModel&) const = default;
};

/// The text in the grids' cells
namespace GenCompGrid
{
   std::_tstring GetText(Float64 value, const WBFL::Units::Length& unit);

   /// Reads a cell. If the text isn't a number, returns false and value is unchanged.
   bool ParseText(LPCTSTR text, const WBFL::Units::Length& unit, Float64& value);
}
