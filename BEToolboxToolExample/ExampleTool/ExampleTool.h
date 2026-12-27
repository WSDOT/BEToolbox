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

#include "resource.h"
#include <BEToolboxCommand.h>
#include <ToolImpl.h>

#include "ExampleToolDocTemplate.h"
#include "ExampleToolDoc.h"
#include "ExampleToolView.h"
#include "ExampleToolChildFrame.h"

class CExampleTool : public CToolImpl<CExampleToolDoc, CExampleToolChildFrame, CExampleToolView, CExampleToolDocTemplate, IDR_EXAMPLE>, public IHeadlessTool
{
public:
   virtual CString GetName() const override { return _T("ExampleTool"); }

   // IHeadlessTool: for BEToolboxCmd.exe. The name, what the tool does, more help (or nothing), and the extension of its files.
   ToolDescription GetDescription() const override { return { L"ExampleTool", L"Analyze a simple span beam with a uniform load", L"", L".bet" }; }
   std::unique_ptr<CToolSession> CreateSession() const override { return std::make_unique<CExampleToolSession>(); }
};
