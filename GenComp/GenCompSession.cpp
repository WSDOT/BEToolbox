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
#include "GenCompSession.h"
#include "GenCompChapterBuilder.h"
#include "GenCompFile.h"

CGenCompSession::CGenCompSession()
{
   AddReport(_T("GenComp"), std::make_shared<CToolTitlePageBuilder>(_T("BEToolbox"), _T("General Composite Section Properties")), { std::make_shared<CGenCompChapterBuilder>(*this) });
}

std::vector<std::_tstring> CGenCompSession::Check() const
{
   std::vector<std::_tstring> problems;
   if (const auto error = m_Model.FindError())
      problems.push_back(*error);
   return problems;
}

std::optional<WBFL::EAF::UnitMode> CGenCompSession::ReadFile(const std::filesystem::path& file)
{
   return LoadGenCompFile(file, m_Model);
}

void CGenCompSession::WriteFile(const std::filesystem::path& file) const
{
   SaveGenCompFile(file, m_Model, GetUnitMode());
}
