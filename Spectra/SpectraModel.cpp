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

#include <WBFLTypes.h>
#include "SpectraModel.h"
#include <Math\PiecewiseFunction.h>
#include <System\CheckedRead.h>
#include <System\Checks.h>
#include <cfloat>
#include <fstream>

using namespace WBFL::System;

namespace SiteFactors
{
   const Table& GetTable(SpecificationType specification, Period period)
   {
      // Every row has the factors for a site class, A to E. Each has one for every acceleration in the first row.

      // WSDOT BDM Table 3.4.2.3-1A, Fpga
      static const Table bdmZero{ { 0.1, 0.2, 0.3, 0.4, 0.5, 0.6 }, { {
         { 0.8, 0.8, 0.8, 0.8, 0.8, 0.8 },
         { 0.9, 0.9, 0.9, 0.9, 0.9, 0.9 },
         { 1.3, 1.2, 1.2, 1.2, 1.2, 1.2 },
         { 1.6, 1.4, 1.3, 1.2, 1.1, 1.1 },
         { 2.4, 1.9, 1.6, 1.4, 1.2, 1.1 } } } };

      // WSDOT BDM Table 3.4.2.3-1B, Fa, for the 0.2 sec period
      static const Table bdmShort{ { 0.25, 0.50, 0.75, 1.00, 1.25, 1.50 }, { {
         { 0.8, 0.8, 0.8, 0.8, 0.8, 0.8 },
         { 0.9, 0.9, 0.9, 0.9, 0.9, 0.9 },
         { 1.3, 1.3, 1.2, 1.2, 1.2, 1.2 },
         { 1.6, 1.4, 1.2, 1.1, 1.0, 1.0 },
         { 2.4, 1.7, 1.3, 1.0, 0.9, 0.9 } } } };

      // WSDOT BDM Table 3.4.2.3.2, Fv, for the 1.0 sec period
      static const Table bdmLong{ { 0.1, 0.2, 0.3, 0.4, 0.5, 0.6 }, { {
         { 0.8, 0.8, 0.8, 0.8, 0.8, 0.8 },
         { 0.8, 0.8, 0.8, 0.8, 0.8, 0.8 },
         { 1.5, 1.5, 1.5, 1.5, 1.5, 1.4 },
         { 2.4, 2.2, 2.0, 1.9, 1.8, 1.7 },
         { 4.2, 3.3, 2.8, 2.4, 2.2, 2.0 } } } };

      // LRFD 3.10.3.2 and Guide Specifications 3.4.2.3 have the same tables
      static const Table aashtoZero{ { 0.1, 0.2, 0.3, 0.4, 0.5 }, { {
         { 0.8, 0.8, 0.8, 0.8, 0.8 },
         { 1.0, 1.0, 1.0, 1.0, 1.0 },
         { 1.2, 1.2, 1.1, 1.0, 1.0 },
         { 1.6, 1.4, 1.2, 1.1, 1.0 },
         { 2.5, 1.7, 1.2, 0.9, 0.9 } } } };

      static const Table aashtoShort{ { 0.25, 0.50, 0.75, 1.00, 1.25 }, aashtoZero.Factors };

      static const Table aashtoLong{ { 0.1, 0.2, 0.3, 0.4, 0.5 }, { {
         { 0.8, 0.8, 0.8, 0.8, 0.8 },
         { 1.0, 1.0, 1.0, 1.0, 1.0 },
         { 1.7, 1.6, 1.5, 1.4, 1.3 },
         { 2.4, 2.0, 1.8, 1.6, 1.5 },
         { 3.5, 3.2, 2.8, 2.4, 2.4 } } } };

      const bool bBDM = (specification == WSDOT_BDM);
      switch (period)
      {
      case Period::Zero: return bBDM ? bdmZero : aashtoZero;
      case Period::Short: return bBDM ? bdmShort : aashtoShort;
      default: return bBDM ? bdmLong : aashtoLong;
      }
   }

