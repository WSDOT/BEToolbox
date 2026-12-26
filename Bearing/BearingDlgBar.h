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
#include <EngTools\Bearing.h>
#include <EngTools\BearingLoads.h>
#include <EngTools\BearingCalculator.h>
#include "BearingDoc.h"
#include <MfcTools\MetaFileStatic.h>





// CBearingDialogBar
class CBearingDialogBar : public CDialogBar
{
	DECLARE_DYNAMIC(CBearingDialogBar)

public:
	CBearingDialogBar();
	virtual ~CBearingDialogBar();

   /// The values to show. Call UpdateData(FALSE) next.
   void SetModel(const CBearingModel& model);

   /// The values in the panel. Call UpdateData(TRUE) first; it must have returned TRUE.
   CBearingModel GetModel() const;

private:

	int m_method = 0;
	Float64 m_length = 0;
	Float64 m_width = 0;
	Float64 m_cover = 0;
	Float64 m_layer = 0;
	Float64 m_shim = 0;
	IndexType m_n_layers = 0;
	Float64 m_Gmin = 0;
	Float64 m_Gmax = 0;
	Float64 m_Fy = 0;
	Float64 m_Fth = 0;
	Float64 m_DL = 0;
	Float64 m_LL = 0;
	Float64 m_rot_st = 0;
	Float64 m_rot_cy = 0;
	Float64 m_rot_x = 0;
	Float64 m_rot_y = 0;
	Float64 m_shear_def = 0;
	bool m_fixed_x = false;
	bool m_fixed_y = false;
	bool m_ext_plates = false;
	WBFL::LRFD::BDSManager::Edition m_specification = WBFL::LRFD::BDSManager::GetLatestEdition();
	CBearingModel m_model; ///< holds what the panel doesn't show



protected:
	DECLARE_MESSAGE_MAP()

#if defined _DEBUG
   void AssertValid() const;
#endif
   
   virtual void DoDataExchange(CDataExchange* pDX) override;

public:
   virtual BOOL Create(CWnd* pParentWnd, UINT nIDTemplate, UINT nStyle, UINT nID) override;

};
