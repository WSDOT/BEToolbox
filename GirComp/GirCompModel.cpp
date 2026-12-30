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

#include "GirCompModel.h"
#include <GeomModel\CompositeBeam.h>
#include <GeomModel\GenericShape.h>
#include <GeomModel\PlateGirder.h>
#include <GeomModel\ShapeProperties.h>
#include <System\CheckedRead.h>
#include <System\Checks.h>
#include <System\Tokenizer.h>
#include <Units\Convert.h>
#include <MathEx.h>
#include <algorithm>

using namespace WBFL::System;
using BeamType = CompositeGirder::BeamType;
using Measure = WBFL::Units::Measure;

const std::vector<RolledSection>& GetRolledSections()
{
   static const std::vector<RolledSection> sections = []
   {
      struct Row { LPCTSTR Name; Float64 A, D, bf, I; }; // [in]
      static const Row rows[] =
      {
         { _T("W44X335"), 98.5, 44.0, 15.9, 31100 },
         { _T("W44X290"), 85.4, 43.6, 15.8, 27000 },
         { _T("W44X262"), 77.2, 43.3, 15.8, 24100 },
         { _T("W44X230"), 67.8, 42.9, 15.8, 20800 },
         { _T("W40X593"), 174, 43.0, 16.7, 50400 },
         { _T("W40X503"), 148, 42.1, 16.4, 41600 },
         { _T("W40X431"), 127, 41.3, 16.2, 34800 },
         { _T("W40X397"), 117, 41.0, 16.1, 32000 },
         { _T("W40X372"), 110, 40.6, 16.1, 29600 },
         { _T("W40X362"), 106, 40.6, 16.0, 28900 },
         { _T("W40X324"), 95.3, 40.2, 15.9, 25600 },
         { _T("W40X297"), 87.3, 39.8, 15.8, 23200 },
         { _T("W40X277"), 81.5, 39.7, 15.8, 21900 },
         { _T("W40X249"), 73.5, 39.4, 15.8, 19600 },
         { _T("W40X215"), 63.5, 39.0, 15.8, 16700 },
         { _T("W40X199"), 58.8, 38.7, 15.8, 14900 },
         { _T("W40X392"), 116, 41.6, 12.4, 29900 },
         { _T("W40X331"), 97.7, 40.8, 12.2, 24700 },
         { _T("W40X327"), 95.9, 40.8, 12.1, 24500 },
         { _T("W40X294"), 86.2, 40.4, 12.0, 21900 },
         { _T("W40X278"), 82.3, 40.2, 12.0, 20500 },
         { _T("W40X264"), 77.4, 40.0, 11.9, 19400 },
         { _T("W40X235"), 69.1, 39.7, 11.9, 17400 },
         { _T("W40X211"), 62.1, 39.4, 11.8, 15500 },
         { _T("W40X183"), 53.3, 39.0, 11.8, 13200 },
         { _T("W40X167"), 49.3, 38.6, 11.8, 11600 },
         { _T("W40X149"), 43.8, 38.2, 11.8, 9800 },
         { _T("W36X652"), 192, 41.1, 17.6, 50600 },
         { _T("W36X529"), 156, 39.8, 17.2, 39600 },
         { _T("W36X487"), 143, 39.3, 17.1, 36000 },
         { _T("W36X441"), 130, 38.9, 17.0, 32100 },
         { _T("W36X395"), 116, 38.4, 16.8, 28500 },
         { _T("W36X361"), 106, 38.0, 16.7, 25700 },
         { _T("W36X330"), 96.9, 37.7, 16.6, 23300 },
         { _T("W36X302"), 89.0, 37.3, 16.7, 21100 },
         { _T("W36X282"), 82.9, 37.1, 16.6, 19600 },
         { _T("W36X262"), 77.2, 36.9, 16.6, 17900 },
         { _T("W36X247"), 72.5, 36.7, 16.5, 16700 },
         { _T("W36X231"), 68.2, 36.5, 16.5, 15600 },
         { _T("W36X256"), 75.3, 37.4, 12.2, 16800 },
         { _T("W36X232"), 68.0, 37.1, 12.1, 15000 },
         { _T("W36X210"), 61.9, 36.7, 12.2, 13200 },
         { _T("W36X194"), 57.0, 36.5, 12.1, 12100 },
         { _T("W36X182"), 53.6, 36.3, 12.1, 11300 },
         { _T("W36X170"), 50.0, 36.2, 12.0, 10500 },
         { _T("W36X160"), 47.0, 36.0, 12.0, 9760 },
         { _T("W36X150"), 44.3, 35.9, 12.0, 9040 },
         { _T("W36X135"), 39.9, 35.6, 12.0, 7800 },
         { _T("W33X387"), 114, 36.0, 16.2, 24300 },
         { _T("W33X354"), 104, 35.6, 16.1, 22000 },
         { _T("W33X318"), 93.7, 35.2, 16.0, 19500 },
         { _T("W33X291"), 85.6, 34.8, 15.9, 17700 },
         { _T("W33X263"), 77.4, 34.5, 15.8, 15900 },
         { _T("W33X241"), 71.1, 34.2, 15.9, 14200 },
         { _T("W33X221"), 65.3, 33.9, 15.8, 12900 },
         { _T("W33X201"), 59.1, 33.7, 15.7, 11600 },
         { _T("W33X169"), 49.5, 33.8, 11.5, 9290 },
         { _T("W33X152"), 44.9, 33.5, 11.6, 8160 },
         { _T("W33X141"), 41.5, 33.3, 11.5, 7450 },
         { _T("W33X130"), 38.3, 33.1, 11.5, 6710 },
         { _T("W33X118"), 34.7, 32.9, 11.5, 5900 },
         { _T("W30X391"), 115, 33.2, 15.6, 20700 },
         { _T("W30X357"), 105, 32.8, 15.5, 18700 },
         { _T("W30X326"), 95.9, 32.4, 15.4, 16800 },
         { _T("W30X292"), 86.0, 32.0, 15.3, 14900 },
         { _T("W30X261"), 77.0, 31.6, 15.2, 13100 },
         { _T("W30X235"), 69.3, 31.3, 15.1, 11700 },
         { _T("W30X211"), 62.3, 30.9, 15.1, 10300 },
         { _T("W30X191"), 56.1, 30.7, 15.0, 9200 },
         { _T("W30X173"), 50.9, 30.4, 15.0, 8230 },
         { _T("W30X148"), 43.6, 30.7, 10.5, 6680 },
         { _T("W30X132"), 38.8, 30.3, 10.5, 5770 },
         { _T("W30X124"), 36.5, 30.2, 10.5, 5360 },
         { _T("W30X116"), 34.2, 30.0, 10.5, 4930 },
         { _T("W30X108"), 31.7, 29.8, 10.5, 4470 },
         { _T("W30X99"), 29.0, 29.7, 10.5, 3990 },
         { _T("W30X90"), 26.3, 29.5, 10.4, 3610 },
         { _T("W27X539"), 159, 32.5, 15.3, 25600 },
         { _T("W27X368"), 109, 30.4, 14.7, 16200 },
         { _T("W27X336"), 99.2, 30.0, 14.6, 14600 },
         { _T("W27X307"), 90.2, 29.6, 14.4, 13100 },
         { _T("W27X281"), 83.1, 29.3, 14.4, 11900 },
         { _T("W27X258"), 76.1, 29.0, 14.3, 10800 },
         { _T("W27X235"), 69.4, 28.7, 14.2, 9700 },
         { _T("W27X217"), 63.9, 28.4, 14.1, 8910 },
         { _T("W27X194"), 57.1, 28.1, 14.0, 7860 },
         { _T("W27X178"), 52.5, 27.8, 14.1, 7020 },
         { _T("W27X161"), 47.6, 27.6, 14.0, 6310 },
         { _T("W27X146"), 43.2, 27.4, 14.0, 5660 },
         { _T("W27X129"), 37.8, 27.6, 10.0, 4760 },
         { _T("W27X114"), 33.6, 27.3, 10.1, 4080 },
         { _T("W27X102"), 30.0, 27.1, 10.0, 3620 },
         { _T("W27X94"), 27.6, 26.9, 10.0, 3270 },
         { _T("W27X84"), 24.7, 26.7, 10.0, 2850 },
         { _T("W24X370"), 109, 28.0, 13.7, 13400 },
         { _T("W24X335"), 98.3, 27.5, 13.5, 11900 },
         { _T("W24X306"), 89.7, 27.1, 13.4, 10700 },
         { _T("W24X279"), 81.9, 26.7, 13.3, 9600 },
         { _T("W24X250"), 73.5, 26.3, 13.2, 8490 },
         { _T("W24X229"), 67.2, 26.0, 13.1, 7650 },
         { _T("W24X207"), 60.7, 25.7, 13.0, 6820 },
         { _T("W24X192"), 56.5, 25.5, 13.0, 6260 },
         { _T("W24X176"), 51.7, 25.2, 12.9, 5680 },
         { _T("W24X162"), 47.8, 25.0, 13.0, 5170 },
         { _T("W24X146"), 43.0, 24.7, 12.9, 4580 },
         { _T("W24X131"), 38.6, 24.5, 12.9, 4020 },
         { _T("W24X117"), 34.4, 24.3, 12.8, 3540 },
         { _T("W24X104"), 30.7, 24.1, 12.8, 3100 },
         { _T("W24X103"), 30.3, 24.5, 9.00, 3000 },
         { _T("W24X94"), 27.7, 24.3, 9.07, 2700 },
         { _T("W24X84"), 24.7, 24.1, 9.02, 2370 },
         { _T("W24X76"), 22.4, 23.9, 8.99, 2100 },
         { _T("W24X68"), 20.1, 23.7, 8.97, 1830 },
         { _T("W24X62"), 18.2, 23.7, 7.04, 1550 },
         { _T("W24X55"), 16.2, 23.6, 7.01, 1350 },
         { _T("W21X201"), 59.3, 23.0, 12.6, 5310 },
         { _T("W21X182"), 53.6, 22.7, 12.5, 4730 },
         { _T("W21X166"), 48.8, 22.5, 12.4, 4280 },
         { _T("W21X147"), 43.2, 22.1, 12.5, 3630 },
         { _T("W21X132"), 38.8, 21.8, 12.4, 3220 },
         { _T("W21X122"), 35.9, 21.7, 12.4, 2960 },
         { _T("W21X111"), 32.6, 21.5, 12.3, 2670 },
         { _T("W21X101"), 29.8, 21.4, 12.3, 2420 },
         { _T("W21X93"), 27.3, 21.6, 8.42, 2070 },
         { _T("W21X83"), 24.4, 21.4, 8.36, 1830 },
         { _T("W21X73"), 21.5, 21.2, 8.30, 1600 },
         { _T("W21X68"), 20.0, 21.1, 8.27, 1480 },
         { _T("W21X62"), 18.3, 21.0, 8.24, 1330 },
         { _T("W21X55"), 16.2, 20.8, 8.22, 1140 },
         { _T("W21X48"), 14.1, 20.6, 8.14, 959 },
         { _T("W21X57"), 16.7, 21.1, 6.56, 1170 },
         { _T("W21X50"), 14.7, 20.8, 6.53, 984 },
         { _T("W21X44"), 13.0, 20.7, 6.50, 843 },
         { _T("W18X311"), 91.6, 22.3, 12.0, 6970 },
         { _T("W18X283"), 83.3, 21.9, 11.9, 6170 },
         { _T("W18X258"), 76.0, 21.5, 11.8, 5510 },
         { _T("W18X234"), 68.6, 21.1, 11.7, 4900 },
         { _T("W18X211"), 62.3, 20.7, 11.6, 4330 },
         { _T("W18X192"), 56.2, 20.4, 11.5, 3870 },
         { _T("W18X175"), 51.4, 20.0, 11.4, 3450 },
         { _T("W18X158"), 46.3, 19.7, 11.3, 3060 },
         { _T("W18X143"), 42.0, 19.5, 11.2, 2750 },
         { _T("W18X130"), 38.3, 19.3, 11.2, 2460 },
         { _T("W18X119"), 35.1, 19.0, 11.3, 2190 },
         { _T("W18X106"), 31.1, 18.7, 11.2, 1910 },
         { _T("W18X97"), 28.5, 18.6, 11.1, 1750 },
         { _T("W18X86"), 25.3, 18.4, 11.1, 1530 },
         { _T("W18X76"), 22.3, 18.2, 11.0, 1330 },
         { _T("W18X71"), 20.9, 18.5, 7.64, 1170 },
         { _T("W18X65"), 19.1, 18.4, 7.59, 1070 },
         { _T("W18X60"), 17.6, 18.2, 7.56, 984 },
         { _T("W18X55"), 16.2, 18.1, 7.53, 890 },
         { _T("W18X50"), 14.7, 18.0, 7.50, 800 },
         { _T("W18X46"), 13.5, 18.1, 6.06, 712 },
         { _T("W18X40"), 11.8, 17.9, 6.02, 612 },
         { _T("W18X35"), 10.3, 17.7, 6.00, 510 },
         { _T("W16X100"), 29.4, 17.0, 10.4, 1490 },
         { _T("W16X89"), 26.2, 16.8, 10.4, 1300 },
         { _T("W16X77"), 22.6, 16.5, 10.3, 1110 },
         { _T("W16X67"), 19.6, 16.3, 10.2, 954 },
         { _T("W16X57"), 16.8, 16.4, 7.12, 758 },
         { _T("W16X50"), 14.7, 16.3, 7.07, 659 },
         { _T("W16X45"), 13.3, 16.1, 7.04, 586 },
         { _T("W16X40"), 11.8, 16.0, 7.00, 518 },
         { _T("W16X36"), 10.6, 15.9, 6.99, 448 },
         { _T("W16X31"), 9.13, 15.9, 5.53, 375 },
         { _T("W16X26"), 7.68, 15.7, 5.50, 301 },
         { _T("W14X730"), 215, 22.4, 17.9, 14300 },
         { _T("W14X665"), 196, 21.6, 17.7, 12400 },
         { _T("W14X605"), 178, 20.9, 17.4, 10800 },
         { _T("W14X550"), 162, 20.2, 17.2, 9430 },
         { _T("W14X500"), 147, 19.6, 17.0, 8210 },
         { _T("W14X455"), 134, 19.0, 16.8, 7190 },
         { _T("W14X426"), 125, 18.7, 16.7, 6600 },
         { _T("W14X398"), 117, 18.3, 16.6, 6000 },
         { _T("W14X370"), 109, 17.9, 16.5, 5440 },
         { _T("W14X342"), 101, 17.5, 16.4, 4900 },
         { _T("W14X311"), 91.4, 17.1, 16.2, 4330 },
         { _T("W14X283"), 83.3, 16.7, 16.1, 3840 },
         { _T("W14X257"), 75.6, 16.4, 16.0, 3400 },
         { _T("W14X233"), 68.5, 16.0, 15.9, 3010 },
         { _T("W14X211"), 62.0, 15.7, 15.8, 2660 },
         { _T("W14X193"), 56.8, 15.5, 15.7, 2400 },
         { _T("W14X176"), 51.8, 15.2, 15.7, 2140 },
         { _T("W14X159"), 46.7, 15.0, 15.6, 1900 },
         { _T("W14X145"), 42.7, 14.8, 15.5, 1710 },
         { _T("W14X132"), 38.8, 14.7, 14.7, 1530 },
         { _T("W14X120"), 35.3, 14.5, 14.7, 1380 },
         { _T("W14X109"), 32.0, 14.3, 14.6, 1240 },
         { _T("W14X99"), 29.1, 14.2, 14.6, 1110 },
         { _T("W14X90"), 26.5, 14.0, 14.5, 999 },
         { _T("W14X82"), 24.0, 14.3, 10.1, 881 },
         { _T("W14X74"), 21.8, 14.2, 10.1, 795 },
         { _T("W14X68"), 20.0, 14.0, 10.0, 722 },
         { _T("W14X61"), 17.9, 13.9, 10.0, 640 },
         { _T("W14X53"), 15.6, 13.9, 8.06, 541 },
         { _T("W14X48"), 14.1, 13.8, 8.03, 484 },
         { _T("W14X43"), 12.6, 13.7, 8.00, 428 },
         { _T("W14X38"), 11.2, 14.1, 6.77, 385 },
         { _T("W14X34"), 10.0, 14.0, 6.75, 340 },
         { _T("W14X30"), 8.85, 13.8, 6.73, 291 },
         { _T("W14X26"), 7.69, 13.9, 5.03, 245 },
         { _T("W14X22"), 6.49, 13.7, 5.00, 199 },
         { _T("W12X336"), 98.9, 16.8, 13.4, 4060 },
         { _T("W12X305"), 89.5, 16.3, 13.2, 3550 },
         { _T("W12X279"), 81.9, 15.9, 13.1, 3110 },
         { _T("W12X252"), 74.1, 15.4, 13.0, 2720 },
         { _T("W12X230"), 67.7, 15.1, 12.9, 2420 },
         { _T("W12X210"), 61.8, 14.7, 12.8, 2140 },
         { _T("W12X190"), 56.0, 14.4, 12.7, 1890 },
         { _T("W12X170"), 50.0, 14.0, 12.6, 1650 },
         { _T("W12X152"), 44.7, 13.7, 12.5, 1430 },
         { _T("W12X136"), 39.9, 13.4, 12.4, 1240 },
         { _T("W12X120"), 35.2, 13.1, 12.3, 1070 },
         { _T("W12X106"), 31.2, 12.9, 12.2, 933 },
         { _T("W12X96"), 28.2, 12.7, 12.2, 833 },
         { _T("W12X87"), 25.6, 12.5, 12.1, 740 },
         { _T("W12X79"), 23.2, 12.4, 12.1, 662 },
         { _T("W12X72"), 21.1, 12.3, 12.0, 597 },
         { _T("W12X65"), 19.1, 12.1, 12.0, 533 },
         { _T("W12X58"), 17.0, 12.2, 10.0, 475 },
         { _T("W12X53"), 15.6, 12.1, 10.0, 425 },
         { _T("W12X50"), 14.6, 12.2, 8.08, 391 },
         { _T("W12X45"), 13.1, 12.1, 8.05, 348 },
         { _T("W12X40"), 11.7, 11.9, 8.01, 307 },
         { _T("W12X35"), 10.3, 12.5, 6.56, 285 },
         { _T("W12X30"), 8.79, 12.3, 6.52, 238 },
         { _T("W12X26"), 7.65, 12.2, 6.49, 204 },
         { _T("W12X22"), 6.48, 12.3, 4.03, 156 },
         { _T("W12X19"), 5.57, 12.2, 4.01, 130 },
         { _T("W12X16"), 4.71, 12.0, 3.99, 103 },
         { _T("W12X14"), 4.16, 11.9, 3.97, 88.6 },
         { _T("W10X112"), 32.9, 11.4, 10.4, 716 },
         { _T("W10X100"), 29.3, 11.1, 10.3, 623 },
         { _T("W10X88"), 26.0, 10.8, 10.3, 534 },
         { _T("W10X77"), 22.7, 10.6, 10.2, 455 },
         { _T("W10X68"), 19.9, 10.4, 10.1, 394 },
         { _T("W10X60"), 17.7, 10.2, 10.1, 341 },
         { _T("W10X54"), 15.8, 10.1, 10.0, 303 },
         { _T("W10X49"), 14.4, 10.0, 10.0, 272 },
         { _T("W10X45"), 13.3, 10.1, 8.02, 248 },
         { _T("W10X39"), 11.5, 9.92, 7.99, 209 },
         { _T("W10X33"), 9.71, 9.73, 7.96, 171 },
         { _T("W10X30"), 8.84, 10.5, 5.81, 170 },
         { _T("W10X26"), 7.61, 10.3, 5.77, 144 },
         { _T("W10X22"), 6.49, 10.2, 5.75, 118 },
         { _T("W10X19"), 5.62, 10.2, 4.02, 96.3 },
         { _T("W10X17"), 4.99, 10.1, 4.01, 81.9 },
         { _T("W10X15"), 4.41, 9.99, 4.00, 68.9 },
         { _T("W10X12"), 3.54, 9.87, 3.96, 53.8 },
         { _T("W8X67"), 19.7, 9.00, 8.28, 272 },
         { _T("W8X58"), 17.1, 8.75, 8.22, 228 },
         { _T("W8X48"), 14.1, 8.50, 8.11, 184 },
         { _T("W8X40"), 11.7, 8.25, 8.07, 146 },
         { _T("W8X35"), 10.3, 8.12, 8.02, 127 },
         { _T("W8X31"), 9.13, 8.00, 8.00, 110 },
         { _T("W8X28"), 8.25, 8.06, 6.54, 98.0 },
         { _T("W8X24"), 7.08, 7.93, 6.50, 82.7 },
         { _T("W8X21"), 6.16, 8.28, 5.27, 75.3 },
         { _T("W8X18"), 5.26, 8.14, 5.25, 61.9 },
         { _T("W8X15"), 4.44, 8.11, 4.02, 48.0 },
         { _T("W8X13"), 3.84, 7.99, 4.00, 39.6 },
         { _T("W8X10"), 2.96, 7.89, 3.94, 30.8 },
         { _T("W6X25"), 7.34, 6.38, 6.08, 53.4 },
         { _T("W6X20"), 5.87, 6.20, 6.02, 41.4 },
         { _T("W6X15"), 4.43, 5.99, 5.99, 29.1 },
         { _T("W6X16"), 4.74, 6.28, 4.03, 32.1 },
         { _T("W6X12"), 3.55, 6.03, 4.00, 22.1 },
         { _T("W6X9"), 2.68, 5.90, 3.94, 16.4 },
         { _T("W6X8.5"), 2.52, 5.83, 3.94, 14.9 },
         { _T("W5X19"), 5.56, 5.15, 5.03, 26.3 },
         { _T("W5X16"), 4.71, 5.01, 5.00, 21.4 },
         { _T("W4X13"), 3.83, 4.16, 4.06, 11.3 },
         //{ _T("M12.5X12.4"), 3.63, 12.5, 3.75, 89.3 },
         //{ _T("M12.5X11.6"), 3.40, 12.5, 3.50, 80.3 },
         //{ _T("M12X11.8"), 3.47, 12.0, 3.07, 72.2 },
         //{ _T("M12X10.8"), 3.18, 12.0, 3.07, 66.7 },
         //{ _T("M12X10"), 2.95, 12.0, 3.25, 61.7 },
         //{ _T("M10X9"), 2.65, 10.0, 2.69, 39.0 },
         //{ _T("M10X8"), 2.37, 9.95, 2.69, 34.6 },
         //{ _T("M10X7.5"), 2.22, 9.99, 2.69, 33.0 },
         //{ _T("M8X6.5"), 1.92, 8.00, 2.28, 18.5 },
         //{ _T("M8X6.2"), 1.82, 8.00, 2.28, 17.6 },
         //{ _T("M6X4.4"), 1.29, 6.00, 1.84, 7.23 },
         //{ _T("M6X3.7"), 1.09, 5.92, 2.00, 5.96 },
         //{ _T("M5X18.9"), 5.56, 5.00, 5.00, 24.2 },
         //{ _T("M4X6"), 1.75, 3.80, 3.80, 4.72 },
         //{ _T("M4X4.08"), 1.27, 4.00, 2.25, 3.53 },
         //{ _T("M4X3.45"), 1.01, 4.00, 2.25, 2.86 },
         //{ _T("M4X3.2"), 1.01, 4.00, 2.25, 2.86 },
         //{ _T("M3X2.9"), 0.914, 3.00, 2.25, 1.50 },
         //{ _T("HP18X204"), 60.2, 18.3, 18.1, 3480 },
         //{ _T("HP18X181"), 53.2, 18.0, 18.0, 3020 },
         //{ _T("HP18X157"), 46.2, 17.7, 17.9, 2570 },
         //{ _T("HP18X135"), 39.9, 17.5, 17.8, 2200 },
         //{ _T("HP16X183"), 54.1, 16.5, 16.3, 2510 },
         //{ _T("HP16X162"), 47.7, 16.3, 16.1, 2190 },
         //{ _T("HP16X141"), 41.7, 16.0, 16.0, 1870 },
         //{ _T("HP16X121"), 35.8, 15.8, 15.9, 1590 },
         //{ _T("HP16X101"), 29.9, 15.5, 15.8, 1300 },
         //{ _T("HP16X88"), 25.8, 15.3, 15.7, 1110 },
         //{ _T("HP14X117"), 34.4, 14.2, 14.9, 1220 },
         //{ _T("HP14X102"), 30.1, 14.0, 14.8, 1050 },
         //{ _T("HP14X89"), 26.1, 13.8, 14.7, 904 },
         //{ _T("HP14X73"), 21.4, 13.6, 14.6, 729 },
         //{ _T("HP12X84"), 24.6, 12.3, 12.3, 650 },
         //{ _T("HP12X74"), 21.8, 12.1, 12.2, 569 },
         //{ _T("HP12X63"), 18.4, 11.9, 12.1, 472 },
         //{ _T("HP12X53"), 15.5, 11.8, 12.0, 393 },
         //{ _T("HP10X57"), 16.7, 9.99, 10.2, 294 },
         //{ _T("HP10X42"), 12.4, 9.70, 10.1, 210 },
         //{ _T("HP8X36"), 10.6, 8.02, 8.16, 119 },
      };

      std::vector<RolledSection> result;
      result.reserve(std::size(rows));
      for (const auto& row : rows)
      {
         result.push_back({ row.Name,
            WBFL::Units::ConvertToSysUnits(row.A, Measure::Inch2),
            WBFL::Units::ConvertToSysUnits(row.D, Measure::Inch),
            WBFL::Units::ConvertToSysUnits(row.bf, Measure::Inch),
            WBFL::Units::ConvertToSysUnits(row.I, Measure::Inch4) });
      }
      return result;
   }();
   return sections;
}

