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

// PrismaticGirder.cpp : implementation file
//

#include "stdafx.h"
#include "..\resource.h"
#include "PGStableDoc.h"
#include "PGStablePrismaticGirder.h"
#include "PGStableDDX.h"
#include <MFCTools\MFCTools.h>

#include <IFace\BeamFactory.h>

#include <PsgLib\UnitServer.h>

#include <Stability/Stability.h>
#include <psgLib/SpecificationCriteria.h>
#include <psgLib/PrestressedElementCriteria.h>

// inline functions to convert rebar data
inline BarSize GetBarSize(WBFL::Materials::Rebar::Size size)
{
   switch (size)
   {
   case WBFL::Materials::Rebar::Size::bs3:  return bs3;
   case WBFL::Materials::Rebar::Size::bs4:  return bs4;
   case WBFL::Materials::Rebar::Size::bs5:  return bs5;
   case WBFL::Materials::Rebar::Size::bs6:  return bs6;
   case WBFL::Materials::Rebar::Size::bs7:  return bs7;
   case WBFL::Materials::Rebar::Size::bs8:  return bs8;
   case WBFL::Materials::Rebar::Size::bs9:  return bs9;
   case WBFL::Materials::Rebar::Size::bs10: return bs10;
   case WBFL::Materials::Rebar::Size::bs11: return bs11;
   case WBFL::Materials::Rebar::Size::bs14: return bs14;
   case WBFL::Materials::Rebar::Size::bs18: return bs18;
   default:
      ATLASSERT(false); // should not get here
   }

   ATLASSERT(false); // should not get here
   return bs3;
}

inline RebarGrade GetRebarGrade(WBFL::Materials::Rebar::Grade grade)
{
   RebarGrade matGrade;
   switch (grade)
   {
   case WBFL::Materials::Rebar::Grade40: matGrade = Grade40; break;
   case WBFL::Materials::Rebar::Grade::Grade60: matGrade = Grade60; break;
   case WBFL::Materials::Rebar::Grade75: matGrade = Grade75; break;
   case WBFL::Materials::Rebar::Grade80: matGrade = Grade80; break;
   case WBFL::Materials::Rebar::Grade100: matGrade = Grade100; break;
   default:
      ATLASSERT(false);
   }

   return matGrade;
}

inline MaterialSpec GetRebarSpecification(WBFL::Materials::Rebar::Type type)
{
   return (type == WBFL::Materials::Rebar::Type::A615 ? msA615 : (type == WBFL::Materials::Rebar::Type::A706 ? msA706 : msA1035));
}


// Utility class to implement abstract data needs for alternate tensile stress requirement for pgstable models
class PGStableAlternateTensStressDataProvider : public WBFL::Stability::IAlternateTensStressDataProvider
{
public:
   PGStableAlternateTensStressDataProvider(IShape* pShape, Float64 L, Float64 Hg, const CPGStableLongitudinalRebarData& rebarData) :
      m_pShape(pShape),
      m_RebarData(rebarData),
      m_L(L),
      m_Hg(Hg),
      m_IsInit(false)
   {
   }

   // IAlternateTensStressDataProvider
   virtual HRESULT GetGirderShape(Float64 Xs, IShape** ppShape) override
   {
      if (m_pShape)
      {
         return m_pShape.CopyTo(ppShape);
      }
      else
      {
         ATLASSERT(0);
         *ppShape = nullptr;
         return E_FAIL;
      }
   }

   virtual HRESULT CreateRebarSection(Float64 Xs, IRebarSection** ppSection) override
   {
      Init();

      CComPtr<IRebarSection> pRebarSection;
      pRebarSection.CoCreateInstance(CLSID_RebarSection);

      MaterialSpec  matSpec = GetRebarSpecification(m_RebarData.BarType);
      RebarGrade    matGrade = GetRebarGrade(m_RebarData.BarGrade);

      for (const auto& barrow : m_RebarData.RebarRows)
      {
         BarSize       matSize = GetBarSize(barrow.BarSize);
         CComPtr<IRebar> rebar;
         m_RebarFactory->CreateRebar(matSpec, matGrade, matSize, m_UnitConvert, 0, &rebar);

         Float64 db;
         rebar->get_NominalDiameter(&db);

         Float64 topCover = barrow.Cover;

         // X location of left most bar
         Float64 barLoc = -1.0 * ((barrow.NumberOfBars - 1) * barrow.BarSpacing) / 2.0;
         for (int ibar = 0; ibar < barrow.NumberOfBars; ibar++)
         {
            CComPtr<IPoint2d> point;
            point.CoCreateInstance(CLSID_Point2d);
            point->Move(barLoc, m_Hg - topCover - db);

            Float64 lftDist = Xs;
            Float64 rgtDist = m_L - Xs;

            CComPtr<IRebarSectionItem> sectionItem;
            sectionItem.CoCreateInstance(CLSID_RebarSectionItem);
            sectionItem->Init(point, 1000.0, 1000.0, htNone, htNone, rebar);

            pRebarSection->Add(sectionItem);

            barLoc += barrow.BarSpacing;
         }
      }

      return pRebarSection.CopyTo(ppSection);
   }

private:
   void Init()
   {
      if (!m_IsInit)
      {
         // Create com objects we need for all rebar calls
         // Tebar factory. This does the work of creating rebar objects
         m_RebarFactory.CoCreateInstance(CLSID_RebarFactory);

         // Need a unit server object for units conversion in factory
         CComPtr<IUnitServer> unitServer;
         unitServer.CoCreateInstance(CLSID_UnitServer);
         HRESULT hr = ConfigureUnitServer(unitServer);
         ATLASSERT(SUCCEEDED(hr));

         unitServer->get_UnitConvert(&m_UnitConvert);

         m_IsInit = true;
      }
   }

private:
   PGStableAlternateTensStressDataProvider();
   CComPtr<IShape> m_pShape;
   CPGStableLongitudinalRebarData m_RebarData;
   Float64 m_L;
   Float64 m_Hg;
   bool m_IsInit;
   CComPtr<IRebarFactory> m_RebarFactory;
   CComPtr<IUnitConvert> m_UnitConvert;
};



