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

// ExampleToolDoc.cpp : implementation file
//

#include "stdafx.h"
#include "..\resource.h"
#include "ExampleToolDoc.h"
#include "ExampleToolChildFrame.h"
#include "ExampleToolChapterBuilder.h"
#include "BEToolboxStatusBar.h"
#include "ExampleTool.hh"

#include <EAF\EAFUtilities.h>
#include <EAF\EAFApp.h>
#include <EAF\Help.h>
#include <ReportManager\ReportManager.h>
#include <System\Logger.h>



// CExampleToolDoc

IMPLEMENT_DYNCREATE(CExampleToolDoc, CBEToolboxDoc)

CExampleToolDoc::CExampleToolDoc()
{
   // The tool has one report with one chapter
   auto pReportBuilder = std::make_shared<WBFL::ReportMgr::ReportBuilder>(_T("Example Tool"));
   pReportBuilder->AddChapterBuilder(std::make_shared<CExampleToolChapterBuilder>(m_Beam));
   GetReportManager()->AddReportBuilder(pReportBuilder);

   EnableUIHints(FALSE); // not using UIHints feature
}

CExampleToolDoc::~CExampleToolDoc()
{
}


BEGIN_MESSAGE_MAP(CExampleToolDoc, CBEToolboxDoc)
   ON_COMMAND(ID_HELP_FINDER, OnHelpFinder)
END_MESSAGE_MAP()

void CExampleToolDoc::OnHelpFinder()
{
   EAFHelp(EAFGetDocument()->GetDocumentationSetName(),IDH_EXAMPLE);
}


// CExampleToolDoc diagnostics

#ifdef _DEBUG
void CExampleToolDoc::AssertValid() const
{
	CBEToolboxDoc::AssertValid();
}

#ifndef _WIN32_WCE
void CExampleToolDoc::Dump(CDumpContext& dc) const
{
	CBEToolboxDoc::Dump(dc);
}
#endif
#endif //_DEBUG

BOOL CExampleToolDoc::Init()
{
   if (!CBEToolboxDoc::Init())
   {
      return FALSE;
   }

   // The data for a new document. If a file is being opened, LoadTheDocument is called next.
   m_Beam = CSimpleBeam();
   return TRUE;
}

void CExampleToolDoc::OnCloseDocument()
{
   CBEToolboxDoc::OnCloseDocument();
}

void CExampleToolDoc::SetBeam(const CSimpleBeam& beam)
{
   if (m_Beam == beam)
      return;

   m_Beam = beam;

   // Log with a category for your tool. Debug messages are off unless the user turns the category on.
   WBFL_LOG(_T("BEToolbox.ExampleTool"), Debug, _T("Beam changed: L = {} m, w = {} N/m"), beam.GetSpanLength(), beam.GetUniformLoad());

   SetModifiedFlag();
   UpdateAllViews(nullptr);
}

bool CExampleToolDoc::WriteTheDocument(WBFL::System::IStructuredSave* pStrSave)
{
   m_Beam.Save(pStrSave);
   return true;
}

WBFL::EAF::Broker::LoadResult CExampleToolDoc::LoadTheDocument(WBFL::System::IStructuredLoad* pStrLoad)
{
   // Don't catch XStructuredLoad here. The framework catches it, logs where in the file the problem is,
   // tells the user that the file can't be opened, and discards this document.
   m_Beam.Load(pStrLoad);
   return WBFL::EAF::Broker::LoadResult::Success;
}

void CExampleToolDoc::LoadDocumentSettings()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   CBEToolboxDoc::LoadDocumentSettings();
}

void CExampleToolDoc::SaveDocumentSettings()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   CBEToolboxDoc::SaveDocumentSettings();
}

CString CExampleToolDoc::GetDocumentationRootLocation()
{
   // clearly a dummy URL, but you get the idea... this is the
   // URL where your documentation is located
   // be sure to include the last '/'
   return _T("http://www.somewhere.com/Documentation/");

   //CEAFApp* pApp = EAFGetApp();
   //return pApp->GetDocumentationRootLocation();
}

CString CExampleToolDoc::GetDocumentationSetName()
{
   // Return the name of your documentation set
   return _T("ExampleDocs");
   //return CBEToolboxDoc::GetDocumentationSetName(); // this returns BEToolbox
}

CString CExampleToolDoc::GetDocumentationURL()
{
   // Return the URL for documation for the application
   // Called by GetDocumenentLocation to form the complete
   // documentation URL. The typical format for documentation URLs is:
   // For an Online source
   //     GetDocumentationRootLocation() + m_pszExeName + major.minor version number
   // For a local source
   //     GetDocumentationRootLocation() + m_pszExename

   return GetDocumentationRootLocation();
}

CString CExampleToolDoc::GetToolbarSectionName()
{
   // This is the name that is used in the registry to
   // save/load the toolbar state
   return _T("ExampleTool");
}

UINT CExampleToolDoc::GetToolbarID()
{
   // return the resource ID for this tool's toolbar
   return IDR_EXAMPLE;
}

void CExampleToolDoc::LoadToolbarResource()
{
   // Set the module state to this DLL before the BEToolbox application
   // loads the toolbar resource (identified by the return value of GetToolbarID())
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   CBEToolboxDoc::LoadToolbarResource();
}

