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

// CPGStableFormView form view

class CPGStableFormView : public CFormView
{
	DECLARE_DYNAMIC(CPGStableFormView)

   virtual void OnActivateView() = 0;
   virtual void OnDeactivateView() = 0;
	virtual void RefreshReport() = 0;
	virtual BOOL IsDataValid() = 0;

   virtual BOOL Create(LPCTSTR lpszClassName, LPCTSTR lpszWindowName, DWORD dwRequestedStyle, const RECT& rect, CWnd* pParentWnd, UINT nID, CCreateContext* pContext) override;

protected:
	CPGStableFormView(UINT nTemplate);
	virtual ~CPGStableFormView();

	// There was a bug that cause reports to be generated during OnInitialUpdate (document loading time).
	// This is undesirable for many reasons The class and data member below should be used in child class' 
	// OnInitialUpdate and RefreshReport() to prevent this
	class OnInitBoolHolder
	{
	public:
		OnInitBoolHolder(BOOL& rBool) :
			m_rBool(rBool)
		{
			m_rBool = FALSE;
		}

		~OnInitBoolHolder()
		{
			m_rBool = TRUE;
		}

		BOOL& m_rBool;

	};

	BOOL m_bViewInitialized; // set to FALSE until OnInitialUpdate completes. The child dialog windows are not created until OnInitialUpdate is called

};
