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
#include "ExampleToolDoc.h"
#include "ExampleToolView.h"
#include "ExampleToolChildFrame.h"

// CExampleToolView

IMPLEMENT_DYNCREATE(CExampleToolView, CEAFReportView)

CExampleToolView::CExampleToolView()
{

}

CExampleToolView::~CExampleToolView()
{
}

BEGIN_MESSAGE_MAP(CExampleToolView, CEAFReportView)
   ON_COMMAND(ID_FILE_PRINT_DIRECT,&CExampleToolView::OnFilePrint)
END_MESSAGE_MAP()

std::shared_ptr<const WBFL::ReportMgr::ReportSpecification> CExampleToolView::CreateReportSpecification() const
{
   CExampleToolDoc* pDoc = (CExampleToolDoc*)GetDocument();

   std::vector<std::_tstring> rptNames = pDoc->GetReportManager()->GetReportNames();

   auto pRptBuilder = pDoc->GetReportManager()->FindReportBuilder(rptNames.front());
   WBFL::ReportMgr::ReportDescription rptDesc = pRptBuilder->GetReportDescription();

   auto pRptSpecBuilder = pRptBuilder->GetReportSpecificationBuilder();
   auto pRptSpec = pRptSpecBuilder->CreateDefaultReportSpec(rptDesc);

   return pRptSpec;
}

std::shared_ptr<WBFL::ReportMgr::ReportBrowser> CExampleToolView::CreateReportBrowser()
{
   if (m_pReportSpec == nullptr)
      return nullptr;

   CExampleToolDoc* pDoc = (CExampleToolDoc*)GetDocument();
   return pDoc->GetReportManager()->CreateReportBrowser(GetSafeHwnd(), 0, m_pReportSpec, std::shared_ptr<const WBFL::ReportMgr::ReportSpecificationBuilder>());
}

void CExampleToolView::RefreshReport()
{
   CExampleToolDoc* pDoc = (CExampleToolDoc*)GetDocument();


   CEAFReportViewCreationData data;
   data.m_RptIdx = 0;
   data.m_bPromptForSpec = false;
   data.m_pReportBuilderMgr = pDoc->GetReportManager();
   CEAFDocTemplate* pDocTemplate = (CEAFDocTemplate*)pDoc->GetDocTemplate();
   pDocTemplate->SetViewCreationData((void*)&data);

   // refresh the report
   auto pBuilder = pDoc->GetReportManager()->FindReportBuilder(m_pReportSpec->GetReportName());
   auto pReport = pBuilder->CreateReport( m_pReportSpec );
   m_pReportBrowser->UpdateReport( pReport, true );
}

// CExampleToolView diagnostics

#ifdef _DEBUG
void CExampleToolView::AssertValid() const
{
	CEAFReportView::AssertValid();
}

#ifndef _WIN32_WCE
void CExampleToolView::Dump(CDumpContext& dc) const
{
	CEAFReportView::Dump(dc);
}
#endif
#endif //_DEBUG


// CExampleToolView message handlers

void CExampleToolView::OnInitialUpdate()
{
   CExampleToolDoc* pDoc = (CExampleToolDoc*)GetDocument();

   CEAFReportViewCreationData data;
   data.m_RptIdx = 0;
   data.m_bPromptForSpec = false;
   data.m_pReportBuilderMgr = pDoc->GetReportManager();
   CEAFDocTemplate* pDocTemplate = (CEAFDocTemplate*)pDoc->GetDocTemplate();
   pDocTemplate->SetViewCreationData((void*)&data);

   CEAFReportView::OnInitialUpdate();

   // show the document's beam in the input panel
   CExampleToolChildFrame* pFrame = (CExampleToolChildFrame*)GetParentFrame();
   pFrame->ShowBeam(pDoc->GetBeam());
}
