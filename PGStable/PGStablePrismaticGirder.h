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

#include <MfcTools\MetaFileStatic.h>
#include "PGStableStressPointGrid.h"
#include "PGStablePointLoadGrid.h"
#include "PGStableGirderControl.h"
#include "PGStableLongRebarGrid.h"
#include "PGStableNumbers.h"
#include <optional>

// CPGStablePrismaticGirder dialog

class CPGStablePrismaticGirder : public CDialog, public CPGStableGirderControlParent
{
	DECLARE_DYNAMIC(CPGStablePrismaticGirder)

public:
	CPGStablePrismaticGirder(CWnd* pParent = nullptr);   // standard constructor
	virtual ~CPGStablePrismaticGirder();

// Dialog Data
	enum { IDD = IDD_PRISMATIC_GIRDER };

   // CPGStableGirderControlParent
   virtual std::vector<std::pair<Float64,Float64>> GetGirderProfile() override;
   virtual void GetStrandProfiles(std::vector<std::pair<Float64,Float64>>* pvStraight,std::vector<std::pair<Float64,Float64>>* pvHarped,std::vector<std::pair<Float64,Float64>>* pvTemp) override;

   // data validation to avoid tab changing when data is bad
   BOOL IsDataValid();


protected:
	virtual void DoDataExchange(CDataExchange* pDX) override;    // DDX/DDV support

   CMetaFileStatic m_StrandLayout;
   CPGStableGirderControl m_ctrlGirder;
   std::unique_ptr<CPGStablePointLoadGrid> m_pPointLoadGrid;
   std::unique_ptr<CPGStableStressPointGrid> m_pStressPointGrid;
   std::unique_ptr<CPGStableLongRebarGrid> m_pPGStableLongRebarGrid;

   CPGStableNumbers m_Numbers;
   std::optional<PGStableGridText::StressPoints> m_UserStressPoints; ///< the user's stress points, while computed ones are shown

   CRebarMaterialComboBox m_cbRebar;

   /// Reads the girder, and the strands if pStrands isn't nullptr. Returns false if a value isn't right.
   bool TryReadGirder(WBFL::Stability::Girder& girder, CPGStableStrands* pStrands);
   void UpdateStressPoints();

	DECLARE_MESSAGE_MAP()
public:
   afx_msg void OnAddPointLoad();
   afx_msg void OnRemovePointLoad();
   afx_msg void OnUpdateRemove(CCmdUI* pCmdUI);
   afx_msg LRESULT OnCommandHelp(WPARAM, LPARAM lParam);

   BOOL AreLoadsSelected();
   virtual BOOL OnInitDialog() override;
   afx_msg void OnPSMethodChanged();
   afx_msg void OnGirderChanged();
   afx_msg void OnBnClickedComputeStressPoints();
   afx_msg void OnBnClickedDefineStressPoints();
   afx_msg void OnBnClickedInsertRebarRow();
   afx_msg void OnChangedStressPointDimension();
   afx_msg void OnRebarMaterialChanged();
   afx_msg void OnRemoveRebarRows();
   virtual void OnCancel();
   virtual void OnOK();

   void OnUnitsChanged();
   void UpdateRebarControls();
};