   Float64 GetFactor(SpecificationType specification, Period period, SiteClass siteClass, Float64 acceleration)
   {
      const auto& table = GetTable(specification, period);
      PRECONDITION_INDEX(siteClass, table.Factors.size());
      const auto& factors = table.Factors[siteClass];

      WBFL::Math::PiecewiseFunction function;
      function.SetOutOfRangeBehavior(WBFL::Math::PiecewiseFunction::OutOfRangeBehavior::ExtendOuterValue);
      for (std::size_t i = 0; i < factors.size(); i++)
         function.AddPoint(table.Accelerations[i], factors[i]);
      return function.Evaluate(acceleration);
   }
}

std::optional<CSeismicHazardMap> CSeismicHazardMap::Load(const std::filesystem::path& file)
{
   std::vector<SpectralValues> values(SPECTRAL_VALUE_COUNT);
   const std::streamsize size = values.size() * sizeof(SpectralValues);

   std::ifstream ifile(file, std::ios::binary);
   ifile.read(reinterpret_cast<char*>(values.data()), size);
   if (!ifile || ifile.gcount() != size || ifile.peek() != std::ifstream::traits_type::eof())
      return std::nullopt;

   auto isAt = [](const SpectralValues& value, Float64 lat, Float64 lng) { return abs(value.lat - lat) < 1.0e-6 && abs(value.lng - lng) < 1.0e-6; };
   if (!isAt(values.front(), MAX_LATITUDE, MIN_LONGITUDE) || !isAt(values.back(), MIN_LATITUDE, MAX_LONGITUDE))
      return std::nullopt;

   return CSeismicHazardMap(std::move(values));
}

CSeismicHazardMap::CSeismicHazardMap(std::vector<SpectralValues> values) :
   m_Values(std::move(values))
{
   PRECONDITION(m_Values.size() == SPECTRAL_VALUE_COUNT);
}

bool CSeismicHazardMap::IsOnMap(Float64 lat, Float64 lng)
{
   return MIN_LATITUDE <= lat && lat <= MAX_LATITUDE && MIN_LONGITUDE <= lng && lng <= MAX_LONGITUDE; // false for NaN
}

CSeismicHazardMap::Accelerations CSeismicHazardMap::GetAccelerations(Float64 lat, Float64 lng) const
{
   PRECONDITION(IsOnMap(lat, lng));
   Accelerations accelerations;
   GetSpectralValues(lat, lng, m_Values.data(), &accelerations.S1, &accelerations.Ss, &accelerations.PGA);
   return accelerations;
}

CSpectraModel::Result CSpectraModel::ComputeSpectra(const CSeismicHazardMap& map, CResponseSpectra* pSpectra) const
{
   PRECONDITION_NOT_NULL(pSpectra);

   if (!CSeismicHazardMap::IsOnMap(Latitude, Longitude))
      return Result::InvalidLocation;

   if (Class == scF)
      return Result::SiteSpecific; // the specifications don't have site factors for this class, whatever the acceleration is

   const auto acc = map.GetAccelerations(Latitude, Longitude);
   pSpectra->Init(acc.PGA, acc.Ss, acc.S1,
      SiteFactors::GetFactor(Specification, SiteFactors::Period::Zero, Class, acc.PGA),
      SiteFactors::GetFactor(Specification, SiteFactors::Period::Short, Class, acc.Ss),
      SiteFactors::GetFactor(Specification, SiteFactors::Period::Long, Class, acc.S1));
   return Result::OK;
}

LPCTSTR CSpectraModel::GetDescription(Result result)
{
   switch (result)
   {
   case Result::InvalidLocation: return _T("Site Coordinates are invalid.");
   case Result::SiteSpecific: return _T("Site Specific analysis is required.");
   default: return _T("OK");
   }
}

