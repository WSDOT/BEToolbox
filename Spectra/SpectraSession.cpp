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
#include "SpectraSession.h"
#include "SpectraChapterBuilder.h"
#include <System\Checks.h>

CSpectraSession::CSpectraSession()
{
   AddReport(_T("Spectra"), std::make_shared<CToolTitlePageBuilder>(_T("BEToolbox"), _T("Spectra"), _T("Spectra.png")), { std::make_shared<CSpectraChapterBuilder>(*this) });
}

std::vector<std::_tstring> CSpectraSession::Check() const
{
   CResponseSpectra spectra;
   const auto result = ComputeSpectra(&spectra);
   if (result == CSpectraModel::Result::OK)
      return {};
   return { CSpectraModel::GetDescription(result) };
}

void CSpectraSession::New()
{
   if (!m_Map)
   {
      // The map is next to this DLL
      AFX_MANAGE_STATE(AfxGetStaticModuleState());
      TCHAR library[MAX_PATH];
      ::GetModuleFileName(AfxGetInstanceHandle(), library, MAX_PATH);
      const auto file = std::filesystem::path(library).replace_filename(_T("us_hazard_7pc75.2014.bin"));
      m_Map = CSeismicHazardMap::Load(file);
      if (!m_Map)
         THROW_TOOLFILE(MissingData, { { _T("file"), file.wstring() } });
   }
   CModelSession::New();
}

CSpectraModel::Result CSpectraSession::ComputeSpectra(CResponseSpectra* pSpectra) const
{
   PRECONDITION(m_Map.has_value()); // New was called
   return m_Model.ComputeSpectra(*m_Map, pSpectra);
}
