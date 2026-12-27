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
#include "PGStableTitlePageBuilder.h"
#include "PGStableSession.h"
#include <Reporter\Reporter.h>

using namespace WBFL::Reporter;

CPGStableTitlePageBuilder::CPGStableTitlePageBuilder(const CPGStableSession& session) :
   CToolTitlePageBuilder(_T("PGStable"), _T("Prestressed Girder Stability Analysis")), m_Session(session)
{
}

Chapter* CPGStableTitlePageBuilder::Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>& pRptSpec) const
{
   auto* pTitlePage = CToolTitlePageBuilder::Build(pRptSpec);

   auto* pPara = new Paragraph(_T("BEToolboxPrintOnly"));
   *pTitlePage << pPara;

   Table* pTable = StyleManager::CreateTableNoHeading(2, _T("Project Properties"));
   *pPara << pTable << rptNewLine;

   const auto& project = m_Session.GetModel();
   RowIndexType row = 0;
   for (const auto& [name, value] : { std::pair{ _T("Engineer"), &project.Engineer }, std::pair{ _T("Company"), &project.Company }, std::pair{ _T("Job"), &project.Job }, std::pair{ _T("Comments"), &project.Comments } })
   {
      (*pTable)(row, 0) << name;
      (*pTable)(row, 1) << value->c_str();
      row++;
   }
   return pTitlePage;
}

std::unique_ptr<WBFL::ReportMgr::TitlePageBuilder> CPGStableTitlePageBuilder::Clone() const
{
   return std::make_unique<CPGStableTitlePageBuilder>(*this);
}
