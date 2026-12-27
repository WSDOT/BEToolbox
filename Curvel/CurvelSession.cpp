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
#include "CurvelSession.h"
#include "CurvelChapterBuilder.h"
#include "CurvelFile.h"

CCurvelSession::CCurvelSession()
{
   AddReport(_T("Curvel"), std::make_shared<CToolTitlePageBuilder>(_T("BEToolbox"), _T("CURVEL - Vertical Curve Calculations"), _T("Curvel.png")), { std::make_shared<CCurvelChapterBuilder>(*this) });
}

std::vector<std::_tstring> CCurvelSession::Check() const
{
   std::vector<std::_tstring> problems;
   if (const auto error = m_Model.FindError())
      problems.push_back(*error);
   return problems;
}

std::optional<WBFL::EAF::UnitMode> CCurvelSession::ReadFile(const std::filesystem::path& file)
{
   LoadCurvelFile(file, m_Model);
   return std::nullopt; // the units aren't in the file
}

void CCurvelSession::WriteFile(const std::filesystem::path& file) const
{
   SaveCurvelFile(file, m_Model);
}
