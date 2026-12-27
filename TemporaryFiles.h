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

#include <optional>
#include <string>
#include <vector>

/// Names for temporary files, such as the graphs in a report. The files are deleted with this object, so
/// keep it for as long as the report is shown.
class CTemporaryFiles
{
public:
   CTemporaryFiles() = default;
   ~CTemporaryFiles();
   CTemporaryFiles(const CTemporaryFiles&) = delete;
   CTemporaryFiles& operator=(const CTemporaryFiles&) = delete;

   /// Returns the full path for a new file in the user's temporary folder. The file isn't created.
   /// \param prefix Start of the file's name
   /// \param extension Extension without the period
   /// \return No value if there isn't a temporary folder
   std::optional<std::_tstring> CreateName(LPCTSTR prefix, LPCTSTR extension);

private:
   std::vector<std::_tstring> m_Files;
};
