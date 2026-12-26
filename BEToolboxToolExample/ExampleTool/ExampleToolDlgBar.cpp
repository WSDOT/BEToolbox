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

#include "stdafx.h"
#include "..\resource.h"
#include "ExampleToolDlgBar.h"
#include "SimpleBeam.h"
#include <EAF\EAFApp.h>
#include <MFCTools\CustomDDX.h>

IMPLEMENT_DYNAMIC(CExampleToolDlgBar, CDialogBar)

void CExampleToolDlgBar::DoDataExchange(CDataExchange* pDX)
{
   CDialogBar::DoDataExchange(pDX);

   CEAFApp* pApp = EAFGetApp();
   const WBFL::Units::IndirectMeasure* pDisplayUnits = pApp->GetDisplayUnits();

   int units = (pApp->GetUnitsMode() == WBFL::EAF::UnitMode::US ? 0 : 1);
   DDX_Radio(pDX, IDC_US, units);

   // DDX_UnitValueAndTag converts between system units and the user's units.
   // The DDV functions tell the user what is wrong, and UpdateData(TRUE) then returns FALSE.
   DDX_UnitValueAndTag(pDX, IDC_SPAN_LENGTH, IDC_SPAN_LENGTH_UNIT, m_SpanLength, pDisplayUnits->SpanLength);
   DDV_UnitValueGreaterThanZero(pDX, IDC_SPAN_LENGTH, m_SpanLength, pDisplayUnits->SpanLength);
   DDV_UnitValueLimitOrLess(pDX, IDC_SPAN_LENGTH, m_SpanLength, CSimpleBeam::MaxSpanLength, pDisplayUnits->SpanLength);

   DDX_UnitValueAndTag(pDX, IDC_UNIFORM_LOAD, IDC_UNIFORM_LOAD_UNIT, m_UniformLoad, pDisplayUnits->ForcePerLength);
   DDV_UnitValueZeroOrMore(pDX, IDC_UNIFORM_LOAD, m_UniformLoad, pDisplayUnits->ForcePerLength);
   DDV_UnitValueLimitOrLess(pDX, IDC_UNIFORM_LOAD, m_UniformLoad, CSimpleBeam::MaxUniformLoad, pDisplayUnits->ForcePerLength);
}
