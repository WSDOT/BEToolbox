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
#include "GenCompChapterBuilder.h"
#include "..\BEToolboxColors.h"

#include <Reporter\Reporter.h>
#include <Graphing/GraphXY.h>

#include <GeomModel/ShapeProperties.h>

using namespace WBFL::Reporter;

CGenCompChapterBuilder::CGenCompChapterBuilder(CGenCompDoc* pDoc)
{
   m_pDoc = pDoc;
}

LPCTSTR CGenCompChapterBuilder::GetName() const
{
   return _T("GenComp");
}

Uint16 CGenCompChapterBuilder::GetMaxLevel() const
{
   return 1;
}

Chapter* CGenCompChapterBuilder::Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>& pRptSpec,Uint16 level) const
{
   Chapter* pChapter = new Chapter;
   Paragraph* pPara;

   pPara = new Paragraph;
   (*pChapter) << pPara;

   Table* pLayoutTable = StyleManager::CreateLayoutTable(4);

   (*pPara) << pLayoutTable;

   CEAFApp* pApp = EAFGetApp();
   const WBFL::Units::IndirectMeasure* pDispUnits = pApp->GetDisplayUnits();

   INIT_UV_PROTOTYPE( LengthUnitValue,  length, pDispUnits->ComponentDim, false);

   Table* pPrimaryPointsTable = StyleManager::CreateDefaultTable(2,_T("Basic Section"));

   (*pLayoutTable)(0,0) << pPrimaryPointsTable;
   (*pPrimaryPointsTable)(0,0) << COLHDR(_T("X"),LengthUnitTag, pDispUnits->ComponentDim);
   (*pPrimaryPointsTable)(0,1) << COLHDR(_T("Y"),LengthUnitTag, pDispUnits->ComponentDim);


   Table* pSecondaryPointsTable = StyleManager::CreateDefaultTable(2,_T("Composite Piece"));

   (*pLayoutTable)(0,1) << pSecondaryPointsTable;
   (*pSecondaryPointsTable)(0,0) << COLHDR(_T("X"),LengthUnitTag, pDispUnits->ComponentDim);
   (*pSecondaryPointsTable)(0,1) << COLHDR(_T("Y"),LengthUnitTag, pDispUnits->ComponentDim);

   //
   // Echo Input
   //
   const auto& model = m_pDoc->GetModel();
   auto writePoints = [&length](Table& table, const std::vector<GenCompPoint>& points)
   {
      RowIndexType row = table.GetNumberOfHeaderRows();
      for (const auto& point : points)
      {
         table(row,0) << length.SetValue(point.X);
         table(row,1) << length.SetValue(point.Y);
         row++;
      }
   };
   writePoints(*pPrimaryPointsTable, model.BasicSection);
   writePoints(*pSecondaryPointsTable, model.CompositePiece);

   // Properties
   if (auto error = model.FindError())
   {
      (*pLayoutTable)(0,2) << *error << rptNewLine;
   }
   else
   {
      (*pLayoutTable)(0,2) << Bold(_T("Basic Section Properties")) << rptNewLine;
      WriteSectionProperties((*pLayoutTable)(0,2), model.ComputeBasicProperties());

      (*pLayoutTable)(0,3) << Bold(_T("Composite Section Properties")) << rptNewLine;
      (*pLayoutTable)(0,3) << _T("Modular Ratio, n = ") << model.ModularRatio << rptNewLine;
      WriteSectionProperties((*pLayoutTable)(0,3), model.ComputeCompositeProperties());
   }

   
   pPara = new Paragraph;
   *pChapter << pPara;
   *pPara << rptNewPage;

   // The drawing is there also when something is wrong. It can show which point it is.
   if (Image* pImage = CreateImage())
      *pPara << pImage << rptNewLine;
   else
      *pPara << _T("The drawing could not be created") << rptNewLine;


   return pChapter;
}

