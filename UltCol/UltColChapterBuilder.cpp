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
#include "UltColChapterBuilder.h"
#include "..\BEToolboxColors.h"
#include <Reporter\Reporter.h>
#include <Graphing/GraphXY.h>

using namespace WBFL::Reporter;

CUltColChapterBuilder::CUltColChapterBuilder(CUltColDoc* pDoc)
{
   m_pDoc = pDoc;
}

LPCTSTR CUltColChapterBuilder::GetName() const
{
   return _T("UltCol");
}

Uint16 CUltColChapterBuilder::GetMaxLevel() const
{
   return 1;
}

Chapter* CUltColChapterBuilder::Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>& pRptSpec,Uint16 level) const
{
   Chapter* pChapter = new Chapter;
   Paragraph* pPara;

   pPara = new Paragraph;
   (*pChapter) << pPara;

   Table* pLayoutTable = StyleManager::CreateLayoutTable(2);
   (*pPara) << pLayoutTable;

   //
   // Echo Input
   //
   CEAFApp* pApp = EAFGetApp();
   const WBFL::Units::IndirectMeasure* pDispUnits = pApp->GetDisplayUnits();

   INIT_UV_PROTOTYPE( LengthUnitValue,  length, pDispUnits->ComponentDim, true);
   INIT_UV_PROTOTYPE( AreaUnitValue,    area,   pDispUnits->Area,         true);
   INIT_UV_PROTOTYPE( StressUnitValue,  stress, pDispUnits->Stress,       true);
   INIT_UV_PROTOTYPE( StressUnitValue,  modE,   pDispUnits->ModE,         true);

   const auto& model = m_pDoc->GetModel();
   const auto& column = model.Column;
   const Float64 ecl = model.CompressionStrainLimit;
   const Float64 etl = model.TensionStrainLimit;

   Float64 diameter = column.GetDiameter();
   Float64 cover = column.GetCover();
   Float64 As = column.GetAs();
   Float64 fc = column.GetFc();
   Float64 fy = column.GetFy();
   Float64 Es = column.GetEs();

   (*pLayoutTable)(0,1) << _T("Diameter = ") << length.SetValue(diameter) << rptNewLine;
   (*pLayoutTable)(0,1) << Sub2(_T("f'"),_T("c")) << _T(" = ") << stress.SetValue(fc) << rptNewLine;
   (*pLayoutTable)(0,1) << _T("Cover = ") << length.SetValue(cover) << rptNewLine;
   (*pLayoutTable)(0,1) << Sub2(_T("A"),_T("s")) << _T(" = ") << area.SetValue(As) << rptNewLine;
   (*pLayoutTable)(0,1) << Sub2(_T("E"),_T("s")) << _T(" = ") << modE.SetValue(Es) << rptNewLine;
   (*pLayoutTable)(0,1) << Sub2(_T("f"),_T("y")) << _T(" = ") << stress.SetValue(fy) << rptNewLine;
   (*pLayoutTable)(0,1) << Sub2(symbol(epsilon),_T("cl")) << _T(" = ") << ecl << rptNewLine;
   (*pLayoutTable)(0,1) << Sub2(symbol(epsilon),_T("tl")) << _T(" = ") << etl << rptNewLine;
   (*pLayoutTable)(0,1) << _T("0.75 ") << symbol(LTE) << _T(" ") << symbol(phi) << _T(" = 0.75 + 0.15(") << Sub2(symbol(epsilon),_T("t")) << _T(" - ") << Sub2(symbol(epsilon),_T("cl")) << _T(")/(") << Sub2(symbol(epsilon),_T("tl")) << _T(" - ") << Sub2(symbol(epsilon),_T("cl"))<< _T(") ") << symbol(LTE) << _T(" 0.9") << rptNewLine;

   (*pLayoutTable)(0,1) << rptNewLine;

   if (auto error = model.FindError())
   {
      (*pLayoutTable)(0,1) << *error << rptNewLine;
      return pChapter;
   }

   const auto points = model.ComputeInteraction();

   if (Image* pImage = CreateImage(points))
      (*pLayoutTable)(0,1) << pImage;
   else
      (*pLayoutTable)(0,1) << _T("The interaction diagram could not be created") << rptNewLine;

   //
   // Create the table
   //
   INIT_UV_PROTOTYPE( ForceUnitValue,  axial,  pDispUnits->GeneralForce, false);
   INIT_UV_PROTOTYPE( MomentUnitValue, moment, pDispUnits->Moment,  false);

   Table* pTable = StyleManager::CreateDefaultTable(5);
   (*pLayoutTable)(0,0) << pTable;

   (*pTable)(0,0) << COLHDR(Sub2(_T("M"),_T("n")), MomentUnitTag, pDispUnits->Moment);
   (*pTable)(0,1) << COLHDR(Sub2(_T("P"),_T("n")), ForceUnitTag,  pDispUnits->GeneralForce);
   (*pTable)(0,2) << symbol(phi);
   (*pTable)(0,3) << COLHDR(symbol(phi) << Sub2(_T("M"),_T("n")), MomentUnitTag, pDispUnits->Moment);
   (*pTable)(0,4) << COLHDR(symbol(phi) << Sub2(_T("P"),_T("n")), ForceUnitTag,  pDispUnits->GeneralForce);


   RowIndexType row = pTable->GetNumberOfHeaderRows();

   for (const auto& point : points)
   {
      (*pTable)(row,0) << moment.SetValue(point.Mn);
      (*pTable)(row,1) << axial.SetValue(point.Pn);
      (*pTable)(row,2) << point.Phi;
      (*pTable)(row,3) << moment.SetValue(point.Mr);
      (*pTable)(row,4) << axial.SetValue(point.Pr);

      row++;
   }

   return pChapter;
}