LPCTSTR CSpectraModel::GetDescription(SpecificationType specification)
{
   switch (specification)
   {
   case WSDOT_BDM: return _T("WSDOT Bridge Design Manual");
   case AASHTO_LRFD: return _T("AASHTO LRFD Bridge Design Specifications, 8th Edition");
   case AASHTO_SEISMIC: return _T("AASHTO Guide Specifications for LRFD Seismic Bridge Design, 2nd Edition");
   }
   CHECK(false); // is there a new specification?
   return _T("");
}

LPCTSTR CSpectraModel::GetDescription(SiteClass siteClass)
{
   static const LPCTSTR descriptions[] = { _T("Hard Rock"), _T("Rock"), _T("Very Dense Soil and Soft Rock"), _T("Stiff Soil"), _T("Soft Clay Soil"), _T("Site Specific") };
   PRECONDITION_INDEX(siteClass, std::size(descriptions));
   return descriptions[siteClass];
}

LPCTSTR CSpectraModel::GetName(SiteClass siteClass)
{
   static const LPCTSTR names[] = { _T("A"), _T("B"), _T("C"), _T("D"), _T("E"), _T("F") };
   PRECONDITION_INDEX(siteClass, std::size(names));
   return names[siteClass];
}

void CSpectraModel::Export(std::ostream& os, const CResponseSpectra& spectra, const std::_tstring& date) const
{
   auto narrow = [](const std::_tstring& text) // all the text here is ASCII
   {
      std::string result;
      for (auto c : text) result += static_cast<char>(c);
      return result;
   };

   os << "$ This response spectrum created by BridgeLink-BEToolbox-Spectra, " << narrow(date) << '\n';
   os << "$ Site Coordinates: " << Latitude << "\xB0 N, " << -Longitude << "\xB0 W" << '\n'; // B0 is the degree sign
   os << "$ Site Soil Classification: Site Class " << narrow(GetName(Class)) << " - " << narrow(GetDescription(Class)) << '\n';
   os << "$ Frequency (Hz)   Acceleration (g)" << '\n';

   const auto values = spectra.GetSpectraValues(SPECTRUM_MAX_PERIOD, SPECTRUM_STEP_SIZE);
   for (auto value = values.rbegin(); value != values.rend(); value++) // from the lowest frequency
   {
      const auto& [period, Sa] = *value;
      os << (period == 0 ? DBL_MAX : 1 / period) << '\t' << Sa << '\n';
   }
}

namespace
{
   const TCHAR* const UnitName = _T("Spectra");
   constexpr Float64 CurrentVersion = 2.0; // version 2 added the specification
}

void CSpectraModel::Save(IStructuredSave* pSave) const
{
   PRECONDITION_NOT_NULL(pSave);
   pSave->BeginUnit(UnitName, CurrentVersion);
   pSave->Property(_T("Specification"), static_cast<Int32>(Specification));
   pSave->Property(_T("Latitude"), Latitude);
   pSave->Property(_T("Longitude"), Longitude);
   pSave->Property(_T("SiteClass"), static_cast<Int32>(Class));
   pSave->EndUnit(); // Spectra
}

void CSpectraModel::Load(IStructuredLoad* pLoad)
{
   PRECONDITION_NOT_NULL(pLoad);

   const auto version = BeginRequiredUnit(pLoad, UnitName);
   if (version != 1.0 && version != CurrentVersion)
      THROW_LOAD(BadVersion, pLoad);

   CSpectraModel model;
   if (1.0 < version)
      model.Specification = ReadEnum(pLoad, _T("Specification"), { WSDOT_BDM, AASHTO_LRFD, AASHTO_SEISMIC });
   model.Latitude = Read<Float64>(pLoad, _T("Latitude"));
   model.Longitude = Read<Float64>(pLoad, _T("Longitude"));
   model.Class = ReadEnum(pLoad, _T("SiteClass"), { scA, scB, scC, scD, scE, scF });
   if (!pLoad->EndUnit()) // Spectra
      THROW_LOAD(InvalidFileFormat, pLoad);

   *this = model;
}
