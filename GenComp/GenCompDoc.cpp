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

// GenCompDoc.cpp : implementation file
//

#include "stdafx.h"
#include "..\resource.h"
#include "GenCompDoc.h"
#include "GenCompFile.h"
#include "GenCompTitlePageBuilder.h"
#include "GenCompChapterBuilder.h"
#include "GenCompChildFrame.h"
#include "..\BEToolboxStatusBar.h"

#include <EAF\EAFUtilities.h>
#include <EAF\EAFApp.h>
#include <System\Logger.h>
#include <System\XStructuredLoad.h>
#include <System\XStructuredSave.h>

static const TCHAR* const LogCategory = _T("BEToolbox.GenComp");

// CGenCompDoc

IMPLEMENT_DYNCREATE(CGenCompDoc, CBEToolboxDoc)

CGenCompDoc::CGenCompDoc() : CBEToolboxDoc()
{
   std::shared_ptr<WBFL::ReportMgr::ReportBuilder> pRptBuilder(std::make_shared<WBFL::ReportMgr::ReportBuilder>(_T("GenComp")));
   GetReportManager()->AddReportBuilder(pRptBuilder);

   std::shared_ptr<WBFL::ReportMgr::TitlePageBuilder> pTitlePageBuilder(std::make_shared<CGenCompTitlePageBuilder>());
   pRptBuilder->SetTitlePageBuilder( pTitlePageBuilder );

   std::shared_ptr<WBFL::ReportMgr::ChapterBuilder> pChBuilder(std::make_shared<CGenCompChapterBuilder>(this) );
   pRptBuilder->AddChapterBuilder(pChBuilder);

   EnableUIHints(FALSE); // not using UIHints feature
}

CGenCompDoc::~CGenCompDoc()
{
}


BEGIN_MESSAGE_MAP(CGenCompDoc, CBEToolboxDoc)
   ON_COMMAND(ID_HELP_FINDER, OnHelpFinder)
END_MESSAGE_MAP()

void CGenCompDoc::OnHelpFinder()
{
   EAFHelp(EAFGetDocument()->GetDocumentationSetName(),IDH_GENCOMP);
}


// CGenCompDoc diagnostics

#ifdef _DEBUG
void CGenCompDoc::AssertValid() const
{
	CBEToolboxDoc::AssertValid();
}

#ifndef _WIN32_WCE
void CGenCompDoc::Dump(CDumpContext& dc) const
{
	CBEToolboxDoc::Dump(dc);
}
#endif
#endif //_DEBUG

CString CGenCompDoc::GetToolbarSectionName()
{
   return _T("GenComp");
}

BOOL CGenCompDoc::OnNewDocument()
{
   if ( !CBEToolboxDoc::OnNewDocument() )
      return FALSE;

   m_Model = GenCompModel();

   return TRUE;
}

BOOL CGenCompDoc::OpenTheDocument(LPCTSTR lpszPathName)
{
   try
   {
      // The units change only when the whole file was read
      const auto unitMode = LoadGenCompFile(lpszPathName, m_Model);
      EAFGetApp()->SetUnitsMode(unitMode);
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

BOOL CGenCompDoc::SaveTheDocument(LPCTSTR lpszPathName)
{
   try
   {
      SaveGenCompFile(lpszPathName, m_Model, EAFGetApp()->GetUnitsMode());
      return TRUE;
   }
   catch (const WBFL::System::XStructuredSave& e)
   {
      WBFL::System::Logger::Exception(LogCategory, e, WBFL::System::LogSeverity::Warning);
      HandleSaveDocumentError(GetPersistenceError(e), GetSavePathName(lpszPathName));
      return FALSE;
   }
}

void CGenCompDoc::LoadDocumentSettings()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   __super::LoadDocumentSettings();
}

void CGenCompDoc::SaveDocumentSettings()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   __super::SaveDocumentSettings();
}

CString CGenCompDoc::GetDocumentationRootLocation()
{
   CEAFApp* pApp = EAFGetApp();
   return pApp->GetDocumentationRootLocation();
}

void CGenCompDoc::OnOldFormat(LPCTSTR lpszPathName)
{
   EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, _T("Error: Invalid file format.\n\nThis is not a GenComp file or it is in a legacy format that is not supported"));
}

void CGenCompDoc::SetModel(const GenCompModel& model)
{
   if (m_Model == model)
      return;

   m_Model = model;
   WBFL_LOG(LogCategory, Debug, _T("Section changed: n = {}, {} points in the basic section, {} in the composite piece"), m_Model.ModularRatio, m_Model.BasicSection.size(), m_Model.CompositePiece.size());

   SetModifiedFlag();
   UpdateAllViews(nullptr);
}
