# 3dmaster-core

> **3dmaster 共享 3D / CAD 渲染与解析核心库（基于 Qt6 + OpenCASCADE 8.0.0）**  
> **Shared 3D / CAD rendering & parsing core library for the 3dmaster project (Qt6 + OpenCASCADE 8.0.0)**

[🇨🇳 中文](#-中文说明) | [🇺🇸 English](#-english)

---

<a id="-中文说明"></a>

## 🇨🇳 中文说明

### 仓库定位
`3dmaster-core` 是以下两个桌面预览插件的**唯一核心代码真相源（Single Source of Truth）**：
- 🔍 **[3dmaster-seer](https://github.com/luxp1990/3dmaster-seer)** — 面向 Windows Seer 的 3D / CAD 预览插件
- 🚀 **[3dmaster-quicklook](https://github.com/luxp1990/3dmaster-quicklook)** — 面向 Windows QuickLook 的 3D / CAD 预览插件

### 目录结构
```text
3dmaster-core/
├── CMakeLists.txt                  # 定义静态库目标 3dmaster_core
├── LICENSE                         # MIT 正文，其后附有 OCCT 说明
├── README.md
├── THIRD_PARTY_NOTICES.md          # 第三方组件清单草稿（非正式法律意见）
├── include/
│   ├── i18n.h                      # 中英双语运行时切换（支持可选宿主 QSettings 读取）
│   ├── model_data.h                # 网格、原型实例与包围盒数据结构
│   ├── model_loader_worker.h       # 异步模型解析器（STEP/IGES/glTF/3MF/STL/OBJ/PLY/OFF/PRT）
│   ├── master_widget.h             # Qt6 OpenGL 视口控件
│   └── master_sidebar.h            # 装配体结构树与剖切/显示控制侧边栏
└── src/
    ├── model_loader_worker.cpp
    ├── master_widget.cpp
    └── master_sidebar.cpp
```

### 宿主项目集成方式
两个插件仓库通过 Git Submodule 将本仓库固定在各自仓库根目录的 `core/` 路径下，并检出到与宿主插件版本对齐的本仓 tag：

```bash
git submodule add https://github.com/luxp1990/3dmaster-core.git core
# 当前最新配套 tag 为 v1.2.6
git -C core checkout v1.2.6
```

在宿主 `CMakeLists.txt` 中通过 `add_subdirectory(.../core ...)` 引入并链接 `3dmaster_core`（支持传入 `OCCT_DIR` / `OCCT_INCLUDE_DIR` 或开启 `3DMASTER_CORE_DISABLE_OCCT`）。

### 版本号规则
- **锁定同步版本（Lockstep Versioning）**：宿主插件版本与本仓 tag 对齐；当前最新为 **v1.2.6**（`268020bce179e8ff3870f7e9da8b43105fcb3bdb`，即 `3dmaster-seer` v1.2.6 与 `3dmaster-quicklook` v1.2.6 的 `core/` 子模块）。请检出本仓已经存在、且与所用宿主版本相同的 tag。
- 本仓已有 tag：`v1.2.0`、`v1.2.1`、`v1.2.6`。宿主 `v1.2.2` 与 `v1.2.1` 指向同一提交。宿主 `v1.2.3`–`v1.2.5` 在本仓没有同名 tag，`git checkout` 这些名字会失败。

### 许可证
本仓库源码按根目录 [LICENSE](LICENSE) 前半的 **MIT** 正文授权。同一文件在 MIT 正文之后说明本项目使用 Open CASCADE Technology (OCCT)，并给出 [OCCT 许可页面](https://dev.opencascade.org/resources/licensing)（文件中写的是 GNU LGPL 2.1 及附加例外）。第三方组件索引草稿见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)，该文件不是法律意见。

`LICENSE` 在 MIT 正文后还附有 OCCT 说明，GitHub 的许可证识别可能把本仓库显示为 **Other**（SPDX `NOASSERTION`）。以 `LICENSE` 文件为准。

---

<a id="-english"></a>

## 🇺🇸 English

### Purpose
`3dmaster-core` is the **Single Source of Truth** for the shared C++ / Qt6 / OpenCASCADE 8.0.0 rendering and model-loading core consumed by:
- 🔍 **[3dmaster-seer](https://github.com/luxp1990/3dmaster-seer)** — 3D / CAD preview plugin for Windows Seer
- 🚀 **[3dmaster-quicklook](https://github.com/luxp1990/3dmaster-quicklook)** — 3D / CAD preview plugin for Windows QuickLook

### Repository Layout
```text
3dmaster-core/
├── CMakeLists.txt                  # Defines static library target 3dmaster_core
├── LICENSE                         # MIT text, followed by an OCCT notice
├── README.md
├── THIRD_PARTY_NOTICES.md          # Draft third-party inventory (not a legal opinion)
├── include/
│   ├── i18n.h                      # Bilingual (zh/en) runtime i18n with optional host QSettings
│   ├── model_data.h                # Mesh, prototype-instance, and bounds data structures
│   ├── model_loader_worker.h       # Async model parsers (STEP/IGES/glTF/3MF/STL/OBJ/PLY/OFF/PRT)
│   ├── master_widget.h             # Qt6 OpenGL viewport widget
│   └── master_sidebar.h            # Assembly tree & section/display control sidebar
└── src/
    ├── model_loader_worker.cpp
    ├── master_widget.cpp
    └── master_sidebar.cpp
```

### Consuming as a Submodule
Each plugin repository pins `3dmaster-core` as a Git submodule at repo-root `core/`, checked out to the tag that matches the host plugin version:

```bash
git submodule add https://github.com/luxp1990/3dmaster-core.git core
# Current latest lockstep tag is v1.2.6
git -C core checkout v1.2.6
```

The shell `CMakeLists.txt` adds `core/` via `add_subdirectory(...)` and links `3dmaster_core` (reusing the shell's `Qt6` and `OCCT_DIR` / `OCCT_INCLUDE_DIR` configuration, or `3DMASTER_CORE_DISABLE_OCCT=ON` for mesh-only test builds).

### Versioning Rule
- **Lockstep Versioning**: host plugin versions align with this repository’s tags; the current latest is **v1.2.6** (`268020bce179e8ff3870f7e9da8b43105fcb3bdb`, the `core/` submodule of `3dmaster-seer` v1.2.6 and `3dmaster-quicklook` v1.2.6). Check out a tag that exists here and matches the host release you are building.
- Tags in this repository today: `v1.2.0`, `v1.2.1`, and `v1.2.6`. Host `v1.2.2` points at the same commit as `v1.2.1`. Host `v1.2.3`–`v1.2.5` have no matching tag here, so `git checkout` of those names fails.

### License
Source in this repository is under the **MIT** text at the top of [LICENSE](LICENSE). The same file then states that the project uses Open CASCADE Technology (OCCT) and links to the [OCCT licensing page](https://dev.opencascade.org/resources/licensing) (the file names GNU LGPL 2.1 with an additional exception). A draft index of third-party components is in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). That file is not a legal opinion.

`LICENSE` appends an OCCT notice after the MIT text, so GitHub’s license detector may show this repository as **Other** (SPDX `NOASSERTION`). The `LICENSE` file is the statement to read.
