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

#include <afxwin.h>
#include "ToolLoader.h"
#include <BEToolboxTool.h>
#include <EAF\ComponentLoader.h>
#include <EAF\ComponentObject.h>
#include <initguid.h>
#include <BEToolboxCLSID.h>

using WBFL::EAF::ComponentManager;

std::vector<std::filesystem::path> GetToolFolders()
{
   return WBFL::EAF::GetComponentFolders(L"BridgeLink");
}

LoadedTools LoadTools(const std::vector<std::filesystem::path>& folders)
{
   WBFL::EAF::LoadComponentManifests(folders, L".Manifest.BEToolbox");

   LoadedTools tools;
   for (const auto& component : WBFL::EAF::FindComponents(CATID_BEToolboxTool, folders))
   {
      if (const auto tool = ComponentManager::GetInstance().CreateComponent<IBEToolboxTool>(component))
         tools.push_back({ tool->GetName().GetString(), std::dynamic_pointer_cast<IHeadlessTool>(tool), WBFL::EAF::GetComponentVersion(component) });
   }
   return tools;
}

void UnloadTools()
{
   ComponentManager::Terminate();
}