const RolledSection* FindRolledSection(const std::_tstring& name)
{
   const auto& sections = GetRolledSections();
   const auto found = std::find_if(sections.begin(), sections.end(), [&](const auto& section) { return section.Name == name; });
   return found == sections.end() ? nullptr : &*found;
}

CompositeGirder::CompositeGirder()
{
   Type = BeamType::BuiltUp;
   Area = 0;
   I = 0;
   D = WBFL::Units::ConvertToSysUnits(122, Measure::Inch);
   tWeb = WBFL::Units::ConvertToSysUnits(0.438, Measure::Inch);
   wTopFlange = WBFL::Units::ConvertToSysUnits(22, Measure::Inch);
   tTopFlange = WBFL::Units::ConvertToSysUnits(1.25, Measure::Inch);
   wBotFlange = WBFL::Units::ConvertToSysUnits(22, Measure::Inch);
   tBotFlange = WBFL::Units::ConvertToSysUnits(2.25, Measure::Inch);
   wSlab = WBFL::Units::ConvertToSysUnits(84, Measure::Inch);
   tSlab = WBFL::Units::ConvertToSysUnits(7, Measure::Inch);
   G = WBFL::Units::ConvertToSysUnits(0.5, Measure::Inch);
   N = { 8, 16, 24 };
}

