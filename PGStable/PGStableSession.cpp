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
#include "PGStableSession.h"
#include "PGStableChapterBuilders.h"
#include "PGStableTitlePageBuilder.h"
#include <format>

CPGStableSession::CPGStableSession()
{
   const auto pTitlePage = std::make_shared<CPGStableTitlePageBuilder>(*this);
   for (const auto& [name, modelType] : { std::pair{ _T("Lifting"), ModelType::Lifting }, std::pair{ _T("Hauling"), ModelType::Hauling }, std::pair{ _T("OneEndSeated"), ModelType::OneEndSeated } })
      AddReport(name, pTitlePage, { std::make_shared<CPGStableSummaryChapterBuilder>(*this, modelType), std::make_shared<CPGStableDetailsChapterBuilder>(*this, modelType) });
}

std::vector<std::_tstring> CPGStableSession::Check() const
{
   std::vector<std::_tstring> problems;
   for (const auto& [name, modelType] : { std::pair{ _T("Lifting"), ModelType::Lifting }, std::pair{ _T("Hauling"), ModelType::Hauling }, std::pair{ _T("One end seated"), ModelType::OneEndSeated } })
   {
      if (const auto error = m_Model.Model.FindError(modelType))
         problems.push_back(std::format(_T("{}: {}"), name, *error));
   }
   return problems;
}
