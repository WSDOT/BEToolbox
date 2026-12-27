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

// CCurvelDoc document
#include "..\BEToolboxDoc.h"
#include "CurvelModel.h"
#include <ReportManager\ReportManager.h>

class CCurvelDoc : public CBEToolboxDoc
{
	DECLARE_DYNCREATE(CCurvelDoc)

public:
	CCurvelDoc();
	virtual ~CCurvelDoc();

   virtual CString GetToolbarSectionName() override;

   const std::shared_ptr<WBFL::ReportMgr::ReportSpecificationBuilder>& GetReportSpecificationBuilder() const;
   const std::shared_ptr<WBFL::ReportMgr::ReportSpecification>& GetDefaultReportSpecification() const;

   const CurvelModel& GetModel() const { return m_Model; }

   /// Changes the input. Does nothing if it is the same. The caller updates the report.
   void SetModel(const CurvelModel& model);

#ifdef _DEBUG
	virtual void AssertValid() const override;
#ifndef _WIN32_WCE
	virtual void Dump(CDumpContext& dc) const override;
#endif
#endif

	virtual BOOL OnNewDocument() override;

protected:
   virtual BOOL OpenTheDocument(LPCTSTR lpszPathName) override;
   virtual BOOL SaveTheDocument(LPCTSTR lpszPathName) override;

   virtual void LoadDocumentSettings() override;
   virtual void SaveDocumentSettings() override;

   virtual CString GetDocumentationRootLocation() override;

   virtual void OnOldFormat(LPCTSTR lpszPathName) override;

   afx_msg void OnHelpFinder();
   DECLARE_MESSAGE_MAP()

private:
   CurvelModel m_Model;

   std::shared_ptr<WBFL::ReportMgr::ReportSpecificationBuilder> m_pRptSpecBuilder;
   std::shared_ptr<WBFL::ReportMgr::ReportSpecification> m_pDefaultRptSpec; // this is the default spec that is
   // used to get things started... after the report is displayed, the view holds the real report spec
};
