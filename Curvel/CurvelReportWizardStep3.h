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

#include "CurvelGrid.h"


#include "CurvelModel.h"

// CCurvelReportWizardStep3 dialog

class CCurvelReportWizardStep3 : public CPropertyPage
{
	DECLARE_DYNAMIC(CCurvelReportWizardStep3)

public:
	CCurvelReportWizardStep3();
	virtual ~CCurvelReportWizardStep3();

   /// Puts this page's values in the model
   void UpdateModel(CurvelModel& model) const;

// Dialog Data
	enum { IDD = IDD_CURVEL_WIZ_3 };

protected:
	virtual void DoDataExchange(CDataExchange* pDX) override;    // DDX/DDV support
   virtual BOOL PreTranslateMessage(MSG* pMsg) override;

   void InitFromModel(const CurvelModel& model);

   afx_msg void OnHelp();

   CCurvelLocationGrid<IndividualStation> m_IndividualStationGrid;
   std::vector<IndividualStation> m_IndividualStations;

   CCurvelLocationGrid<StationRange> m_StationRangeGrid;
   std::vector<StationRange> m_StationRanges;

   CCurvelLocationGrid<SkewLine> m_SkewLineGrid;
   std::vector<SkewLine> m_SkewLines;

	DECLARE_MESSAGE_MAP()
public:
   virtual LRESULT OnWizardNext() override;
   virtual LRESULT OnWizardBack() override;
   virtual BOOL OnWizardFinish() override;
   virtual BOOL OnInitDialog() override;
   virtual BOOL OnSetActive() override;
   virtual BOOL OnKillActive() override;

   afx_msg void OnAddIndividualStation();
   afx_msg void OnRemoveIndividualStation();
   afx_msg void OnUpdateRemoveIndividualStation(CCmdUI* pCmdUI);

   afx_msg void OnAddStationRange();
   afx_msg void OnRemoveStationRange();
   afx_msg void OnUpdateRemoveStationRange(CCmdUI* pCmdUI);

   afx_msg void OnAddSkewLine();
   afx_msg void OnRemoveSkewLine();
   afx_msg void OnUpdateRemoveSkewLine(CCmdUI* pCmdUI);
};
