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

/// \file SpectraModel.h
/// The Spectra tool's data, calculation and files. It doesn't use MFC, so the unit tests can use it without
/// the program.

#include "ResponseSpectra.h"
#include "..\SpectraBuilder\SpectraValues.h"
#include <System\IStructuredLoad.h>
#include <System\IStructuredSave.h>
#include <array>
#include <filesystem>
#include <iosfwd>
#include <optional>
#include <string>
#include <vector>

/// Site factors from the specifications: they adjust the hazard map's accelerations for the site's soil
namespace SiteFactors
{
   enum class Period { Zero, Short, Long }; ///< Fpga, Fa and Fv

   /// A table from a specification. Between the accelerations, the factors are interpolated. Outside of them,
   /// they are the first or last factor.
   struct Table
   {
      std::vector<Float64> Accelerations;
      std::array<std::vector<Float64>, 5> Factors; ///< for site classes A to E. There are none for F.
   };

   const Table& GetTable(SpecificationType specification, Period period);
   Float64 GetFactor(SpecificationType specification, Period period, SiteClass siteClass, Float64 acceleration);
}

/// The 2014 USGS seismic hazard map, 7% probability of exceedance in 75 years
class CSeismicHazardMap
{
public:
   /// Reads the map. No value if the file can't be read or isn't the map.
   static std::optional<CSeismicHazardMap> Load(const std::filesystem::path& file);

   /// \param values One for each point of the map's grid, row by row from the north west corner
   explicit CSeismicHazardMap(std::vector<SpectralValues> values);

   /// \param lng Longitude, less than zero for west
   static bool IsOnMap(Float64 lat, Float64 lng);

   struct Accelerations { Float64 PGA, Ss, S1; };

   /// The location must be on the map
   Accelerations GetAccelerations(Float64 lat, Float64 lng) const;

private:
   std::vector<SpectralValues> m_Values;
};

/// The input for a response spectrum. The default values are the ones in a new document.
class CSpectraModel
{
public:
   SpecificationType Specification = WSDOT_BDM;

   // the Bridge Office, 7345 Linderson Way SW, Tumwater, WA 98501
   Float64 Latitude = 46.981394;
   Float64 Longitude = -122.91888; ///< less than zero for west

   SiteClass Class = scB;

   enum class Result { OK, InvalidLocation, SiteSpecific };

   /// Computes the design response spectrum. pSpectra is only changed if the result is OK.
   [[nodiscard]] Result ComputeSpectra(const CSeismicHazardMap& map, CResponseSpectra* pSpectra) const;

   /// Says for the user why there is no spectrum
   static LPCTSTR GetDescription(Result result);
   static LPCTSTR GetDescription(SpecificationType specification);
   static LPCTSTR GetDescription(SiteClass siteClass);
   static LPCTSTR GetName(SiteClass siteClass); ///< A to F

   /// Writes the spectrum for CSiBridge: frequency and acceleration, in lines after comments that start with $
   void Export(std::ostream& os, const CResponseSpectra& spectra, const std::_tstring& date) const;

   void Save(WBFL::System::IStructuredSave* pSave) const;

   /// Reads a model. A location that isn't on the map is read, so the user can correct it.
   /// Throws WBFL::System::XStructuredLoad if the file isn't right; this model is then unchanged.
   void Load(WBFL::System::IStructuredLoad* pLoad);

   bool operator==(const CSpectraModel&) const = default;
};
