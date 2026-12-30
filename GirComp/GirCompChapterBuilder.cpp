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
#include "GirCompChapterBuilder.h"
#include <Reporter\Reporter.h>
#include <algorithm>

using namespace WBFL::Reporter;


CGirCompChapterBuilder::CGirCompChapterBuilder(const CGirCompSession& session) :
m_Session(session),
m_Length(WBFL::Units::Measure::Inch,0.001,12,2),
m_Area(WBFL::Units::Measure::Feet2,0.001,12,2),
m_SectionModulus(WBFL::Units::Measure::Feet3,0.001,16,2),
m_MomentOfInertia(WBFL::Units::Measure::Feet4,0.001,16,2)
{
   m_Length.Format          = WBFL::System::NumericFormatTool::Format::Fixed;
   m_Area.Format            = WBFL::System::NumericFormatTool::Format::Fixed;
   m_SectionModulus.Format  = WBFL::System::NumericFormatTool::Format::Fixed;
   m_MomentOfInertia.Format = WBFL::System::NumericFormatTool::Format::Fixed;
}

CGirCompChapterBuilder::~CGirCompChapterBuilder(void)
{
}

LPCTSTR CGirCompChapterBuilder::GetName() const
{
   return _T("GirComp");
}

Uint16 CGirCompChapterBuilder::GetMaxLevel() const
{
   return 1;
}

Chapter* CGirCompChapterBuilder::Build(const std::shared_ptr<const WBFL::ReportMgr::ReportSpecification>& pRptSpec,Uint16 level) const
{
   Chapter* pChapter = new Chapter;
   Paragraph* pPara;

   const auto& girders = m_Session.GetModel().Girders;
   if (girders.empty())
   {
      pPara = new Paragraph;
      (*pChapter) << pPara;
      *pPara << _T("Press the Add button to enter a girder") << rptNewLine;
      return pChapter;
   }

   const bool bUS = (m_Session.GetUnitMode() == WBFL::EAF::UnitMode::US);
   m_Length.UnitOfMeasure          = (bUS ? WBFL::Units::Measure::Inch  : WBFL::Units::Measure::Millimeter);
   m_Area.UnitOfMeasure            = (bUS ? WBFL::Units::Measure::Inch2 : WBFL::Units::Measure::Millimeter2);
   m_SectionModulus.UnitOfMeasure  = (bUS ? WBFL::Units::Measure::Inch3 : WBFL::Units::Measure::Millimeter3);
   m_MomentOfInertia.UnitOfMeasure = (bUS ? WBFL::Units::Measure::Inch4 : WBFL::Units::Measure::Millimeter4);

   IndexType problem = 1;
   for (const auto& girder : girders)
   {
      if (1 < problem) // each one starts on a new page
      {
         pPara = new Paragraph;
         (*pChapter) << pPara;
         *pPara << rptNewPage;
      }

      pPara = new Paragraph(StyleManager::GetHeadingStyle());
      (*pChapter) << pPara;
      *pPara << _T("Problem No. ") << problem++ << rptNewLine;

      ReportGirder(pChapter, girder);
   }

   if (std::any_of(girders.begin(), girders.end(), [](const auto& girder) { return !girder.FindError(); }))
      ExplainStresses(pChapter);

   return pChapter;
}

void CGirCompChapterBuilder::ReportGirder(Chapter* pChapter, const CompositeGirder& girder) const
{
   Paragraph* pPara = new Paragraph;
   *pChapter << pPara;

   // The properties can't be computed for a girder with an error, for example one from an old file
   if (const auto error = girder.FindError())
   {
      *pPara << *error << rptNewLine;
      return;
   }

   INIT_UV_PROTOTYPE( LengthUnitValue,  length,          m_Length,          true);
   INIT_UV_PROTOTYPE( Length2UnitValue, area,            m_Area,            true);
   INIT_UV_PROTOTYPE( Length4UnitValue, momentOfInertia, m_MomentOfInertia, true);

   if (girder.Type == CompositeGirder::BeamType::BuiltUp)
   {
      *pPara << _T("Built-Up Beam Dimensions") << rptNewLine;
      *pPara << _T("Web ") << length.SetValue(girder.D) << _T(" by ");
      *pPara << length.SetValue(girder.tWeb);
      *pPara << _T(" Top Flange ") << length.SetValue(girder.wTopFlange) << _T(" by ");
      *pPara << length.SetValue(girder.tTopFlange) << rptNewLine;

      *pPara << _T("Bot Flange ") << length.SetValue(girder.wBotFlange) << _T(" by ");
      *pPara << length.SetValue(girder.tBotFlange);
   }
   else
   {
      if (girder.Type == CompositeGirder::BeamType::Rolled)
         *pPara << _T("Rolled Beam Section Properties (") << girder.RolledSectionName << _T(")") << rptNewLine;
      else
         *pPara << _T("General Beam Section Properties") << rptNewLine;

      *pPara << _T("Area = ") << area.SetValue(girder.Area) << _T(" ");
      *pPara << _T("Depth = ") << length.SetValue(girder.D) << _T(" ");
      *pPara << _T("I = ") << momentOfInertia.SetValue(girder.I) << rptNewLine;
   }

   *pPara << _T(" Slab ") << length.SetValue(girder.wSlab) << _T(" by ");
   *pPara << length.SetValue(girder.tSlab);
   *pPara << _T(" G = ") << length.SetValue(girder.G) << rptNewLine;

   if (girder.Type == CompositeGirder::BeamType::BuiltUp)
      ReportGirderProperties(pChapter, girder);

   for (std::size_t i = 0; i < girder.N.size(); i++)
      ReportCompositeProperties(pChapter, girder, i);
}

