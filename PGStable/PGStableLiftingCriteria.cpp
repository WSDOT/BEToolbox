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

#include "PGStableLiftingCriteria.h"
#include "PGStablePersistence.h"
#include <Units\Convert.h>
#include <System\Checks.h>
#include <MathEx.h>
#include <utility>

using namespace PGStablePersistence;

namespace
{
   constexpr Float64 CurrentVersion = 2.0;
}

CPGStableLiftingCriteria::CPGStableLiftingCriteria()
{
   MinFScr = 1.0;
   MinFSf = 1.5;
   CompressionCoefficient_GlobalStress = 0.65;
   CompressionCoefficient_PeakStress = 0.70;

   auto pLimit = std::make_shared<TensionLimit>();
   pLimit->Lambda = 1.0;
   pLimit->TensionCoefficient = WBFL::Units::ConvertToSysUnits(0.0948, WBFL::Units::Measure::SqrtKSI);
   pLimit->bMaxTension = false;
   pLimit->MaxTension = WBFL::Units::ConvertToSysUnits(0.2, WBFL::Units::Measure::KSI);
   pLimit->TensionCoefficientWithRebar = WBFL::Units::ConvertToSysUnits(0.1900, WBFL::Units::Measure::SqrtKSI);
   TensionStressLimit = pLimit;
}

CPGStableLiftingCriteria::CPGStableLiftingCriteria(const CPGStableLiftingCriteria& other) : CPGStableLiftingCriteria()
{
   *this = other;
}

CPGStableLiftingCriteria& CPGStableLiftingCriteria::operator=(const CPGStableLiftingCriteria& other)
{
   return *this = static_cast<const WBFL::Stability::LiftingCriteria&>(other);
}

CPGStableLiftingCriteria& CPGStableLiftingCriteria::operator=(const WBFL::Stability::LiftingCriteria& other)
{
   const auto* pLimit = dynamic_cast<const TensionLimit*>(other.TensionStressLimit.get());
   PRECONDITION_NOT_NULL(pLimit);
   auto pCopy = std::make_shared<TensionLimit>(*pLimit); // before the assignment, because other can be this object
   WBFL::Stability::LiftingCriteria::operator=(other);
   TensionStressLimit = pCopy;
   return *this;
}

CPGStableLiftingCriteria::TensionLimit& CPGStableLiftingCriteria::GetTensionLimit()
{
   return const_cast<TensionLimit&>(std::as_const(*this).GetTensionLimit());
}

const CPGStableLiftingCriteria::TensionLimit& CPGStableLiftingCriteria::GetTensionLimit() const
{
   const auto* pLimit = dynamic_cast<const TensionLimit*>(TensionStressLimit.get());
   PRECONDITION_NOT_NULL(pLimit);
   return *pLimit;
}

bool CPGStableLiftingCriteria::operator==(const CPGStableLiftingCriteria& other) const
{
   const auto& limit = GetTensionLimit();
   const auto& otherLimit = other.GetTensionLimit();

   return IsEqual(MinFScr, other.MinFScr)
      && IsEqual(MinFSf, other.MinFSf)
      && IsEqual(CompressionCoefficient_GlobalStress, other.CompressionCoefficient_GlobalStress)
      && IsEqual(CompressionCoefficient_PeakStress, other.CompressionCoefficient_PeakStress)
      && IsEqual(limit.TensionCoefficient, otherLimit.TensionCoefficient)
      && limit.bMaxTension == otherLimit.bMaxTension
      && IsEqual(limit.MaxTension, otherLimit.MaxTension)
      && IsEqual(limit.TensionCoefficientWithRebar, otherLimit.TensionCoefficientWithRebar);
}

void CPGStableLiftingCriteria::Save(WBFL::System::IStructuredSave* pSave) const
{
   PRECONDITION_NOT_NULL(pSave);
   const auto& limit = GetTensionLimit();
   pSave->BeginUnit(_T("Criteria"), CurrentVersion);
   pSave->Property(_T("FScr"), MinFScr);
   pSave->Property(_T("FSf"), MinFSf);
   pSave->Property(_T("CompressionCoefficient_GlobalStress"), CompressionCoefficient_GlobalStress);
   pSave->Property(_T("CompressionCoefficient_PeakStress"), CompressionCoefficient_PeakStress);
   pSave->Property(_T("TensionCoefficient"), limit.TensionCoefficient);
   pSave->Property(_T("UseMaxTension"), limit.bMaxTension);
   pSave->Property(_T("MaxTension"), limit.MaxTension);
   pSave->Property(_T("TensionCoefficientWithRebar"), limit.TensionCoefficientWithRebar);
   pSave->EndUnit(); // Criteria
}

void CPGStableLiftingCriteria::Load(WBFL::System::IStructuredLoad* pLoad)
{
   PRECONDITION_NOT_NULL(pLoad);

   CPGStableLiftingCriteria criteria(*this);
   auto& limit = criteria.GetTensionLimit();
   const auto version = BeginUnit(pLoad, _T("Criteria"), CurrentVersion);
   criteria.MinFScr = ReadNumber(pLoad, _T("FScr"));
   criteria.MinFSf = ReadNumber(pLoad, _T("FSf"));
   if (version < 2)
   {
      // there was one coefficient
      criteria.CompressionCoefficient_GlobalStress = ReadNumber(pLoad, _T("CompressionCoefficient"));
      criteria.CompressionCoefficient_PeakStress = criteria.CompressionCoefficient_GlobalStress;
   }
   else
   {
      criteria.CompressionCoefficient_GlobalStress = ReadNumber(pLoad, _T("CompressionCoefficient_GlobalStress"));
      criteria.CompressionCoefficient_PeakStress = ReadNumber(pLoad, _T("CompressionCoefficient_PeakStress"));
   }
   limit.TensionCoefficient = ReadNumber(pLoad, _T("TensionCoefficient"));
   limit.bMaxTension = WBFL::System::Read<bool>(pLoad, _T("UseMaxTension"));
   limit.MaxTension = ReadNumber(pLoad, _T("MaxTension"));
   limit.TensionCoefficientWithRebar = ReadNumber(pLoad, _T("TensionCoefficientWithRebar"));
   EndUnit(pLoad); // Criteria

   *this = criteria;
}
