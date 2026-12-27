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
#include "GirCompChildFrame.h"
#include "..\BEToolboxStatusBar.h"

#include <EAF\EAFUtilities.h>
#include <EAF\EAFApp.h>

#include <System\Logger.h>

// CGirCompDoc

IMPLEMENT_DYNCREATE(CGirCompDoc, CBEToolboxDoc)

CGirCompDoc::CGirCompDoc() : CBEToolboxDoc()
{
   UseSession(m_Session);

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
   if (GetGirders() == girders)
      return;

   CGirCompModel model;
   model.Girders = girders;
   m_Session.SetModel(model);
   WBFL_LOG(_T("BEToolbox.GirComp"), Debug, _T("Girders changed: {} girders"), girders.size());

   SetModifiedFlag();
   UpdateAllViews(nullptr);
}
