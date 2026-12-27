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

#include "PGStableFile.h"
#include "PGStablePersistence.h"
#include <System\Checks.h>
#include <System\FileStream.h>
#include <System\StructuredSaveXml.h>
#include <System\XStructuredSave.h>
#include <utility>

using namespace PGStablePersistence;

namespace
{
   constexpr Float64 PropertiesVersion = 1.0;
   constexpr Float64 LibraryVersion = 3.0;
   const std::_tstring NoEntry(_T("None"));

   std::_tstring ReadText(WBFL::System::IStructuredLoad* pLoad, LPCTSTR name)
   {
      return WBFL::System::Read<std::_tstring>(pLoad, name);
   }

   void SaveEntry(WBFL::System::IStructuredSave* pSave, LPCTSTR name, const std::_tstring& entry)
   {
      pSave->Property(name, entry.empty() ? NoEntry.c_str() : entry.c_str());
   }

   std::_tstring LoadEntry(WBFL::System::IStructuredLoad* pLoad, LPCTSTR name)
   {
      auto entry = ReadText(pLoad, name);
      return entry == NoEntry ? std::_tstring() : entry;
   }
}

void PGStableProject::Save(WBFL::System::IStructuredSave* pSave, WBFL::EAF::UnitMode unitMode) const
{
   PRECONDITION_NOT_NULL(pSave);
   pSave->BeginUnit(_T("ProjectProperties"), PropertiesVersion);
   pSave->Property(_T("Engineer"), Engineer.c_str());
   pSave->Property(_T("Company"), Company.c_str());
   pSave->Property(_T("Job"), Job.c_str());
   pSave->Property(_T("Comments"), Comments.c_str());
   pSave->EndUnit(); // ProjectProperties

   pSave->BeginUnit(_T("LibraryReferences"), LibraryVersion);
   SaveEntry(pSave, _T("ProjectCriteria"), ProjectCriteria);
   SaveEntry(pSave, _T("Girder"), Girder);
   SaveEntry(pSave, _T("HaulTruck"), HaulTruck);
   SaveEntry(pSave, _T("OneEndSeatedHaulTruck"), OneEndSeatedHaulTruck); // added in version 2
   pSave->EndUnit(); // LibraryReferences

   Model.Save(pSave, unitMode);
}

WBFL::EAF::UnitMode PGStableProject::Load(WBFL::System::IStructuredLoad* pLoad)
{
   PRECONDITION_NOT_NULL(pLoad);

   PGStableProject project;
   BeginUnit(pLoad, _T("ProjectProperties"), PropertiesVersion);
   project.Engineer = ReadText(pLoad, _T("Engineer"));
   project.Company = ReadText(pLoad, _T("Company"));
   project.Job = ReadText(pLoad, _T("Job"));
   project.Comments = ReadText(pLoad, _T("Comments"));
   EndUnit(pLoad); // ProjectProperties

   const auto version = BeginUnit(pLoad, _T("LibraryReferences"), LibraryVersion);
   project.ProjectCriteria = LoadEntry(pLoad, _T("ProjectCriteria"));
   project.Girder = LoadEntry(pLoad, _T("Girder"));
   project.HaulTruck = LoadEntry(pLoad, _T("HaulTruck"));
   project.OneEndSeatedHaulTruck = 1 < version ? LoadEntry(pLoad, _T("OneEndSeatedHaulTruck")) : project.HaulTruck;
   EndUnit(pLoad); // LibraryReferences

   const auto unitMode = project.Model.Load(pLoad);
   *this = std::move(project);
   return unitMode;
}

void SavePGStableFile(LPCTSTR lpszFile, const PGStableProject& project, WBFL::EAF::UnitMode unitMode)
{
   PRECONDITION_NOT_NULL(lpszFile);
   WBFL::System::FileStream file;
   if (!file.open(lpszFile, false))
      WBFL_THROW(WBFL::System::XStructuredSave, BadWrite, { { _T("file"), lpszFile } });

   WBFL::System::StructuredSaveXml save;
   save.BeginSave(&file);
   save.BeginUnit(_T("BEToolbox"), 1.0);
   project.Save(&save, unitMode);
   save.EndUnit(); // BEToolbox
   save.EndSave();
}
