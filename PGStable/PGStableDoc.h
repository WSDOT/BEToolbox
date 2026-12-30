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

#pragma once

// CPGStableDoc document
#include "..\BEToolboxLib.h"
#include "..\BEToolboxDoc.h"
#include "PGStableFile.h"
#include "PGStableSession.h"
#include "PGStableProjectCriteria.h"
#include "PGStableModel.h"
#include "PGStablePluginCATID.h"

#include <ReportManager\ReportManager.h>
#include <PsgLib\LibraryManager.h>


static CString gs_strCriteria(_T("Define project criteria"));
static CString gs_strHaulTruck(_T("Define haul truck"));
static CString gs_strGirder(_T("Define girder properties"));

#define HINT_UPDATE_DATA 1

class BETCLASS CPGStableDoc : public CBEToolboxDoc
{
	DECLARE_DYNCREATE(CPGStableDoc)

public:
	CPGStableDoc();
	virtual ~CPGStableDoc();

   virtual CString GetToolbarSectionName() override;

   const CString& GetCriteria() const;
   void SetCriteria(LPCTSTR lpszCriteria);

   const CString& GetHaulTruck() const;
   void SetHaulTruck(LPCTSTR lpszHaulTruck);

   const CString& GetOneEndSeatedHaulTruck() const;
   void SetOneEndSeatedHaulTruck(LPCTSTR lpszHaulTruck);

   const CString& GetGirder() const;
   void SetGirder(LPCTSTR lpszGirder);

   void SetProjectProperties(const CString& strEngineer,const CString& strCompany,const CString& strJob,const CString& strComments);
   void GetProjectProperties(CString* pstrEngineer,CString* pstrCompany,CString* pstrJob,CString* pstrComments) const;

   void SetGirderType(GirderType type);
   GirderType GetGirderType() const;

   void SetStressPointType(int stressPointType);
   int GetStressPointType() const;

   const WBFL::Stability::Girder& GetGirder(GirderType type) const;
   void SetGirder(GirderType type,const WBFL::Stability::Girder& girder);

   const CPGStableStrands& GetStrands(GirderType girderType, ModelType modelType) const;
   void SetStrands(GirderType girderType, ModelType modelType,const CPGStableStrands& strands);

   const WBFL::Stability::LiftingStabilityProblem& GetLiftingStabilityProblem() const;
   void SetLiftingStabilityProblem(const WBFL::Stability::LiftingStabilityProblem& stabilityProblem);

   const WBFL::Stability::HaulingStabilityProblem& GetHaulingStabilityProblem() const;
   void SetHaulingStabilityProblem(const WBFL::Stability::HaulingStabilityProblem& stabilityProblem);

   const WBFL::Stability::OneEndSeatedStabilityProblem& GetOneEndSeatedStabilityProblem() const;
   void SetOneEndSeatedStabilityProblem(const WBFL::Stability::OneEndSeatedStabilityProblem& stabilityProblem);

   const CPGStableLiftingCriteria& GetLiftingCriteria() const;
   void SetLiftingCriteria(const CPGStableLiftingCriteria& criteria);

   const CPGStableHaulingCriteria& GetHaulingCriteria() const;
   void SetHaulingCriteria(const CPGStableHaulingCriteria& criteria);

   const CPGStableOneEndSeatedCriteria& GetOneEndSeatedCriteria() const;
   void SetOneEndSeatedCriteria(const CPGStableOneEndSeatedCriteria& criteria);
   void CopyHaulingToOneEndSeated();

   Float64 GetDensity() const;
   void SetDensity(Float64 density);

   Float64 GetDensityWithRebar() const;
   void SetDensityWithRebar(Float64 density);

   WBFL::Materials::ConcreteType GetConcreteType() const;
   void SetConcreteType(WBFL::Materials::ConcreteType type);

   Float64 GetK1() const;
   void SetK1(Float64 k1);

   Float64 GetK2() const;
   void SetK2(Float64 k2);

   void GetLiftingMaterials(Float64* pFci,bool* pbComputeEci,Float64* pFrCoefficient) const;
   void SetLiftingMaterials(Float64 fci,bool bComputeEci,Float64 frCoefficient);

