Tools without windows {#BEToolbox_Sessions}
=====================
A tool is used in more than one way: in BridgeLink's windows, from the command line, and by the unit tests. Scripts and other programs can follow. They must all give the same results, the same reports and the same messages. That is only sure if they all use the same code, so everything that isn't a window is in one object, the tool's **session**.

| Part | What it does |
|------|--------------|
| Model, such as `CUltColModel` | The input, the calculation and the reasons it can't be done. It knows nothing about files on a disk, units for display, or reports. |
| Session, `CToolSession` | Has the model. Opens and saves files, checks the input, knows the display units, and has the reports. |
| `CBEToolboxDoc` | Makes a session the document of a window. Call `UseSession` in the constructor. |
| `IHeadlessTool` | Describes the tool, and creates sessions for whoever doesn't have a window |
| `RunBEToolboxCommand` | The command line, except for the start of the program. It is in BEToolbox.dll, so the unit tests can run it. |
| `BEToolboxCmd.exe` | Loads the tools and passes the command line on. `WBFL::EAF::ConsoleProgram` starts it and its log. |

Most sessions derive from `CModelSession<Model>`, which has the data in `m_Model` and creates it for a new document. The session of the example tool, `CExampleToolSession`, is the shortest one.

What a session does
-------------------
**It adds its reports in its constructor**, with `AddReport`. Give the chapter builders a reference to the session. They take the data and the units from it, never from the document or `EAFGetApp()`: on the command line there is no document, and the application isn't BridgeLink.

**It checks the input.** `Check` returns a text for each reason the results can't be computed. The reports show the same texts.

**It reads and writes files.** Override `Load` and `Save` if the file is saved as units and properties. A tool with a format of its own, such as GenComp, overrides `HasOwnFormat`, `ReadFile` and `WriteFile`. The data must stay as it was if a file isn't right.

A session never shows a message, a wait cursor or a window.

Chapter builders only report
----------------------------
A chapter builder writes what the model gives it. It converts units and formats numbers, and that is all the arithmetic it does. If a report needs a value that the model doesn't have, such as a product or a total, add it to the model and test it there. A calculation in a report can't be tested, and it will differ from the one in the window or in the export some day.

Pictures in reports
-------------------
Draw into a `CImage`, and make a picture for the report with `WBFL::Reporter::CreatePngImage`. The picture is in memory. Don't write picture files: nobody knows when they can be deleted. `CreatePngImage` returns nothing if the picture can't be made. Leave it out of the report then.

Errors
------
| What goes wrong | What is thrown | Who tells the user |
|-----------------|----------------|--------------------|
| A file doesn't exist, or can't be opened | `XToolFile` | The document in BridgeLink, `RunToolRequest` everywhere else |
| Something in a file isn't right | `XStructuredLoad` | The same |
| A file can't be written | `XStructuredSave` | The same |
| A report can't be written | `WBFL::ReportMgr::XReportFile` | The same. `WBFL::EAF::GetReportFileErrorMessage` has the text. |
| The results can't be computed | Nothing. `Check` returns the reasons. | The report, or the command `check` |
| A fault in the program | Anything else | BridgeLink's crash report, or exit code 4 and the log |

Put anything new that uses the tools without a window on `RunToolRequest`, so its messages and its log are the same as those of the command line.

A tool for the command line
---------------------------
The tool class, which has `IBEToolboxTool`, also derives from `IHeadlessTool`:

~~~~~~~~~~
class CExampleTool : public CToolImpl<...>, public IHeadlessTool
{
public:
   CString GetName() const override { return _T("ExampleTool"); }
   ToolDescription GetDescription() const override { return { L"ExampleTool", L"Analyze a simple span beam with a uniform load", L"", L".bet" }; }
   std::unique_ptr<CToolSession> CreateSession() const override { return std::make_unique<CExampleToolSession>(); }
};
~~~~~~~~~~

`BEToolboxCmd.exe` reads the same manifests as BridgeLink, so nothing else has to be registered. A tool without the interface still works in BridgeLink, and the command line says that it can only be used there. The interface has its version in its name. If it ever has to change, add a new version and keep the old one, so that extensions that are already installed don't break.

A tool doesn't need a report. Then only the command `check` works for its files.

The rules for command lines in all of our programs are in "Command Lines" in the WBFL developer documentation.

Code that runs without BridgeLink
---------------------------------
- `EAFGetApp()` and `AfxGetMainWnd()` have nothing to give. Don't use them in the model, the session, or the chapter builders.
- The path of the program isn't always BridgeLink's. Look for a file that is installed with the tool next to the tool's DLL, as `CSpectraSession` does.
- Libraries for windows, such as Coin3D, are only started for a program with windows. See `dllmain.cpp` in BEToolboxExtensions.

Testing
-------
`BEToolboxCmdUnitTests` runs every tool from the command line, checks the reports, and checks what users are told when something isn't right. When you add a tool to BEToolbox.dll, add it to the list in `CommandTests.cpp`. An extension tests its session in its own project, as `TestExampleToolSession.cpp` does.
