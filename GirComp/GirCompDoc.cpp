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

// GirCompDoc.cpp : implementation file
//

#include "stdafx.h"
#include "..\resource.h"
#include "GirCompDoc.h"
#include "GirCompTitlePageBuilder.h"
#include "GirCompChapterBuilder.h"
#include "GirCompChildFrame.h"
#include "..\BEToolboxStatusBar.h"

#include <EAF\EAFUtilities.h>
#include <EAF\EAFApp.h>

#include <System\Logger.h>

// CGirCompDoc

IMPLEMENT_DYNCREATE(CGirCompDoc, CBEToolboxDoc)

CGirCompDoc::CGirCompDoc() : CBEToolboxDoc()
{
   std::shared_ptr<WBFL::ReportMgr::ReportBuilder> pRptBuilder(std::make_shared<WBFL::ReportMgr::ReportBuilder>(_T("GirComp")));
   GetReportManager()->AddReportBuilder(pRptBuilder);

   std::shared_ptr<WBFL::ReportMgr::TitlePageBuilder> pTitlePageBuilder(std::make_shared<CGirCompTitlePageBuilder>());
   pRptBuilder->SetTitlePageBuilder( pTitlePageBuilder );

   std::shared_ptr<WBFL::ReportMgr::ChapterBuilder> pChBuilder(std::make_shared<CGirCompChapterBuilder>(this) );
   pRptBuilder->AddChapterBuilder(pChBuilder);

   EnableUIHints(FALSE); // not using UIHints feature
}

CGirCompDoc::~CGirCompDoc()
{
}


BEGIN_MESSAGE_MAP(CGirCompDoc, CBEToolboxDoc)
   ON_COMMAND(ID_HELP_FINDER, OnHelpFinder)
END_MESSAGE_MAP()

void CGirCompDoc::OnHelpFinder()
{
   EAFHelp(EAFGetDocument()->GetDocumentationSetName(),IDH_GIRCOMP);
}


// CGirCompDoc diagnostics

#ifdef _DEBUG
void CGirCompDoc::AssertValid() const
{
	CBEToolboxDoc::AssertValid();
}

#ifndef _WIN32_WCE
void CGirCompDoc::Dump(CDumpContext& dc) const
{
	CBEToolboxDoc::Dump(dc);
}
#endif
#endif //_DEBUG

BOOL CGirCompDoc::Init()
{
   if ( !CBEToolboxDoc::Init() )
      return FALSE;

   // The data for a new document. If a file is being opened, LoadTheDocument is called next.
   m_Model = CGirCompModel();

   return TRUE;
}

void CGirCompDoc::OnCloseDocument()
{
   EAFGetApp()->SetUnitsMode(WBFL::EAF::UnitMode::US);

   CBEToolboxDoc::OnCloseDocument();
}

void CGirCompDoc::LoadDocumentSettings()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   __super::LoadDocumentSettings();
}

void CGirCompDoc::SaveDocumentSettings()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   __super::SaveDocumentSettings();
}

CString CGirCompDoc::GetDocumentationRootLocation()
{
   CEAFApp* pApp = EAFGetApp();
   return pApp->GetDocumentationRootLocation();
}

bool CGirCompDoc::WriteTheDocument(WBFL::System::IStructuredSave* pStrSave)
{
   m_Model.Save(pStrSave, EAFGetApp()->GetUnitsMode());
   return true;
}

WBFL::EAF::Broker::LoadResult CGirCompDoc::LoadTheDocument(WBFL::System::IStructuredLoad* pStrLoad)
{
   // The framework catches XStructuredLoad, logs it, and tells the user that the file can't be opened.
   // The units change only when the whole file was read.
   auto unitMode = m_Model.Load(pStrLoad);
   EAFGetApp()->SetUnitsMode(unitMode);
   return WBFL::EAF::Broker::LoadResult::Success;
}

CString CGirCompDoc::GetToolbarSectionName()
{
   return _T("GirComp");
}

void CGirCompDoc::OnOldFormat(LPCTSTR lpszPathName)
{
   EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, _T("Error: Invalid file format.\n\nThis is not a GirComp file or it is in a legacy format that is not supported"));
}

void CGirCompDoc::SetGirders(const std::vector<CompositeGirder>& girders)
{
   if (m_Model.Girders == girders)
      return;

   m_Model.Girders = girders;
   WBFL_LOG(_T("BEToolbox.GirComp"), Debug, _T("Girders changed: {} girders"), girders.size());

   SetModifiedFlag();
   UpdateAllViews(nullptr);
}
