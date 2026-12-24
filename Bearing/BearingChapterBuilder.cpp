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
#include "BearingChapterBuilder.h"
#include <Reporter\Reporter.h>
#include <EngTools\BearingReporter.h>
#include <EngTools\BearingDesignCriteria.h>

using namespace WBFL::Reporter;

CBearingChapterBuilder::CBearingChapterBuilder(CBearingDoc* pDoc)
{
   m_pDoc = pDoc;
}

CBearingChapterBuilder::~CBearingChapterBuilder(void)
{

}

LPCTSTR CBearingChapterBuilder::GetName() const
{
   return _T("Bearing");
}

Uint16 CBearingChapterBuilder::GetMaxLevel() const
{
   return 1;
}

Chapter* CBearingChapterBuilder::Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>& pRptSpec,Uint16 level) const
{
	CEAFApp* pApp = EAFGetApp();
	const WBFL::Units::IndirectMeasure* pDispUnits = pApp->GetDisplayUnits();

	const auto& brg{ m_pDoc->GetBearing()};
	const auto& brg_loads{ m_pDoc->GetBearingLoads()};
	const auto& brg_criteria{m_pDoc->GetBearingDesignCriteria() };



	///set bearing criteria using project design criteria


	Chapter* pChapter = new Chapter;
	Paragraph* pPara = new Paragraph;
	(*pChapter) << pPara;


	WBFL::EngTools::BearingCalculator brg_calc;
	WBFL::EngTools::BearingCheckArtifact artifact = brg_calc.CheckBearing(brg, brg_loads, brg_criteria);

	std::unique_ptr<WBFL::EngTools::BearingReporter> BrgReporter;
	BrgReporter->BuildSpecCheckChapter(pDispUnits, pChapter, pPara, artifact);

	return pChapter;
}
