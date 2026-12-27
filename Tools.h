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

#include "ToolImpl.h"
#include "BEToolboxCommand.h"

#include ".\BoxGdr\BoxGdrDocTemplate.h"
#include ".\BoxGdr\BoxGdrDoc.h"
#include ".\BoxGdr\BoxGdrRptView.h"
#include ".\BoxGdr\BoxGdrChildFrame.h"

#include ".\GenComp\GenCompDocTemplate.h"
#include ".\GenComp\GenCompDoc.h"
#include ".\GenComp\GenCompRptView.h"
#include ".\GenComp\GenCompChildFrame.h"

#include ".\GirComp\GirCompDocTemplate.h"
#include ".\GirComp\GirCompDoc.h"
#include ".\GirComp\GirCompRptView.h"
#include ".\GirComp\GirCompChildFrame.h"

#include ".\UltCol\UltColDocTemplate.h"
#include ".\UltCol\UltColDoc.h"
#include ".\UltCol\UltColView.h"
#include ".\UltCol\UltColChildFrame.h"

#include ".\Curvel\CurvelDocTemplate.h"
#include ".\Curvel\CurvelDoc.h"
#include ".\Curvel\CurvelRptView.h"
#include ".\Curvel\CurvelChildFrame.h"

#include ".\PGStable\PGStableDocTemplate.h"
#include ".\PGStable\PGStableDoc.h"
#include ".\PGStable\PGStableTabView.h"
#include ".\PGStable\PGStableChildFrame.h"

#include ".\Spectra\SpectraDocTemplate.h"
#include ".\Spectra\SpectraDoc.h"
#include ".\Spectra\SpectraRptView.h"
#include ".\Spectra\SpectraChildFrame.h"

#include ".\Bearing\BearingDocTemplate.h"
#include ".\Bearing\BearingDoc.h"
#include ".\Bearing\BearingRptView.h"
#include ".\Bearing\BearingChildFrame.h"


class CBoxGdrTool : public CToolImpl<CBoxGdrDoc, CBoxGdrChildFrame, CBoxGdrRptView, CBoxGdrDocTemplate, IDR_BOXGDR>, public IHeadlessTool
{
public:
   virtual CString GetName() const override { return _T("BoxGdr"); }
   ToolDescription GetDescription() const override { return { L"BoxGdr", L"Compute the section properties of box girders", L"", L".BoxGdr" }; }
   std::unique_ptr<CToolSession> CreateSession() const override { return std::make_unique<CBoxGdrSession>(); }
};

class CGenCompTool : public CToolImpl<CGenCompDoc, CGenCompChildFrame, CGenCompRptView, CGenCompDocTemplate,IDR_GENCOMP>, public IHeadlessTool
{
public:
   virtual CString GetName() const override { return _T("GenComp"); }
   ToolDescription GetDescription() const override { return { L"GenComp", L"Compute the section properties of composite sections of any shape", L"", L".GenComp" }; }
   std::unique_ptr<CToolSession> CreateSession() const override { return std::make_unique<CGenCompSession>(); }
};

class CGirCompTool : public CToolImpl<CGirCompDoc, CGirCompChildFrame, CGirCompRptView, CGirCompDocTemplate, IDR_GIRCOMP>, public IHeadlessTool
{
public:
   virtual CString GetName() const override { return _T("GirComp"); }
   ToolDescription GetDescription() const override { return { L"GirComp", L"Compute the section properties of composite steel girders", L"", L".GirComp" }; }
   std::unique_ptr<CToolSession> CreateSession() const override { return std::make_unique<CGirCompSession>(); }
};

class CUltColTool : public CToolImpl<CUltColDoc, CUltColChildFrame, CUltColView, CUltColDocTemplate, IDR_ULTCOL>, public IHeadlessTool
{
public:
   virtual CString GetName() const override { return _T("UltCol"); }
   ToolDescription GetDescription() const override { return { L"UltCol", L"Find the capacity of circular columns", L"", L".UltCol" }; }
   std::unique_ptr<CToolSession> CreateSession() const override { return std::make_unique<CUltColSession>(); }
};

class CCurvelTool : public CToolImpl<CCurvelDoc, CCurvelChildFrame, CCurvelRptView, CCurvelDocTemplate, IDR_CURVEL>, public IHeadlessTool
{
public:
   virtual CString GetName() const override { return _T("Curvel"); }
   ToolDescription GetDescription() const override { return { L"Curvel", L"Compute the elevations of a vertical curve", L"", L".Curvel" }; }
   std::unique_ptr<CToolSession> CreateSession() const override { return std::make_unique<CCurvelSession>(); }
};

class CPGStableTool : public CToolImpl<CPGStableDoc, CPGStableChildFrame, CPGStableTabView, CPGStableDocTemplate, IDR_PGSTABLE>, public IHeadlessTool
{
public:
   virtual CString GetName() const override { return _T("PGStable"); }
   ToolDescription GetDescription() const override { return { L"PGStable", L"Check the stability of prestressed girders during lifting and hauling", L"", L".PGStable" }; }
   std::unique_ptr<CToolSession> CreateSession() const override { return std::make_unique<CPGStableSession>(); }
};

class CSpectraTool : public CToolImpl<CSpectraDoc, CSpectraChildFrame, CSpectraRptView, CSpectraDocTemplate, IDR_SPECTRA>, public IHeadlessTool
{
public:
   virtual CString GetName() const override { return _T("Spectra"); }
   ToolDescription GetDescription() const override { return { L"Spectra", L"Compute the design response spectrum of a location", L"", L".Spectra" }; }
   std::unique_ptr<CToolSession> CreateSession() const override { return std::make_unique<CSpectraSession>(); }
};

class CBearingTool : public CToolImpl<CBearingDoc, CBearingChildFrame, CBearingRptView, CBearingDocTemplate, IDR_BEARING>, public IHeadlessTool
{
public:
   virtual CString GetName() const override { return _T("Bearing"); }
   ToolDescription GetDescription() const override { return { L"BrgCalc", L"Check elastomeric bearings", L"", L".BrgCalc" }; }
   std::unique_ptr<CToolSession> CreateSession() const override { return std::make_unique<CBearingSession>(); }
};
