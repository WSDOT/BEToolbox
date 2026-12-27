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
#include "ExampleToolSession.h"
#include "ExampleToolChapterBuilder.h"

CExampleToolSession::CExampleToolSession()
{
   // The tool has one report with one chapter
   AddReport(_T("Example Tool"), std::make_shared<CToolTitlePageBuilder>(_T("Example Tool"), _T("Simple Span Beam")), { std::make_shared<CExampleToolChapterBuilder>(*this) });
}

std::vector<std::_tstring> CExampleToolSession::Check() const
{
   // Return a text for each reason the results can't be computed. Here there aren't any: the input panel and the file only accept
   // beams that can be analyzed.
   return {};
}

std::optional<WBFL::EAF::UnitMode> CExampleToolSession::Load(WBFL::System::IStructuredLoad* pLoad)
{
   // Don't catch XStructuredLoad here. BridgeLink and the command line catch it, log where in the file the problem is, and tell the
   // user that the file can't be opened.
   m_Model.Load(pLoad);
   return std::nullopt; // return the display units if your file has them
}

void CExampleToolSession::Save(WBFL::System::IStructuredSave* pSave) const
{
   m_Model.Save(pSave);
}
