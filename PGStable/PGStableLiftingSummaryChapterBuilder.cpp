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

#include "stdafx.h"
#include "PGStableLiftingSummaryChapterBuilder.h"
#include "PGStableChapter.h"

using namespace WBFL::Reporter;

CPGStableLiftingSummaryChapterBuilder::CPGStableLiftingSummaryChapterBuilder(CPGStableDoc* pDoc)
{
   m_pDoc = pDoc;
}

CPGStableLiftingSummaryChapterBuilder::~CPGStableLiftingSummaryChapterBuilder(void)
{
}

LPCTSTR CPGStableLiftingSummaryChapterBuilder::GetName() const
{
   return _T("Lifting Summary");
}

Uint16 CPGStableLiftingSummaryChapterBuilder::GetMaxLevel() const
{
   return 1;
}

Chapter* CPGStableLiftingSummaryChapterBuilder::Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>& pRptSpec,Uint16 level) const
{
   return BuildPGStableChapter(*m_pDoc, ModelType::Lifting, [this](Chapter* pChapter)
   {
      const auto& girder = m_pDoc->GetGirder(m_pDoc->GetGirderType());
      const auto artifact = m_pDoc->GetLiftingCheckArtifact(); // the analysis puts its values into the problem
      const auto& problem = m_pDoc->GetLiftingStabilityProblem();

      WBFL::Stability::LiftingStabilityReporter reporter;
      reporter.BuildSpecCheckChapter(&girder, &problem, &artifact, pChapter, EAFGetApp()->GetDisplayUnits());
   });
}
