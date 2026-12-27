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
#include "CurvelFile.h"
#include <System\Logger.h>
#include <System\XStructuredLoad.h>
#include <System\XStructuredSave.h>
#include "CurvelTitlePageBuilder.h"
#include "CurvelChapterBuilder.h"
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
   // Setup the reporting mechanism
   std::shared_ptr<WBFL::ReportMgr::ReportSpecificationBuilder> pRptSpecBuilder( std::make_shared<CCurvelReportSpecificationBuilder>() );
   m_pRptSpecBuilder = pRptSpecBuilder;

   std::shared_ptr<WBFL::ReportMgr::ReportBuilder> pRptBuilder(std::make_shared<WBFL::ReportMgr::ReportBuilder>(_T("Curvel")));
   pRptBuilder->SetReportSpecificationBuilder(pRptSpecBuilder);
   GetReportManager()->AddReportBuilder(pRptBuilder);

   std::shared_ptr<WBFL::ReportMgr::TitlePageBuilder> pTitlePageBuilder(std::make_shared<CCurvelTitlePageBuilder>());
   pRptBuilder->SetTitlePageBuilder( pTitlePageBuilder );

   std::shared_ptr<WBFL::ReportMgr::ChapterBuilder> pChBuilder(std::make_shared<CCurvelChapterBuilder>(this) );
   pRptBuilder->AddChapterBuilder(pChBuilder);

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

BOOL CCurvelDoc::OnNewDocument()
{
   if ( !CBEToolboxDoc::OnNewDocument() )
      return FALSE;

   m_Model = CurvelModel();

   return TRUE;
}

BOOL CCurvelDoc::OpenTheDocument(LPCTSTR lpszPathName)
{
   try
   {
      LoadCurvelFile(lpszPathName, m_Model);
      return TRUE;
   }
   catch (const WBFL::System::XStructuredLoad& e)
   {
      // a file that isn't right is rejected input
      WBFL::System::Logger::Exception(LogCategory, e, WBFL::System::LogSeverity::Warning);
      HandleOpenDocumentError(GetPersistenceError(e), lpszPathName);
      return FALSE;
   }
}

BOOL CCurvelDoc::SaveTheDocument(LPCTSTR lpszPathName)
{
   try
   {
      SaveCurvelFile(lpszPathName, m_Model);
      return TRUE;
   }
   catch (const WBFL::System::XStructuredSave& e)
   {
      WBFL::System::Logger::Exception(LogCategory, e, WBFL::System::LogSeverity::Warning);
      HandleSaveDocumentError(GetPersistenceError(e), GetSavePathName(lpszPathName));
      return FALSE;
   }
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
   if (m_Model == model)
      return;

   m_Model = model;
   WBFL_LOG(LogCategory, Debug, _T("Input changed: {} individual stations, {} station ranges, {} skew lines"), m_Model.IndividualStations.size(), m_Model.StationRanges.size(), m_Model.SkewLines.size());

   SetModifiedFlag();
}
