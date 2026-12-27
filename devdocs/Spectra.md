Spectra Tool {#BEToolbox_Spectra}
============
The Spectra tool (`*.Spectra`) computes the design response spectrum for a location and a class of soil, and exports it for CSiBridge.

| Class | What it does |
|-------|--------------|
| `CSpectraModel` | The input, `ComputeSpectra`, the export and the file format. No MFC. |
| `CSeismicHazardMap` | The accelerations from the USGS hazard map. No MFC. |
| `SiteFactors` | The specifications' tables of site factors. The report shows the same tables. No MFC. |
| `CResponseSpectra` | The spectrum: accelerations, periods and the seismic design category. No MFC. |
| `CSpectraSession` | The model and the map, its files and the report, without a window. See \ref BEToolbox_Sessions. |
| `CSpectraDoc` | The document of the window. It has a session. `SetModel` changes the model and updates the report. |
| `CSpectraDialogBar` | The input panel. |
| `CSpectraChapterBuilder` | Writes the report. |

The hazard map
--------------
`us_hazard_7pc75.2014.bin` is next to the program. It has the 2014 USGS accelerations with a 7% probability of exceedance in 75 years, for every 0.05 degree. `SpectraBuilder` made it from the USGS files in `BEToolbox\USGS`. `SpectraBuilder\SpectraValues.h` has the map's limits and the format of a value.

`GetSpectralValues` divides the square around the location into two triangles, and interpolates in the plane through the triangle's corners. A location on the map's south or east edge uses the last square, not the one after it.

Site class F
------------
The specifications have no site factors for site class F. The result is always `SiteSpecific`, whatever the acceleration is.

The input panel
---------------
The report is updated while the user types a coordinate. Text that isn't a number yet, such as an empty box or a minus sign, is ignored then: the user is still typing. The Update and Export buttons tell the user if a value isn't right.

File format
-----------
The current version is 2.0. Version 1.0 didn't have the specification, and those files use the WSDOT Bridge Design Manual. The longitude is less than zero for west. A file is rejected if a value is missing or isn't one of the choices. A location that isn't on the map is accepted, so the user can correct it.
