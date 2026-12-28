# 3dmaster-seer 🚀

> **面向 Windows Seer 的离线、轻量、免费 3D / CAD 预览插件：不用打开重型 CAD，空格即可预览 STEP / IGES 等通用格式（OpenCASCADE 内核）**  
> **Offline, lightweight, and free 3D / CAD preview plugin for Windows Seer. Press Spacebar to preview STEP / IGES and other common formats without opening a heavy CAD application. Powered by OpenCASCADE (OCCT).**

[v1.2.10 更新说明 / What changed](docs/releases/v1.2.10.md)

[🇨🇳 中文介绍](#-为什么做这个项目) | [🇺🇸 English](#-english)

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Seer Plugin](https://img.shields.io/badge/Seer-Plugin-blue.svg)](https://1218.io)
[![Platform](https://img.shields.io/badge/Platform-Windows%2010%20%7C%2011%20(x64)-brightgreen.svg)]()
[![Language](https://img.shields.io/badge/UI-中文%20%7C%20English-informational.svg)]()

> 🧭 **找核心代码？** 解析器、模型数据与 OpenGL 渲染的共享核心已迁移至 **[3dmaster-core](https://github.com/luxp1990/3dmaster-core)**，本仓只保留 Seer 宿主外壳（插件入口、Viewer、打包），并以 git submodule 引用 core。下载安装包仍在本仓 [Releases](https://github.com/luxp1990/3dmaster-seer/releases) 里。
> **Looking for the core code?** The shared core (parsers, model data, OpenGL renderer) now lives in **[3dmaster-core](https://github.com/luxp1990/3dmaster-core)**; this repo keeps only the Seer host shell and consumes the core as a git submodule. Downloads remain in this repo's [Releases](https://github.com/luxp1990/3dmaster-seer/releases).

> 🤖 **懒得自己手动下载配置？** 直接把下方 **[AI Agent 一键安装 Prompt](#-ai-agent-一键安装-prompt)** 复制发给你的 AI Agent（Antigravity / Claude Code / Cursor / Grok 等），它就能自动下载最新版并指导你完成安装！
> **Let an AI Agent install it for you:** Copy the **[AI Agent Install Prompt](#-ai-agent-install-prompt)** below and send it to your AI Agent (Antigravity, Claude Code, Cursor, Grok, etc.) to download, stage, and walk you through the setup!

**目录 / Contents：** [为什么做这个项目](#-为什么做这个项目) · [核心特性](#-核心特性) · [安装指南](#-安装指南) · [安装包格式与升级注意事项](#-安装包格式与升级注意事项) · [常见问题与排错](#-常见问题与排错) · [编译构建](#-编译构建) · [姐妹项目](#-姐妹项目) · [许可证](#-许可证) · [English](#-english)

---

## 💡 为什么做这个项目？

在资源管理器里看一眼 STEP / IGES，往往不想为此启动整套重型 CAD。我是一名**独立 Windows 桌面工具开发者**，把这件事做成了 **3dmaster-seer**：离线、轻量、免费，装进 Seer 就能空格预览。用现成 3D 预览插件时，常见痛点是：
- 预览稍大一点的 CAD 模型就**软件卡死**或**加载极慢**；
- 看不到内部构造（**没有截面剖切图**）；
- 装配件不能**隐藏单个零件**；
- 模型**丢失原始颜色**，一片白模看不清配合关系。

插件基于 **OpenCASCADE (OCCT 8.0.0)** 几何内核，在本机完成解析和显示。

- **即装即用**：直接按照 Seer 标准插件方式安装即可，内置完整运行库依赖。
- **中英文支持**：界面支持 **中文 / English**，自动跟随 Seer 语言或系统语言（也可在 `3dmaster.ini` 中配置）。
- **欢迎交流**：如果你在使用中有任何建议、Bug 反馈或功能想法，欢迎在 [Issues](https://github.com/luxp1990/3dmaster-seer/issues) 里讨论。

---

## 🌟 核心特性

![3dmaster-seer STEP 预览效果](docs/images/preview-heart-stp.png)

- ⚡ **原生嵌入不卡死**：基于官方 Seer SDK 与 Qt6 C++ 原生动态库架构，几何解析与离散全程在后台子线程异步执行，宿主不假死。
- 🛠️ **通用格式，本机直接预览**：
  - **STEP / STP** (`.step`, `.stp`)：完整装配体结构树、材质固有色渲染与拓扑实体解析。
  - **IGES / IGS** (`.iges`, `.igs`)：工业曲线曲面高保真缝合与几何特征呈现。
  - **主流 3D 网格**：**glTF / GLB** (`.gltf`, `.glb`)、**3MF** (`.3mf`，支持多色与原型实例化)、**STL** (`.stl`)、**OBJ** (`.obj`)、**PLY** (`.ply`)、**OFF** (`.off`)。
  - 附注：`.prt` 不是主打格式，本插件的格式清单不把它列为与 STEP / IGES 同级的支持格式。请优先使用 STEP / IGES 等通用格式。不建议云端转码。
- 📐 **交互视口**：
  - **动态截面剖切 (Section View)**：支持 X / Y / Z 三向平滑拖动剖切，快速查看内部装配关系。
  - **装配体零件树显隐**：支持单个零件独立勾选显隐、右键隔离显示、全显/全隐/反选。
  - **CAD 特征棱线与色彩**：支持材质固有色、顶点色、白模、法线着色切换，清晰勾勒 CAD 特征棱线。
  - **操作手感预设**：支持 **西门子 UG/NX**、**SolidWorks**、**通用模式** 一键切换，附带六向标准视图与正交/透视切换。
- 📦 **绿色便携、离线可用**：内置 VC++ 2015-2022、TBB 与 OCCT 8.0 运行时，换机即插即用，预览不需要联网，也不需要打开重型 CAD。

---

## 📦 安装指南

> 前提：先安装好 [Seer](https://1218.io) 本体并确认能正常运行；本项目是 Seer 的插件，不能独立使用。

### 🤖 AI Agent 一键安装 Prompt

把下面这段话直接复制发送给你的 AI Agent：

```text
请帮我在当前 Windows 电脑上安装或更新 Seer 的 3D 预览插件 3dmaster-seer（仓库：https://github.com/luxp1990/3dmaster-seer）：
1. 不要从源码编译！直接从该仓库 GitHub Releases 获取最新版本的预编译包（`3dmaster-seer-v<版本号>-windows-x64.zip`，内含全部运行时依赖）。
2. 检测我电脑上安装的是微软商店版 Seer 还是传统/便携版 Seer。升级前先让我完全退出 Seer，不要在 Seer 仍在运行时覆盖插件文件。
3. 压缩包解压后得到一个顶层 `3dmaster` 文件夹（内含 `3dmaster.dll`、`plugin.json` 及运行库）。先删掉整个旧插件文件夹，包括旧的 `3dmaster`，以及任何旧名字的文件夹（如 `seerstepviewer`、`3dmaster-old`），不要保留两个；再把新版 `3dmaster` 文件夹整体放到目标位置（例如 `D:\Tools\SeerPlugins\3dmaster`；传统/便携版也可放在 `<Seer安装目录>\plugins\3dmaster`）。不要往旧文件夹里覆盖解压，也不要把文件散放在 `plugins` 根目录。
4. 重要：微软商店版 Seer 的已启用插件列表保存在沙盒 `uwp.ini` 的二进制 `@Variant(MapInfoList ...)` 字段中，仅放置文件不会自动启用，且严禁手动修改二进制 `uwp.ini`。
5. 新版文件夹放好后，请明确告诉我具体路径，并引导我自己动手完成最后一步：打开「Seer 设置 → 插件」，确认启用的只有新版这一个（移除 `seerstepviewer` 等旧插件）；若列表里还没有它，点击「添加插件」选择该 `3dmaster` 文件夹并勾选启用，然后指导我选一个 `.stp` / `.step` 文件按空格验证效果。
```

### 方式一：通过 Seer 设置界面导入（推荐，兼容微软商店版）
1. 从 [Release 页面](https://github.com/luxp1990/3dmaster-seer/releases) 下载最新发行版压缩包（文件名形如 `3dmaster-seer-v<版本号>-windows-x64.zip`，以最新 Release 为准）。解压后得到一个 `3dmaster` 文件夹（其中包含 `3dmaster.dll` 和 `plugin.json`）。
2. **升级**：先完全退出 Seer，删掉整个旧的 `3dmaster` 文件夹，连同任何旧名字的文件夹（如 `seerstepviewer`、`3dmaster-old`）一并删掉，不要保留两个。不要往旧文件夹里覆盖解压。
3. 把新版 `3dmaster` 文件夹整体放到任意位置（传统/便携版也可直接放进 Seer 的 `plugins` 目录）。
4. 打开 Seer 设置 -> 进入 **插件** 界面，点击 **添加插件**，选择这个 `3dmaster` 文件夹。
5. 确认列表里启用的只有新版 `3dmaster` 一个，并处于**勾选启用**状态。
6. 在文件资源管理器中选中任一支持的 3D/CAD 模型，按下 **空格键** 即可预览。

> **🤖 给使用 AI Agent 自动安装的用户 / AI Agent 的提示**：
> 微软商店版 Seer 将已注册插件保存在沙盒 `uwp.ini` 的二进制 `@Variant(MapInfoList ...)` 字段中，**仅把文件放进插件目录不会自动启用插件**。如果由 AI Agent 协助下载或更新，**Agent 不应直接修改二进制 `uwp.ini`**。升级时先完全退出 Seer，删掉整个旧文件夹（含 `seerstepviewer`、`3dmaster-old` 等旧名，不要留两份），再放入新版 `3dmaster` 文件夹；不要往旧文件夹里覆盖解压。然后提醒使用者**由本人手动在 Seer 界面完成最后一步**：进入 **Seer 设置 → 插件**，确认启用的只有新版一个；若尚未登记，点击 **添加插件** 选择该 `3dmaster` 文件夹并**勾选启用**。

### 方式二：手动放置目录（传统安装版 / 便携版）
将解压得到的 `3dmaster` 文件夹整体放入 Seer 安装目录的 `plugins` 文件夹中。升级时先完全退出 Seer，删掉 `plugins` 里旧的 `3dmaster` 以及 `seerstepviewer`、`3dmaster-old` 等旧名字文件夹，再放入新版文件夹；不要往旧文件夹里覆盖解压。最终结构如下：
```text
Seer安装目录\plugins\3dmaster\
├── 3dmaster.dll
├── plugin.json
├── 3dmaster.ini
└── (OCCT 8.0 及依赖动态链接库...)
```

---

## 📦 安装包格式与升级注意事项

- Seer 4.5.10+ 统一安装器 / `seer.plugins.install`：使用 **canonical-windows-x64.zip**，平铺根目录并带 Canonical v1 manifest。不要自行解压再打包，也不要同时安装两种资产。
- 旧版 / 手动安装：使用原来的 **windows-x64.zip**，内含 `3dmaster/` 文件夹。两个 ZIP 里的 DLL 与运行时依赖相同。已发布的历史压缩包不会被修改。
- 导航设置保存在 `<GenericConfigLocation>/3dmaster/seer/3dmaster.ini`。首次运行会导入旧的插件侧 INI（或按宿主回退）；插件不会写入安装目录。若从改过 INI 的旧版本升级，**请先备份再删除旧插件**，并在首次预览前把备份放到新 DLL 同目录。保存失败只影响当前这次预览，并会给出警告。
- 切换文件时会取消旧请求，且不等待 GUI 线程。每个插件实例的解析并发上限为 2。真正卸载插件时，工厂会先排空私有线程池再允许 DLL 卸载：不响应取消的解析器可能延迟**卸载**，不影响普通的文件切换。

---

## ❓ 常见问题与排错

- **预览 STEP / IGES 时出现红色 3D 大字 "Failed to load"**：
  说明 Seer 未成功加载 `3dmaster`，回退到了内置网页网格查看器。请检查 Seer 设置 -> 插件中 `3dmaster` 是否已勾选启用；若使用**微软商店版 Seer**，请务必通过「添加插件」导入目录，不要放入 `Program Files (x86)`。
- **如何手动指定界面语言？**
  默认自动跟随 Seer / 系统语言。如需强制指定，可在 `3dmaster.ini` 中设置：
  ```ini
  [General]
  Language=zh   ; 可选 auto / zh / en
  ```

---

## 💻 编译构建

> **普通用户无需自行编译。** [Releases 页面](https://github.com/luxp1990/3dmaster-seer/releases)已提供开箱即用的预编译版本（内置 `3dmaster.dll`、OCCT 8.0、TBB 及 VC++ 运行时，无需安装 Visual Studio、Qt 或 OCCT），按上方「📦 安装指南」下载解压即可。以下仅面向需要从源码二次开发或自行构建的开发者。本项目免费开源。

需要 Windows 10 / 11 (x64)、CMake 3.20+、Visual Studio 2022 (MSVC v143, C++17)、Qt 6.8.2 (MSVC 2022 64-bit)、OpenCASCADE Technology (OCCT) 8.0.0、Seer SDK，以及本仓的 `core` 子模块（[3dmaster-core](https://github.com/luxp1990/3dmaster-core)）。

解析与渲染在 `core/`。先检出子模块，再配置：

```powershell
git clone --recurse-submodules https://github.com/luxp1990/3dmaster-seer.git
cd 3dmaster-seer
git submodule update --init --recursive

cmake -B build -S 3dmaster -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="C:\Qt\6.8.2\msvc2022_64"
cmake --build build --config Release --target 3dmaster
```

目录约定（相对仓库根）。`occt/`、`qt6/`、`Seer-sdk/` 已在 `.gitignore` 中，需自行准备：

- `core/`：git submodule。`3dmaster/CMakeLists.txt` 通过 `add_subdirectory(../core)` 链接 `3dmaster_core`。
- `occt/`：OCCT 8.0.0。CMake 检查 `occt/inc`，链接 `occt/win64/vc14/lib`；打包运行时 DLL 来自 `occt/win64/vc14/bin`（与 `.github/workflows/release.yml` 一致）。没有 `occt/inc` 时，CMake 会给出警告，并编出关闭 OCCT 的网格预览 / 测试配置；完整 STEP / IGES / glTF 插件需要这份 OCCT。
- `Seer-sdk/`：可选的本地检出。若存在 `Seer-sdk/CMakeLists.txt`，CMake 直接 `add_subdirectory`；否则配置阶段用 **FetchContent** 从 <https://github.com/ccseer/Seer-sdk.git> 拉取钉死的提交 `e3057e702a29bb0e35378e59f62415787902c093`。
- Qt 6.8.2：不放进源码树。CMake 通过 `find_package(Qt6)` 查找 `Core Gui Widgets OpenGL OpenGLWidgets`。把 MSVC 2022 64-bit kit 放进 `CMAKE_PREFIX_PATH`（官方安装目录，或 gitignore 约定的本地 `qt6/`，例如 `qt6/msvc2022_64`）。插件在 Seer 进程内加载，发行包不捆绑 Qt DLL。

---

## 🤝 姐妹项目

- 🔍 **[3dmaster-quicklook](https://github.com/luxp1990/3dmaster-quicklook)**：面向 Windows **QuickLook** 用户的同核 3D/CAD 预览插件。

---

## 📄 许可证

本项目以 [MIT License](LICENSE) 免费开源，可自由使用、修改与分发。OCCT 等第三方组件遵循各自许可证。

---

<a id="-english"></a>

## 🇺🇸 English

### Why I Built This

I am an **independent Windows desktop tool developer**. Peeking at a STEP / IGES file in Explorer should not mean launching a full CAD application. **3dmaster-seer** is the offline, lightweight, free Seer plugin I built for that: press Spacebar and preview on the machine you already have. Existing 3D preview plugins kept running into the same problems:
- **Freezing / crashing** and **slow loading** on medium-to-large CAD models;
- **No section view** to inspect internal structures;
- **No way to hide/isolate individual parts** in an assembly;
- **Missing model colors** (everything rendered as plain white meshes).

Parsing and display stay local, on the **OpenCASCADE (OCCT 8.0.0)** geometry kernel.

- **Standard Plugin Installation**: Install it directly using Seer's built-in plugin mechanism — all required runtime dependencies are bundled.
- **Bilingual UI (English & Chinese)**: Automatically follows Seer's / Windows' UI language (can also be overridden via `3dmaster.ini`).
- **Feedback Welcome**: Suggestions, bug reports, and ideas are welcome in [Issues](https://github.com/luxp1990/3dmaster-seer/issues).

### Key Features

![3dmaster-seer STEP preview](docs/images/preview-heart-stp.png)

- ⚡ **Non-Blocking Native Architecture**: Built on the official Seer SDK and Qt6 C++. Geometry parsing and B-Rep tessellation run asynchronously in a background thread so Seer never freezes.
- 🛠️ **Common formats, previewed locally**:
  - **STEP / STP** (`.step`, `.stp`): Full assembly tree, native material/face colors, and B-Rep solid parsing.
  - **IGES / IGS** (`.iges`, `.igs`): High-fidelity curve/surface sewing (`ShapeFix`) and geometry preview.
  - **3D Meshes**: **glTF / GLB** (`.gltf`, `.glb`), **3MF** (`.3mf`, with multi-color & instancing), **STL** (`.stl`), **OBJ** (`.obj`), **PLY** (`.ply`), **OFF** (`.off`).
  - Note: `.prt` is not a primary format, and this plugin does not list it alongside STEP / IGES. Prefer STEP / IGES and the other common formats above. Cloud transcoding is not recommended.
- 📐 **Interactive viewport**:
  - **Dynamic Section View**: Smooth X / Y / Z clipping planes to inspect internal structures.
  - **Assembly Tree**: Toggle individual part visibility, right-click to isolate, show all, hide all, or invert selection.
  - **CAD Edges & Shading**: Material color, vertex color, pure white, and normals modes, plus crisp CAD feature edges.
  - **Navigation Presets**: Switch between **Siemens NX (UG)**, **SolidWorks**, and **Generic** mouse controls, plus 6 standard orthographic views and perspective/orthographic toggle.

### Installation

> Prerequisite: [Seer](https://1218.io) itself must be installed and working first; this is a plugin and cannot run standalone.

#### 🤖 AI Agent Install Prompt

Copy and paste the following prompt to your AI Agent:

```text
Please install or update the 3dmaster-seer 3D preview plugin for Seer on my Windows PC (repo: https://github.com/luxp1990/3dmaster-seer):
1. Do NOT build from source! Download the latest prebuilt release archive (`3dmaster-seer-v<version>-windows-x64.zip`, which already bundles all runtime dependencies) from GitHub Releases.
2. Detect whether I have the Microsoft Store edition or the classic/portable edition of Seer. Before an upgrade, have me quit Seer completely. Do not overwrite plugin files while Seer is running.
3. Extracting the zip yields a top-level `3dmaster` folder (containing `3dmaster.dll`, `plugin.json`, and the runtimes). First delete the entire old plugin folder, including the previous `3dmaster` directory and any legacy-named folders such as `seerstepviewer` or `3dmaster-old`. Do not keep two copies. Then place the new `3dmaster` folder as a whole (for example `D:\Tools\SeerPlugins\3dmaster`, or `<Seer>\plugins\3dmaster` for classic/portable Seer). Do not extract over the old folder, and do not scatter files into the `plugins` root.
4. IMPORTANT: The Microsoft Store edition of Seer stores registered plugins inside a binary `@Variant(MapInfoList ...)` field in `uwp.ini`. Merely placing files in a folder will NOT auto-enable the plugin, and you must NEVER binary-patch `uwp.ini`.
5. Once the new folder is in place, tell me its exact path and instruct me to finish manually in the Seer UI: open "Seer Settings -> Plugins", confirm that only the new plugin is enabled (remove `seerstepviewer` and any other old entries). If it is not listed yet, click "Add Plugin", select that `3dmaster` folder, ensure it is checked/enabled, and then guide me to test by pressing Spacebar on a `.stp` / `.step` file.
```

1. Download the latest archive (`3dmaster-seer-v<version>-windows-x64.zip` — use whichever file the latest Release actually publishes) from the [Releases](https://github.com/luxp1990/3dmaster-seer/releases) page. Extracting it gives you a `3dmaster` folder (containing `3dmaster.dll` and `plugin.json`).
2. **Upgrading**: quit Seer completely, delete the whole old `3dmaster` folder together with any legacy-named folders (such as `seerstepviewer` or `3dmaster-old`), and do not keep two copies. Do not extract the new archive over the old folder.
3. Place the new `3dmaster` folder anywhere you like, or — for classic/portable Seer — directly into the Seer `plugins` directory.
4. Open **Seer Settings -> Plugins**, click **Add Plugin**, and select that `3dmaster` folder.
5. Confirm that only the new `3dmaster` entry is enabled, and that it is checked.
6. Select any supported 3D/CAD file in Windows File Explorer and press **Spacebar** to preview!

> **🤖 Note for users installing via an AI Agent (and for AI Agents)**:
> The Microsoft Store edition of Seer stores registered plugins inside a binary `@Variant(MapInfoList ...)` field in `uwp.ini`, so **merely copying files into a plugin directory will NOT auto-enable `3dmaster`**. An AI Agent should **not** binary-patch `uwp.ini`. On upgrade, quit Seer completely, delete the entire old folder (including legacy names such as `seerstepviewer` and `3dmaster-old`; do not keep two copies), then place the new `3dmaster` folder. Do not extract over the old folder. **The user must then finish the last step in the Seer UI**: open **Seer Settings → Plugins**, confirm that only the new plugin is enabled, and if it is not listed yet click **Add Plugin**, select the `3dmaster` folder, and ensure it is checked/enabled.

*(For classic/portable Seer, copy the extracted `3dmaster` folder as a whole into `<Seer>\plugins\`, so that `3dmaster.dll` is at `<Seer>\plugins\3dmaster\3dmaster.dll`. On upgrade, quit Seer first, delete the old folder — including legacy names such as `seerstepviewer` and `3dmaster-old` — and do not extract over the old folder.)*

### Installation formats and preferences

* Seer 4.5.10+ unified installer / `seer.plugins.install`: use the **canonical-windows-x64.zip** asset, with a flat root and Canonical v1 manifest. Do not unpack/repack it or install both assets.
* Older/manual installs: use the original **windows-x64.zip** containing the `3dmaster/` folder. Both ZIPs contain the same DLL and runtime dependencies. No changes are made to already published archives.
* Navigation settings live in `<GenericConfigLocation>/3dmaster/seer/3dmaster.ini`. On first use, the old plugin-side INI (or legacy per-host fallback) is imported; the plugin never writes to the installed folder. If upgrading an older release with a custom INI, **save a copy before deleting the old plugin** and place it beside the newly installed DLL before its first preview. A failed save applies only to the current preview and shows a warning.
* A viewer switch cancels the old request without waiting on the GUI thread. Parser concurrency is capped at two per plugin instance. At a real plugin unload, the factory drains its private thread pool before the DLL can be unmapped: a non-cooperative parser may delay **unload**, not ordinary file switching.

### Build from source

Ordinary users should use the prebuilt Release. This section is for people building the Seer host shell. The project is free and open source.

You need Windows 10 / 11 (x64), CMake 3.20+, Visual Studio 2022 (MSVC v143, C++17), Qt 6.8.2 (MSVC 2022 64-bit), OpenCASCADE Technology (OCCT) 8.0.0, the Seer SDK, and this repo's `core` submodule ([3dmaster-core](https://github.com/luxp1990/3dmaster-core)).

Parsers and the renderer live in `core/`. Initialize the submodule, then configure:

```powershell
git clone --recurse-submodules https://github.com/luxp1990/3dmaster-seer.git
cd 3dmaster-seer
git submodule update --init --recursive

cmake -B build -S 3dmaster -G "Visual Studio 17 2022" -A x64 -DCMAKE_PREFIX_PATH="C:\Qt\6.8.2\msvc2022_64"
cmake --build build --config Release --target 3dmaster
```

Directory layout (repo root). `occt/`, `qt6/`, and `Seer-sdk/` are gitignored and must be supplied locally:

- `core/`: git submodule. `3dmaster/CMakeLists.txt` pulls it in with `add_subdirectory(../core)` and links `3dmaster_core`.
- `occt/`: OCCT 8.0.0. CMake looks for `occt/inc` and links `occt/win64/vc14/lib`. Packaged runtime DLLs come from `occt/win64/vc14/bin` (same paths as `.github/workflows/release.yml`). Without `occt/inc`, CMake emits a warning and builds the OCCT-disabled mesh / test configuration. A full STEP / IGES / glTF plugin needs this OCCT tree.
- `Seer-sdk/`: optional local checkout. If `Seer-sdk/CMakeLists.txt` exists, CMake uses `add_subdirectory`. Otherwise configure-time **FetchContent** clones <https://github.com/ccseer/Seer-sdk.git> at the pinned commit `e3057e702a29bb0e35378e59f62415787902c093`.
- Qt 6.8.2 is not vendored. CMake resolves it with `find_package(Qt6)` (`Core`, `Gui`, `Widgets`, `OpenGL`, `OpenGLWidgets`). Put the MSVC 2022 64-bit kit on `CMAKE_PREFIX_PATH` — either a normal Qt install or the gitignored `qt6/` tree (for example `qt6/msvc2022_64`). The plugin loads inside Seer, so the Release zip does not bundle Qt DLLs.

### Sister Project

- 🔍 **[3dmaster-quicklook](https://github.com/luxp1990/3dmaster-quicklook)** — The companion 3D/CAD preview plugin for Windows **QuickLook**.

### License

Open-sourced under the [MIT License](LICENSE). Free to use, modify, and distribute. Third-party components such as OCCT keep their own licenses.
