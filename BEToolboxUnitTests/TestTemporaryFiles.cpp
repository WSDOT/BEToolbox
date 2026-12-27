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

#include "pch.h"
#include <CppUnitTest.h>
#include "..\TemporaryFiles.h"
#include <filesystem>
#include <fstream>
#include <set>
#include <tchar.h>

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace BEToolboxUnitTests
{
   TEST_CLASS(TestTemporaryFiles)
   {
   public:
      TEST_METHOD(Names_AreDifferentAndInTheTemporaryFolder)
      {
         CTemporaryFiles files, others;
         std::set<std::_tstring> names;
         for (int i = 0; i < 50; i++)
         {
            names.insert(files.CreateName(_T("test_"), _T("png")).value());
            names.insert(others.CreateName(_T("test_"), _T("png")).value());
         }
         Assert::AreEqual(std::size_t(100), names.size());
         for (const auto& name : names)
         {
            const std::filesystem::path path(name);
            Assert::IsTrue(std::filesystem::equivalent(path.parent_path(), std::filesystem::temp_directory_path()));
            Assert::IsTrue(path.extension() == ".png");
            Assert::IsFalse(std::filesystem::exists(path));
         }
      }

      TEST_METHOD(Files_AreDeletedWithTheObject)
      {
         std::filesystem::path path;
         {
            CTemporaryFiles files;
            path = files.CreateName(_T("test_"), _T("txt")).value();
            std::ofstream(path) << "text";
            Assert::IsTrue(std::filesystem::exists(path));
         }
         Assert::IsFalse(std::filesystem::exists(path));
      }
   };
}