void CompositeGirder::SetRolledSection(const RolledSection& section)
{
   RolledSectionName = section.Name;
   Area = section.Area;
   D = section.D;
   wTopFlange = section.wFlange;
   I = section.I;
}

void CompositeGirder::ClearUnusedValues()
{
   if (Type != BeamType::Rolled)
      RolledSectionName.clear();

   for (std::size_t c = 0; c < GirCompGrid::Columns.size(); c++)
   {
      const auto& column = GirCompGrid::Columns[c];
      // D has two columns, one for each meaning
      if (column.pGetValue && GirCompGrid::GetUse(Type, c) == GirCompGrid::Use::Hidden && column.pGetValue(*this) != &D)
         *column.pGetValue(*this) = 0;
   }
}

std::optional<std::_tstring> CompositeGirder::FindError() const
{
   if (Type == BeamType::Rolled && FindRolledSection(RolledSectionName) == nullptr)
      return _T("Choose a shape for the rolled section.");

   CompositeGirder girder(*this); // the columns give access to change a value
   for (std::size_t c = 0; c < GirCompGrid::Columns.size(); c++)
   {
      const auto& column = GirCompGrid::Columns[c];
      if (column.pGetValue == nullptr || GirCompGrid::GetUse(Type, c) == GirCompGrid::Use::Hidden)
         continue;

      const Float64 value = *column.pGetValue(girder);
      if (!(0 <= value && value <= MaxValue) || (value == 0 && !column.bCanBeZero)) // the first is true for NaN
         return GirCompGrid::GetFullName(c) + (column.bCanBeZero ? _T(" must be zero or more, and not too large.") : _T(" must be greater than zero, and not too large."));
   }
   return std::nullopt;
}