namespace
{
   void DDX_Girder(CDataExchange* pDX, CPGStableNumbers& numbers, WBFL::Stability::Girder& girder)
   {
      using Limit = CPGStableNumbers::Limit;
      const auto& units = *EAFGetApp()->GetDisplayUnits();

      CHECK(girder.GetSectionCount() == 1); // prismatic girders have only one section
      IndexType sectIdx = 0;
      Float64 Ag, Ixx, Iyy, Ixy, Xleft, Ytop, Hg, Wtf, Wbf;
      girder.GetSectionProperties(sectIdx, WBFL::Stability::Section::Start, &Ag, &Ixx, &Iyy, &Ixy, &Xleft, &Ytop, &Hg, &Wtf, &Wbf);
      Float64 L = girder.GetSectionLength(sectIdx);
      Float64 precamber = girder.GetPrecamber();

      Ytop *= -1; //this is in girder section coordinates, convert to Y positive down coordinates

      numbers.UnitValue(pDX, IDC_HG, IDC_HG_UNIT, Hg, units.ComponentDim, Limit::Positive);
      numbers.UnitValue(pDX, IDC_WTF, IDC_WTF_UNIT, Wtf, units.ComponentDim, Limit::Positive);
      numbers.UnitValue(pDX, IDC_WBF, IDC_WBF_UNIT, Wbf, units.ComponentDim, Limit::Positive);
      numbers.UnitValue(pDX, IDC_AREA, IDC_AREA_UNIT, Ag, units.Area, Limit::Positive);
      numbers.UnitValue(pDX, IDC_IX, IDC_IX_UNIT, Ixx, units.MomentOfInertia, Limit::Positive);
      numbers.UnitValue(pDX, IDC_IY, IDC_IY_UNIT, Iyy, units.MomentOfInertia, Limit::Positive);
      numbers.UnitValue(pDX, IDC_IXY, IDC_IXY_UNIT, Ixy, units.MomentOfInertia); // can be +, -, 0
      numbers.UnitValue(pDX, IDC_YTOP, IDC_YTOP_UNIT, Ytop, units.ComponentDim, Limit::Positive);
      numbers.UnitValue(pDX, IDC_XLEFT, IDC_XLEFT_UNIT, Xleft, units.ComponentDim, Limit::Positive);
      numbers.UnitValue(pDX, IDC_PRECAMBER, IDC_PRECAMBER_UNIT, precamber, units.ComponentDim);
      numbers.UnitValue(pDX, IDC_L, IDC_L_UNIT, L, units.SpanLength, Limit::Positive);

      if (pDX->m_bSaveAndValidate)
      {
         Ytop *= -1;
         girder.ClearSections();
         girder.AddSection(L, Ag, Ixx, Iyy, Ixy, Xleft, Ytop, Hg, Wtf, Wbf);
         girder.SetPrecamber(precamber);
      }
   }

