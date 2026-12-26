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

// BearingDoc.cpp : implementation file
//

#include "stdafx.h"
#include "..\resource.h"
#include "BearingDoc.h"
#include "BearingTitlePageBuilder.h"
#include "BearingChapterBuilder.h"
#include "BearingChildFrame.h"
#include "..\BEToolboxStatusBar.h"

#include <EAF\EAFUtilities.h>
#include <EAF\EAFApp.h>
#include <BEToolbox.hh>
#include <EAF/Help.h>
#include <System\Logger.h>


// CBearingDoc

IMPLEMENT_DYNCREATE(CBearingDoc, CBEToolboxDoc)

CBearingDoc::CBearingDoc() : CBEToolboxDoc()
{
   std::shared_ptr<WBFL::ReportMgr::ReportBuilder> pRptBuilder(std::make_shared<WBFL::ReportMgr::ReportBuilder>(_T("Bearing")));

   pRptBuilder->EnableHeadingNumbers(true);

   GetReportManager()->AddReportBuilder(pRptBuilder);

   std::shared_ptr<WBFL::ReportMgr::TitlePageBuilder> pTitlePageBuilder(std::make_shared<CBearingTitlePageBuilder>());
   pRptBuilder->SetTitlePageBuilder( pTitlePageBuilder );

   std::shared_ptr<WBFL::ReportMgr::ChapterBuilder> pChBuilder(std::make_shared<CBearingChapterBuilder>(this) );
   pRptBuilder->AddChapterBuilder(pChBuilder);

   EnableUIHints(FALSE); // not using UIHints feature
}

CBearingDoc::~CBearingDoc()
{
}

CString CBearingDoc::GetToolbarSectionName()
{
   return _T("Bearing");
}

BEGIN_MESSAGE_MAP(CBearingDoc, CBEToolboxDoc)
   ON_COMMAND(ID_HELP_FINDER, OnHelpFinder)
END_MESSAGE_MAP()


void CBearingDoc::SetModel(const CBearingModel& model)
{
   m_Model = model;

   const auto& bearing = m_Model.GetBearing();
   WBFL_LOG(_T("BEToolbox.Bearing"), Debug, _T("Bearing changed: L = {} m, W = {} m, {} layers"), bearing.GetLength(), bearing.GetWidth(), bearing.GetNumIntLayers());

   SetModifiedFlag();
   UpdateAllViews(nullptr);
}

void CBearingDoc::OnHelpFinder()
{
   EAFHelp(EAFGetDocument()->GetDocumentationSetName(),IDH_BEARING);
}


// CBearingDoc diagnostics

#ifdef _DEBUG
void CBearingDoc::AssertValid() const
{
	CBEToolboxDoc::AssertValid();
}

#ifndef _WIN32_WCE
void CBearingDoc::Dump(CDumpContext& dc) const
{
	CBEToolboxDoc::Dump(dc);
}
#endif
#endif //_DEBUG

BOOL CBearingDoc::Init()
{
   if ( !CBEToolboxDoc::Init() )
      return FALSE;

   // The data for a new document. If a file is being opened, LoadTheDocument is called next.
   m_Model = CBearingModel();

   return TRUE;
}

void CBearingDoc::OnCloseDocument()
{
   CBEToolboxDoc::OnCloseDocument();
}

bool CBearingDoc::WriteTheDocument(WBFL::System::IStructuredSave* pStrSave)
{
   m_Model.Save(pStrSave, EAFGetApp()->GetUnitsMode());
   return true;
}

WBFL::EAF::Broker::LoadResult CBearingDoc::LoadTheDocument(WBFL::System::IStructuredLoad* pStrLoad)
{
   // The framework catches XStructuredLoad, logs it, and tells the user that the file can't be opened.
   // The units change only when the whole bearing was read.
   auto unitMode = m_Model.Load(pStrLoad);
   EAFGetApp()->SetUnitsMode(unitMode);
   return WBFL::EAF::Broker::LoadResult::Success;
}

void CBearingDoc::LoadDocumentSettings()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   __super::LoadDocumentSettings();
}

void CBearingDoc::SaveDocumentSettings()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   __super::SaveDocumentSettings();
}

CString CBearingDoc::GetDocumentationRootLocation()
{
   CEAFApp* pApp = EAFGetApp();
   return pApp->GetDocumentationRootLocation();
}

