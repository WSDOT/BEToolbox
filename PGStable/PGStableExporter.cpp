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

// PGStableExporter.cpp : Implementation of CPGStableExporter
#include "stdafx.h"
#include <System\Checks.h>
#include "..\resource.h"

#include "PGStableExporter.h"
#include "PGStableFile.h"
#include <PsgLib\GirderLibraryEntry.h>

#include <EAF/AutoProgress.h>
#include <EAF\EAFApp.h>
#include <EAF\EAFDocument.h>
#include <EAF\EAFUtilities.h>
#include <EAF\NotificationService.h>
#include <EAF\SafeSave.h>
#include <System\Logger.h>
#include <System\XStructuredSave.h>

#include <IFace\Intervals.h>
#include <IFace\Bridge.h>
#include <IFace\Project.h>
#include <IFace\GirderHandlingSpecCriteria.h>
#include <IFace\PrestressForce.h>
#include <IFace\AnalysisResults.h>
#include <IFace\DocumentType.h>
#include <IFace\Selection.h>
#include <IFace\BeamFactory.h>
#include <IFace/PointOfInterest.h>

#include <PgsExt\Prompts.h>
#include <PsgLib\SplicedGirderData.h>
#include <PsgLib\PrecastSegmentData.h>
#include <PsgLib\GirderLabel.h>


CPGStableExporter::CPGStableExporter()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   VERIFY(m_Bitmap.LoadBitmap(IDB_PGSTABLE));
}

void CPGStableExporter::Init(UINT nCmdID)
{
}

CString CPGStableExporter::GetMenuText() const
{
   return CString("BEToolbox:PGStable model");
}

HBITMAP CPGStableExporter::GetBitmapHandle() const
{
   return m_Bitmap;
}

CString CPGStableExporter::GetCommandHintText() const
{
   return CString("Export BEToolbox:PGStable model\nTool tip text");
}