   void DDX_PrismaticGirderStrands(CDataExchange* pDX, CPGStableNumbers& numbers, CPGStableStrands& strands)
   {
      using Limit = CPGStableNumbers::Limit;
      const auto& units = *EAFGetApp()->GetDisplayUnits();

      DDX_CBEnum(pDX, IDC_PS_METHOD, strands.strandMethod);
      numbers.UnitValue(pDX, IDC_EX, IDC_EX_UNIT, strands.ex, units.ComponentDim);
      numbers.UnitValue(pDX, IDC_XFER_LENGTH, IDC_XFER_LENGTH_UNIT, strands.XferLength, units.ComponentDim, Limit::ZeroOrMore);

      strands.YsMeasure = BOTTOM_STRANDS;
      strands.YtMeasure = TOP_STRANDS;

      strands.Xh1 = 0;
      strands.Xh1Measure = FRACTION;
      strands.Yh1Measure = TOP_STRANDS;

      strands.Xh2Measure = FRACTION;
      strands.Yh2Measure = BOTTOM_STRANDS;

      numbers.UnitValue(pDX, IDC_YS, IDC_YS_UNIT, strands.Ys, units.ComponentDim, Limit::ZeroOrMore);
      numbers.UnitValue(pDX, IDC_YTEMP, IDC_YTEMP_UNIT, strands.Yt, units.ComponentDim, Limit::ZeroOrMore);
      numbers.UnitValue(pDX, IDC_YH1, IDC_YH1_UNIT, strands.Yh1, units.ComponentDim, Limit::ZeroOrMore);
      numbers.UnitValue(pDX, IDC_YH2, IDC_YH2_UNIT, strands.Yh2, units.ComponentDim, Limit::ZeroOrMore);
      numbers.Number(pDX, IDC_HP, strands.Xh2);
      numbers.CheckRange(pDX, IDC_HP, strands.Xh2, 0.0, 0.5, _T("Enter a number from 0 to 0.5."));

      if (pDX->m_bSaveAndValidate)
      {
         strands.Xh3 = 1.0 - strands.Xh2;
         strands.Xh3Measure = FRACTION;
         strands.Yh3 = strands.Yh2;
         strands.Yh3Measure = strands.Yh2Measure;

         strands.Xh4 = 1.0;
         strands.Xh4Measure = FRACTION;
         strands.Yh4 = strands.Yh1;
         strands.Yh4Measure = strands.Yh1Measure;
      }
   }
}

// CPGStablePrismaticGirder dialog

IMPLEMENT_DYNAMIC(CPGStablePrismaticGirder, CDialog)

CPGStablePrismaticGirder::CPGStablePrismaticGirder(CWnd* pParent /*=nullptr*/)
	: CDialog(CPGStablePrismaticGirder::IDD, pParent)
{
}

CPGStablePrismaticGirder::~CPGStablePrismaticGirder()
{
}

