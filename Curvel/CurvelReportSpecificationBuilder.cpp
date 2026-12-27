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
#include "..\resource.h"
#include "CurvelReportSpecificationBuilder.h"
#include "CurvelReportWizard.h"
#include "CurvelDoc.h"

CCurvelReportSpecificationBuilder::CCurvelReportSpecificationBuilder() :
WBFL::ReportMgr::ReportSpecificationBuilder()
{
}

CCurvelReportSpecificationBuilder::~CCurvelReportSpecificationBuilder(void)
{
}

std::shared_ptr<WBFL::ReportMgr::ReportSpecification> CCurvelReportSpecificationBuilder::CreateReportSpec(const WBFL::ReportMgr::ReportDescription& rptDesc,std::shared_ptr<WBFL::ReportMgr::ReportSpecification> pRptSpec) const
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());

   CCurvelDoc* pDoc = (CCurvelDoc*)EAFGetDocument();

   CCurvelReportWizard wiz(pDoc->GetModel());

   if ( wiz.DoModal() == ID_WIZFINISH )
   {
      auto pNewRptSpec(std::make_shared<WBFL::ReportMgr::ReportSpecification>(rptDesc.GetReportName()));
      rptDesc.ConfigureReportSpecification(pNewRptSpec);

      pDoc->SetModel(wiz.GetModel());

      return pNewRptSpec;
   }
   else
   {
      // Wizard was canceled... if there was an initialization spec, return it
      if ( pRptSpec )
         return pRptSpec;

      // otherwise, return the default spec (which, for the case of CURVEL, is with the document object)
      return pDoc->GetDefaultReportSpecification();
   }
}