Float64 CompositeGirder::GetGirderDepth() const
{
   return Type == BeamType::BuiltUp ? tTopFlange + D + tBotFlange : D;
}

static WBFL::Geometry::PlateGirder CreatePlateGirder(const CompositeGirder& girder)
{
   WBFL::Geometry::PlateGirder plateGirder;
   plateGirder.SetTopFlangeWidth(girder.wTopFlange);
   plateGirder.SetTopFlangeThickness(girder.tTopFlange);
   plateGirder.SetBottomFlangeWidth(girder.wBotFlange);
   plateGirder.SetBottomFlangeThickness(girder.tBotFlange);
   plateGirder.SetWebHeight(girder.D);
   plateGirder.SetWebWidth(girder.tWeb);
   return plateGirder;
}

GirderProperties CompositeGirder::ComputeGirderProperties() const
{
   PRECONDITION(Type == BeamType::BuiltUp);
   PRECONDITION(!FindError().has_value());

   const auto plateGirder = CreatePlateGirder(*this);
   const auto shape = plateGirder.GetProperties();

   GirderProperties properties;
   properties.Area = shape.GetArea();
   properties.I = shape.GetIxx();
   properties.Yt = shape.GetYtop();
   properties.Yb = shape.GetYbottom();
   properties.St = IsZero(properties.Yt) ? 0 : properties.I / properties.Yt;
   properties.Sb = IsZero(properties.Yb) ? 0 : properties.I / properties.Yb;
   properties.QTopFlange = plateGirder.GetQTopFlange();
   properties.QBottomFlange = plateGirder.GetQBottomFlange();
   return properties;
}

