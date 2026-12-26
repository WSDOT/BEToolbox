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

#include "BearingModel.h"
#include <EngTools\BearingCalculator.h>
#include <System\CheckedRead.h>
#include <System\Checks.h>
#include <Units\Convert.h>
#include <climits>

using namespace WBFL::EngTools;
using WBFL::System::Read;

namespace
{
   const TCHAR* const UnitName = _T("Bearing");

   // Version 1.0: first version
   // Version 1.1: added Use_External_Plates
   // Version 1.2: added Specification; Analysis_Method_A is now Analysis_Method, with the same values
   constexpr Float64 CurrentVersion = 1.2;

   const TCHAR* const GreaterThanZero = _T("a value greater than zero");
   const TCHAR* const ZeroOrMore = _T("zero or more");

   // both are false for NaN
   bool IsPositive(Float64 value) noexcept { return 0 < value; }
   bool IsZeroOrMore(Float64 value) noexcept { return 0 <= value; }

   // Reads a value and checks it. A bad value in a file is a rejected file, not a programming error.
   Float64 ReadValue(WBFL::System::IStructuredLoad* pLoad, LPCTSTR name, bool (*isValid)(Float64) noexcept, LPCTSTR expected)
   {
      auto value = Read<Float64>(pLoad, name);
      if (!isValid(value))
      {
         auto text = std::to_tstring(value);
         WBFL::System::ThrowLoadError(WBFL::System::XStructuredLoad::Reason::BadValue, pLoad, name, &text, expected, std::source_location::current());
      }
      return value;
   }

   IndexType ReadLayers(WBFL::System::IStructuredLoad* pLoad)
   {
      auto nLayers = WBFL::System::ReadCount(pLoad, _T("n"), INT_MAX);
      if (nLayers == 0)
      {
         std::_tstring text(_T("0"));
         WBFL::System::ThrowLoadError(WBFL::System::XStructuredLoad::Reason::BadValue, pLoad, _T("n"), &text, _T("one or more layers"), std::source_location::current());
      }
      return nLayers;
   }
}

CBearingModel::CBearingModel()
{
   using WBFL::Units::ConvertToSysUnits;
   using Measure = WBFL::Units::Measure;

   Bearing bearing;
   bearing.SetLength(ConvertToSysUnits(11.0, Measure::Inch));
   bearing.SetWidth(ConvertToSysUnits(27.0, Measure::Inch));
   bearing.SetShearModulusMinimum(ConvertToSysUnits(140, Measure::PSI));
   bearing.SetShearModulusMaximum(ConvertToSysUnits(190, Measure::PSI));
   bearing.SetIntermediateLayerThickness(ConvertToSysUnits(0.5, Measure::Inch));
   bearing.SetCoverThickness(ConvertToSysUnits(0.25, Measure::Inch));
   bearing.SetSteelShimThickness(ConvertToSysUnits(0.0747, Measure::Inch));
   bearing.SetYieldStrength(ConvertToSysUnits(36, Measure::KSI));
   bearing.SetFatigueThreshold(ConvertToSysUnits(24, Measure::KSI));
   bearing.SetNumIntLayers(4);
   bearing.SetDensityElastomer(ConvertToSysUnits(74.93, Measure::LbfPerFeet3));
   bearing.SetDensitySteel(ConvertToSysUnits(490.0, Measure::LbfPerFeet3));
   bearing.SetUseExternalPlates(false);

   BearingLoads loads;
   loads.SetDeadLoad(ConvertToSysUnits(86.0, Measure::Kip));
   loads.SetLiveLoad(ConvertToSysUnits(47.0, Measure::Kip));
   loads.SetShearDeformation(ConvertToSysUnits(0.47, Measure::Inch));
   loads.SetRotationX(0.014);
   loads.SetRotationY(0.005);
   loads.SetStaticRotation(0.008);
   loads.SetCyclicRotation(0.006);
   loads.SetFixedTranslationX(true);
   loads.SetFixedTranslationY(false);

   Set(bearing, loads, BearingAnalysisMethod::MethodB, WBFL::LRFD::BDSManager::GetLatestEdition());
}