void CGirCompChapterBuilder::ExplainStresses(Chapter* pChapter) const
{
   Paragraph* pPara = new Paragraph(StyleManager::GetHeadingStyle());
   *pChapter << pPara;
   *pPara << _T("Computing Stresses") << rptNewLine;

   pPara = new Paragraph;
   *pChapter << pPara;
   *pPara << _T("N is the modulus of elasticity of the girder divided by the modulus of the slab. The properties for steel are for a slab transformed to steel. The properties for concrete are for a girder transformed to concrete, and are N times larger.") << rptNewLine;
   *pPara << _T("Section moduli, with the ") << Sub2(_T("I"),_T("c")) << _T(" of the same column: ");
   *pPara << Sub2(_T("S"),_T("slab")) << _T(" = ") << Sub2(_T("I"),_T("c")) << _T("/") << Sub2(_T("Y"),_T("t-slab")) << _T(", ");
   *pPara << Sub2(_T("S"),_T("t")) << _T(" = ") << Sub2(_T("I"),_T("c")) << _T("/") << Sub2(_T("Y"),_T("t-steel")) << _T(", ");
   *pPara << Sub2(_T("S"),_T("b")) << _T(" = ") << Sub2(_T("I"),_T("c")) << _T("/") << Sub2(_T("Y"),_T("b")) << rptNewLine;
   *pPara << rptNewLine;
   *pPara << _T("M is a moment carried by the composite section, with the properties for the N of that load.") << rptNewLine;
   *pPara << _T("Stress in the steel, top of girder: f = M/") << Sub2(_T("S"),_T("t")) << _T(" for steel") << rptNewLine;
   *pPara << _T("Stress in the steel, bottom of girder: f = M/") << Sub2(_T("S"),_T("b")) << _T(" for steel") << rptNewLine;
   *pPara << _T("Stress in the concrete, top of slab: f = M/") << Sub2(_T("S"),_T("slab")) << _T(" for concrete") << rptNewLine;
   *pPara << _T("Stress in the concrete at the top of the girder: f = M/") << Sub2(_T("S"),_T("t")) << _T(" for concrete") << rptNewLine;
   *pPara << rptNewLine;
   *pPara << _T("Don't mix them: the stress in the steel is N times M/S for concrete, and the stress in the concrete is M/S for steel divided by N. There is no concrete at the bottom of the girder, so ") << Sub2(_T("S"),_T("b")) << _T(" for concrete is only useful with that factor.") << rptNewLine;
   *pPara << _T("Loads placed before the slab hardens are carried by the girder alone. Use the properties of the girder for them, and add the stresses of all loads.") << rptNewLine;
   *pPara << _T("The slab is assumed to be uncracked.") << rptNewLine;
   *pPara << _T("Q is for steel. The shear flow is VQ/") << Sub2(_T("I"),_T("c")) << _T(", with ") << Sub2(_T("I"),_T("c")) << _T(" for steel.") << rptNewLine;
}

