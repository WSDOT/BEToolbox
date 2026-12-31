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

#include <MfcTools\MetaFileStatic.h>
#include "GenCompDimensionGrid.h"
#include <memory>

// CGenCompDialogBar
class CGenCompDialogBar : public CDialogBar
{
	DECLARE_DYNAMIC(CGenCompDialogBar)

public:
	CGenCompDialogBar();
	virtual ~CGenCompDialogBar();

   virtual BOOL Create(CWnd* pParentWnd,UINT nIDTemplate,UINT nStyle,UINT nID) override;

   /// Shows a model in the current display units
   void ShowModel(const GenCompModel& model);

   /// Reads the panel. Returns false if a value isn't right; the user has been told.
   bool ReadModel(GenCompModel& model);

   CGenCompDimensionGrid& GetBasicSectionGrid() { return *m_pBasicSectionGrid; }
   CGenCompDimensionGrid& GetCompositePieceGrid() { return *m_pCompositePieceGrid; }

protected:
	DECLARE_MESSAGE_MAP()

#if defined _DEBUG
   void AssertValid() const;
#endif

   virtual void DoDataExchange(CDataExchange* pDX) override;
   void InitGrids();

   // The constructor of a grid uses the data that GXInit made for the current module state. This object is a member of the
   // frame window, which MFC creates in the module state of the program. GXInit was called in the module state of this DLL,
   // so InitGrids creates the grids, when that is the current one. Grids that are members crash the program.
   std::unique_ptr<CGenCompDimensionGrid> m_pBasicSectionGrid;
   std::unique_ptr<CGenCompDimensionGrid> m_pCompositePieceGrid;
   GenCompModel m_Model; ///< the values going to or from the panel
};