void CPGStablePrismaticGirder::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
   {
      AFX_MANAGE_STATE(AfxGetStaticModuleState());
      DDX_MetaFileStatic(pDX, IDC_STRAND_LAYOUT, m_StrandLayout, AfxGetResourceHandle(), _T("PrismaticStrandLayout"), _T("Metafile") );
   }
   DDX_Control(pDX,IDC_GIRDER,m_ctrlGirder);

   CEAFApp* pApp = EAFGetApp();
   const WBFL::Units::IndirectMeasure* pDispUnits = pApp->GetDisplayUnits();

   CView* pParent = (CView*)GetParent();
   CPGStableDoc* pDoc = (CPGStableDoc*)pParent->GetDocument();

   CString strGirder = pDoc->GetGirder();
   DDX_CBString(pDX,IDC_GIRDER_LIST,strGirder);

   WBFL::Stability::Girder girder = pDoc->GetGirder(GirderType::Prismatic);
   CPGStableStrands lifting_strands = pDoc->GetStrands(GirderType::Prismatic, ModelType::Lifting);
   CPGStableStrands hauling_strands = pDoc->GetStrands(GirderType::Prismatic, ModelType::Hauling);
   CPGStableStrands one_end_seated_strands = pDoc->GetStrands(GirderType::Prismatic, ModelType::OneEndSeated);


   Float64 Cd = girder.GetDragCoefficient();
   m_Numbers.Number(pDX, IDC_DRAG_COEFFICIENT, Cd, CPGStableNumbers::Limit::Positive);

   DDX_Control(pDX, IDC_MILD_STEEL_SELECTOR, m_cbRebar);

   CPGStableLongitudinalRebarData rebarData(pDoc->GetPGStableLongitudinalRebarData());
   m_Numbers.UnitValue(pDX, IDC_COVER_LIMIT, IDC_COVER_LIMIT_UNIT, rebarData.MaxCoverToUseHigherTensionStressLimit, pDispUnits->ComponentDim, CPGStableNumbers::Limit::ZeroOrMore);
   DDX_RebarMaterial(pDX, IDC_MILD_STEEL_SELECTOR, rebarData.BarType, rebarData.BarGrade);
   m_pPGStableLongRebarGrid->SetMaterial(rebarData.BarType, rebarData.BarGrade);
   if (!pDX->m_bSaveAndValidate || (m_pPGStableLongRebarGrid->GetStyle() & WS_VISIBLE)) // the user can't correct a grid that is hidden
      DDX_PGStableGrid(pDX, IDC_LONG_GRID, *m_pPGStableLongRebarGrid, rebarData.RebarRows, m_Numbers);

   DDX_Girder(pDX, m_Numbers, girder);
   DDX_PrismaticGirderStrands(pDX, m_Numbers, lifting_strands);
   DDX_PrismaticGirderStrands(pDX, m_Numbers, hauling_strands);
   DDX_PrismaticGirderStrands(pDX, m_Numbers, one_end_seated_strands);

   int stressPointType = pDoc->GetStressPointType();
   DDX_Radio(pDX, IDC_COMPUTE_STRESS_POINTS, stressPointType);

   if (!pDX->m_bSaveAndValidate || stressPointType == DEFINE_STRESS_POINTS)
   {
      auto stressPoints = PGStableGridText::GetStressPoints(girder);
      DDX_PGStableGrid(pDX, IDC_STRESS_POINT_GRID, *m_pStressPointGrid, stressPoints, m_Numbers);
      if (pDX->m_bSaveAndValidate)
         girder.SetStressPoints(0, stressPoints[0], stressPoints[1], stressPoints[2], stressPoints[3]);
      else
         m_pStressPointGrid->Enable(stressPointType == DEFINE_STRESS_POINTS);
   }

   Float64 densityWithRebar = pDoc->GetDensityWithRebar();
   Float64 density = pDoc->GetDensity();
   m_Numbers.UnitValue(pDX, IDC_DENSITY, IDC_DENSITY_UNIT, density, pDispUnits->Density, CPGStableNumbers::Limit::Positive);
   m_Numbers.UnitValue(pDX, IDC_DENSITY_WITH_REBAR, IDC_DENSITY_WITH_REBAR_UNIT, densityWithRebar, pDispUnits->Density, CPGStableNumbers::Limit::Positive);

   auto concrete_type = pDoc->GetConcreteType();
   DDX_RadioEnum(pDX, IDC_NWC, concrete_type);

   Float64 K1 = pDoc->GetK1();
   Float64 K2 = pDoc->GetK2();
   m_Numbers.Number(pDX, IDC_K1, K1);
   m_Numbers.Number(pDX, IDC_K2, K2);

   std::vector<std::pair<Float64,Float64>> vLoads = girder.GetAdditionalLoads();
   DDX_PGStableGrid(pDX, IDC_POINT_LOAD_GRID, *m_pPointLoadGrid, vLoads, m_Numbers);

   if ( pDX->m_bSaveAndValidate )
   {
      // everything was read, so now the document can change
      pDoc->SetPGStableLongitudinalRebarData(rebarData);

      girder.SetAdditionalLoads(vLoads);

      girder.SetDragCoefficient(Cd);

      pDoc->SetStressPointType(stressPointType);

      pDoc->SetGirder(strGirder);

      // We can only compute alternative allowable tensile stress if we have a girder entry with a shape to integrate over. 
      const GirderLibraryEntry* pGdrEntry = pDoc->GetGirderLibraryEntry();
      if (pGdrEntry != nullptr)
      {
         auto pFactory = pGdrEntry->GetBeamFactory();
         GirderLibraryEntry::Dimensions dimensions = pGdrEntry->GetDimensions();

         CComPtr<IGirderSection> gdrSection;
         pFactory->CreateGirderSection(nullptr, INVALID_ID, dimensions, -1.0, -1.0, &gdrSection);

         CComPtr<IShape> pShape;
         gdrSection.QueryInterface(&pShape);

         // bounding box and height
         CComPtr<IRect2d> bbox;
         pShape->get_BoundingBox(&bbox);
         Float64 Hg;
         bbox->get_Height(&Hg);

         Float64 length = girder.GetGirderLength();

         std::shared_ptr<WBFL::Stability::IAlternateTensStressDataProvider> pATSP(std::make_shared<PGStableAlternateTensStressDataProvider>(pShape, length, Hg, rebarData));
         girder.SetAlternateTensStressDataProvider(pATSP);
      }
      else
      {
         girder.SetAlternateTensStressDataProvider(nullptr);
      }

      pDoc->SetGirder(GirderType::Prismatic,girder);
      pDoc->SetStrands(GirderType::Prismatic, ModelType::Lifting, lifting_strands);
      pDoc->SetStrands(GirderType::Prismatic, ModelType::Hauling, hauling_strands);
      pDoc->SetStrands(GirderType::Prismatic, ModelType::OneEndSeated, one_end_seated_strands);

      pDoc->SetDensity(density);
      pDoc->SetDensityWithRebar(densityWithRebar);

      pDoc->SetConcreteType(concrete_type);

      pDoc->SetK1(K1);
      pDoc->SetK2(K2);
   }

   if ( !pDX->m_bSaveAndValidate )
   {
      m_ctrlGirder.Invalidate();
      m_ctrlGirder.UpdateWindow();
      UpdateRebarControls();
   }
}


BEGIN_MESSAGE_MAP(CPGStablePrismaticGirder, CDialog)
   ON_BN_CLICKED(IDC_ADD, &CPGStablePrismaticGirder::OnAddPointLoad)
   ON_BN_CLICKED(IDC_REMOVE, &CPGStablePrismaticGirder::OnRemovePointLoad)
   ON_UPDATE_COMMAND_UI(IDC_REMOVE,&CPGStablePrismaticGirder::OnUpdateRemove)
	ON_MESSAGE(WM_HELP, OnCommandHelp)
   ON_CBN_SELCHANGE(IDC_PS_METHOD, &CPGStablePrismaticGirder::OnPSMethodChanged)
   ON_CBN_SELCHANGE(IDC_GIRDER_LIST, &CPGStablePrismaticGirder::OnGirderChanged)
   ON_CBN_SELCHANGE(IDC_MILD_STEEL_SELECTOR, &CPGStablePrismaticGirder::OnRebarMaterialChanged)