void CPGStableExporter::Export(std::shared_ptr<WBFL::EAF::Broker> pBroker)
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());

   CSegmentKey segmentKey(0,0,0);
   GET_IFACE2(pBroker,ISelection,pSelection);
   CSelection selection = pSelection->GetSelection();
   if ( selection.Type == CSelection::Girder )
   {
      segmentKey.groupIndex  = selection.GroupIdx;
      segmentKey.girderIndex = selection.GirderIdx;
   }
   else if ( selection.Type == CSelection::Segment )
   {
      segmentKey.groupIndex   = selection.GroupIdx;
      segmentKey.girderIndex  = selection.GirderIdx;
      segmentKey.segmentIndex = selection.SegmentIdx;
   }

   GET_IFACE2(pBroker,IDocumentType,pDocType);
   if ( pDocType->IsPGSuperDocument())
   {
      CGirderKey girderKey(segmentKey);
      if ( pgsSelectGirder(girderKey) == IDCANCEL )
      {
         return;
      }

      segmentKey = CSegmentKey(girderKey,0);
   }
   else
   {
      if ( pgsSelectSegment(segmentKey) == IDCANCEL )
      {
         return;
      }
   }

   GET_IFACE2(pBroker, IMaterials, pMaterials);
   if (::IsUHPC(pMaterials->GetSegmentConcreteType(segmentKey)))
   {
      EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, _T("This girder can't be exported. PGStable does not support UHPC concrete."));
      return;
   }

   GET_IFACE2(pBroker,IEAFDocument,pDoc);
   CString strExtension(_T("PGStable"));
   CString strDefaultFileName;
   if ( pDocType->IsPGSuperDocument() )
   {
      strDefaultFileName.Format(_T("%s%s_Span_%s_Girder_%s.%s"),
         pDoc->GetFileRoot(), // path to file
         pDoc->GetFileTitle(), // the file name without path or extension
         LABEL_SPAN(segmentKey.groupIndex),
         LABEL_GIRDER(segmentKey.girderIndex),
         strExtension);
   }
   else
   {
      strDefaultFileName.Format(_T("%s%s_Group_%s_Girder_%s_Segment_%d.%s"),
         pDoc->GetFileRoot(), // path to file
         pDoc->GetFileTitle(), // the file name without path or extension
         LABEL_SPAN(segmentKey.groupIndex),
         LABEL_GIRDER(segmentKey.girderIndex),
         LABEL_SEGMENT(segmentKey.segmentIndex),
         strExtension);
   }

	CFileDialog fileDlg(FALSE,strExtension,strDefaultFileName,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, _T("PGStable File (*.PGStable)|*.PGStable||"));
	if (fileDlg.DoModal() == IDOK)
	{
      PGStableProject project;
      if ( !ConfigureModel(pBroker,segmentKey,project.Model) )
      {
         return;
      }

      GET_IFACE2(pBroker,IProjectProperties,pProjProps);
      project.Engineer = pProjProps->GetEngineer();
      project.Company = pProjProps->GetCompany();
      project.Job = pProjProps->GetJobNumber();

      GET_IFACE2(pBroker,ISpecification,pSpec);
      GET_IFACE2(pBroker,IBridgeDescription,pBridgeDesc);
      project.ProjectCriteria = pSpec->GetSpecification();
      project.HaulTruck = pBridgeDesc->GetGirder(segmentKey)->GetSegment(segmentKey.segmentIndex)->HandlingData.HaulTruckName;
      project.OneEndSeatedHaulTruck = project.HaulTruck;

      const GirderLibraryEntry* pGirderEntry = pBridgeDesc->GetGirder(segmentKey)->GetGirderLibraryEntry();
      auto factory = pGirderEntry->GetBeamFactory();

      auto splicedBeamFactory = std::dynamic_pointer_cast<PGS::Beams::SplicedBeamFactory>(factory); // using only PGSuper prismatic beams... want splicedFactory to be nullptr
      if ( splicedBeamFactory == nullptr && factory->IsPrismatic(segmentKey) )
      {
         project.Girder = pBridgeDesc->GetGirder(segmentKey)->GetGirderName();
      }

      // An existing file is replaced only when the new one is complete
      const auto unitMode = EAFGetApp()->GetUnitsMode();
      const CString strFile = fileDlg.GetPathName();
      bool bSaved = false;
      try
      {
         bSaved = WBFL::EAF::SafeSave(strFile.GetString(), [&](const std::filesystem::path& file)
         {
            SavePGStableFile(file.c_str(), project, unitMode);
            return true;
         }) == WBFL::EAF::SafeSaveResult::Saved;
      }
      catch (const WBFL::System::XStructuredSave& e)
      {
         WBFL::System::Logger::Exception(_T("BET.PGStable"), e, WBFL::System::LogSeverity::Warning);
      }

      if ( !bSaved )
      {
         CString strMsg;
         strMsg.Format(_T("The model wasn't exported. %s can't be written."),strFile.GetString());
         EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, strMsg.GetString());
         return;
      }

      AfxMessageBox(_T("Export complete"),MB_OK | MB_ICONINFORMATION);
   }
}

