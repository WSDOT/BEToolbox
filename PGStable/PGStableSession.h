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

/// \file PGStableSession.h
/// The PGStable tool without its windows

#include "..\BEToolboxSession.h"
#include "PGStableFile.h"

class CPGStableSession : public CModelSession<PGStableProject>
{
public:
   CPGStableSession();

   /// The document changes the project's values one at a time
   PGStableProject& GetProject() { return m_Model; }

   /// Every kind of analysis has a report, and some girders can't be analyzed for all of them
   std::vector<std::_tstring> Check() const override;

   std::optional<WBFL::EAF::UnitMode> Load(WBFL::System::IStructuredLoad* pLoad) override { return m_Model.Load(pLoad); }
   void Save(WBFL::System::IStructuredSave* pSave) const override { m_Model.Save(pSave, GetUnitMode()); }
};
