Curvel Tool {#BEToolbox_Curvel}
============
The Curvel tool (`*.Curvel`) computes the elevations, grades and crown slopes of a roadway with one vertical curve. PGSuper and PGSplice can import and export its files.

| Class | What it does |
|-------|--------------|
| `CurvelModel` | The input, `FindError` and `Compute`. No MFC. |
| `CurvelFile.h` | Reads and writes the files. No MFC. |
| `CurvelText.h` | Converts between the input and the text in the cells of the grids. No MFC. |
| `CCurvelDoc` | Owns the model. |
| `CCurvelReportWizard` | The input wizard. It works with a copy of the model, and the report specification builder gives that copy to the document when the user is finished. |
| `CCurvelLocationGrid` | A grid in the wizard. `CCurvelGrid` is its base. |
| `CCurvelSession` | The model, its files and the report, without a window. See \ref BEToolbox_Sessions. |
| `CCurvelChapterBuilder` | Writes the report. |
| `CCurvelImporter`, `CCurvelExporter` | The plug-ins for PGSuper and PGSplice. |
| `CurvelRoadwayData.h` | The conversions between `CurvelModel` and the roadway data of PGSuper (`IFace/RoadwayData.h`), used by the plug-ins. No MFC, so they have unit tests. The tests compare the elevations of an imported section with Curvel's own. |

The calculation
---------------
`Compute` uses `WBFL::COGO`: a `Profile` with a `VerticalCurve`, and a `Surface` for the crown slopes. An `Alignment` has the "L" Line's curve for one skew line at a time.

The slopes don't change before the first superelevation station and after the last one. Between them they are interpolated.

If the user doesn't correct for superelevation, the skew lines are still reported with crown slopes. They are the default values, -0.02.

Tests
-----
`BEToolbox\TestFiles` has two files with the results the program gave in 2013, and the results of the mainframe program it replaced. The unit tests have the 2013 values.

The wizard
----------
MFC fills a page from its member variables every time the page is shown. `OnWizardBack` must call `UpdateData`, or what the user typed on the page is lost.

`FindError` is checked again when the user presses Finish. Every value can be right on its own while a skew line never reaches its offset.

The grids
---------
The three grids are the same class with other columns. To change a column, change the tables in `CurvelText.cpp`. See the rules for grids in @ref BEToolbox_BoxGdr.

Stations and lengths are shown in the user's display units, and must be read with the same units.

File format
-----------
The format is in `BEToolboxXML\Curvel_Version_2.0.xsd`. A version 1 file is converted with a style sheet when it is read. The lengths in a file are in meters, unless it has a declaration of units. A file is always saved in meters without a declaration.

The superelevation is only in a file if it is used. Input that can't be computed is read, and the report says what is wrong with it.
