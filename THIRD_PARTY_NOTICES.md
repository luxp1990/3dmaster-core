# Third-party notices (draft)

本文件是 `3dmaster-core` 的第三方组件**清单草稿**，方便读者顺着链接核对上游条款。它不是法律意见、许可授予或合规结论。分发二进制文件前，请自行阅读上游许可证，并在需要时咨询专业人士。

This file is a **draft inventory** of components used by `3dmaster-core`. It is not a legal opinion, a license grant, or a compliance conclusion. Read the upstream terms before you distribute a binary, and get advice from a qualified person when you need it.

代码依赖以提交 `268020bce179e8ff3870f7e9da8b43105fcb3bdb` 为准。annotated tag `v1.2.6` 指向该提交，宿主 `3dmaster-seer` 与 `3dmaster-quicklook` 的 v1.2.6 也把 `core/` 固定在这里。该 tag **不包含**本文件；本文件是随后补上的文档。本仓库**没有**把下列第三方源码树放进 git。

The dependency description matches commit `268020bce179e8ff3870f7e9da8b43105fcb3bdb`. Annotated tag `v1.2.6` points at that commit, and host `3dmaster-seer` / `3dmaster-quicklook` v1.2.6 pin `core/` there. That tag does **not** contain this file; this file was added afterward as documentation. This repository does **not** vendor the third-party source trees below.

## 本仓库源码 / This repository

- 根目录 [LICENSE](LICENSE) 前半是 MIT 正文，版权行写的是 `Copyright (c) 2026 3dmaster contributors`。
- 同一文件后半写明本项目使用 OCCT，并指向 OCCT 官方许可说明。因为 MIT 正文后面还有这段说明，GitHub 的自动识别可能显示 **Other**（SPDX `NOASSERTION`）。以 `LICENSE` 文件为准。
- The top of [LICENSE](LICENSE) is the MIT text (`Copyright (c) 2026 3dmaster contributors`). The rest of that file describes OCCT use and points at OCCT’s licensing page. GitHub may therefore display **Other** (SPDX `NOASSERTION`). Read `LICENSE`.

## Open CASCADE Technology (OCCT)

- **未随本仓库分发。** 宿主在构建时通过 `OCCT_DIR` 或 `OCCT_INCLUDE_DIR` 提供头文件与库。README 写的版本是 **8.0.0**。设置 `3DMASTER_CORE_DISABLE_OCCT=ON` 可做不含 OCCT、只保留网格解析的构建。
- **Not shipped in this repo.** Host builds supply headers and libraries through `OCCT_DIR` or `OCCT_INCLUDE_DIR`. The README names version **8.0.0**. `3DMASTER_CORE_DISABLE_OCCT=ON` builds a mesh-only library without OCCT.
- 代码引用位置：`include/model_loader_worker.h`（`Standard_Handle.hxx`）、`src/model_loader_worker.cpp`。用途包括 STEP（`STEPCAFControl`）、IGES（`IGESControl`）、glTF（`DEGLTF`）、B-Rep 网格化（`BRepMesh`）以及 XCAF 文档、颜色与零件名。
- Call sites: `include/model_loader_worker.h` (`Standard_Handle.hxx`) and `src/model_loader_worker.cpp`. Uses include STEP (`STEPCAFControl`), IGES (`IGESControl`), glTF (`DEGLTF`), B-Rep meshing (`BRepMesh`), and XCAF document, color, and part-name data.
- [LICENSE](LICENSE) 写的是：OCCT 使用 GNU LGPL 2.1 及附加例外，详见 <https://dev.opencascade.org/resources/licensing>。这里只转述该文件，不另作许可判断。
- [LICENSE](LICENSE) states that OCCT is under the GNU LGPL version 2.1 with an additional exception and points to <https://dev.opencascade.org/resources/licensing>. This notice repeats that statement and does not add a separate licensing conclusion.
- 上游：<https://dev.opencascade.org/> ，源码仓库 <https://github.com/Open-Cascade-SAS/OCCT>
- Upstream: <https://dev.opencascade.org/> and <https://github.com/Open-Cascade-SAS/OCCT>

## Qt 6

- **未随本仓库分发。** `CMakeLists.txt` 链接 `Qt6::Core`、`Qt6::Gui`、`Qt6::Widgets`、`Qt6::OpenGL`、`Qt6::OpenGLWidgets`（若存在，还包括 `Qt6::CorePrivate` / `Qt6::GuiPrivate`）。
- **Not shipped in this repo.** `CMakeLists.txt` links `Qt6::Core`, `Qt6::Gui`, `Qt6::Widgets`, `Qt6::OpenGL`, and `Qt6::OpenGLWidgets` (and `Qt6::CorePrivate` / `Qt6::GuiPrivate` when those targets exist).
- `src/model_loader_worker.cpp` 为读取 3MF（ZIP）包含了 Qt 私有头 `QZipReader`：Qt 6.6 及以上用 `QtCore/private/qzipreader_p.h`，更早版本用 `QtGui/private/qzipreader_p.h`。
- `src/model_loader_worker.cpp` includes Qt’s private `QZipReader` header to read 3MF (ZIP) packages: `QtCore/private/qzipreader_p.h` on Qt 6.6 and later, `QtGui/private/qzipreader_p.h` before that.
- Qt 对外提供 LGPL、GPL 与商业许可等不同选项，具体适用哪一种取决于宿主实际链接的 Qt 构建。本草稿不判断某个二进制适用哪一种。
- The Qt Company publishes LGPL, GPL, and commercial terms, among others. Which terms apply depends on the Qt build a host actually links. This draft does not decide that for any binary.
- <https://www.qt.io/licensing/>

## 工具链与系统头文件 / Toolchain and system headers

- 源码还包含 C++ 标准库，以及在 Windows 上的 `windows.h`。这些来自编译工具链或操作系统，本仓库没有拷贝它们的源码。
- Sources also include the C++ standard library and, on Windows, `windows.h`. Those come from the compiler toolchain or the operating system. This repository does not copy their source.

## 本清单未覆盖的内容 / Out of scope for this draft

- STL、OBJ、PLY、OFF、3MF 的解析实现写在 `src/model_loader_worker.cpp` 里，使用 Qt 与 C++ 标准库，本仓库中看不到单独嵌入的第三方解析库（例如 Assimp）。若后续引入新的依赖，应更新本文件。
- STL, OBJ, PLY, OFF, and 3MF parsing in `src/model_loader_worker.cpp` is written against Qt and the C++ standard library. This tree does not contain a separately embedded parser library (for example Assimp). Update this file if a new dependency is added.
- 宿主插件仓库（`3dmaster-seer`、`3dmaster-quicklook`）自己的依赖不在本清单范围内。
- Dependencies that exist only in the host plugin repositories (`3dmaster-seer`, `3dmaster-quicklook`) are outside this inventory.