Image* CUltColChapterBuilder::CreateImage(const std::vector<UltColPoint>& points) const
{
   CEAFApp* pApp = EAFGetApp();
   const WBFL::Units::IndirectMeasure* pDispUnits = pApp->GetDisplayUnits();

   CImage image;
   image.Create(500,500,32);
   CRect rect(CPoint(0,0),CSize(image.GetWidth(),image.GetHeight()));

   CDC* pDC = CDC::FromHandle(image.GetDC());

   // fill the background of the image (otherwise it will be black)
   CBrush brush(GRAPH_BACKGROUND);
   CBrush* pOldBrush = pDC->SelectObject(&brush);
   pDC->Rectangle(rect);
   pDC->SelectObject(pOldBrush);

   WBFL::Units::MomentTool momentTool(pDispUnits->Moment);
   WBFL::Units::AxialTool  axialTool(pDispUnits->GeneralForce);
   WBFL::Graphing::GraphXY graph(&momentTool,&axialTool);

   graph.SetOutputRect(rect);
   graph.SetClientAreaColor(GRAPH_BACKGROUND);
   graph.SetGridPenStyle(GRAPH_GRID_PEN_STYLE, GRAPH_GRID_PEN_WEIGHT, GRAPH_GRID_COLOR);

   graph.SetTitle(_T("Interaction Diagram"));

   // Setup X-axis
   CString strMoment;
   strMoment.Format(_T("Moment (%s)"),pDispUnits->Moment.UnitOfMeasure.UnitTag().c_str());
   graph.SetXAxisTitle(strMoment.LockBuffer());
   strMoment.UnlockBuffer();
   graph.XAxisNiceRange(true);
   graph.SetXAxisNumberOfMinorTics(0);
   graph.SetXAxisNumberOfMajorTics(11);
   graph.SetXAxisLabelAngle(350); // 35 degrees

   // Setup Y-axis
   CString strAxial;
   strAxial.Format(_T("Axial (%s)"),pDispUnits->GeneralForce.UnitOfMeasure.UnitTag().c_str());
   graph.SetYAxisTitle(strAxial.LockBuffer());
   strAxial.UnlockBuffer();
   graph.YAxisNiceRange(true);
   graph.SetYAxisNumberOfMinorTics(5);
   graph.SetYAxisNumberOfMajorTics(21);

   IndexType series1 = graph.CreateDataSeries(_T(""),PS_SOLID,1,BLUE);
   IndexType series2 = graph.CreateDataSeries(_T(""),PS_SOLID,1,GREEN);

   const auto& momentUnit = pDispUnits->Moment.UnitOfMeasure;
   const auto& forceUnit = pDispUnits->GeneralForce.UnitOfMeasure;
   for (const auto& point : points)
   {
      graph.AddPoint(series1, WBFL::Graphing::Point(WBFL::Units::ConvertFromSysUnits(point.Mn, momentUnit), WBFL::Units::ConvertFromSysUnits(point.Pn, forceUnit)));
      graph.AddPoint(series2, WBFL::Graphing::Point(WBFL::Units::ConvertFromSysUnits(point.Mr, momentUnit), WBFL::Units::ConvertFromSysUnits(point.Pr, forceUnit)));
   }

   graph.UpdateGraphMetrics(pDC->GetSafeHdc());
   graph.Draw(pDC->GetSafeHdc());

   image.ReleaseDC();

   const auto file = m_TemporaryFiles.CreateName(_T("ultcol_"), _T("png"));
   if (!file || FAILED(image.Save(file->c_str(), Gdiplus::ImageFormatPNG)))
      return nullptr;

   Image* pImage = new Image(file->c_str(),Image::Baseline,Image::Right);
   return pImage;
}
