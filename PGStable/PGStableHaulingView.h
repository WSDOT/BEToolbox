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

#include "PGStableTruckView.h"

/// Hauling the girder
class CPGStableHaulingView : public CPGStableTruckView
{
	DECLARE_DYNCREATE(CPGStableHaulingView)

public:
	enum { IDD = IDD_PGSTABLEHAULINGVIEW };

protected:
	CPGStableHaulingView();           // protected constructor used by dynamic creation

	virtual void DoDataExchange(CDataExchange* pDX) override;    // DDX/DDV support
   virtual void FillLists() override;
   virtual void LoadCriteria() override;
   virtual void UpdateControls() override;
   virtual std::initializer_list<int> GetCriteriaControls() const override;
   virtual void UpdateTruckControls(const HaulTruckLibraryEntry* pTruck) override;

	DECLARE_MESSAGE_MAP()
   afx_msg void OnClickedTensionMaxSuper();

private:
   CPGStableHaulingCriteria m_HaulingCriteria;
};
