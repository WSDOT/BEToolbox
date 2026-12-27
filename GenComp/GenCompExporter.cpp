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

// GenCompExporter.cpp : Implementation of CGenCompExporter
#include "stdafx.h"
#include "..\resource.h"
#include "GenCompExporter.h"
#include "GenCompFile.h"
#include <EAF\EAFApp.h>
#include <EAF\SafeSave.h>
#include <System\Logger.h>
#include <System\XStructuredSave.h>

#include <IFace\Project.h>
#include <IFace\Bridge.h>
#include <IFace\Intervals.h>
#include <EAF\EAFDisplayUnits.h>
#include <IFace\Selection.h>
#include <EAF\EAFDocument.h>
#include <IFace\DocumentType.h>
#include <IFace/PointOfInterest.h>

#include <PsgLib\GirderLabel.h>
#include <PsgLib\BridgeDescription2.h>
#include <PgsExt\Prompts.h>



CGenCompExporter::CGenCompExporter()
{
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   VERIFY(m_Bitmap.LoadBitmap(IDB_GENCOMP));
}

HRESULT CGenCompExporter::Init(UINT nCmdID)
{
   return S_OK;
}

CString CGenCompExporter::GetMenuText() const
{
   return CString("BEToolbox:GenComp composite girder section model");
}

HBITMAP CGenCompExporter::GetBitmapHandle() const
{
   return m_Bitmap;
}

CString CGenCompExporter::GetCommandHintText() const
{
   return CString("BEToolbox:GenComp model\nTool tip text");
}