//   ON_WM_KILLFOCUS()
   ON_BN_CLICKED(IDC_COMPUTE_STRESS_POINTS, &CPGStablePrismaticGirder::OnBnClickedComputeStressPoints)
   ON_BN_CLICKED(IDC_DEFINE_STRESS_POINTS, &CPGStablePrismaticGirder::OnBnClickedDefineStressPoints)
   ON_BN_CLICKED(IDC_INSERT_REBAR_ROW, &CPGStablePrismaticGirder::OnBnClickedInsertRebarRow)
   ON_EN_CHANGE(IDC_HG, &CPGStablePrismaticGirder::OnChangedStressPointDimension)
   ON_EN_CHANGE(IDC_WTF, &CPGStablePrismaticGirder::OnChangedStressPointDimension)
   ON_EN_CHANGE(IDC_WBF, &CPGStablePrismaticGirder::OnChangedStressPointDimension)
   ON_EN_CHANGE(IDC_YTOP, &CPGStablePrismaticGirder::OnChangedStressPointDimension)
   ON_EN_CHANGE(IDC_XLEFT, &CPGStablePrismaticGirder::OnChangedStressPointDimension)
   ON_BN_CLICKED(IDC_REMOVE_REBAR_ROW, OnRemoveRebarRows)
END_MESSAGE_MAP()


LRESULT CPGStablePrismaticGirder::OnCommandHelp(WPARAM, LPARAM lParam)
{
   EAFHelp( EAFGetDocument()->GetDocumentationSetName(), IDH_PGSTABLE_PRISMATIC_GIRDER_VIEW );
   return TRUE;
}

BOOL CPGStablePrismaticGirder::OnInitDialog()
{
   {
   AFX_MANAGE_STATE(AfxGetStaticModuleState());
   m_pStressPointGrid = std::make_unique<CPGStableStressPointGrid>();
   m_pStressPointGrid->SubclassDlgItem(IDC_STRESS_POINT_GRID, this);
   m_pStressPointGrid->CustomInit();

   m_pPointLoadGrid = std::make_unique<CPGStablePointLoadGrid>();
	m_pPointLoadGrid->SubclassDlgItem(IDC_POINT_LOAD_GRID, this);
   m_pPointLoadGrid->CustomInit();

   m_pPGStableLongRebarGrid = std::make_unique<CPGStableLongRebarGrid>();
   m_pPGStableLongRebarGrid->SubclassDlgItem(IDC_LONG_GRID, this);
   m_pPGStableLongRebarGrid->CustomInit();

   m_ctrlGirder.SubclassDlgItem(IDC_GIRDER,this);
   m_ctrlGirder.CustomInit();
   }

   CComboBox* pcbMethod = (CComboBox*)GetDlgItem(IDC_PS_METHOD);
   pcbMethod->SetItemData(pcbMethod->AddString(_T("Simplified")),(DWORD_PTR)CPGStableStrands::Simplified);
   pcbMethod->SetItemData(pcbMethod->AddString(_T("Detailed")),(DWORD_PTR)CPGStableStrands::Detailed);

   CPGStableDoc* pDoc = (CPGStableDoc*)EAFGetDocument();
   CComboBox* pcbGirders = (CComboBox*)GetDlgItem(IDC_GIRDER_LIST);
   pcbGirders->AddString(gs_strGirder);
   const GirderLibrary* pLib = pDoc->GetGirderLibrary();
   WBFL::Library::KeyListType keyList;
   pLib->KeyList(keyList);
   for (const auto& key : keyList)
   {
      // fill combo box with only the names of prismatic girders
      const GirderLibraryEntry* pGirderEntry = (const GirderLibraryEntry*)(pLib->FindEntry(key.c_str()));
      if ( pDoc->IsPermittedGirderEntry(pGirderEntry) )
      {
         pcbGirders->AddString(key.c_str());
      }
   }

   CDialog::OnInitDialog();

   OnPSMethodChanged();
   OnGirderChanged();

   return TRUE;  // return TRUE unless you set the focus to a control
   // EXCEPTION: OCX Property Pages should return FALSE
}

// CPGStablePrismaticGirder message handlers

void CPGStablePrismaticGirder::OnAddPointLoad()
{
   // TODO: Add your control notification handler code here
   m_pPointLoadGrid->AddItem();
}

void CPGStablePrismaticGirder::OnRemovePointLoad()
{
   m_pPointLoadGrid->RemoveSelectedItems();
}

void CPGStablePrismaticGirder::OnUpdateRemove(CCmdUI* pCmdUI)
{
   pCmdUI->Enable(AreLoadsSelected() ? TRUE : FALSE);
}