   void GetHaulingMaterials(Float64* pFc,bool* pbComputeEc,Float64* pFrCoefficient) const;
   void SetHaulingMaterials(Float64 fc,bool bComputeEc,Float64 frCoefficient);

   void GetOneEndSeatedMaterials(Float64* pFc, bool* pbComputeEc, Float64* pFrCoefficient) const;
   void SetOneEndSeatedMaterials(Float64 fc, bool bComputeEc, Float64 frCoefficient);

   void SetHeightOfGirderBottomAboveRoadway(ModelType modelType,Float64 Hgb);
   Float64 GetHeightOfGirderBottomAboveRoadway(ModelType modelType) const;

   void SetPGStableLongitudinalRebarData(const CPGStableLongitudinalRebarData& rData);
   const CPGStableLongitudinalRebarData& GetPGStableLongitudinalRebarData() const;

   CString UpdateEc(const CString& strFc);

   void GetStrandProfiles(const CPGStableStrands& strands,const WBFL::Stability::Girder& girder,std::vector<std::pair<Float64,Float64>>* pvStraight,std::vector<std::pair<Float64,Float64>>* pvHarped,std::vector<std::pair<Float64,Float64>>* pvTemp) const;

   /// Looks for values that the girder can't be analyzed with. Returns text for the user, or nothing if there aren't any.
   std::optional<std::_tstring> FindError(ModelType modelType) const;

   WBFL::Stability::LiftingResults GetLiftingResults() const;
   WBFL::Stability::HaulingResults GetHaulingResults() const;
   WBFL::Stability::OneEndSeatedResults GetOneEndSeatedResults() const;

   WBFL::Stability::LiftingCheckArtifact GetLiftingCheckArtifact() const;
   WBFL::Stability::HaulingCheckArtifact GetHaulingCheckArtifact() const;
   WBFL::Stability::OneEndSeatedCheckArtifact GetOneEndSeatedCheckArtifact() const;

   const SpecLibrary* GetSpecLibrary() const;
   const SpecLibraryEntry* GetSpecLibraryEntry() const;

   const HaulTruckLibrary* GetHaulTruckLibrary() const;
   /// Gets the values of a haul truck in the library. There are none if the user enters the values or the library doesn't have the truck.
   std::optional<PGStableHaulTruck> GetHaulTruckValues(LPCTSTR lpszHaulTruck) const;

   const GirderLibrary* GetGirderLibrary() const;
   const GirderLibraryEntry* GetGirderLibraryEntry() const;

   bool IsPermittedGirderEntry(const GirderLibraryEntry* pGirderEntry) const;

#ifdef _DEBUG
	virtual void AssertValid() const override;
#ifndef _WIN32_WCE
	virtual void Dump(CDumpContext& dc) const override;
#endif
#endif

protected:
   /// called when a document is created (New or Open)
   virtual BOOL Init() override;

   // Plugins
   virtual CATID GetDocumentPluginCATID() override { return CATID_PGStablePlugin; };

   /// Loads the library of project criteria, girders and haul trucks that PGSuper uses. If it can't be loaded, the user is told
   /// and can enter the values.
   void LoadPGSLibrary();

   // Called by the framework when the document is to be loaded and saved
   virtual bool WriteTheDocument(WBFL::System::IStructuredSave* pStrSave) override;
   virtual WBFL::EAF::Broker::LoadResult LoadTheDocument(WBFL::System::IStructuredLoad* pStrLoad) override;

   virtual void LoadDocumentSettings() override;
   virtual void SaveDocumentSettings() override;

   virtual CString GetDocumentationRootLocation() override;
   virtual UINT GetToolbarID() override;

   CString m_strProjectCriteria;
   CString m_strHaulTruck;
   CString m_strOneEndSeatedHaulTruck;
   CString m_strGirder;

   CPGStableSession m_Session;
   CPGStableModel& m_Model = m_Session.GetProject().Model;

   psgLibraryManager m_LibMgr;

   afx_msg void OnHelpFinder();
	DECLARE_MESSAGE_MAP()
};
