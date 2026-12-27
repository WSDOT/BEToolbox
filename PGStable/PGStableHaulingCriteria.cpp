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

#include "PGStableHaulingCriteria.h"
#include "PGStablePersistence.h"
#include <Units\Convert.h>
#include <System\Checks.h>
#include <MathEx.h>
#include <utility>

using namespace PGStablePersistence;
using WBFL::Stability::HaulingSlope;

namespace
{
   constexpr Float64 CurrentVersion = 2.0;

   // The second name was meant to be Superelevation. It can't change, because files have it.
   const std::pair<LPCTSTR, HaulingSlope> Slopes[] = { { _T("CrownSlope"), HaulingSlope::CrownSlope }, { _T("MaxSuper"), HaulingSlope::Superelevation } };
}

CPGStableHaulingCriteria::CPGStableHaulingCriteria()
{
   MinFScr = 1.0;
   MinFSf = 1.5;
   CompressionCoefficient_GlobalStress = 0.65;
   CompressionCoefficient_PeakStress = 0.70;

   MaxClearSpan = WBFL::Units::ConvertToSysUnits(130.0, WBFL::Units::Measure::Feet);
   MaxLeadingOverhang = WBFL::Units::ConvertToSysUnits(15, WBFL::Units::Measure::Feet);
   MaxGirderWeight = WBFL::Units::ConvertToSysUnits(200.0, WBFL::Units::Measure::Kip);

   auto pLimit = std::make_shared<TensionLimit>();
   pLimit->TensionCoefficient.fill(WBFL::Units::ConvertToSysUnits(0.0948, WBFL::Units::Measure::SqrtKSI));
   pLimit->bMaxTension.fill(false);
   pLimit->MaxTension.fill(WBFL::Units::ConvertToSysUnits(0.2, WBFL::Units::Measure::KSI));
   pLimit->TensionCoefficientWithRebar[+HaulingSlope::CrownSlope] = WBFL::Units::ConvertToSysUnits(0.1900, WBFL::Units::Measure::SqrtKSI);
   pLimit->TensionCoefficientWithRebar[+HaulingSlope::Superelevation] = WBFL::Units::ConvertToSysUnits(0.24, WBFL::Units::Measure::SqrtKSI);
   TensionStressLimit = pLimit;
}

CPGStableHaulingCriteria::CPGStableHaulingCriteria(const CPGStableHaulingCriteria& other) : CPGStableHaulingCriteria()
{
   *this = other;
}

CPGStableHaulingCriteria& CPGStableHaulingCriteria::operator=(const CPGStableHaulingCriteria& other)
{
   return *this = static_cast<const WBFL::Stability::HaulingCriteria&>(other);
}

CPGStableHaulingCriteria& CPGStableHaulingCriteria::operator=(const WBFL::Stability::HaulingCriteria& other)
{
   const auto* pLimit = dynamic_cast<const TensionLimit*>(other.TensionStressLimit.get());
   PRECONDITION_NOT_NULL(pLimit);
   auto pCopy = std::make_shared<TensionLimit>(*pLimit); // before the assignment, because other can be this object
   WBFL::Stability::HaulingCriteria::operator=(other);
   TensionStressLimit = pCopy;
   return *this;
}

CPGStableHaulingCriteria::TensionLimit& CPGStableHaulingCriteria::GetTensionLimit()
{
   return const_cast<TensionLimit&>(std::as_const(*this).GetTensionLimit());
}

const CPGStableHaulingCriteria::TensionLimit& CPGStableHaulingCriteria::GetTensionLimit() const
{
   const auto* pLimit = dynamic_cast<const TensionLimit*>(TensionStressLimit.get());
   PRECONDITION_NOT_NULL(pLimit);
   return *pLimit;
}