bool CBearingModel::IsValid(const Bearing& bearing) noexcept
{
   return IsPositive(bearing.GetLength())
      && IsPositive(bearing.GetWidth())
      && IsPositive(bearing.GetShearModulusMinimum())
      && IsPositive(bearing.GetShearModulusMaximum())
      && IsPositive(bearing.GetIntermediateLayerThickness())
      && IsPositive(bearing.GetCoverThickness())
      && IsZeroOrMore(bearing.GetSteelShimThickness())
      && IsZeroOrMore(bearing.GetYieldStrength())
      && IsZeroOrMore(bearing.GetFatigueThreshold())
      && IsZeroOrMore(bearing.GetDensitySteel())
      && IsZeroOrMore(bearing.GetDensityElastomer())
      && 0 < bearing.GetNumIntLayers();
}

bool CBearingModel::IsValid(Edition edition) noexcept
{
   return OldestEdition <= edition && edition < Edition::LastEdition;
}

void CBearingModel::Set(const Bearing& bearing, const BearingLoads& loads, BearingAnalysisMethod method, Edition edition)
{
   PRECONDITION(IsValid(bearing));
   PRECONDITION(IsValid(edition));

   m_Bearing = bearing;
   m_Loads = loads;
   m_Criteria.AnalysisMethod = method;
   m_Criteria.SetSpecification(edition);
   m_Criteria.SetBearing(bearing, loads); // the allowable values are computed from this copy
}

BearingCheckArtifact CBearingModel::Check() const
{
   return BearingCalculator().CheckBearing(m_Bearing, m_Loads, m_Criteria);
}

void CBearingModel::Save(WBFL::System::IStructuredSave* pSave, WBFL::EAF::UnitMode unitMode) const
{
   PRECONDITION_NOT_NULL(pSave);
   pSave->BeginUnit(UnitName, CurrentVersion);
   pSave->Property(_T("Specification"), static_cast<Int32>(m_Criteria.GetSpecification()));
   pSave->Property(_T("Units"), static_cast<Int32>(unitMode));
   pSave->Property(_T("Analysis_Method"), static_cast<Int32>(m_Criteria.AnalysisMethod));
   pSave->Property(_T("Fixed_X_Translation"), m_Loads.GetFixedTranslationX());
   pSave->Property(_T("Fixed_Y_Translation"), m_Loads.GetFixedTranslationY());
   pSave->Property(_T("Use_External_Plates"), m_Bearing.UseExternalPlates());
   pSave->Property(_T("Length"), m_Bearing.GetLength());
   pSave->Property(_T("Width"), m_Bearing.GetWidth());
   pSave->Property(_T("Gmin"), m_Bearing.GetShearModulusMinimum());
   pSave->Property(_T("Gmax"), m_Bearing.GetShearModulusMaximum());
   pSave->Property(_T("tlayer"), m_Bearing.GetIntermediateLayerThickness());
   pSave->Property(_T("tcover"), m_Bearing.GetCoverThickness());
   pSave->Property(_T("tshim"), m_Bearing.GetSteelShimThickness());
   pSave->Property(_T("fy"), m_Bearing.GetYieldStrength());
   pSave->Property(_T("fth"), m_Bearing.GetFatigueThreshold());
   pSave->Property(_T("n"), static_cast<Uint64>(m_Bearing.GetNumIntLayers()));
   pSave->Property(_T("ps"), m_Bearing.GetDensitySteel());
   pSave->Property(_T("pe"), m_Bearing.GetDensityElastomer());
   pSave->Property(_T("DL"), m_Loads.GetDeadLoad());
   pSave->Property(_T("LL"), m_Loads.GetLiveLoad());
   pSave->Property(_T("rotx"), m_Loads.GetRotationX());
   pSave->Property(_T("roty"), m_Loads.GetRotationY());
   pSave->Property(_T("rot_static"), m_Loads.GetStaticRotation());
   pSave->Property(_T("rot_cyclic"), m_Loads.GetCyclicRotation());
   pSave->Property(_T("shear_def"), m_Loads.GetShearDeformation());
   pSave->EndUnit();
}