void CGenCompChapterBuilder::WriteSectionProperties(Paragraph& para,const WBFL::Geometry::ShapeProperties& shapeProps) const
{
   CEAFApp* pApp = EAFGetApp();
   const WBFL::Units::IndirectMeasure* pDispUnits = pApp->GetDisplayUnits();

   INIT_UV_PROTOTYPE( LengthUnitValue,  length, pDispUnits->ComponentDim, true);
   INIT_UV_PROTOTYPE( Length2UnitValue,  area, pDispUnits->Area, true);
   INIT_UV_PROTOTYPE( Length4UnitValue,  momentOfInertia, pDispUnits->MomentOfInertia, true);

   Float64 Area = shapeProps.GetArea();
   Float64 Ixx = shapeProps.GetIxx();
   Float64 Iyy = shapeProps.GetIyy();
   Float64 Ixy = shapeProps.GetIxy();
   Float64 yt = shapeProps.GetYtop();
   Float64 yb = shapeProps.GetYbottom();
   Float64 xl = shapeProps.GetXleft();
   Float64 xr = shapeProps.GetXright();

   para << _T("Area = ") << area.SetValue(Area) << rptNewLine;
   para << _T("Xl = ") << length.SetValue(xl) << rptNewLine;
   para << _T("Xr = ") << length.SetValue(xr) << rptNewLine;
   para << _T("Yt = ") << length.SetValue(yt) << rptNewLine;
   para << _T("Yb = ") << length.SetValue(yb) << rptNewLine;
   para << _T("Ixx = ") << momentOfInertia.SetValue(Ixx) << rptNewLine;
   para << _T("Iyy = ") << momentOfInertia.SetValue(Iyy) << rptNewLine;
   para << _T("Ixy = ") << momentOfInertia.SetValue(Ixy) << rptNewLine;
}

Image* CGenCompChapterBuilder::CreateImage() const
{
   CEAFApp* pApp = EAFGetApp();
   const WBFL::Units::IndirectMeasure* pDispUnits = pApp->GetDisplayUnits();

   CImage image;
   image.Create(500,500,32);
   CRect rect(CPoint(0,0),CSize(image.GetWidth(),image.GetHeight()));

   CDC* pDC = CDC::FromHandle(image.GetDC());

   // fill the background of the image (otherwise it will be black)
   CBrush brush(ALICEBLUE);
   CBrush* pOldBrush = pDC->SelectObject(&brush);
   pDC->Rectangle(rect);
   pDC->SelectObject(pOldBrush);

   WBFL::Units::LengthTool lengthTool(pDispUnits->ComponentDim);
   WBFL::Graphing::GraphXY graph(&lengthTool,&lengthTool);

   graph.SetOutputRect(rect);
   graph.SetClientAreaColor(GRAPH_BACKGROUND);
   graph.SetGridPenStyle(GRAPH_GRID_PEN_STYLE, GRAPH_GRID_PEN_WEIGHT, GRAPH_GRID_COLOR);

   graph.IsotropicAxes(true);
   graph.DrawGrid(true);
   graph.DrawLegend(false);

   //graph.SetTitle(_T("Interaction Diagram"));

   // Setup X-axis
   CString strXAxis;
   strXAxis.Format(_T("X (%s)"),pDispUnits->ComponentDim.UnitOfMeasure.UnitTag().c_str());
   graph.SetXAxisTitle(strXAxis.LockBuffer());
   strXAxis.UnlockBuffer();
   graph.XAxisNiceRange(true);
   graph.SetXAxisNumberOfMinorTics(0);
   graph.SetXAxisNumberOfMajorTics(11);
   graph.SetXAxisLabelAngle(350); // 35 degrees

   // Setup Y-axis
   CString strYAxis;
   strYAxis.Format(_T("Y (%s)"),pDispUnits->ComponentDim.UnitOfMeasure.UnitTag().c_str());
   graph.SetYAxisTitle(strYAxis.LockBuffer());
   strYAxis.UnlockBuffer();
   graph.YAxisNiceRange(true);
   graph.SetYAxisNumberOfMinorTics(0);
   graph.SetYAxisNumberOfMajorTics(11);

   IndexType primarySeries = graph.CreateDataSeries(_T(""),PS_SOLID,1,BLUE);
   IndexType secondarySeries = graph.CreateDataSeries(_T(""),PS_SOLID,1,BLUE);

   auto addShape = [&](IndexType series, const std::vector<GenCompPoint>& points)
   {
      auto addPoint = [&](const GenCompPoint& point)
      {
         const auto& unit = pDispUnits->ComponentDim.UnitOfMeasure;
         graph.AddPoint(series, WBFL::Graphing::Point(WBFL::Units::ConvertFromSysUnits(point.X, unit), WBFL::Units::ConvertFromSysUnits(point.Y, unit)));
      };

      for (const auto& point : points)
         addPoint(point);

      if (!points.empty())
         addPoint(points.front()); // close the shape
   };
   addShape(primarySeries, m_pDoc->GetModel().BasicSection);
   addShape(secondarySeries, m_pDoc->GetModel().CompositePiece);

   // Updates the graph metrics based on "nice" axis ranges
   graph.UpdateGraphMetrics(pDC->GetSafeHdc());
   graph.Draw(pDC->GetSafeHdc());

   image.ReleaseDC();

   const auto file = m_TemporaryFiles.CreateName(_T("gencomp_"), _T("png"));
   if (!file || FAILED(image.Save(file->c_str(), Gdiplus::ImageFormatPNG)))
      return nullptr;

   Image* pImage = new Image(file->c_str(),Image::Baseline,Image::None);
   return pImage;
}
