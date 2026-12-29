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

#pragma once

// CBEToolboxDoc document
#include "BEToolboxLib.h"
#include "BEToolboxSession.h"
#include <EAF\EAFDocument.h>
#include <ReportManager\ReportBuilderManager.h>

class BETCLASS CBEToolboxDoc : public CEAFDocument
{
	DECLARE_DYNAMIC(CBEToolboxDoc)

public:
	CBEToolboxDoc();
	virtual ~CBEToolboxDoc();

   virtual void DoIntegrateWithUI(BOOL bIntegrate) override;
   virtual BOOL GetStatusBarMessageString(UINT nID,CString& rMessage) const override;
   virtual BOOL GetToolTipMessageString(UINT nID, CString& rMessage) const override;

   /// The tools calculate when a view is drawn or a report is made. The results that a tool keeps (M3C, RCCapacity) are stored when they are
   /// complete, so an error can't leave wrong ones. A tool that stores results in steps has to override this and discard them.
   virtual bool DiscardResults() override;

   const std::shared_ptr<WBFL::ReportMgr::ReportBuilderManager>& GetReportManager();
   const std::shared_ptr<const WBFL::ReportMgr::ReportBuilderManager>& GetReportManager() const;

#ifdef _DEBUG
	virtual void AssertValid() const override;
#ifndef _WIN32_WCE
	virtual void Dump(CDumpContext& dc) const override;
#endif
#endif

protected:
   /// Makes this the document of a session. A document that has one in a member calls this in its constructor. The document then creates,
   /// opens and saves the session's data, shows its reports, and gives it the application's display units. A document without a session
   /// overrides Init, WriteTheDocument and LoadTheDocument.
   void UseSession(CToolSession& session);

   /// called when a document is created (New or Open)
   virtual BOOL Init();

   virtual bool WriteTheDocument(WBFL::System::IStructuredSave* pStrSave) override;
   virtual WBFL::EAF::Broker::LoadResult LoadTheDocument(WBFL::System::IStructuredLoad* pStrLoad) override;
   virtual BOOL OpenTheDocument(LPCTSTR lpszPathName) override;
   virtual BOOL SaveTheDocument(LPCTSTR lpszPathName) override;

   virtual void LoadToolbarState() override;
   virtual void SaveToolbarState() override;

   afx_msg void OnAbout();

	DECLARE_MESSAGE_MAP()
public:
   virtual BOOL OnOpenDocument(LPCTSTR lpszPathName) override;
   virtual void OnCloseDocument() override;
   virtual CString GetRootNodeName() override;
   virtual Float64 GetRootNodeVersion() override;

protected:
   std::shared_ptr<WBFL::EAF::ToolBar> m_MyToolBar;


   virtual void OnOldFormat(LPCTSTR lpszPathName);

   virtual UINT GetToolbarID();
   virtual void LoadToolbarResource();
   virtual HINSTANCE GetResourceInstance() override;

   HICON m_hMainFrameBigIcon;
   HICON m_hMainFrameSmallIcon;

private:
   CToolSession* m_pSession = nullptr;
   std::shared_ptr<WBFL::ReportMgr::ReportBuilderManager> m_pRptMgr{ WBFL::ReportMgr::ReportBuilderManager::Create() };
   std::shared_ptr<const WBFL::ReportMgr::ReportBuilderManager> m_pConstRptMgr{ m_pRptMgr };
};