WBFL::EAF::UnitMode CBearingModel::Load(WBFL::System::IStructuredLoad* pLoad)
{
   PRECONDITION_NOT_NULL(pLoad);

   // What an older file doesn't have is as in a new document
   const CBearingModel newModel;
   auto bearing = newModel.GetBearing();
   auto loads = newModel.GetLoads();
   auto edition = newModel.GetCriteria().GetSpecification();

   auto version = WBFL::System::BeginRequiredUnit(pLoad, UnitName);
   if (!(1.0 <= version && version <= CurrentVersion))
      THROW_LOAD(BadVersion, pLoad);

   if (1.1 < version)
      edition = WBFL::System::ReadEnum(pLoad, _T("Specification"), OldestEdition, WBFL::LRFD::BDSManager::GetLatestEdition());

   auto unitMode = WBFL::System::ReadEnum(pLoad, _T("Units"), { WBFL::EAF::UnitMode::SI, WBFL::EAF::UnitMode::US });

   auto method = WBFL::System::ReadEnum(pLoad, 1.1 < version ? _T("Analysis_Method") : _T("Analysis_Method_A"), { BearingAnalysisMethod::MethodA, BearingAnalysisMethod::MethodB });

   loads.SetFixedTranslationX(Read<bool>(pLoad, _T("Fixed_X_Translation")));
   loads.SetFixedTranslationY(Read<bool>(pLoad, _T("Fixed_Y_Translation")));

   if (1.0 < version)
      bearing.SetUseExternalPlates(Read<bool>(pLoad, _T("Use_External_Plates")));

   bearing.SetLength(ReadValue(pLoad, _T("Length"), &IsPositive, GreaterThanZero));
   bearing.SetWidth(ReadValue(pLoad, _T("Width"), &IsPositive, GreaterThanZero));
   bearing.SetShearModulusMinimum(ReadValue(pLoad, _T("Gmin"), &IsPositive, GreaterThanZero));
   bearing.SetShearModulusMaximum(ReadValue(pLoad, _T("Gmax"), &IsPositive, GreaterThanZero));
   bearing.SetIntermediateLayerThickness(ReadValue(pLoad, _T("tlayer"), &IsPositive, GreaterThanZero));
   bearing.SetCoverThickness(ReadValue(pLoad, _T("tcover"), &IsPositive, GreaterThanZero));
   bearing.SetSteelShimThickness(ReadValue(pLoad, _T("tshim"), &IsZeroOrMore, ZeroOrMore));
   bearing.SetYieldStrength(ReadValue(pLoad, _T("fy"), &IsZeroOrMore, ZeroOrMore));
   bearing.SetFatigueThreshold(ReadValue(pLoad, _T("fth"), &IsZeroOrMore, ZeroOrMore));
   bearing.SetNumIntLayers(ReadLayers(pLoad));
   bearing.SetDensitySteel(ReadValue(pLoad, _T("ps"), &IsZeroOrMore, ZeroOrMore));
   bearing.SetDensityElastomer(ReadValue(pLoad, _T("pe"), &IsZeroOrMore, ZeroOrMore));
   loads.SetDeadLoad(Read<Float64>(pLoad, _T("DL")));
   loads.SetLiveLoad(Read<Float64>(pLoad, _T("LL")));
   loads.SetRotationX(Read<Float64>(pLoad, _T("rotx")));
   loads.SetRotationY(Read<Float64>(pLoad, _T("roty")));
   loads.SetStaticRotation(Read<Float64>(pLoad, _T("rot_static")));
   loads.SetCyclicRotation(Read<Float64>(pLoad, _T("rot_cyclic")));
   loads.SetShearDeformation(Read<Float64>(pLoad, _T("shear_def")));

   if (!pLoad->EndUnit())
      THROW_LOAD(InvalidFileFormat, pLoad);

   Set(bearing, loads, method, edition);
   return unitMode;
}
