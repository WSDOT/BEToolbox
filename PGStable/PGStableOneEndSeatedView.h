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

/// One end of the girder is lifted, and the other end is on the haul truck
class CPGStableOneEndSeatedView : public CPGStableTruckView
{
	DECLARE_DYNCREATE(CPGStableOneEndSeatedView)

public:
	enum { IDD = IDD_PGSTABLEONEENDSEATEDVIEW };

protected:
	CPGStableOneEndSeatedView();           // protected constructor used by dynamic creation

	virtual void DoDataExchange(CDataExchange* pDX) override;    // DDX/DDV support
   virtual void OnInitialUpdate() override;
   virtual void LoadCriteria() override;
   virtual std::initializer_list<int> GetCriteriaControls() const override;

	DECLARE_MESSAGE_MAP()

   afx_msg void OnCopy();

private:
   /// Copies the input for lifting and hauling to the document's input for this view
   void CopyInput();

   CPGStableOneEndSeatedCriteria m_OneEndSeatedCriteria;
};
