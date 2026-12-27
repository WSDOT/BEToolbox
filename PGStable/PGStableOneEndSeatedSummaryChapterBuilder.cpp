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
#include "PGStableOneEndSeatedSummaryChapterBuilder.h"
#include "PGStableChapter.h"

using namespace WBFL::Reporter;

CPGStableOneEndSeatedSummaryChapterBuilder::CPGStableOneEndSeatedSummaryChapterBuilder(CPGStableDoc* pDoc)
{
   m_pDoc = pDoc;
}

CPGStableOneEndSeatedSummaryChapterBuilder::~CPGStableOneEndSeatedSummaryChapterBuilder(void)
{
}

LPCTSTR CPGStableOneEndSeatedSummaryChapterBuilder::GetName() const
{
   return _T("One End Seated Summary");
}

Uint16 CPGStableOneEndSeatedSummaryChapterBuilder::GetMaxLevel() const
{
   return 1;
}

Chapter* CPGStableOneEndSeatedSummaryChapterBuilder::Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>& pRptSpec,Uint16 level) const
{
   return BuildPGStableChapter(*m_pDoc, ModelType::OneEndSeated, [this](Chapter* pChapter)
   {
      const auto& girder = m_pDoc->GetGirder(m_pDoc->GetGirderType());
      const auto artifact = m_pDoc->GetOneEndSeatedCheckArtifact(); // the analysis puts its values into the problem
      const auto& problem = m_pDoc->GetOneEndSeatedStabilityProblem();

      WBFL::Stability::OneEndSeatedStabilityReporter reporter;
      reporter.BuildSpecCheckChapter(&girder, &problem, &artifact, pChapter, EAFGetApp()->GetDisplayUnits());
   });
}
