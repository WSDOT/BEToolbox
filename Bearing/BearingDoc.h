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

// CBearingDoc document
#include "..\BEToolboxDoc.h"
#include <WBFLTools.h>
#include <WBFLUnitServer.h>
#include <LRFD/BDSManager.h>
#include <ReportManager\ReportManager.h>
#include <Math\PiecewiseFunction.h>
#include <EngTools\Bearing.h>
#include <EngTools\BearingLoads.h>
#include <EngTools\BearingDesignCriteria.h>


class CBearingDoc : public CBEToolboxDoc
{
	DECLARE_DYNCREATE(CBearingDoc)

public:
	CBearingDoc();
	virtual ~CBearingDoc();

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

   // This document's data still persists through WBFLTools' COM interfaces. The overrides above reach
   // these through the WBFLTools persistence shim (COM Migration Plan, Part 2 step 4).
   HRESULT WriteTheDocumentCom(IStructuredSave* pStrSave);
   HRESULT LoadTheDocumentCom(IStructuredLoad* pStrLoad);

   virtual void LoadDocumentSettings() override;
   virtual void SaveDocumentSettings() override;

   virtual CString GetDocumentationRootLocation() override;

   afx_msg void OnHelpFinder();
	DECLARE_MESSAGE_MAP()

public:
   virtual void OnCloseDocument() override;

   const WBFL::EngTools::BearingDesignCriteria& GetBearingDesignCriteria() const;

   void SetBearing(const WBFL::EngTools::Bearing& brg, const WBFL::EngTools::BearingLoads& brg_loads, 
	   const WBFL::EngTools::BearingDesignCriteria& brg_criteria);
   const WBFL::EngTools::Bearing& GetBearing() const;
   const WBFL::EngTools::BearingLoads& GetBearingLoads() const;

private:

	WBFL::EngTools::BearingDesignCriteria m_criteria;
	WBFL::EngTools::Bearing m_bearing;
	WBFL::EngTools::BearingLoads m_bearing_loads;

};
