GenComp Tool {#BEToolbox_GenComp}
===========
The GenComp tool (`*.GenComp`) computes the section properties of a basic section and a composite piece. Each is a polygon entered as points in a grid. PGSuper and PGSplice can export a girder section to it.

| Class | What it does |
|-------|--------------|
| `GenCompModel` | The points, the modular ratio, `FindError`, and the properties. No MFC. |
| `GenCompFile.h` | Reads and writes files. No MFC. |
| `CGenCompDimensionGrid` | A grid of points. It doesn't know the document. |
| `CGenCompDialogBar` | The input panel. `ReadModel` gives a model only when every value is right. |
| `CGenCompSession` | The model, its files and the report, without a window. See \ref BEToolbox_Sessions. |
| `CGenCompDoc` | The document of the window. It has a session. `SetModel` changes it and updates the report. |
| `CGenCompExporter` | Exports a girder section from PGSuper and PGSplice. |

The rules for grids are in \ref BEToolbox_BoxGdr.

File format
-----------
The format is in `BEToolboxXML\GenComp_Version_2.0.xsd`. Coordinates are lengths, and can be in any unit that the file declares. They are converted to system units when the file is read. A file is always written in system units, without a declaration.

`ReadXMLFile` in `BEToolboxXML` reads the file, brings it to the current version with a style sheet, and gives it to the generated reader. Whatever goes wrong becomes a `WBFL::System::XStructuredLoad`. The library never shows a message; the document does.

The generated reader stops at the first element in a list that it doesn't know, and doesn't say so. Compare the number of elements in the document with the number that were read, as `GenComp.cpp` does.
