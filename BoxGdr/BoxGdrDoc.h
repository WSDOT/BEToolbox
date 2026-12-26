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

// CBoxGdrDoc document
#include "..\BEToolboxDoc.h"
#include "BoxGirder.h"
#include <ReportManager\ReportManager.h>

class CBoxGdrDoc : public CBEToolboxDoc
{
	DECLARE_DYNCREATE(CBoxGdrDoc)

public:
	CBoxGdrDoc();
	virtual ~CBoxGdrDoc();

   virtual CString GetToolbarSectionName() override;

   const std::vector<BoxGirderDimensions>& GetGirders() const { return m_Model.Girders; }

   /// Changes the girders and updates the report. Does nothing if they are the same.
   void SetGirders(const std::vector<BoxGirderDimensions>& girders);

#ifdef _DEBUG
	virtual void AssertValid() const override;
#ifndef _WIN32_WCE
	virtual void Dump(CDumpContext& dc) const override;
#endif
#endif

protected:
   /// called when a document is created (New or Open)
   virtual BOOL Init() override; 

   // Called by the framework when the document is to be loaded and saved
   virtual bool WriteTheDocument(WBFL::System::IStructuredSave* pStrSave) override;
   virtual WBFL::EAF::Broker::LoadResult LoadTheDocument(WBFL::System::IStructuredLoad* pStrLoad) override;

   virtual void LoadDocumentSettings() override;
   virtual void SaveDocumentSettings() override;

   virtual CString GetDocumentationRootLocation() override;

   virtual void OnOldFormat(LPCTSTR lpszPathName) override;

   CBoxGirderModel m_Model;

   afx_msg void OnHelpFinder();
	DECLARE_MESSAGE_MAP()
public:

   // over-ride default behavior by destroying column
   virtual void OnCloseDocument() override;
};
