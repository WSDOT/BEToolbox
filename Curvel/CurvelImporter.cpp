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

// CurvelImporter.cpp : Implementation of CCurvelImporter
#include "stdafx.h"
#include "..\resource.h"
#include "CurvelImporter.h"

#include <EAF/AutoProgress.h>
#include <IFace\Project.h>

#include "CurvelFile.h"
#include <EAF\EAFApp.h>
#include <System\Logger.h>
#include <System\XStructuredLoad.h>

CCurvelImporter::CCurvelImporter()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   VERIFY(m_Bitmap.LoadBitmap(IDB_CURVEL));
}

HRESULT CCurvelImporter::Init(UINT nCmdID)
{
   return S_OK;
}

CString CCurvelImporter::GetMenuText() const
{
   return CString("BEToolbox:Curve vertical profile model");
}

HBITMAP CCurvelImporter::GetBitmapHandle() const
{
   return m_Bitmap;
}

CString CCurvelImporter::GetCommandHintText() const
{
   return CString("Import BEToolbox:Curvel model\nTool tip text");
}

HRESULT CCurvelImporter::Import(std::shared_ptr<WBFL::EAF::Broker> pBroker)
{
	CFileDialog  fileDlg(TRUE,_T("Curvel"),_T(""),OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, _T("Curvel File (*.Curvel)|*.Curvel||"));
	if (fileDlg.DoModal() == IDOK)
   {
      CString strFileName(fileDlg.GetPathName());
      CurvelModel model;
      std::optional<std::_tstring> error;
      try
      {
         LoadCurvelFile(strFileName.GetString(), model);
         error = model.FindRoadwayError();
      }
      catch (const WBFL::System::XStructuredLoad& e)
      {
         // a file that isn't right is rejected input
         WBFL::System::Logger::Exception(_T("BEToolbox.Curvel"), e, WBFL::System::LogSeverity::Warning);
         error = _T("The file can't be read, or it isn't a Curvel file.");
      }

      if (error)
      {
         CString strMsg;
         strMsg.Format(_T("%s wasn't imported. %s"), strFileName.GetString(), error->c_str());
         EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, strMsg.GetString());
         return E_FAIL;
      }

      ProfileData2 profileData;
      profileData.Station = model.PVIStation;
      profileData.Elevation = model.PVIElevation;
      profileData.Grade = model.EntryGrade;

      VertCurveData vcd;
      vcd.PVIStation = profileData.Station;
      vcd.ExitGrade = model.ExitGrade;
      vcd.L1 = model.Length;
      vcd.L2 = 0;
      profileData.VertCurves.push_back(vcd);

      const bool bCrossSectionData = model.bCorrectForSuperelevation;
      RoadwaySectionData sectionData;
      if ( bCrossSectionData )
      {
         Float64 cpo = model.ProfileGradeOffset;

         if (IsZero(cpo))
         {
            sectionData.NumberOfSegmentsPerSection = 2;
            sectionData.AlignmentPointIdx = 1;
            sectionData.ProfileGradePointIdx = 1;
         }
         else if (cpo > 0.0) 
         {
            sectionData.NumberOfSegmentsPerSection = 3;
            sectionData.AlignmentPointIdx = 1;
            sectionData.ProfileGradePointIdx = 1;
         }
         else // (cpo < 0.0) 
         {
            sectionData.NumberOfSegmentsPerSection = 3;
            sectionData.AlignmentPointIdx = 2;
            sectionData.ProfileGradePointIdx = 2;
         }

         for ( const auto& point : model.Superelevation )
         {
            RoadwaySectionTemplate crown;
            crown.Station  = point.Station;
            crown.LeftSlope     = point.LeftSlope;
            crown.RightSlope    = point.RightSlope;

            // add extra segments for crown point offset
            if (!IsZero(cpo))
            {
               RoadwaySegmentData seg;
               if (0.0 < cpo)
               {
                  seg.Length = cpo;
                  seg.Slope = crown.LeftSlope;
               }
               else
               {
                  seg.Length = -cpo;
                  seg.Slope = crown.RightSlope;
               }

               crown.SegmentDataVec.push_back(seg);
            }

            sectionData.RoadwaySectionTemplates.push_back(crown);
         }
      }

      GET_IFACE2(pBroker,IEvents,pEvents);
      pEvents->HoldEvents();

      GET_IFACE2(pBroker,IRoadwayData,pRoadway);
      pRoadway->SetProfileData2(profileData);

      if ( bCrossSectionData )
      {
         pRoadway->SetRoadwaySectionData(sectionData);
      }

      pEvents->FirePendingEvents();

      CString strMsg;
      strMsg.Format(_T("Profile and Cross Section data was successfully imported from %s\n\nCurvel data does not include horizontal alignment information. Verify your alignment data is correct."),fileDlg.GetPathName());
      AfxMessageBox(strMsg,MB_OK | MB_ICONINFORMATION);
   }
   return S_OK;
}