std::optional<CompositeGirderProperties> CompositeGirder::ComputeCompositeProperties(std::size_t modularRatio) const
{
   PRECONDITION(modularRatio < N.size());
   PRECONDITION(!FindError().has_value());

   WBFL::Geometry::CompositeBeam compositeBeam;
   compositeBeam.SetHaunchDepth(G);
   compositeBeam.SetGrossSlabDepth(tSlab);
   compositeBeam.SetTributarySlabWidth(wSlab);
   compositeBeam.SetEffectiveSlabWidth(wSlab);
   compositeBeam.SetBeamE(N[modularRatio]);
   compositeBeam.SetSlabE(1.0);
   compositeBeam.SetHaunchWidth(wTopFlange);

   if (Type == BeamType::BuiltUp)
   {
      compositeBeam.SetBeam(CreatePlateGirder(*this));
   }
   else
   {
      WBFL::Geometry::GenericShape shape;
      shape.SetArea(Area);
      shape.SetIxx(I);

      auto centroid = shape.GetCentroid();
      centroid->Move(0, D / 2);
      shape.SetCentroid(centroid);

      shape.SetYtop(D / 2);
      shape.SetYbottom(D / 2);
      shape.SetXleft(wTopFlange / 2);
      shape.SetXright(wTopFlange / 2);
      compositeBeam.SetBeam(shape);
   }

   // Transform the section to the modulus of the steel girder. The first moments of area below are for the steel too.
   const auto shape = compositeBeam.GetElasticProperties().TransformProperties(N[modularRatio]);

   CompositeGirderProperties properties;
   properties.Yb = shape.GetYbottom();
   if (GetGirderDepth() < properties.Yb)
      return std::nullopt;

   properties.Yslab = shape.GetYtop();
   properties.Yt = properties.Yslab - (tSlab + G); // from the top of the girder, not of the slab

   const auto transform = [&](Float64 I)
   {
      CompositeGirderProperties::Transformed transformed;
      transformed.I = I;
      transformed.St = IsZero(properties.Yt) ? 0 : I / properties.Yt;
      transformed.Sb = IsZero(properties.Yb) ? 0 : I / properties.Yb;
      return transformed;
   };
   properties.Steel = transform(shape.GetIxx());
   properties.Concrete = transform(N[modularRatio] * shape.GetIxx()); // N = Egirder/Eslab
   properties.SSlab = IsZero(properties.Yslab) ? 0 : properties.Concrete.I / properties.Yslab;

   properties.QSlab = compositeBeam.GetQslab();
   if (Type == BeamType::BuiltUp)
   {
      properties.QBottomFlange = compositeBeam.GetQ(tBotFlange);
      properties.QSlabAndTopFlange = compositeBeam.GetQ(tBotFlange + D);
   }
   return properties;
}