void CGirCompChapterBuilder::ReportGirderProperties(Chapter* pChapter, const CompositeGirder& girder) const
{
   INIT_UV_PROTOTYPE( LengthUnitValue,  length,          m_Length,          true);
   INIT_UV_PROTOTYPE( Length2UnitValue, area,            m_Area,            true);
   INIT_UV_PROTOTYPE( Length4UnitValue, momentOfInertia, m_MomentOfInertia, true);
   INIT_UV_PROTOTYPE( Length3UnitValue, sectionModulus,  m_SectionModulus,  true);

   const auto properties = girder.ComputeGirderProperties();

   Paragraph* pPara = new Paragraph;
   *pChapter << pPara;
   *pPara << _T("Girder Properties") << rptNewLine;
   *pPara << Sub2(_T("I"),_T("g")) << _T(" = ") << momentOfInertia.SetValue(properties.I) << _T(" ");
   *pPara << Sub2(_T("S"),_T("b")) << _T(" = ") << sectionModulus.SetValue(properties.Sb) << _T(" ");
   *pPara << Sub2(_T("S"),_T("t")) << _T(" = ") << sectionModulus.SetValue(properties.St) << rptNewLine;

   *pPara << Sub2(_T("Y"),_T("b")) << _T(" = ") << length.SetValue(properties.Yb) << _T(" ");
   *pPara << Sub2(_T("Y"),_T("t")) << _T(" = ") << length.SetValue(properties.Yt) << rptNewLine;

   *pPara << _T("Q Bot Flange") << _T(" = ") << sectionModulus.SetValue(properties.QBottomFlange) << _T(" ");
   *pPara << _T("Q Top Flange") << _T(" = ") << sectionModulus.SetValue(properties.QTopFlange) << _T(" ");
   *pPara << _T("Steel Area = ") << area.SetValue(properties.Area) << rptNewLine;
}

void CGirCompChapterBuilder::ReportCompositeProperties(Chapter* pChapter, const CompositeGirder& girder, std::size_t modularRatio) const
{
   INIT_UV_PROTOTYPE( LengthUnitValue,  length,          m_Length,          true);
   INIT_UV_PROTOTYPE( Length4UnitValue, momentOfInertia, m_MomentOfInertia, true);
   INIT_UV_PROTOTYPE( Length3UnitValue, sectionModulus,  m_SectionModulus,  true);

   Paragraph* pPara = new Paragraph;
   *pChapter << pPara;
   *pPara << _T("Composite Girder Properties N = ") << girder.N[modularRatio] << rptNewLine;

   const auto properties = girder.ComputeCompositeProperties(modularRatio);
   if (!properties)
   {
      *pPara << _T("Neutral Axis Lies in Slab") << rptNewLine;
      return;
   }

   // Steel and concrete side by side, so nobody has to guess which material a value is for
   Table* pTable = StyleManager::CreateDefaultTable(3);
   *pPara << pTable << rptNewLine;
   (*pTable)(0,0) << _T("Property");
   (*pTable)(0,1) << _T("For steel") << rptNewLine << _T("(stress in the girder)");
   (*pTable)(0,2) << _T("For concrete") << rptNewLine << _T("(stress in the slab)");

   (*pTable)(1,0) << Sub2(_T("I"),_T("c"));
   (*pTable)(1,1) << momentOfInertia.SetValue(properties->Steel.I);
   (*pTable)(1,2) << momentOfInertia.SetValue(properties->Concrete.I);

   (*pTable)(2,0) << Sub2(_T("S"),_T("slab")) << _T(", top of slab");
   (*pTable)(2,1) << _T("-"); // there isn't any steel
   (*pTable)(2,2) << sectionModulus.SetValue(properties->SSlab);

   (*pTable)(3,0) << Sub2(_T("S"),_T("t")) << _T(", top of girder");
   (*pTable)(3,1) << sectionModulus.SetValue(properties->Steel.St);
   (*pTable)(3,2) << sectionModulus.SetValue(properties->Concrete.St);

   (*pTable)(4,0) << Sub2(_T("S"),_T("b")) << _T(", bottom of girder");
   (*pTable)(4,1) << sectionModulus.SetValue(properties->Steel.Sb);
   (*pTable)(4,2) << sectionModulus.SetValue(properties->Concrete.Sb);

   // The locations are the same for steel and concrete
   *pPara << Sub2(_T("Y"),_T("t-slab")) << _T(" = ") << length.SetValue(properties->Yslab) << _T(", from the centroid to the top of the slab") << rptNewLine;
   *pPara << Sub2(_T("Y"),_T("t-steel")) << _T(" = ") << length.SetValue(properties->Yt) << _T(", from the centroid to the top of the girder") << rptNewLine;
   *pPara << Sub2(_T("Y"),_T("b")) << _T(" = ") << length.SetValue(properties->Yb) << _T(", from the centroid to the bottom of the girder") << rptNewLine;

   const bool bBuiltUp = (girder.Type == CompositeGirder::BeamType::BuiltUp);
   if (bBuiltUp)
      *pPara << _T("Q Bot Flange") << _T(" = ") << sectionModulus.SetValue(properties->QBottomFlange) << _T(" ");

   *pPara << _T("Q Slab") << _T(" = ") << sectionModulus.SetValue(properties->QSlab) << _T(" ");

   if (bBuiltUp)
      *pPara << _T("Q Slab & Top Flange") << _T(" = ") << sectionModulus.SetValue(properties->QSlabAndTopFlange) << _T(" ");
}
