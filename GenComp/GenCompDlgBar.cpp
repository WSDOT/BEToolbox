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

// DlgBar.cpp : implementation file
//

#include "stdafx.h"
#include "..\resource.h"
#include <EAF\EAFApp.h>
#include "GenCompDlgBar.h"
#include <MFCTools\CustomDDX.h>

// CGenCompDialogBar

IMPLEMENT_DYNAMIC(CGenCompDialogBar, CDialogBar)

CGenCompDialogBar::CGenCompDialogBar()
{
}

CGenCompDialogBar::~CGenCompDialogBar()
{
}


BEGIN_MESSAGE_MAP(CGenCompDialogBar, CDialogBar)
END_MESSAGE_MAP()



// CGenCompDialogBar message handlers



void CGenCompDialogBar::DoDataExchange(CDataExchange* pDX)
{
   CDialogBar::DoDataExchange(pDX);

   CEAFApp* pApp = EAFGetApp();

   int i = (pApp->GetUnitsMode() == WBFL::EAF::UnitMode::US ? 0 : 1);
   DDX_Radio(pDX,IDC_US,i);

   DDX_Text(pDX,IDC_N,m_Model.ModularRatio);
   DDV_NonNegativeDouble(pDX,IDC_N,m_Model.ModularRatio);

   if (pDX->m_bSaveAndValidate)
   {
      // the grids tell the user when a cell isn't right
      if (!m_pBasicSectionGrid->ReadPoints(m_Model.BasicSection) || !m_pCompositePieceGrid->ReadPoints(m_Model.CompositePiece))
         pDX->Fail();
   }
   else
   {
      m_pBasicSectionGrid->Fill(m_Model.BasicSection);
      m_pCompositePieceGrid->Fill(m_Model.CompositePiece);
   }
}

void CGenCompDialogBar::ShowModel(const GenCompModel& model)
{
   m_Model = model;
   UpdateData(FALSE);
}

bool CGenCompDialogBar::ReadModel(GenCompModel& model)
{
   if (!UpdateData(TRUE))
      return false;

   model = m_Model;
   return true;
}

BOOL CGenCompDialogBar::Create(CWnd* pParentWnd,UINT nIDTemplate,UINT nStyle,UINT nID)
{
   if ( !CDialogBar::Create(pParentWnd,nIDTemplate,nStyle,nID) )
      return FALSE;

   InitGrids();

   return TRUE;
}

void CGenCompDialogBar::InitGrids()
{
   // See the grids in the header
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   m_pBasicSectionGrid = std::make_unique<CGenCompDimensionGrid>();
   m_pCompositePieceGrid = std::make_unique<CGenCompDimensionGrid>();

	m_pBasicSectionGrid->SubclassDlgItem(IDC_PRIMARY_SHAPE_GRID, this);
   m_pBasicSectionGrid->CustomInit(_T("Basic Section"));

	m_pCompositePieceGrid->SubclassDlgItem(IDC_SECONDARY_SHAPE_GRID, this);
   m_pCompositePieceGrid->CustomInit(_T("Composite Piece"));
}

#if defined _DEBUG
void CGenCompDialogBar::AssertValid() const
{
   AFX_MANAGE_STATE(AfxGetAppModuleState());
   CDialogBar::AssertValid();
}
#endif