bool CPGStableHaulingCriteria::operator==(const CPGStableHaulingCriteria& other) const
{
   const auto& limit = GetTensionLimit();
   const auto& otherLimit = other.GetTensionLimit();

   for (auto slope : { HaulingSlope::CrownSlope, HaulingSlope::Superelevation })
   {
      if (!IsEqual(limit.TensionCoefficient[+slope], otherLimit.TensionCoefficient[+slope]) ||
          limit.bMaxTension[+slope] != otherLimit.bMaxTension[+slope] ||
          !IsEqual(limit.MaxTension[+slope], otherLimit.MaxTension[+slope]) ||
          !IsEqual(limit.TensionCoefficientWithRebar[+slope], otherLimit.TensionCoefficientWithRebar[+slope]))
         return false;
   }

   return IsEqual(MinFScr, other.MinFScr)
      && IsEqual(MinFSf, other.MinFSf)
      && IsEqual(CompressionCoefficient_GlobalStress, other.CompressionCoefficient_GlobalStress)
      && IsEqual(CompressionCoefficient_PeakStress, other.CompressionCoefficient_PeakStress)
      && IsEqual(MaxClearSpan, other.MaxClearSpan)
      && IsEqual(MaxLeadingOverhang, other.MaxLeadingOverhang)
      && IsEqual(MaxGirderWeight, other.MaxGirderWeight);
}

void CPGStableHaulingCriteria::Save(WBFL::System::IStructuredSave* pSave) const
{
   PRECONDITION_NOT_NULL(pSave);
   const auto& limit = GetTensionLimit();
   pSave->BeginUnit(_T("Criteria"), CurrentVersion);
   pSave->Property(_T("FScr"), MinFScr);
   pSave->Property(_T("FSf"), MinFSf);
   pSave->Property(_T("GlobalCompressionCoefficient"), CompressionCoefficient_GlobalStress);
   pSave->Property(_T("PeakCompressionCoefficient"), CompressionCoefficient_PeakStress);
   for (const auto& [name, slope] : Slopes)
   {
      pSave->BeginUnit(name, 1.0);
      pSave->Property(_T("TensionCoefficient"), limit.TensionCoefficient[+slope]);
      pSave->Property(_T("UseMaxTension"), limit.bMaxTension[+slope]);
      pSave->Property(_T("MaxTension"), limit.MaxTension[+slope]);
      pSave->Property(_T("TensionCoefficientWithRebar"), limit.TensionCoefficientWithRebar[+slope]);
      pSave->EndUnit();
   }
   pSave->Property(_T("MaxClearSpan"), MaxClearSpan);
   pSave->Property(_T("MaxLeadingOverhang"), MaxLeadingOverhang);
   pSave->Property(_T("MaxGirderWeight"), MaxGirderWeight);
   pSave->EndUnit(); // Criteria
}

void CPGStableHaulingCriteria::Load(WBFL::System::IStructuredLoad* pLoad)
{
   PRECONDITION_NOT_NULL(pLoad);

   CPGStableHaulingCriteria criteria(*this);
   auto& limit = criteria.GetTensionLimit();
   const auto version = BeginUnit(pLoad, _T("Criteria"), CurrentVersion);
   criteria.MinFScr = ReadNumber(pLoad, _T("FScr"));
   criteria.MinFSf = ReadNumber(pLoad, _T("FSf"));
   if (version < 2)
   {
      // there was one coefficient
      criteria.CompressionCoefficient_GlobalStress = ReadNumber(pLoad, _T("CompressionCoefficient"));
   }
   else
   {
      criteria.CompressionCoefficient_GlobalStress = ReadNumber(pLoad, _T("GlobalCompressionCoefficient"));
      criteria.CompressionCoefficient_PeakStress = ReadNumber(pLoad, _T("PeakCompressionCoefficient"));
   }
   for (const auto& [name, slope] : Slopes)
   {
      BeginUnit(pLoad, name, 1.0);
      limit.TensionCoefficient[+slope] = ReadNumber(pLoad, _T("TensionCoefficient"));
      limit.bMaxTension[+slope] = WBFL::System::Read<bool>(pLoad, _T("UseMaxTension"));
      limit.MaxTension[+slope] = ReadNumber(pLoad, _T("MaxTension"));
      limit.TensionCoefficientWithRebar[+slope] = ReadNumber(pLoad, _T("TensionCoefficientWithRebar"));
      EndUnit(pLoad);
   }
   criteria.MaxClearSpan = ReadNumber(pLoad, _T("MaxClearSpan"));
   criteria.MaxLeadingOverhang = ReadNumber(pLoad, _T("MaxLeadingOverhang"));
   criteria.MaxGirderWeight = ReadNumber(pLoad, _T("MaxGirderWeight"));
   EndUnit(pLoad); // Criteria

   *this = criteria;
}
