BEToolboxToolExample

An example of a BEToolbox tool in its own DLL (an extension). Copy it to start a new tool.
It analyzes a simple span beam with a uniform load.

How it works, and how to turn a copy into your own tool, is described in
devdocs/Adding_a_tool_to_BEToolbox.md in the BEToolbox repository.

  CLSID.h                    The tool's unique identifier
  dllmain.cpp                Tells BridgeLink which tools are in the DLL
  ExampleTool/SimpleBeam     The data, calculation and file format. No MFC, so it can be tested.
  ExampleTool/ExampleToolSession  The files, units and report, without a window. The command line uses it too.
  ExampleTool/ExampleTool*   The document, window, input panel, report and view
  ExampleToolUnitTests       The unit tests