namespace GirCompGrid
{
   namespace
   {
      constexpr auto H = Use::Hidden;
      constexpr auto S = Use::Shown;
      constexpr auto E = Use::Entered;

      const std::array<LPCTSTR, 3> TypeNames{ _T("Rolled"), _T("General"), _T("Built-up") };

      // One of a list, by position or by name
      template <class NameAt>
      std::optional<std::size_t> FindChoice(LPCTSTR text, std::size_t count, NameAt nameAt)
      {
         long position;
         if (Tokenizer::ParseLong(text, &position))
            return 0 <= position && static_cast<std::size_t>(position) < count ? std::optional<std::size_t>(position) : std::nullopt;

         for (std::size_t i = 0; i < count; i++)
         {
            if (_tcsicmp(text, nameAt(i)) == 0)
               return i;
         }
         return std::nullopt;
      }

      LPCTSTR GetShapeName(std::size_t i) { return GetRolledSections()[i].Name.c_str(); }
      LPCTSTR GetTypeName(std::size_t i) { return TypeNames[i]; }

      template <class Function>
      auto WithUnit(Unit unit, const WBFL::Units::IndirectMeasure& units, Function function)
      {
         switch (unit)
         {
         case Unit::Area: return function(units.Area.UnitOfMeasure);
         case Unit::MomentOfInertia: return function(units.MomentOfInertia.UnitOfMeasure);
         default: return function(units.ComponentDim.UnitOfMeasure);
         }
      }
   }

