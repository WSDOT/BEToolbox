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

#include "UltColModel.h"
#include <System\CheckedRead.h>
#include <System\Checks.h>
#include <Units\Convert.h>

using WBFL::System::Read;

namespace
{
   const TCHAR* const UnitName = _T("UltCol");

   // Version 1.0: first version
   // Version 2.0: added ecl and etl
   constexpr Float64 CurrentVersion = 2.0;

   // More than any real column, and small enough to compute with
   constexpr Float64 MaxDiameter = 1000.0; // [m]
   constexpr Float64 MaxStress = 1.0e12;   // [Pa]

   // all are false for NaN
   bool IsInRange(Float64 value, Float64 max) { return 0 <= value && value <= max; }
   bool IsStress(Float64 value) { return 0 < value && value <= MaxStress; }
}

CUltColModel::CUltColModel() :
   CompressionStrainLimit(0.0020),
   TensionStrainLimit(0.0050)
{
   using WBFL::Units::ConvertToSysUnits;
   using Measure = WBFL::Units::Measure;
   Column.SetDiameter(ConvertToSysUnits(72.0, Measure::Inch));
   Column.SetCover(ConvertToSysUnits(2.0, Measure::Inch));
   Column.SetAs(ConvertToSysUnits(10.0, Measure::Inch2));
   Column.SetFc(ConvertToSysUnits(4.0, Measure::KSI));
   Column.SetFy(ConvertToSysUnits(60.0, Measure::KSI));
   Column.SetEs(ConvertToSysUnits(29000.0, Measure::KSI));
}

std::optional<std::_tstring> CUltColModel::FindError() const
{
   const Float64 diameter = Column.GetDiameter();
   if (!(0 < diameter && diameter <= MaxDiameter))
      return _T("The diameter must be greater than zero, and not more than 1000 m (3280 ft).");

   if (!IsStress(Column.GetFc()) || !IsStress(Column.GetFy()) || !IsStress(Column.GetEs()))
      return _T("The concrete strength, and the yield strength and modulus of elasticity of the reinforcement, must be greater than zero, and not more than 1,000,000 MPa (145,000 ksi).");

   if (!(0 <= Column.GetCover() && Column.GetCover() < diameter / 2))
      return _T("The cover must be zero or more, and less than half of the diameter.");

   if (!(0 <= Column.GetAs() && Column.GetAs() < M_PI * diameter * diameter / 4))
      return _T("The area of reinforcement must be zero or more, and less than the area of the column.");

   if (!IsInRange(CompressionStrainLimit, 1.0) || !IsInRange(TensionStrainLimit, 1.0) || TensionStrainLimit < CompressionStrainLimit)
      return _T("The strain limits must be from 0 to 1, and the tension limit can't be less than the compression limit.");

   return std::nullopt;
}

std::vector<UltColPoint> CUltColModel::ComputeInteraction() const
{
   PRECONDITION(!FindError().has_value());

   // The library gives (moment, axial force) with tension positive
   std::vector<std::pair<Float64, Float64>> nominal, factored;
   Column.ComputeInteraction(PointCount, CompressionStrainLimit, TensionStrainLimit, nominal, factored);
   CHECK(nominal.size() == factored.size());

   std::vector<UltColPoint> points;
   points.reserve(nominal.size());
   for (std::size_t i = 0; i < nominal.size(); i++)
   {
      const auto [Mn, Pn] = nominal[i];
      const auto [Mr, Pr] = factored[i];
      const Float64 phi = Pn != 0 ? Pr / Pn : Mr / Mn; // the axial force can be zero
      points.push_back({ Mn, -Pn, phi, Mr, -Pr });
   }
   return points;
}

void CUltColModel::Save(WBFL::System::IStructuredSave* pSave, WBFL::EAF::UnitMode unitMode) const
{
   PRECONDITION_NOT_NULL(pSave);
   pSave->BeginUnit(UnitName, CurrentVersion);
   pSave->Property(_T("Units"), static_cast<Int32>(unitMode));
   pSave->Property(_T("Diameter"), Column.GetDiameter());
   pSave->Property(_T("Cover"), Column.GetCover());
   pSave->Property(_T("As"), Column.GetAs());
   pSave->Property(_T("fc"), Column.GetFc());
   pSave->Property(_T("fy"), Column.GetFy());
   pSave->Property(_T("Es"), Column.GetEs());
   pSave->Property(_T("ecl"), CompressionStrainLimit);
   pSave->Property(_T("etl"), TensionStrainLimit);
   pSave->EndUnit();
}

WBFL::EAF::UnitMode CUltColModel::Load(WBFL::System::IStructuredLoad* pLoad)
{
   PRECONDITION_NOT_NULL(pLoad);

   const auto version = WBFL::System::BeginRequiredUnit(pLoad, UnitName);
   if (!(1.0 <= version && version <= CurrentVersion))
      THROW_LOAD(BadVersion, pLoad);

   CUltColModel model; // what an older file doesn't have is as in a new document
   const auto unitMode = WBFL::System::ReadEnum(pLoad, _T("Units"), { WBFL::EAF::UnitMode::SI, WBFL::EAF::UnitMode::US });
   model.Column.SetDiameter(Read<Float64>(pLoad, _T("Diameter")));
   model.Column.SetCover(Read<Float64>(pLoad, _T("Cover")));
   model.Column.SetAs(Read<Float64>(pLoad, _T("As")));
   model.Column.SetFc(Read<Float64>(pLoad, _T("fc")));
   model.Column.SetFy(Read<Float64>(pLoad, _T("fy")));
   model.Column.SetEs(Read<Float64>(pLoad, _T("Es")));
   if (1.0 < version)
   {
      model.CompressionStrainLimit = Read<Float64>(pLoad, _T("ecl"));
      model.TensionStrainLimit = Read<Float64>(pLoad, _T("etl"));
   }

   if (!pLoad->EndUnit())
      THROW_LOAD(InvalidFileFormat, pLoad);

   *this = model;
   return unitMode;
}
