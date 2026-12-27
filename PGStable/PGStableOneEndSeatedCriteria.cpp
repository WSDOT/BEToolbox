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

#include "PGStableOneEndSeatedCriteria.h"
#include "PGStablePersistence.h"
#include <Units\Convert.h>
#include <System\Checks.h>
#include <MathEx.h>
#include <utility>

using namespace PGStablePersistence;

namespace
{
   constexpr Float64 CurrentVersion = 1.0;
}

CPGStableOneEndSeatedCriteria::CPGStableOneEndSeatedCriteria()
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

CPGStableOneEndSeatedCriteria::CPGStableOneEndSeatedCriteria(const CPGStableOneEndSeatedCriteria& other) : CPGStableOneEndSeatedCriteria()
{
   *this = other;
}

CPGStableOneEndSeatedCriteria& CPGStableOneEndSeatedCriteria::operator=(const CPGStableOneEndSeatedCriteria& other)
{
   return *this = static_cast<const WBFL::Stability::OneEndSeatedCriteria&>(other);
}

CPGStableOneEndSeatedCriteria& CPGStableOneEndSeatedCriteria::operator=(const WBFL::Stability::OneEndSeatedCriteria& other)
{
   const auto* pLimit = dynamic_cast<const TensionLimit*>(other.TensionStressLimit.get());
   PRECONDITION_NOT_NULL(pLimit);
   auto pCopy = std::make_shared<TensionLimit>(*pLimit); // before the assignment, because other can be this object
   WBFL::Stability::OneEndSeatedCriteria::operator=(other);
   TensionStressLimit = pCopy;
   return *this;
}

CPGStableOneEndSeatedCriteria::TensionLimit& CPGStableOneEndSeatedCriteria::GetTensionLimit()
{
   return const_cast<TensionLimit&>(std::as_const(*this).GetTensionLimit());
}

const CPGStableOneEndSeatedCriteria::TensionLimit& CPGStableOneEndSeatedCriteria::GetTensionLimit() const
{
   const auto* pLimit = dynamic_cast<const TensionLimit*>(TensionStressLimit.get());
   PRECONDITION_NOT_NULL(pLimit);
   return *pLimit;
}

bool CPGStableOneEndSeatedCriteria::operator==(const CPGStableOneEndSeatedCriteria& other) const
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

void CPGStableOneEndSeatedCriteria::Save(WBFL::System::IStructuredSave* pSave) const
{
   PRECONDITION_NOT_NULL(pSave);
   const auto& limit = GetTensionLimit();
   pSave->BeginUnit(_T("Criteria"), CurrentVersion);
   pSave->Property(_T("FScr"), MinFScr);
   pSave->Property(_T("FSf"), MinFSf);
   pSave->Property(_T("GlobalCompressionCoefficient"), CompressionCoefficient_GlobalStress);
   pSave->Property(_T("PeakCompressionCoefficient"), CompressionCoefficient_PeakStress);
   pSave->Property(_T("TensionCoefficient"), limit.TensionCoefficient);
   pSave->Property(_T("UseMaxTension"), limit.bMaxTension);
   pSave->Property(_T("MaxTension"), limit.MaxTension);
   pSave->Property(_T("TensionCoefficientWithRebar"), limit.TensionCoefficientWithRebar);
   pSave->EndUnit(); // Criteria
}

void CPGStableOneEndSeatedCriteria::Load(WBFL::System::IStructuredLoad* pLoad)
{
   PRECONDITION_NOT_NULL(pLoad);

   CPGStableOneEndSeatedCriteria criteria(*this);
   auto& limit = criteria.GetTensionLimit();
   BeginUnit(pLoad, _T("Criteria"), CurrentVersion);
   criteria.MinFScr = ReadNumber(pLoad, _T("FScr"));
   criteria.MinFSf = ReadNumber(pLoad, _T("FSf"));
   criteria.CompressionCoefficient_GlobalStress = ReadNumber(pLoad, _T("GlobalCompressionCoefficient"));
   criteria.CompressionCoefficient_PeakStress = ReadNumber(pLoad, _T("PeakCompressionCoefficient"));
   limit.TensionCoefficient = ReadNumber(pLoad, _T("TensionCoefficient"));
   limit.bMaxTension = WBFL::System::Read<bool>(pLoad, _T("UseMaxTension"));
   limit.MaxTension = ReadNumber(pLoad, _T("MaxTension"));
   limit.TensionCoefficientWithRebar = ReadNumber(pLoad, _T("TensionCoefficientWithRebar"));
   EndUnit(pLoad); // Criteria

   *this = criteria;
}