   // in the order of the grid's columns                                                      Rolled, General, Built-up
   const std::array<Column, 17> Columns
   {
      Column{ _T("Type"), _T("Type"), Unit::None, true, { E, E, E }, nullptr },
      Column{ _T("Shape"), _T("Shape"), Unit::None, true, { E, H, H }, nullptr },
      Column{ _T("General/Rolled"), _T("Ax"), Unit::Area, false, { S, E, H }, [](CompositeGirder& g) { return &g.Area; } },
      Column{ _T(""), _T("D"), Unit::ComponentDim, false, { S, E, H }, [](CompositeGirder& g) { return &g.D; } },
      Column{ _T(""), _T("Ix"), Unit::MomentOfInertia, false, { S, E, H }, [](CompositeGirder& g) { return &g.I; } },
      Column{ _T("Web"), _T("D"), Unit::ComponentDim, false, { H, H, E }, [](CompositeGirder& g) { return &g.D; } },
      Column{ _T(""), _T("t web"), Unit::ComponentDim, false, { H, H, E }, [](CompositeGirder& g) { return &g.tWeb; } },
      Column{ _T("Top Flange"), _T("width"), Unit::ComponentDim, true, { S, E, E }, [](CompositeGirder& g) { return &g.wTopFlange; } },
      Column{ _T(""), _T("thick"), Unit::ComponentDim, true, { H, H, E }, [](CompositeGirder& g) { return &g.tTopFlange; } },
      Column{ _T("Bottom Flange"), _T("width"), Unit::ComponentDim, true, { H, H, E }, [](CompositeGirder& g) { return &g.wBotFlange; } },
      Column{ _T(""), _T("thick"), Unit::ComponentDim, true, { H, H, E }, [](CompositeGirder& g) { return &g.tBotFlange; } },
      Column{ _T("Slab"), _T("width"), Unit::ComponentDim, true, { E, E, E }, [](CompositeGirder& g) { return &g.wSlab; } },
      Column{ _T(""), _T("thick"), Unit::ComponentDim, true, { E, E, E }, [](CompositeGirder& g) { return &g.tSlab; } },
      Column{ _T(""), _T("G"), Unit::ComponentDim, true, { E, E, E }, [](CompositeGirder& g) { return &g.G; } },
      Column{ _T("Modular Ratio"), _T("N1"), Unit::None, false, { E, E, E }, [](CompositeGirder& g) { return &g.N[0]; } },
      Column{ _T(""), _T("N2"), Unit::None, false, { E, E, E }, [](CompositeGirder& g) { return &g.N[1]; } },
      Column{ _T(""), _T("N3"), Unit::None, false, { E, E, E }, [](CompositeGirder& g) { return &g.N[2]; } },
   };

   Use GetUse(BeamType type, std::size_t column)
   {
      return Columns.at(column).Uses.at(static_cast<std::size_t>(type));
   }

   std::_tstring GetFullName(std::size_t column)
   {
      std::size_t first = column;
      while (*Columns.at(first).Group == _T('\0')) first--;
      return std::_tstring(Columns[first].Group) + _T(" ") + Columns[column].Name;
   }

   std::_tstring GetHeading(std::size_t column, const WBFL::Units::IndirectMeasure& units)
   {
      const auto& col = Columns.at(column);
      std::_tstring heading(col.Name);
      if (col.Units != Unit::None)
         heading += _T(" (") + WithUnit(col.Units, units, [](const auto& unit) { return unit.UnitTag(); }) + _T(")");
      return heading;
   }

   std::_tstring GetChoices(std::size_t column)
   {
      std::_tstring choices;
      auto add = [&](LPCTSTR name) { choices += (choices.empty() ? _T("") : _T("\n")) + std::_tstring(name); };
      if (column == TypeColumn)
         for (auto name : TypeNames) add(name);
      else if (column == ShapeColumn)
         for (const auto& section : GetRolledSections()) add(section.Name.c_str());
      return choices;
   }

   std::_tstring GetText(const CompositeGirder& girder, std::size_t column, const WBFL::Units::IndirectMeasure& units)
   {
      const auto& col = Columns.at(column);
      if (column == TypeColumn)
         return std::to_tstring(static_cast<int>(girder.Type));

      if (column == ShapeColumn)
      {
         const auto* pSection = FindRolledSection(girder.RolledSectionName);
         return std::to_tstring(pSection ? pSection - GetRolledSections().data() : 0); // the first shape in the list if there is none yet
      }

      if (GetUse(girder.Type, column) == Use::Hidden)
         return std::_tstring();

      CompositeGirder copy(girder); // the column gives access to change the value
      Float64 value = *col.pGetValue(copy);
      if (col.Units != Unit::None)
         value = WithUnit(col.Units, units, [&](const auto& unit) { return WBFL::Units::ConvertFromSysUnits(value, unit); });

      // 13 digits, so the value doesn't change when it is read back
      TCHAR text[64];
      _stprintf_s(text, _T("%.13g"), value);
      return text;
   }

   bool SetText(CompositeGirder& girder, std::size_t column, LPCTSTR text, const WBFL::Units::IndirectMeasure& units, std::_tstring* pError)
   {
      PRECONDITION_NOT_NULL(text);
      PRECONDITION_NOT_NULL(pError);
      const auto& col = Columns.at(column);

      if (column == TypeColumn)
      {
         const auto type = FindChoice(text, TypeNames.size(), GetTypeName);
         if (!type)
         {
            *pError = _T("Type must be Rolled, General or Built-up");
            return false;
         }
         girder.Type = static_cast<BeamType>(*type);
         return true;
      }

      if (column == ShapeColumn)
      {
         const auto shape = FindChoice(text, GetRolledSections().size(), GetShapeName);
         if (!shape)
         {
            *pError = _T("Shape must be one of the shapes in the list");
            return false;
         }
         girder.SetRolledSection(GetRolledSections()[*shape]);
         return true;
      }

      Float64 value;
      if (!Tokenizer::ParseDouble(text, &value) || !(0 <= value) || (value == 0 && !col.bCanBeZero))
      {
         *pError = GetFullName(column) + (col.bCanBeZero ? _T(" must be a number that is zero or more") : _T(" must be a number greater than zero"));
         return false;
      }
      if (col.Units != Unit::None)
         value = WithUnit(col.Units, units, [&](const auto& unit) { return WBFL::Units::ConvertToSysUnits(value, unit); });
      if (!(value <= CompositeGirder::MaxValue))
      {
         *pError = GetFullName(column) + _T(" is too large");
         return false;
      }
      *col.pGetValue(girder) = value;
      return true;
   }
}