BOOL CPGStablePrismaticGirder::IsDataValid()
{
   return UpdateData(TRUE);
}

BOOL CPGStablePrismaticGirder::AreLoadsSelected()
{
   if ( m_pPointLoadGrid )
   {
      return m_pPointLoadGrid->AreItemsSelected();
   }
   else
   {
      return FALSE;
   }
}

void CPGStablePrismaticGirder::OnPSMethodChanged()
{
   // TODO: Add your control notification handler code here
   CComboBox* pcbMethod = (CComboBox*)GetDlgItem(IDC_PS_METHOD);
   int curSel = pcbMethod->GetCurSel();
   CPGStableStrands::StrandMethod method = (CPGStableStrands::StrandMethod)(pcbMethod->GetItemData(curSel));

   CString strFpeNote;
   if ( method == CPGStableStrands::Simplified )
   {
      strFpeNote = _T("NOTE: Effective prestress force (Fpe) is defined on the Lifting and Hauling tabs");
   }
   else
   {
      strFpeNote = _T("NOTE: Magnitude and location of the effective prestress force (Fpe) is defined on the Lifting and Hauling tabs");
   }
   GetDlgItem(IDC_FPE_NOTE)->SetWindowText(strFpeNote);

   int show = (method == CPGStableStrands::Simplified ? SW_SHOW : SW_HIDE);

   GetDlgItem(IDC_STRAND_LAYOUT)->ShowWindow(show);
   GetDlgItem(IDC_GIRDER)->ShowWindow(method == CPGStableStrands::Simplified ? SW_HIDE : SW_SHOW);

   GetDlgItem(IDC_XFER_LENGTH_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_XFER_LENGTH)->ShowWindow(show);
   GetDlgItem(IDC_XFER_LENGTH_UNIT)->ShowWindow(show);

   GetDlgItem(IDC_STRAND_LAYOUT)->ShowWindow(show);

   GetDlgItem(IDC_YS_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_YS)->ShowWindow(show);
   GetDlgItem(IDC_YS_UNIT)->ShowWindow(show);

   GetDlgItem(IDC_YH1_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_YH1)->ShowWindow(show);
   GetDlgItem(IDC_YH1_UNIT)->ShowWindow(show);

   GetDlgItem(IDC_YH2_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_YH2)->ShowWindow(show);
   GetDlgItem(IDC_YH2_UNIT)->ShowWindow(show);

   GetDlgItem(IDC_HP_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_HP)->ShowWindow(show);
   GetDlgItem(IDC_HP_UNIT)->ShowWindow(show);

   GetDlgItem(IDC_YTEMP_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_YTEMP)->ShowWindow(show);
   GetDlgItem(IDC_YTEMP_UNIT)->ShowWindow(show);

   GetDlgItem(IDC_SS_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_HS_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_TS_LABEL)->ShowWindow(show);

   GetDlgItem(IDC_EX_LABEL)->ShowWindow(show);
   GetDlgItem(IDC_EX)->ShowWindow(show);
   GetDlgItem(IDC_EX_UNIT)->ShowWindow(show);
}

bool CPGStablePrismaticGirder::TryReadGirder(WBFL::Stability::Girder& girder, CPGStableStrands* pStrands)
{
   // The user can still be typing, so nobody is told if a value isn't right
   CPGStableNumbers::CQuiet quiet(m_Numbers);

   CView* pParent = (CView*)GetParent();
   CPGStableDoc* pDoc = (CPGStableDoc*)pParent->GetDocument();
   girder = pDoc->GetGirder(GirderType::Prismatic);
   if (pStrands)
      *pStrands = pDoc->GetStrands(GirderType::Prismatic, ModelType::Lifting);

   try
   {
      CDataExchange dx(this, TRUE);
      DDX_Girder(&dx, m_Numbers, girder);
      if (pStrands)
         DDX_PrismaticGirderStrands(&dx, m_Numbers, *pStrands);
      return true;
   }
   catch (CUserException* pException)
   {
      pException->Delete();
      return false;
   }
}

std::vector<std::pair<Float64,Float64>> CPGStablePrismaticGirder::GetGirderProfile()
{
   std::vector<std::pair<Float64,Float64>> vProfile;

   WBFL::Stability::Girder girder;
   if (!TryReadGirder(girder, nullptr))
      return vProfile;

   IndexType sectIdx = 0;
   Float64 Ag,Ixx,Iyy,Ixy,Xleft,Ytop,Hg,Wtf,Wbf;
   girder.GetSectionProperties(sectIdx,WBFL::Stability::Section::Start,&Ag,&Ixx,&Iyy,&Ixy,&Xleft,&Ytop,&Hg,&Wtf,&Wbf);

   Float64 Lg = girder.GetGirderLength();
   vProfile.emplace_back(0,0);
   vProfile.emplace_back(Lg,0);
   vProfile.emplace_back(Lg,-Hg);
   vProfile.emplace_back(0,-Hg);
   return vProfile;
}