bool CPGStableExporter::ConfigureModel(std::shared_ptr<WBFL::EAF::Broker> pBroker,const CSegmentKey& segmentKey,CPGStableModel& model)
{
   GET_IFACE2(pBroker, ISegmentTendonGeometry, pSegmentTendonGeometry);
   DuctIndexType nSegmentDucts = pSegmentTendonGeometry->GetDuctCount(segmentKey);
   if (0 < nSegmentDucts)
   {
      if (AfxMessageBox(_T("Plant installed segment post-tensioning cannot be exported into the PGStable model. Would you like to proceed?"), MB_ICONINFORMATION | MB_YESNO) == IDNO)
      {
         return false;
      }
   }

   GET_IFACE2(pBroker,IEAFProgress,pProgress);
   WBFL::EAF::AutoProgress ap(pProgress);
   pProgress->UpdateMessage(_T("Exporting PGStable model"));

   GET_IFACE2(pBroker,IIntervals,pIntervals);
   IntervalIndexType releaseIntervalIdx = pIntervals->GetPrestressReleaseInterval(segmentKey);
   IntervalIndexType liftingIntervalIdx = pIntervals->GetLiftSegmentInterval(segmentKey);
   IntervalIndexType haulingIntervalIdx = pIntervals->GetHaulSegmentInterval(segmentKey);

   GET_IFACE2(pBroker,IGirder,pGirder);
   bool bIsPrismatic = pGirder->IsPrismatic(liftingIntervalIdx,segmentKey);
   PRECONDITIONX(bIsPrismatic == pGirder->IsPrismatic(haulingIntervalIdx,segmentKey), _T("Lifting and hauling use the same girder, so its sections must be the same"));

   GET_IFACE2(pBroker,IStrandGeometry,pStrandGeom);
   bool bHasDebonding = pStrandGeom->HasDebonding(segmentKey);

   model.SetGirderType((bIsPrismatic ? GirderType::Prismatic : GirderType::Nonprismatic));
   model.SetGirder(model.GetGirderType(),*pGirder->GetSegmentLiftingStabilityModel(segmentKey));
   model.SetStressPointType(bIsPrismatic ? COMPUTE_STRESS_POINTS : DEFINE_STRESS_POINTS);

   GET_IFACE2(pBroker,IBridge,pBridge);
   Float64 Lg = pBridge->GetSegmentLength(segmentKey);

   GET_IFACE2(pBroker,ISectionProperties,pSectProps);
   GET_IFACE2(pBroker,IPointOfInterest,pPoi);
   GET_IFACE2(pBroker,IPretensionForce,pPSForce);
   
   PoiList vPoi;
   pPoi->GetPointsOfInterest(segmentKey, &vPoi);

   CPGStableStrands liftingStrands = model.GetStrands(model.GetGirderType(),ModelType::Lifting);
   CPGStableStrands haulingStrands = model.GetStrands(model.GetGirderType(), ModelType::Hauling);
   CPGStableStrands oneEndSeatedStrands = model.GetStrands(model.GetGirderType(), ModelType::OneEndSeated);
   liftingStrands.strandMethod = CPGStableStrands::Detailed;
   haulingStrands.strandMethod = CPGStableStrands::Detailed;
   oneEndSeatedStrands.strandMethod = CPGStableStrands::Detailed;

   // The prestress forces below already include the transfer. The transfer length is an analysis point, and the user sees it.
   // The model gives it to hauling and one end seated.
   liftingStrands.XferLength = pPSForce->GetTransferLength(segmentKey, pgsTypes::Straight, pgsTypes::TransferLengthType::Minimum);
   liftingStrands.m_vFpe.clear();
   haulingStrands.m_vFpe.clear();
   oneEndSeatedStrands.m_vFpe.clear();

   for (const pgsPointOfInterest& poi : vPoi)
   {
      Float64 X = poi.GetDistFromStart();
      if ( X < 0 || Lg < X )
      {
         continue;
      }

      Float64 Ytop = pSectProps->GetY(releaseIntervalIdx, poi, pgsTypes::TopGirder);
      Float64 Xleft = pSectProps->GetXleft(releaseIntervalIdx, poi);

      WBFL::Geometry::Point2d es = pStrandGeom->GetEccentricity(releaseIntervalIdx, poi, pgsTypes::Straight);
      Float64 Xs = Xleft + es.X(); // ecc.X() is positive to the right
      Float64 Ys = Ytop + es.Y();

      WBFL::Geometry::Point2d eh = pStrandGeom->GetEccentricity(releaseIntervalIdx,poi,pgsTypes::Harped);
      Float64 Xh = Xleft + eh.X();
      Float64 Yh = Ytop + eh.Y();

      WBFL::Geometry::Point2d et = pStrandGeom->GetEccentricity(releaseIntervalIdx,poi,pgsTypes::Temporary);
      Float64 Xt = Xleft + et.X();
      Float64 Yt = Ytop + et.Y();

      if ( pStrandGeom->GetStrandCount(segmentKey,pgsTypes::Temporary) == 0 )
      {
         // if there aren't any temporary strands, Yt is zero. This value doesn't
         // work well in PGStable so make it 2"
         Yt = WBFL::Units::ConvertToSysUnits(2.0,WBFL::Units::Measure::Inch);
      }

      Float64 Ps = pPSForce->GetPrestressForce(poi,pgsTypes::Straight, liftingIntervalIdx,pgsTypes::Start, pgsTypes::TransferLengthType::Minimum);
      Float64 Ph = pPSForce->GetPrestressForce(poi,pgsTypes::Harped,   liftingIntervalIdx,pgsTypes::Start, pgsTypes::TransferLengthType::Minimum);
      Float64 Pt = pPSForce->GetPrestressForce(poi,pgsTypes::Temporary,liftingIntervalIdx,pgsTypes::Start, pgsTypes::TransferLengthType::Minimum);

      liftingStrands.m_vFpe.insert(CPGStableFpe(X,Ps,Xs,Ys,TOP_STRANDS,Ph,Xh,Yh,TOP_STRANDS,Pt,Xt,Yt,TOP_STRANDS));

      Ps = pPSForce->GetPrestressForce(poi,pgsTypes::Straight, haulingIntervalIdx,pgsTypes::Start, pgsTypes::TransferLengthType::Minimum);
      Ph = pPSForce->GetPrestressForce(poi,pgsTypes::Harped,   haulingIntervalIdx,pgsTypes::Start, pgsTypes::TransferLengthType::Minimum);
      Pt = pPSForce->GetPrestressForce(poi,pgsTypes::Temporary,haulingIntervalIdx,pgsTypes::Start, pgsTypes::TransferLengthType::Minimum);

      haulingStrands.m_vFpe.insert(CPGStableFpe(X,Ps,Xs,Ys,TOP_STRANDS,Ph,Xh,Yh,TOP_STRANDS,Pt,Xt,Yt,TOP_STRANDS));
      oneEndSeatedStrands.m_vFpe.insert(CPGStableFpe(X, Ps, Xs, Ys, TOP_STRANDS, Ph, Xh, Yh, TOP_STRANDS, Pt, Xt, Yt, TOP_STRANDS));
   }

   model.SetStrands(model.GetGirderType(),ModelType::Lifting,liftingStrands);
   model.SetStrands(model.GetGirderType(), ModelType::Hauling, haulingStrands);
   model.SetStrands(model.GetGirderType(), ModelType::OneEndSeated, oneEndSeatedStrands);

   model.SetLiftingStabilityProblem( *pGirder->GetSegmentLiftingStabilityProblem(segmentKey));
   model.SetHaulingStabilityProblem(*pGirder->GetSegmentHaulingStabilityProblem(segmentKey));
   //model.SetOneEndSeatedStabilityProblem(*pGirder->GetSegmentOneEndSeatedStabilityProblem(segmentKey));

   GET_IFACE2(pBroker, IMaterials, pMaterial);
   model.SetK1(pMaterial->GetSegmentEccK1(segmentKey));
   model.SetK2(pMaterial->GetSegmentEccK2(segmentKey));

   if (bIsPrismatic)
   {
      GET_IFACE2(pBroker, ILongitudinalRebar, pLongRebar);
      const CLongitudinalRebarData* pLRD = pLongRebar->GetSegmentLongitudinalRebarData(segmentKey);

      CPGStableLongitudinalRebarData barData;
      barData.BarGrade = pLRD->BarGrade;
      barData.BarType = pLRD->BarType;

      // Only export full length top bars
      for (const auto& row : pLRD->RebarRows)
      {
         if (row.BarLayout == pgsTypes::blFullLength && row.Face == pgsTypes::TopFace)
         {
            CPGStableLongitudinalRebarData::RebarRow barRow;
            barRow.Face = CPGStableLongitudinalRebarData::RebarFace::Top;
            barRow.BarSize = row.BarSize;
            barRow.BarSpacing = row.BarSpacing;
            barRow.Cover = row.Cover;
            barRow.NumberOfBars = row.NumberOfBars;

            barData.RebarRows.push_back(barRow);
         }
      }

      model.SetPGStableLongitudinalRebarData(barData);
   }

   GET_IFACE2(pBroker,ISegmentLiftingSpecCriteria,pSegmentLiftingSpecCriteria);
   GET_IFACE2(pBroker,ISegmentHaulingSpecCriteria,pSegmentHaulingSpecCriteria);

   CPGStableLiftingCriteria liftingCriteria;
   liftingCriteria = pSegmentLiftingSpecCriteria->GetLiftingStabilityCriteria(segmentKey); 
   model.SetLiftingCriteria(liftingCriteria);

   CPGStableHaulingCriteria haulingCriteria;
   haulingCriteria = pSegmentHaulingSpecCriteria->GetHaulingStabilityCriteria(segmentKey);
   model.SetHaulingCriteria(haulingCriteria);

   CPGStableOneEndSeatedCriteria oneEndSeatedCriteria;
   //oneEndSeatedCriteria = pSegmentOneEndSeatedSpecCriteria->GetOneEndSeatedStabilityCriteria(segmentKey);
   model.SetOneEndSeatedCriteria(oneEndSeatedCriteria);

   return true;
}
