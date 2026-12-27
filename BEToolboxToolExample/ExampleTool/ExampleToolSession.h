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

/// \file ExampleToolSession.h
/// The tool without its windows: its data, its file, the check of its input and its report. The document uses it, and so does
/// BEToolboxCmd.exe, so the windows and the command line do the same.

#include <BEToolboxSession.h>
#include "SimpleBeam.h"

/// CModelSession holds the data (GetModel, SetModel) and creates it for a new document
class CExampleToolSession : public CModelSession<CSimpleBeam>
{
public:
   CExampleToolSession();

   std::vector<std::_tstring> Check() const override;

   std::optional<WBFL::EAF::UnitMode> Load(WBFL::System::IStructuredLoad* pLoad) override;
   using CToolSession::Save; // the one for a file
   void Save(WBFL::System::IStructuredSave* pSave) const override;
};
