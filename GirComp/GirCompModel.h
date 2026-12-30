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

/// \file GirCompModel.h
/// The GirComp tool's data, calculation, file format, and the text in its grid. It doesn't use MFC, so the
/// unit tests can use it without the program.

#include <EAF\EAFTypes.h>
#include <System\IStructuredLoad.h>
#include <System\IStructuredSave.h>
#include <Units\Units.h>
#include <array>
#include <optional>
#include <string>
#include <vector>

/// An AISC W-shape, in system units
struct RolledSection
{
   std::_tstring Name;
   Float64 Area;
   Float64 D;
   Float64 wFlange;
   Float64 I;
};

/// All the rolled sections, in the order of the grid's list
const std::vector<RolledSection>& GetRolledSections();

/// Returns nullptr if there is no section with this name
const RolledSection* FindRolledSection(const std::_tstring& name);

/// Section properties of a built-up steel girder
struct GirderProperties
{
   Float64 Area = 0;
   Float64 I = 0;
   Float64 Yt = 0;
   Float64 Yb = 0;
   Float64 St = 0;
   Float64 Sb = 0;
   Float64 QTopFlange = 0;
   Float64 QBottomFlange = 0;
};

/// Section properties of a girder with its slab.
///
/// M/S is a stress in the material that the section is transformed to, so steel and concrete each have their own values.
/// Those for concrete are N times larger. Older versions only reported I, St and Sb for concrete, without saying so.
/// The first moments of area, Q, are for steel.
struct CompositeGirderProperties
{
   /// The composite section, transformed to one material
   struct Transformed
   {
      Float64 I = 0;
      Float64 St = 0;   ///< For the top of the girder
      Float64 Sb = 0;   ///< For the bottom of the girder
   };

   Transformed Steel;    ///< The slab is transformed to steel. For stresses in the girder
   Transformed Concrete; ///< The girder is transformed to concrete. For stresses in the slab
   Float64 SSlab = 0;    ///< For the top of the slab, transformed to concrete
   Float64 Yt = 0;   ///< Centroid to the top of the girder
   Float64 Yslab = 0; ///< Centroid to the top of the slab
   Float64 Yb = 0;   ///< Centroid to the bottom of the girder
   Float64 QSlab = 0;
   Float64 QSlabAndTopFlange = 0; ///< Only for a built-up girder
   Float64 QBottomFlange = 0;     ///< Only for a built-up girder
};

/// A steel girder with a concrete slab, in system units. The figure in the input panel shows the dimensions.
/// The default values are the girder in a new document.
struct CompositeGirder
{
   enum class BeamType { Rolled, General, BuiltUp }; // in the order of the grid's list

   static constexpr Float64 MaxValue = 1000.0; ///< [m, m2, m4] more than any girder, and small enough to compute with
   static constexpr std::size_t ModularRatioCount = 3;

   CompositeGirder();

   BeamType Type;

   std::_tstring RolledSectionName; ///< Only for a rolled section

   Float64 Area; ///< Not for a built-up girder
   Float64 I;    ///< Not for a built-up girder

   Float64 D;    ///< Depth of the web for a built-up girder, otherwise depth of the girder
   Float64 tWeb; ///< Only for a built-up girder
   Float64 wTopFlange; ///< Also the width of the haunch
   Float64 tTopFlange; ///< Only for a built-up girder
   Float64 wBotFlange; ///< Only for a built-up girder
   Float64 tBotFlange; ///< Only for a built-up girder

   Float64 wSlab;
   Float64 tSlab;
   Float64 G;    ///< Depth of the haunch

   std::array<Float64, ModularRatioCount> N; ///< Modular ratios, Egirder/Eslab

   /// Takes the properties of a rolled section
   void SetRolledSection(const RolledSection& section);

   /// Sets the values that this type of girder doesn't use to zero, so they can't be mistaken for data
   void ClearUnusedValues();

   /// Says for the user what is wrong if the properties can't be computed. No value if the girder is all right.
   std::optional<std::_tstring> FindError() const;

   Float64 GetGirderDepth() const;

   /// Properties of the steel girder. Only for a built-up girder that has no error (see FindError).
   [[nodiscard]] GirderProperties ComputeGirderProperties() const;

   /// Properties of the girder with its slab, for one of the modular ratios. No value if the neutral axis is
   /// above the girder. The girder must have no error (see FindError).
   [[nodiscard]] std::optional<CompositeGirderProperties> ComputeCompositeProperties(std::size_t modularRatio) const;

   bool operator==(const CompositeGirder&) const = default;
};

/// The grid's columns and the text in its cells.
///
/// Headings, reading, checking and filling all use the one list of columns, so they can't disagree about
/// which column is which. Columns are counted from 0 here; the grid's column 0 has the row numbers.
namespace GirCompGrid
{
   enum class Unit { None, Area, MomentOfInertia, ComponentDim };

   /// How a type of girder uses a column
   enum class Use
   {
      Hidden, ///< The value has no meaning for this type
      Shown,  ///< The value comes from the rolled section
      Entered
   };

   struct Column
   {
      LPCTSTR Group;  ///< Heading over a group of columns. Empty if it is the same as the column before.
      LPCTSTR Name;
      Unit Units;
      bool bCanBeZero;
      std::array<Use, 3> Uses; ///< for each CompositeGirder::BeamType
      Float64* (*pGetValue)(CompositeGirder&); ///< nullptr for the type and the shape
   };

   constexpr std::size_t TypeColumn = 0;
   constexpr std::size_t ShapeColumn = 1;

   extern const std::array<Column, 17> Columns;

   Use GetUse(CompositeGirder::BeamType type, std::size_t column);

   /// The group and the name, for messages: there are three columns with the name "width"
   std::_tstring GetFullName(std::size_t column);

   std::_tstring GetHeading(std::size_t column, const WBFL::Units::IndirectMeasure& units);

   /// The choices for a cell with a list, separated with new lines. Empty for the other cells.
   std::_tstring GetChoices(std::size_t column);

   /// The text for a cell. A cell with a list has the position in the list.
   std::_tstring GetText(const CompositeGirder& girder, std::size_t column, const WBFL::Units::IndirectMeasure& units);

   /// Reads a cell. A cell with a list can have the position in the list or the name. If the text isn't right,
   /// returns false, says why for the user in pError, and the girder is unchanged.
   bool SetText(CompositeGirder& girder, std::size_t column, LPCTSTR text, const WBFL::Units::IndirectMeasure& units, std::_tstring* pError);
}

/// The girders in a document
class CGirCompModel
{
public:
   std::vector<CompositeGirder> Girders{ CompositeGirder() };

   /// Writes the girders. The display units are saved with them.
   void Save(WBFL::System::IStructuredSave* pSave, WBFL::EAF::UnitMode unitMode) const;

   /// Reads girders and returns the display units saved with them. A girder with an error is read, so the user
   /// can correct it. Throws WBFL::System::XStructuredLoad if the file isn't right; this model is then unchanged.
   [[nodiscard]] WBFL::EAF::UnitMode Load(WBFL::System::IStructuredLoad* pLoad);
};