HRESULT CGenCompExporter::Export(std::shared_ptr<WBFL::EAF::Broker> pBroker)
{
   pgsPointOfInterest poi;
   GET_IFACE2(pBroker,ISelection,pSelection);
   CSelection selection = pSelection->GetSelection();
   if (selection.Type == CSelection::Girder )
   {
      poi = pgsPointOfInterest(CSegmentKey(selection.GroupIdx == INVALID_INDEX ? 0 : selection.GroupIdx,selection.GirderIdx,0),0.0);
   }
   else if ( selection.Type == CSelection::Segment )
   {
      poi = pgsPointOfInterest(CSegmentKey(selection.GroupIdx == INVALID_INDEX ? 0 : selection.GroupIdx,selection.GirderIdx,selection.SegmentIdx),0.0);
   }
   else
   {
      poi = pgsPointOfInterest(CSegmentKey(0,0,0),0.0);
   }

   IntervalIndexType intervalIdx = 0;
   if ( pgsSelectPointOfInterest(poi,intervalIdx) != IDOK )
   {
      return S_FALSE;
   }

   const CSegmentKey& segmentKey(poi.GetSegmentKey());
   GET_IFACE2(pBroker, IDocumentType, pDocType);
   GET_IFACE2(pBroker, IEAFDocument, pDoc);
   CString strExtension(_T("GenComp"));
   CString strDefaultFileName;
   if (pDocType->IsPGSuperDocument())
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


   // write some bridge data to a text file
	CFileDialog fileDlg(FALSE, strExtension, strDefaultFileName,OFN_HIDEREADONLY | OFN_OVERWRITEPROMPT, _T("GenComp File (*.GenComp)|*.GenComp||"));
   if (fileDlg.DoModal() == IDOK)
   {
      GET_IFACE2(pBroker, IShapes, pShapes);
      CComPtr<IShape> shape;
      pShapes->GetSegmentShape(intervalIdx, poi, false, pgsTypes::scGirder, &shape);

      CComPtr<IPoint2dCollection> primaryShapePoints;
      CComPtr<IPoint2dCollection> secondaryShapePoints;
      CComQIPtr<ICompositeShape> compShape(shape);
      if (compShape)
      {
         IndexType nShapes;
         compShape->get_Count(&nShapes);

         CComPtr<IShape> primaryShape;
         CComPtr<ICompositeShapeItem> item;
         compShape->get_Item(0, &item);
         item->get_Shape(&primaryShape);
         primaryShape->get_PolyPoints(&primaryShapePoints);

         if (1 < nShapes)
         {
             for (IndexType i = 1; i < nShapes; i++)
             {
                 CComPtr<IShape> secondaryShape;
                 item.Release();
                 compShape->get_Item(i, &item);
                 item->get_Shape(&secondaryShape);
                 CComPtr<IPoint2dCollection> sShapePoints;
                 secondaryShape->get_PolyPoints(&sShapePoints);
                 IndexType nPtCount = 0;
                 sShapePoints->get_Count(&nPtCount);
                 if (nPtCount == 4) // must be a deck shape
                 {
                     secondaryShapePoints = sShapePoints;
                 }
                 else
                 {
                     //TO DO: deal with shapes for steel components
                 }
             }
         }
      }
      else
      {
         shape->get_PolyPoints(&primaryShapePoints);
      }

      CComPtr<IShape> leftJointShape, rightJointShape;
      pShapes->GetJointShapes(intervalIdx, poi, false, pgsTypes::scGirder, &leftJointShape, &rightJointShape);
      if (leftJointShape)
      {
         if (secondaryShapePoints == nullptr)
         {
            secondaryShapePoints.CoCreateInstance(CLSID_Point2dCollection);
         }

         CComPtr<IPoint2dCollection> points;
         leftJointShape->get_PolyPoints(&points);

         CComPtr<IEnumPoint2d> enumPoints;
         points->get__Enum(&enumPoints);
         CComPtr<IPoint2d> point;
         while (enumPoints->Next(1, &point, nullptr) != S_FALSE)
         {
            secondaryShapePoints->Add(point);
            point.Release();
         }
      }

      if (rightJointShape)
      {
         if (secondaryShapePoints == nullptr)
         {
            secondaryShapePoints.CoCreateInstance(CLSID_Point2dCollection);
         }

         CComPtr<IPoint2dCollection> points;
         rightJointShape->get_PolyPoints(&points);

         CComPtr<IEnumPoint2d> enumPoints;
         points->get__Enum(&enumPoints);
         CComPtr<IPoint2d> point;
         while (enumPoints->Next(1, &point, nullptr) != S_FALSE)
         {
            secondaryShapePoints->Add(point);
            point.Release();
         }
      }


      GET_IFACE2(pBroker, IMaterials, pMaterials);
      Float64 EcGdr;
      if (poi.HasAttribute(POI_CLOSURE))
      {
         EcGdr = pMaterials->GetClosureJointEc(poi.GetSegmentKey(), intervalIdx);
      }
      else
      {
         EcGdr = pMaterials->GetSegmentEc(poi.GetSegmentKey(), intervalIdx);
      }

      GET_IFACE2(pBroker, IBridgeDescription, pIBridgeDesc);
      const CBridgeDescription2* pBridgeDesc = pIBridgeDesc->GetBridgeDescription();
      Float64 EcDeck;
      if (IsNonstructuralDeck(pBridgeDesc->GetDeckDescription()->GetDeckType()))
      {
         if (pBridgeDesc->HasStructuralLongitudinalJoints())
         {
            EcDeck = pMaterials->GetLongitudinalJointEc(intervalIdx);
         }
         else
         {
            EcDeck = 0.0;
         }
      }
      else
      {
         GET_IFACE2(pBroker, IPointOfInterest, pPoi);
         IndexType deckCastingRegionIdx = pPoi->GetDeckCastingRegion(poi);
         ATLASSERT(deckCastingRegionIdx != INVALID_INDEX);
         EcDeck = pMaterials->GetDeckEc(deckCastingRegionIdx,intervalIdx);
      }

      auto getPoints = [](IPoint2dCollection* pPoints)
      {
         std::vector<GenCompPoint> points;
         IndexType nPoints = 0;
         if (pPoints)
            pPoints->get_Count(&nPoints);

         for (IndexType i = 0; i < nPoints; i++)
         {
            CComPtr<IPoint2d> pnt;
            pPoints->get_Item(i, &pnt);
            Float64 x, y;
            pnt->Location(&x, &y);
            points.push_back({ IsZero(x) ? 0 : x, IsZero(y) ? 0 : y });
         }
         return points;
      };

      GenCompModel model;
      model.ModularRatio = ::RoundOff(EcDeck / EcGdr, 0.001);
      model.BasicSection = getPoints(primaryShapePoints);
      model.CompositePiece = getPoints(secondaryShapePoints);

      GET_IFACE2(pBroker,IEAFDisplayUnits,pDisplayUnits);
      const auto unitMode = pDisplayUnits->GetUnitMode();

      // An existing file is replaced only when the new one is complete
      bool bSaved = false;
      const CString strPathName = fileDlg.GetPathName();
      try
      {
         bSaved = WBFL::EAF::SafeSave(strPathName.GetString(), [&](const std::filesystem::path& file)
         {
            SaveGenCompFile(file, model, unitMode);
            return true;
         }) == WBFL::EAF::SafeSaveResult::Saved;
      }
      catch (const WBFL::System::XStructuredSave& e)
      {
         WBFL::System::Logger::Exception(_T("BEToolbox.GenComp"), e, WBFL::System::LogSeverity::Warning);
      }

      if (bSaved)
      {
         AFX_MANAGE_STATE(AfxGetAppModuleState());
         AfxMessageBox(_T("Export complete"),MB_OK | MB_ICONINFORMATION);
         return S_OK;
      }

      CString strMsg;
      strMsg.Format(_T("The section wasn't exported. %s can't be written."), strPathName.GetString());
      EAFGetApp()->GetNotificationService().Notify(WBFL::EAF::NotificationSeverity::Error, strMsg.GetString());
   }		

   return S_FALSE;
}
