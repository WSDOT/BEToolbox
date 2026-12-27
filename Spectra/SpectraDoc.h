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

// CSpectraDoc document
#include "..\BEToolboxDoc.h"
#include "SpectraSession.h"
#include <ReportManager\ReportManager.h>

class CSpectraDoc : public CBEToolboxDoc
{
	DECLARE_DYNCREATE(CSpectraDoc)

public:
	CSpectraDoc();
	virtual ~CSpectraDoc();

   virtual CString GetToolbarSectionName() override;

#ifdef _DEBUG
	virtual void AssertValid() const override;
#ifndef _WIN32_WCE
	virtual void Dump(CDumpContext& dc) const override;
#endif
#endif

protected:
   virtual void LoadDocumentSettings() override;
   virtual void SaveDocumentSettings() override;

   virtual CString GetDocumentationRootLocation() override;


   afx_msg void OnHelpFinder();
	DECLARE_MESSAGE_MAP()

   CSpectraSession m_Session;

public:
   const CSpectraModel& GetModel() const { return m_Session.GetModel(); }

   /// Changes the input and updates the report. Does nothing if it is the same.
   void SetModel(const CSpectraModel& model);

   [[nodiscard]] CSpectraModel::Result ComputeSpectra(CResponseSpectra* pSpectra) const { return m_Session.ComputeSpectra(pSpectra); }

   virtual void OnCloseDocument() override;
};
