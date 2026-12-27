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

/// \file CurvelModel.h
/// The input for a vertical curve and the calculation of its elevations. No MFC.
///
/// Values are in system units. Stations are along the "L" Line. An offset is less than zero left of the line it
/// is measured from, for an observer looking ahead on station. A crown slope is less than zero if the roadway
/// falls away from the crown.

#include <WBFLTypes.h>
#include <Units\Convert.h>
#include <array>
#include <optional>
#include <string>
#include <vector>

struct IndividualStation
{
   Float64 Station{ 0.0 };
   Float64 Offset{ 0.0 }; ///< from the crown point

   bool operator==(const IndividualStation&) const = default;
};

struct StationRange
{
   static constexpr IndexType MaxSpaces = 10000;

   Float64 StartStation{ 0.0 };
   Float64 EndStation{ 0.0 };
   IndexType nSpaces{ 0 }; ///< Only the start station is used if this is zero
   Float64 Offset{ 0.0 }; ///< from the crown point

   bool operator==(const StationRange&) const = default;
};

struct SuperelevationProfilePoint
{
   Float64 Station{ 0.0 };
   Float64 LeftSlope{ 0.0 };
   Float64 RightSlope{ 0.0 };

   bool operator==(const SuperelevationProfilePoint&) const = default;
};

struct SkewLine
{
   enum Type
   {
      RadialFromCrownLine, ///< The offset is normal to the crown line, and measured from it
      AlongSkewFromLLine ///< The offset is along the skew line, and measured from the "L" Line
   };

   Float64 Station{ 0.0 }; ///< where the skew line crosses the "L" Line
   Type OffsetType{ RadialFromCrownLine };
   Float64 Offset{ 0.0 }; ///< depends on OffsetType
   std::_tstring strSkewAngle{ _T("00 00 00") }; ///< as the user entered it, see WBFL::COGO::Angle::FromString
   Float64 Radius{ 0.0 }; ///< of the "L" Line. Zero if it is straight, more than zero if it curves to the right.
   Float64 CrownOffset{ 0.0 }; ///< from the crown point to the "L" Line, normal to the "L" Line

   bool operator==(const SkewLine&) const = default;
};

/// The results at a station
struct CurvelPoint
{
   Float64 Station{ 0.0 };
   Float64 ProfileElevation{ 0.0 }; ///< on the profile grade line
   Float64 Grade{ 0.0 };
   Float64 Offset{ 0.0 }; ///< from the crown point
   Float64 Elevation{ 0.0 }; ///< at the offset
   Float64 LeftSlope{ 0.0 };
   Float64 RightSlope{ 0.0 };
};

struct CurvelSkewResult
{
   Float64 SkewAngle{ 0.0 };
   Float64 SkewDistance{ 0.0 }; ///< along the skew line, from the "L" Line
   CurvelPoint Point; ///< at the end of the skew distance
};

struct CurvelResults
{
   CurvelPoint BVC, EVC, Low, High; ///< on the crown line
   std::vector<CurvelPoint> IndividualStations;
   std::vector<std::vector<CurvelPoint>> StationRanges;
   std::vector<CurvelSkewResult> SkewLines;
};

class CurvelModel
{
public:
   // The vertical curve is symmetric about the PVI
   Float64 EntryGrade{ 0.0 };
   Float64 ExitGrade{ 0.0 };
   Float64 PVIStation{ 0.0 };
   Float64 PVIElevation{ 0.0 };
   Float64 Length{ 0.0 };

   /// The profile grade offset and the crown slopes below are only used if this is true. The default values are
   /// used if it is false.
   bool bCorrectForSuperelevation{ false };
   Float64 ProfileGradeOffset{ 0.0 }; ///< from the crown point to the profile grade line
   std::array<SuperelevationProfilePoint, 3> Superelevation{ GetDefaultSuperelevation() };

   std::vector<IndividualStation> IndividualStations;
   std::vector<StationRange> StationRanges;
   std::vector<SkewLine> SkewLines;

   bool operator==(const CurvelModel&) const = default;

   static std::array<SuperelevationProfilePoint, 3> GetDefaultSuperelevation();

   /// Finds what is wrong with the vertical curve and the superelevation, in words for the user
   std::optional<std::_tstring> FindRoadwayError() const;

   /// Finds why the elevations can't be computed, in words for the user
   std::optional<std::_tstring> FindError() const;

   /// Computes the elevations. FindError must have found nothing.
   CurvelResults Compute() const;
};