void CPGStablePrismaticGirder::GetStrandProfiles(std::vector<std::pair<Float64,Float64>>* pvStraight,std::vector<std::pair<Float64,Float64>>* pvHarped,std::vector<std::pair<Float64,Float64>>* pvTemp)
{
   WBFL::Stability::Girder girder;
   CPGStableStrands strands;
   if (!TryReadGirder(girder, &strands))
      return;

   CView* pParent = (CView*)GetParent();
   CPGStableDoc* pDoc = (CPGStableDoc*)pParent->GetDocument();
   pDoc->GetStrandProfiles(strands,girder,pvStraight,pvHarped,pvTemp);
}


void CPGStablePrismaticGirder::OnGirderChanged()
{
   CString strGirder;
   CComboBox* pCB = (CComboBox*)GetDlgItem(IDC_GIRDER_LIST);
   int curSel = pCB->GetCurSel();
   pCB->GetLBText(curSel,strGirder);

   BOOL bEnable = strGirder == gs_strGirder ? TRUE : FALSE;
   GetDlgItem(IDC_HG)->EnableWindow(bEnable);
   GetDlgItem(IDC_WTF)->EnableWindow(bEnable);
   GetDlgItem(IDC_WBF)->EnableWindow(bEnable);
   GetDlgItem(IDC_AREA)->EnableWindow(bEnable);
   GetDlgItem(IDC_IX)->EnableWindow(bEnable);
   GetDlgItem(IDC_IY)->EnableWindow(bEnable);
   GetDlgItem(IDC_IXY)->EnableWindow(bEnable);
   GetDlgItem(IDC_YTOP)->EnableWindow(bEnable);
   GetDlgItem(IDC_XLEFT)->EnableWindow(bEnable);
   GetDlgItem(IDC_DRAG_COEFFICIENT)->EnableWindow(bEnable);

   if ( !bEnable )
   {
      CPGStableDoc* pDoc = (CPGStableDoc*)EAFGetDocument();
      const GirderLibrary* pLib = pDoc->GetGirderLibrary();
      const GirderLibraryEntry* pEntry = (const GirderLibraryEntry*)(pLib->FindEntry(strGirder));
      if (pEntry == nullptr)
         return; // the values in the window stay

      Float64 Cd = pEntry->GetDragCoefficient();

      auto factory = pEntry->GetBeamFactory();

      auto dimensions = pEntry->GetDimensions();
      CComPtr<IGirderSection> section;
      factory->CreateGirderSection(nullptr,INVALID_ID,dimensions,-1,-1,&section);

      CComPtr<IShape> pShape;
      section.QueryInterface(&pShape);
      ATLASSERT(pShape != nullptr);

      CComPtr<IShapeProperties> shapeProperties;
      pShape->get_ShapeProperties(&shapeProperties);

      Float64 wleft, wright;
      section->get_TopWidth(&wleft, &wright);
      Float64 Wtf = wleft + wright;
      section->get_BottomWidth(&wleft, &wright);
      Float64 Wbf = wleft + wright;
      Float64 Hg;
      section->get_OverallHeight(&Hg);

      Float64 Xleft,Ytop, Ag, Ixx, Iyy, Ixy;
      shapeProperties->get_Area(&Ag);
      shapeProperties->get_Ixx(&Ixx);
      shapeProperties->get_Iyy(&Iyy);
      shapeProperties->get_Ixy(&Ixy);
      shapeProperties->get_Ytop(&Ytop);
      shapeProperties->get_Xleft(&Xleft);

      CEAFApp* pApp = EAFGetApp();
      const WBFL::Units::IndirectMeasure* pDispUnits = pApp->GetDisplayUnits();
      CDataExchange dx(this,false);
      m_Numbers.UnitValue(&dx,IDC_HG,IDC_HG_UNIT, Hg, pDispUnits->ComponentDim);
      m_Numbers.UnitValue(&dx,IDC_WTF,IDC_WTF_UNIT, Wtf, pDispUnits->ComponentDim);
      m_Numbers.UnitValue(&dx,IDC_WBF,IDC_WBF_UNIT, Wbf, pDispUnits->ComponentDim);
      m_Numbers.UnitValue(&dx,IDC_AREA,IDC_AREA_UNIT,Ag,pDispUnits->Area);
      m_Numbers.UnitValue(&dx,IDC_IX,IDC_IX_UNIT,Ixx,pDispUnits->MomentOfInertia);
      m_Numbers.UnitValue(&dx, IDC_IY, IDC_IY_UNIT, Iyy, pDispUnits->MomentOfInertia);
      m_Numbers.UnitValue(&dx, IDC_IXY, IDC_IXY_UNIT, Ixy, pDispUnits->MomentOfInertia);
      m_Numbers.UnitValue(&dx, IDC_YTOP, IDC_YTOP_UNIT, Ytop, pDispUnits->ComponentDim);
      m_Numbers.UnitValue(&dx, IDC_XLEFT, IDC_XLEFT_UNIT, Xleft, pDispUnits->ComponentDim);
      m_Numbers.Number(&dx,IDC_DRAG_COEFFICIENT,Cd);

   }

   UpdateStressPoints();
   UpdateRebarControls();
}

