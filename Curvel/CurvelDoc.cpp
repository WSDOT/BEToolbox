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

// CurvelDoc.cpp : implementation file
//

#include "stdafx.h"
#include "..\resource.h"


#include "CurvelDoc.h"
#include <System\Logger.h>
#include "CurvelChildFrame.h"
#include "CurvelReportSpecificationBuilder.h"
#include "CurvelRptView.h"
#include "..\BEToolboxStatusBar.h"

namespace
{
   constexpr LPCTSTR LogCategory = _T("BEToolbox.Curvel");
}

// CCurvelDoc

IMPLEMENT_DYNCREATE(CCurvelDoc, CBEToolboxDoc)

CCurvelDoc::CCurvelDoc() : CBEToolboxDoc()
{
   UseSession(m_Session);

   // In the window, a wizard for the input comes before the report
   m_pRptSpecBuilder = std::make_shared<CCurvelReportSpecificationBuilder>();
   auto pRptBuilder = GetReportManager()->FindReportBuilder(_T("Curvel"));
   pRptBuilder->SetReportSpecificationBuilder(m_pRptSpecBuilder);

   WBFL::ReportMgr::ReportDescription rptDesc = pRptBuilder->GetReportDescription();
   auto pRptSpec(std::make_shared<WBFL::ReportMgr::ReportSpecification>(rptDesc.GetReportName()));
   rptDesc.ConfigureReportSpecification(pRptSpec);

   m_pDefaultRptSpec = pRptSpec;

   EnableUIHints(FALSE); // not using UIHints feature
}

CCurvelDoc::~CCurvelDoc()
{
}


BEGIN_MESSAGE_MAP(CCurvelDoc, CBEToolboxDoc)
   ON_COMMAND(ID_HELP_FINDER, OnHelpFinder)
END_MESSAGE_MAP()

void CCurvelDoc::OnHelpFinder()
{
   EAFHelp(EAFGetDocument()->GetDocumentationSetName(),IDH_CURVEL);
}


// CCurvelDoc diagnostics

#ifdef _DEBUG
void CCurvelDoc::AssertValid() const
{
	CBEToolboxDoc::AssertValid();
}

#ifndef _WIN32_WCE
void CCurvelDoc::Dump(CDumpContext& dc) const
{
	CBEToolboxDoc::Dump(dc);
}
#endif
#endif //_DEBUG

CString CCurvelDoc::GetToolbarSectionName()
{
   return _T("Curvel");
}

void CCurvelDoc::LoadDocumentSettings()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   __super::LoadDocumentSettings();
}

void CCurvelDoc::SaveDocumentSettings()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   __super::SaveDocumentSettings();
}

CString CCurvelDoc::GetDocumentationRootLocation()
{
   CEAFApp* pApp = EAFGetApp();
   return pApp->GetDocumentationRootLocation();
}

void CCurvelDoc::OnOldFormat(LPCTSTR lpszPathName)
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, _T("Error: Invalid file format.\n\nThis is not a Curvel file or it is in a legacy format that is not supported"));
}

const std::shared_ptr<WBFL::ReportMgr::ReportSpecificationBuilder>& CCurvelDoc::GetReportSpecificationBuilder() const
{
   return m_pRptSpecBuilder;
}

const std::shared_ptr<WBFL::ReportMgr::ReportSpecification>& CCurvelDoc::GetDefaultReportSpecification() const
{
   return m_pDefaultRptSpec;
}

void CCurvelDoc::SetModel(const CurvelModel& model)
{
   if (GetModel() == model)
      return;

   m_Session.SetModel(model);
   WBFL_LOG(LogCategory, Debug, _T("Input changed: {} individual stations, {} station ranges, {} skew lines"), model.IndividualStations.size(), model.StationRanges.size(), model.SkewLines.size());

   SetModifiedFlag();
}
