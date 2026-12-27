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

using namespace WBFL::Reporter;

CBearingChapterBuilder::CBearingChapterBuilder(const CBearingSession& session) : m_Session(session)
{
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
   const WBFL::Units::IndirectMeasure* pDispUnits = &m_Session.GetDisplayUnits();

   Chapter* pChapter = new Chapter;
   Paragraph* pPara = new Paragraph;
   (*pChapter) << pPara;

   auto artifact = m_Session.GetModel().Check();

   WBFL::EngTools::BearingReporter reporter;
   reporter.BuildSpecCheckChapter(pDispUnits, pChapter, pPara, artifact);

   return pChapter;
}