void CPGStablePrismaticGirder::UpdateStressPoints()
{
   if (GetCheckedRadioButton(IDC_COMPUTE_STRESS_POINTS, IDC_DEFINE_STRESS_POINTS) == IDC_COMPUTE_STRESS_POINTS)
   {
      // show the points that the stability library computes, because the analysis uses them
      WBFL::Stability::Girder girder;
      if (TryReadGirder(girder, nullptr))
         m_pStressPointGrid->SetValues(PGStableGridText::GetStressPoints(girder));
   }
}

void CPGStablePrismaticGirder::UpdateRebarControls()
{
   // Must use a girder library with a shape in order to model rebar
   CString strGirder;
   CComboBox* pCB = (CComboBox*)GetDlgItem(IDC_GIRDER_LIST);
   int curSel = pCB->GetCurSel();
   pCB->GetLBText(curSel, strGirder);
   bool bShow = strGirder != gs_strGirder;

   CView* pParent = (CView*)GetParent();
   CPGStableDoc* pDoc = (CPGStableDoc*)pParent->GetDocument();

   bShow &= pDoc->GetGirderType() == Prismatic;

   int Show = bShow ? SW_SHOW : SW_HIDE;

   GetDlgItem(IDC_REINF_CB)->ShowWindow(Show);
   GetDlgItem(IDC_STATIC_REINFMAT)->ShowWindow(Show);
   GetDlgItem(IDC_MILD_STEEL_SELECTOR)->ShowWindow(Show);
   GetDlgItem(IDC_LONG_GRID)->ShowWindow(Show);
   GetDlgItem(IDC_INSERT_REBAR_ROW)->ShowWindow(Show);
   GetDlgItem(IDC_REMOVE_REBAR_ROW)->ShowWindow(Show);

   GetDlgItem(IDC_COVER_LIMIT)->ShowWindow(Show);
   GetDlgItem(IDC_COVER_LIMIT_UNIT)->ShowWindow(Show);
   GetDlgItem(IDC_COVER_LIMIT_TAG)->ShowWindow(Show);

   if (bShow)
   {
      // Move cover from spec entry into UI
      const SpecLibraryEntry* pSpec = pDoc->GetSpecLibraryEntry();
      BOOL bEnable = pSpec == nullptr ? TRUE : FALSE;
      if (!bEnable)
      {
         Float64 cover = pSpec->GetPrestressedElementCriteria().MaxCoverToUseHigherTensionStressLimit;

         CEAFApp* pApp = EAFGetApp();
         const WBFL::Units::IndirectMeasure* pDispUnits = pApp->GetDisplayUnits();
         CDataExchange DX(this, FALSE);
         m_Numbers.UnitValue(&DX, IDC_COVER_LIMIT, IDC_COVER_LIMIT_UNIT, cover, pDispUnits->ComponentDim);
      }

      GetDlgItem(IDC_COVER_LIMIT)->EnableWindow(bEnable);
   }

}

void CPGStablePrismaticGirder::OnBnClickedComputeStressPoints()
{
   // Keep the user's values for when the user changes the choice again
   PGStableGridText::StressPoints stressPoints;
   if (m_pStressPointGrid->GetValues(stressPoints, true))
      m_UserStressPoints = stressPoints;

   // disable the grid since it contains computed values
   m_pStressPointGrid->Enable(false);
   UpdateStressPoints();
}

void CPGStablePrismaticGirder::OnBnClickedDefineStressPoints()
{
   // enable the grid so values can be changed
   m_pStressPointGrid->Enable(true);

   // Restore the user defined stress points. The first time, the user starts with the computed ones.
   if (m_UserStressPoints)
      m_pStressPointGrid->SetValues(*m_UserStressPoints);
}

void CPGStablePrismaticGirder::OnChangedStressPointDimension()
{
   UpdateStressPoints();
}

void CPGStablePrismaticGirder::OnBnClickedInsertRebarRow()
{
   m_pPGStableLongRebarGrid->InsertRebarRow();
}

void CPGStablePrismaticGirder::OnRebarMaterialChanged()
{
   // the bars that the user can choose depend on the material
   WBFL::Materials::Rebar::Type type;
   WBFL::Materials::Rebar::Grade grade;
   m_cbRebar.GetMaterial(&type, &grade);
   m_pPGStableLongRebarGrid->SetMaterial(type, grade);
}

void CPGStablePrismaticGirder::OnCancel()
{
   // prevent [ESC] from closing window
   //__super::OnCancel();
}


void CPGStablePrismaticGirder::OnOK()
{
   // prevent [Enter] from closing window
   //__super::OnOK();
}

void CPGStablePrismaticGirder::OnUnitsChanged()
{
   UpdateData(FALSE);
}

void CPGStablePrismaticGirder::OnRemoveRebarRows()
{
   m_pPGStableLongRebarGrid->RemoveSelectedItems();
}
