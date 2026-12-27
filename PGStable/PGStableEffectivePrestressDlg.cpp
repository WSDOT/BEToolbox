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

// PGStableEffectivePrestressDlg.cpp : implementation file
//

#include "stdafx.h"
#include "..\resource.h"
#include "PGStableEffectivePrestressDlg.h"
#include "PGStableDDX.h"

// CPGStableEffectivePrestressDlg dialog

IMPLEMENT_DYNAMIC(CPGStableEffectivePrestressDlg, CDialog)

CPGStableEffectivePrestressDlg::CPGStableEffectivePrestressDlg(CWnd* pParent /*=nullptr*/)
	: CDialog(CPGStableEffectivePrestressDlg::IDD, pParent)
{

}

CPGStableEffectivePrestressDlg::~CPGStableEffectivePrestressDlg()
{
}

void CPGStableEffectivePrestressDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
   DDX_PGStableGrid(pDX, IDC_FPE_GRID, m_Grid, m_Strands.m_vFpe, m_Numbers);
}


BEGIN_MESSAGE_MAP(CPGStableEffectivePrestressDlg, CDialog)
   ON_BN_CLICKED(IDC_ADD, &CPGStableEffectivePrestressDlg::OnAdd)
   ON_BN_CLICKED(IDC_REMOVE, &CPGStableEffectivePrestressDlg::OnRemove)
END_MESSAGE_MAP()

// CPGStableEffectivePrestressDlg message handlers

BOOL CPGStableEffectivePrestressDlg::OnInitDialog()
{
   m_Grid.SubclassDlgItem(IDC_FPE_GRID,this);
   m_Grid.CustomInit();

   CDialog::OnInitDialog();

   return TRUE;  // return TRUE unless you set the focus to a control
   // EXCEPTION: OCX Property Pages should return FALSE
}

void CPGStableEffectivePrestressDlg::OnAdd()
{
   m_Grid.AddItem();
}

void CPGStableEffectivePrestressDlg::OnRemove()
{
   m_Grid.RemoveSelectedItems();
}
