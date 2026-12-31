PGStable Tool {#BEToolbox_PGStable}
============
The PGStable tool (`*.PGStable`) analyzes the stability of a precast girder when it is lifted, hauled, and lifted from one end while the other end is on the truck. The calculation is in `WBFL::Stability`. PGSuper and PGSplice can export a girder to a PGStable file.

| Class | What it does |
|-------|--------------|
| `CPGStableModel` | The input, `FindError`, and the analysis with the stability library. No MFC. |
| `PGStableProject` in `PGStableFile.h` | Everything in a file. The document and the exporter both use it. No MFC. |
| `CPGStableStrands`, `CPGStableLongitudinalRebarData`, the three criteria classes | Parts of the input. They read and write themselves. No MFC. |
| `PGStableGridText.h` | The columns of the grids, and the conversion between values and text. No MFC. |
| `CPGStableDoc` | Owns the model and applies the library entries. |
| `CPGStableTabView`, `CPGStableGirderView` | The tabs, and the girder's tab with a window for prismatic and one for nonprismatic girders. |
| `CPGStableReportView` | The base of the three tabs with a report. `CPGStableTruckView` adds the haul truck. |
| `CPGStableNumbers` | Shows and reads the numbers in the windows. |
| `CPGStableGrid` | The base of the five grids. |
| `CPGStableSession` | The model, its files and the reports, without a window. See \ref BEToolbox_Sessions. |
| `BuildPGStableChapter` | Makes a chapter, or says why the girder can't be analyzed. |

The edition of LRFD
-------------------
PGStable uses the latest edition of the LRFD specifications. The edition is one setting for the whole program (`WBFL::LRFD::BDSManager`), and PGSuper changes it when it opens a project. Code that calls `WBFL::LRFD` or builds a report must have a `PGStableLrfd::LatestEdition` object, or the results depend on the project that was open before.

One end seated
--------------
This case is the girder on the truck with one end lifted off. It uses the parameters for hauling on purpose:
- The input is copied from hauling every time a file is opened, and when the user presses Copy (`CPGStableModel::CopyHaulingToOneEndSeated`). `Load` does it for older files that don't have one end seated, so the command line program gives the same results. The lifted end is supported at the lift point for lifting. Values that the user entered in this tab are saved, but the next time the file is opened they are replaced.
- The project criteria for hauling at the normal crown slope are used, including the maximum tension stress. `ApplyProjectCriteria` in `PGStableProjectCriteria.h` does this for all three cases, and `ApplyHaulingTruck` and `ApplyOneEndSeatedTruck` do it for the haul trucks. The document only finds the library entry.
- The haul truck and all its values are its own, also the height of the girder bottom above the roadway. Copying brings them over from hauling.
- Hauling's choice to compute Ec is used. The check box in the One End Seated tab doesn't change the analysis.

Input that can't be analyzed
----------------------------
A file can have, and a user can type, values that can't be analyzed. The report calls `FindError` and shows its text in place of the results. The analysis has a precondition that `FindError` doesn't find anything. If you add input, think about the values that the stability library can't use, and add them to `FindError`. The unit test with random damage to a file finds most of them.

Numbers in the windows
----------------------
The windows show fewer digits than the values have. `CPGStableNumbers` and `ShownValues` remember the exact value of every text, so a value only changes when the user changes its text. Without this, opening and saving a file would round it.

The report follows the input while the user is typing. `CPGStableReportView::OnChange` reads the window without messages, and leaves the report as it is until every value is right. The user gets a message when leaving the tab or saving.

Code that fills controls must have a `CUpdating` object. Every change of a control's text sends a notification, and the girder would otherwise be analyzed for each of them with half of the new values.

Only the tab that the user sees has newer values than the document. Don't read the other tabs when saving.

The grids
---------
To add a grid, add its columns and conversions to `PGStableGridText`, and derive from `CPGStableValueGrid`. See the rules for grids in @ref BEToolbox_BoxGdr. A section has two rows, for its start and its end, and they are added and removed together.

File format
-----------
Every part of a file has its own version. The reader accepts all versions since the first. The camber multiplier is written only if it isn't 1, with a higher version of its unit, so earlier versions of the program can still open the other files.

A file has one type of girder. When it is read, the other type gets the same data.

If you change the format, raise the version of the unit, keep the code that reads the older versions, and add a test to `TestPGStable.cpp`.

One strand layout
-----------------
The strands don't move between lifting, hauling and one end seated, so there is one layout and one transfer length. `CPGStableModel::SetStrands` gives those of lifting to the other two cases, and `Load` does the same, because older files of nonprismatic girders can have other harping points for hauling. Each case has its own effective prestress. With detailed strands that includes the sections.

With detailed strands, the entered prestress already includes the transfer. The transfer length is then only the location of an analysis point. It is saved since version 4 of the `Strands` unit; before, it was always 36 inch.
