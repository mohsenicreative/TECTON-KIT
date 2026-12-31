# Third-party notices

This repository distributes TECTON KIT source code and documentation. No third-party SDKs, sample source trees, libraries, runtimes or compiled plug-ins are bundled. The [project license](LICENSE) applies to TECTON KIT. Each dependency retains its own terms.

| Component | Use | Terms and attribution |
| --- | --- | --- |
| Qt 6.8.3 Core, Gui and Widgets | Pattern chooser, layer editor and offscreen UI tests | Copyright The Qt Company Ltd. and other contributors. See [Qt licensing](https://doc.qt.io/qt-6.8/licensing.html), [Qt Widgets](https://doc.qt.io/qt-6.8/qtwidgets-index.html) and [third-party components](https://doc.qt.io/qt-6.8/licenses-used-in-qt.html). Qt offers commercial and open-source licensing options, including LGPLv3 for these modules. |
| Autodesk 3ds Max 2027 and its C++ SDK | Native objects, modifiers, scene access and Batch tests | Autodesk, Inc. Obtain the [SDK](https://aps.autodesk.com/developer/overview/3ds-max-api) separately and review the terms supplied with it. The optional sample test uses a locally built Autodesk sample. |
| Microsoft Visual C++ and Windows SDK | Native build, Windows resources and optional Direct3D 12 diagnostic | Microsoft Corporation. See the [Windows SDK](https://developer.microsoft.com/en-us/windows/downloads/windows-sdk/) and [Visual Studio license terms](https://visualstudio.microsoft.com/license-terms/). |

The standalone geometry libraries require a compiler and its C++ standard library. CMake, Ninja, PowerShell and the selected compiler are external development tools.

Before distributing a binary, review the terms for the specific SDK, runtime and Qt configuration you use. This document does not grant permission to redistribute vendor files or replace any required binary notices, license copies or source offers.

Autodesk and 3ds Max are trademarks of Autodesk, Inc. Qt is a trademark of The Qt Company Ltd. Microsoft, Windows and Visual Studio are trademarks of Microsoft Corporation. TECTON KIT is an independent project.
