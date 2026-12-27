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

// CGenCompDoc document
#include "..\BEToolboxDoc.h"
#include <ReportManager\ReportManager.h>
#include "GenCompModel.h"

class CGenCompDoc : public CBEToolboxDoc
{
	DECLARE_DYNCREATE(CGenCompDoc)

public:
	CGenCompDoc();
	virtual ~CGenCompDoc();

   virtual CString GetToolbarSectionName() override;

   const GenCompModel& GetModel() const { return m_Model; }

   /// Changes the model and updates the report. Does nothing if it is the same.
   void SetModel(const GenCompModel& model);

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

   GenCompModel m_Model;

   afx_msg void OnHelpFinder();
   DECLARE_MESSAGE_MAP()
};
