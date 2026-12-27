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

#include <Windows.h>
#include <WBFLTypes.h>
#include "TemporaryFiles.h"
#include <System\Checks.h>
#include <atomic>
#include <filesystem>

CTemporaryFiles::~CTemporaryFiles()
{
   for (const auto& file : m_Files)
      ::DeleteFile(file.c_str()); // nothing to do if it fails; it is a temporary file
}

std::optional<std::_tstring> CTemporaryFiles::CreateName(LPCTSTR prefix, LPCTSTR extension)
{
   PRECONDITION_NOT_NULL(prefix);
   PRECONDITION_NOT_NULL(extension);

   std::error_code error;
   const auto folder = std::filesystem::temp_directory_path(error);
   if (error)
      return std::nullopt;

   // The process and a count make the name different from every other running program's. A file with the
   // same name can only be left over from a program that didn't end normally.
   static std::atomic<unsigned long> count{ 0 };
   std::_tstring name(prefix);
   name += std::to_tstring(::GetCurrentProcessId()) + _T("_") + std::to_tstring(++count) + _T(".") + extension;

   std::_tstring file = folder.string<TCHAR>();
   if (file.back() != _T('\\'))
      file += _T('\\');
   file += name;
   m_Files.push_back(file);
   return file;
}
