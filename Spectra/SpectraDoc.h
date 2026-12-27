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
#include "SpectraModel.h"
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
   /// called when a document is created (New or Open)
   virtual BOOL Init(); 

   // Called by the framework when the document is to be loaded and saved
   virtual bool WriteTheDocument(WBFL::System::IStructuredSave* pStrSave) override;
   virtual WBFL::EAF::Broker::LoadResult LoadTheDocument(WBFL::System::IStructuredLoad* pStrLoad) override;

   virtual void LoadDocumentSettings() override;
   virtual void SaveDocumentSettings() override;

   virtual CString GetDocumentationRootLocation() override;


   afx_msg void OnHelpFinder();
	DECLARE_MESSAGE_MAP()

   CSpectraModel m_Model;
   std::optional<CSeismicHazardMap> m_Map; ///< read in Init

public:
   const CSpectraModel& GetModel() const { return m_Model; }

   /// Changes the input and updates the report. Does nothing if it is the same.
   void SetModel(const CSpectraModel& model);

   [[nodiscard]] CSpectraModel::Result ComputeSpectra(CResponseSpectra* pSpectra) const;

   virtual void OnCloseDocument() override;
};
