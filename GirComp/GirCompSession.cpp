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
#include "GirCompSession.h"
#include "GirCompChapterBuilder.h"
#include <format>

CGirCompSession::CGirCompSession()
{
   AddReport(_T("GirComp"), std::make_shared<CToolTitlePageBuilder>(_T("BEToolbox"), _T("Composite Section Properties"), _T("GirComp.png")), { std::make_shared<CGirCompChapterBuilder>(*this) });
}

std::vector<std::_tstring> CGirCompSession::Check() const
{
   if (m_Model.Girders.empty())
      return { _T("There are no girders.") };

   std::vector<std::_tstring> problems;
   for (std::size_t i = 0; i < m_Model.Girders.size(); i++)
   {
      if (const auto error = m_Model.Girders[i].FindError())
         problems.push_back(std::format(_T("Problem No. {}: {}"), i + 1, *error));
   }
   return problems;
}
