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

// This file doesn't use the precompiled header (stdafx.h), because the unit test project compiles it too

#include "BEToolboxFile.h"
#include <string_view>

bool IsXmlFile(std::istream& file)
{
   char buffer[8];
   file.read(buffer, sizeof(buffer)); // a shorter file is all right; gcount has what was read
   std::string_view start(buffer, static_cast<std::size_t>(file.gcount()));

   if (start.starts_with("\xEF\xBB\xBF")) // UTF-8 byte order mark
      start.remove_prefix(3);

   using namespace std::string_view_literals;
   return start.starts_with("<?xml")
      || start.starts_with("\xFF\xFE<\0"sv)  // UTF-16
      || start.starts_with("\xFE\xFF\0<"sv); // UTF-16, big endian
}