namespace
{
   const TCHAR* const UnitName = _T("GirComp");
   constexpr Float64 CurrentVersion = 1.0;
   constexpr IndexType MaxGirders = 10000; // far more than a person enters; a damaged file can say anything

   const std::array<LPCTSTR, 3> TypeNamesInFile{ _T("Rolled"), _T("General"), _T("BuiltUp") }; // in the order of BeamType
   const std::array<LPCTSTR, CompositeGirder::ModularRatioCount> ModularRatioNames{ _T("N1"), _T("N2"), _T("N3") };

   void BeginUnit(IStructuredLoad* pLoad, LPCTSTR name)
   {
      if (BeginRequiredUnit(pLoad, name) != CurrentVersion) // there is only one version
         THROW_LOAD(BadVersion, pLoad);
   }

   void EndUnit(IStructuredLoad* pLoad)
   {
      if (!pLoad->EndUnit())
         THROW_LOAD(InvalidFileFormat, pLoad);
   }
}

void CGirCompModel::Save(IStructuredSave* pSave, WBFL::EAF::UnitMode unitMode) const
{
   PRECONDITION_NOT_NULL(pSave);
   pSave->BeginUnit(UnitName, CurrentVersion);
   pSave->Property(_T("Units"), static_cast<Int32>(unitMode));
   pSave->Property(_T("ProblemCount"), static_cast<Uint64>(Girders.size()));
   pSave->BeginUnit(_T("Problems"), CurrentVersion);
   for (const auto& girder : Girders)
   {
      pSave->BeginUnit(_T("Dimensions"), CurrentVersion);
      pSave->Property(_T("ProblemType"), TypeNamesInFile.at(static_cast<std::size_t>(girder.Type)));
      pSave->Property(_T("RolledSectionName"), girder.RolledSectionName.c_str());
      pSave->Property(_T("Area"), girder.Area);
      pSave->Property(_T("MomentOfInertia"), girder.I);
      pSave->Property(_T("D"), girder.D);
      pSave->Property(_T("tWeb"), girder.tWeb);
      pSave->Property(_T("wTopFlange"), girder.wTopFlange);
      pSave->Property(_T("tTopFlange"), girder.tTopFlange);
      pSave->Property(_T("wBotFlange"), girder.wBotFlange);
      pSave->Property(_T("tBotFlange"), girder.tBotFlange);
      pSave->Property(_T("G"), girder.G);
      pSave->Property(_T("tSlab"), girder.tSlab);
      pSave->Property(_T("wSlab"), girder.wSlab);
      for (std::size_t i = 0; i < girder.N.size(); i++)
         pSave->Property(ModularRatioNames[i], girder.N[i]);
      pSave->EndUnit(); // Dimensions
   }
   pSave->EndUnit(); // Problems
   pSave->EndUnit(); // GirComp
}

WBFL::EAF::UnitMode CGirCompModel::Load(IStructuredLoad* pLoad)
{
   PRECONDITION_NOT_NULL(pLoad);

   BeginUnit(pLoad, UnitName);
   auto unitMode = ReadEnum(pLoad, _T("Units"), { WBFL::EAF::UnitMode::SI, WBFL::EAF::UnitMode::US });
   auto nGirders = ReadCount(pLoad, _T("ProblemCount"), MaxGirders);

   std::vector<CompositeGirder> girders;
   BeginUnit(pLoad, _T("Problems"));
   for (IndexType i = 0; i < nGirders; i++)
   {
      CompositeGirder girder;
      BeginUnit(pLoad, _T("Dimensions"));

      auto type = Read<std::_tstring>(pLoad, _T("ProblemType"));
      const auto found = std::find(TypeNamesInFile.begin(), TypeNamesInFile.end(), type);
      if (found == TypeNamesInFile.end())
         ThrowLoadError(XStructuredLoad::Reason::BadValue, pLoad, _T("ProblemType"), &type, _T("Rolled, General or BuiltUp"), std::source_location::current());
      girder.Type = static_cast<BeamType>(found - TypeNamesInFile.begin());

      auto name = Read<std::_tstring>(pLoad, _T("RolledSectionName"));
      const auto* pSection = FindRolledSection(name);
      if (girder.Type == BeamType::Rolled && pSection == nullptr)
         ThrowLoadError(XStructuredLoad::Reason::BadValue, pLoad, _T("RolledSectionName"), &name, _T("a rolled section that the program knows"), std::source_location::current());

      girder.Area = Read<Float64>(pLoad, _T("Area"));
      girder.I = Read<Float64>(pLoad, _T("MomentOfInertia"));
      girder.D = Read<Float64>(pLoad, _T("D"));
      girder.tWeb = Read<Float64>(pLoad, _T("tWeb"));
      girder.wTopFlange = Read<Float64>(pLoad, _T("wTopFlange"));
      girder.tTopFlange = Read<Float64>(pLoad, _T("tTopFlange"));
      girder.wBotFlange = Read<Float64>(pLoad, _T("wBotFlange"));
      girder.tBotFlange = Read<Float64>(pLoad, _T("tBotFlange"));
      girder.G = Read<Float64>(pLoad, _T("G"));
      girder.tSlab = Read<Float64>(pLoad, _T("tSlab"));
      girder.wSlab = Read<Float64>(pLoad, _T("wSlab"));
      for (std::size_t n = 0; n < girder.N.size(); n++)
         girder.N[n] = Read<Float64>(pLoad, ModularRatioNames[n]);
      EndUnit(pLoad); // Dimensions

      // Earlier versions wrote left over numbers for the values that the type doesn't use
      if (girder.Type == BeamType::Rolled)
         girder.SetRolledSection(*pSection);
      girder.ClearUnusedValues();
      girders.push_back(girder);
   }
   EndUnit(pLoad); // Problems
   EndUnit(pLoad); // GirComp

   Girders = std::move(girders);
   return unitMode;
}
