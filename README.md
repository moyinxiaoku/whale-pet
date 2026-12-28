# 大肥鱼桌宠 · DeepSeek 鲸鱼娘 Live2D

<p align="center"><img src="docs/preview.png" width="420" alt="透明窗口叠在桌面上的大肥鱼桌宠"></p>

一只住在 Windows 桌面上的 DeepSeek 鲸鱼娘「大肥鱼」。**v1.3.0 起换成了真正的 Live2D Cubism 5 模型 c_0120**：8 个动作组、44 个表情/装扮，会自己卖萌、回应点击、被拖着走；把文件拖给她，可以选择打开或送进回收站，删除时会端出一大碗米饭吃掉；大小可在 50%–200% 之间自由调整并记住偏好。

> **非商业同人作品**。角色形象与 Live2D 模型版权归 **上善无形 / ZipZipPipe / 氵六青**，模型素材采用 **CC BY-NC-SA 4.0**，仅供个人非商业使用；本仓库不包含原始参考贴图之外的任何商业授权。详见 [版权与许可](#版权与许可)。

![功能拼图：点击反应 / 墨镜 / 锤子 / 干饭](docs/gallery.jpg)

> 拼图顺序：点击反应（左上）、墨镜装扮（右上）、随机动作「锤子」（左下）、删除文件后的干饭（右下）。上方预览是 1920×1080、125% 缩放下透明窗口叠在 DeepSeek Harness 窗口上的实拍。

---

## 下载与运行

- **最新成品**：[GitHub Releases](https://github.com/moyinxiaoku/whale-pet/releases/latest)。v1.3.0 附件名为 `DaFeiYuPet.exe`，下载后即单文件成品；本仓库的 `dist/大肥鱼桌宠.exe` 与它是同一构建（GitHub 附件上传时使用了英文名）。
- **运行环境**：Windows 10 / 11 x64，系统自带 .NET Framework 4.x，以及 **Microsoft Edge WebView2 Runtime**（Windows 11 通常已自带；缺少时启动会弹窗提示，可从 [Microsoft WebView2 页面](https://developer.microsoft.com/microsoft-edge/webview2/) 安装）。不需要 Python、Node.js、Visual Studio 或管理员权限。
- **启动**：把 exe 放到一个**普通本地目录**（例如 `%LOCALAPPDATA%\Programs\whale-pet\`）后双击。首次启动会把内嵌的 WebView2 SDK、页面和模型解压到 `%LOCALAPPDATA%\DaFeiYuPet\`，之后直接复用；壳程序从该目录加载，不写注册表以外的全局内容。
- **不要放在带 Low 完整性标签的目录运行**（本次开发机的 `D:\Doubao` 就是这种目录）。在这种目录运行时，Windows 可能拒绝把文件移入回收站或降级处理；安装到 `%LOCALAPPDATA%\Programs\whale-pet\`（并从这里创建桌面快捷方式）即可正常工作。本机的桌面快捷方式「大肥鱼桌宠」已指向这个安装副本。
- 单实例运行；重复启动会直接退出，不会再开一只。启动后出现在主屏右下角并保持置顶。
- **不联网**：模型、Live2D 渲染库、Cubism Core、页面和图标全部在 exe 内，运行时不请求任何 CDN，也没有更新检查、统计或登录。

### 文件校验（v1.3.0）

```text
dist\大肥鱼桌宠.exe
大小：4,444,672 字节
SHA-256：1F62F4D9284A19CA53795E623F5B008824A799393975860A92494EAA722D0402
```

Release 附件 `DaFeiYuPet.exe` 是同一个文件；下载后可对照哈希。

---

## 能做什么

### 真实的 Live2D，会自己换姿势

- 模型来自 A8Chann 仓库中的「DS鼠控版 · DS鲸鱼娘」**c_0120**：Cubism 5，247 个参数、100 个部件、8 个动作组、44 个表情/装扮（情绪 20、配件 9、道具 15）。
- **7 个动作**：锤子、吹泡泡糖、鲸鱼喷水、掏手机、自拍、快速自拍、挤番茄酱；加上 Idle 共 8 个动作组。动作由模型自带的 `.motion3.json` 驱动，结束后回到待机。
- **44 个表情/装扮**：脸红、星星眼、爱心眼、墨镜、圆眼镜、方眼镜、猫猫/兔兔贴纸、头顶鲸、冒爱心、睡意、问号、蛋包饭、巴菲等，右键菜单里都有中文名字。
- **自动卖萌**：默认开启。没有操作时每 13–22 秒来一次，约 26% 是动作、其余是表情/装扮，并配一句台词；不会连续重复同一个动作。可以在右键菜单里关掉（开关状态会被记住）。
- **点击互动**：左键点她会冒出一句台词、换一个反应表情并冒爱心；台词包括「嗯？怎么啦？」「再戳我就要脸红啦！」等。
- 菜单里的「打个招呼」「摸摸头」「随机卖萌」可以随时点播；「回到右下角」把跑偏的窗口收回来。
- 窗口始终置顶，不提供取消置顶的开关。

### 拖动、大小与位置

- 按住她拖到任意位置；拖动结束后自动停止，不会掉出屏幕。
- **大小 50%–200%**：右键「大小」里有 50/60/70/80/90/100/110/120/130/140/150/175/200% 预设和 ±5% 微调；鼠标在她身上按住 **Ctrl + 滚轮** 每格缩放 5%（不按 Ctrl 的滚轮不会缩放）。
- 缩放后窗口会被收进当前显示器工作区；偏好写入 `HKCU\Software\DaFeiYuPet\Zoom`，重启后保持；自动卖萌的开关写入 `HKCU\Software\DaFeiYuPet\Auto`。删除整个 `HKCU\Software\DaFeiYuPet` 键即可恢复默认。
- 系统缩放变化会在下次启动时按新 DPI 重新计算；运行中改系统缩放不会即时重排窗口（重启即可）。

### 拖文件：打开，或者「吃掉」

把一个或多个文件拖到她身上，会弹出一个小菜单：

1. **打开文件**：用系统默认程序打开（最多 20 个）。没有默认程序的类型（例如本机的 `.txt`）会弹出 Windows 的「打开方式」选择框。
2. **删除文件（送进回收站，喂大肥鱼）**：文件移入 Windows 回收站（调用 `Microsoft.VisualBasic.FileIO.FileSystem.DeleteFile` 的 `SendToRecycleBin`），随后她端出大碗米饭、拿筷子一口一口吃，5.2 秒后说「吃光啦！好满足～」。回收站里的文件仍可还原。
3. 点菜单外任意处取消。

说明与限制：

- 文件夹不能吃，会提示「文件夹吃不下」；单次最多 20 个文件，超出会提示。
- 打开/删除都在工作线程执行，不阻塞动画；成功/失败会有气泡提示。
- 干饭期间不响应点击和右键。
- 实测（本机安装副本）：`test6.txt` 被删除后能在 Windows 回收站中找到；打开 `.txt` 会正常调起系统「打开方式」对话框；打开/删除多文件、取消菜单均通过。

### 右键菜单一览

| 菜单项 | 作用 |
|---|---|
| 💬 打个招呼 | 立即冒一句台词并换表情 |
| 🫳 摸摸头 | 脸红、爱心反应 |
| 🎬 动作 | 7 个动作 + 「回到待机」 |
| 🎭 表情与装扮 | 44 个表情/装扮，「恢复原样」清除当前表情 |
| 🎲 随机卖萌 | 立即随机播放一个动作或表情 |
| ✨ 自动卖萌 | 开关自动待机表演（默认开） |
| 🏠 回到右下角 | 收回主屏右下角 |
| 📏 大小 | 缩小 5%、放大 5%、50%–200% 预设 |
| ℹ️ 关于 | 版本、模型与许可信息 |
| ❌ 退出 | 关闭桌宠 |

托盘图标：**左键**让她打个招呼，**右键**打开同一份菜单。

---

## 资源占用：先说清楚代价

v1.3.0 用的是**真正的 Live2D 模型 + Chromium 内核（WebView2）**，不再是 v1.2.0 的 600 KB 原生 GDI 小壳。画面和动作真实了，但内存也回到「现代 Web 运行时」的量级。以下是本机实测，不美化：

| 项目 | v1.3.0 实测（本机） |
|---|---|
| exe | **4,444,672 字节（约 4.24 MB）**，单文件内嵌全部资源 |
| 首次运行后 `%LOCALAPPDATA%\DaFeiYuPet\` | 约 **36.4 MB** / 343 个文件（含 WebView2 profile 缓存与解压出的 67 个 web 文件） |
| 安装副本目录 `%LOCALAPPDATA%\Programs\whale-pet\` | 约 **9.4 MB** / 69 个文件 |
| 仓库中的 `web/` 原始素材 | 约 5.2 MB / 67 个文件；其中 `c_0120.moc3` 2.12 MB、两张贴图 1.77 MB + 90 KB、44 个表情、8 个动作、vendor 渲染库 801 KB + Cubism Core 207 KB |
| 稳态内存（宿主 + WebView2 全部进程） | 工作集约 **293–391 MB**，私有内存约 **404–415 MB** |
| 稳态 CPU | 约 **1.35–1.46 个 CPU 核心**（单核的 135%–146%，本机无独显、软件渲染时） |
| 进程数 | 3 个：宿主进程 + WebView2 浏览器进程 + 崩溃报告进程 |

> 对比：v1.2.0 原生版约 4 MB 私有内存、14 MB 工作集、几乎 0 CPU，但它只能显示 v1.0 的平面贴图，**无法播 c_0120 的骨骼动作和 44 个表情**。v1.3.0 为了真实 Live2D 必须接受这套运行时开销；这是当前方案下测到的最低内存配置，不是「比原生版更省」。

**已做的省内存措施**（都在 `src/host/Program.cs` / `web/app.js` 里）：

- WebView2 以 `--single-process --disable-gpu --enable-low-end-device-mode` 等参数启动，只保留一个浏览器进程，使用软件渲染；`MemoryUsageTargetLevel.Low`，JS 堆上限 16 MB。
- 页面渲染分辨率 `resolution: 1`，帧率限制 30 FPS；模型渲染缓冲区只分配 64 MB；页面不加载任何外部字体或网络资源。
- 全部资源打进 exe，按内容哈希只解压一次，旧版本目录启动时清理。

**要更低 CPU 的取舍**：若你的机器更在意 CPU 而不是内存，可用环境变量 `WHALE_PET_BROWSER_ARGS` **整体替换**默认 Chromium 参数。本机实测去掉单进程/禁用 GPU 后（多进程 + GPU，`--enable-low-end-device-mode --disable-dev-shm-usage --no-sandbox --js-flags=--max-old-space-size=16 --optimize-for-size --disable-background-networking --mute-audio`），总工作集约 618 MB、私有约 506 MB，但 CPU 降到约 25% 单核；默认值优先照顾内存，所以保留低内存配置。改这个变量后内存会明显上升，不想折腾就用默认。

---

## 怎么做的

```text
whale_pet/
├─ dist/大肥鱼桌宠.exe      单文件成品（由 tools/build.ps1 生成）
├─ src/
│  ├─ host/Program.cs       WinForms + WebView2 组合式渲染宿主：透明窗口、鼠标/滚轮/拖放、菜单、托盘、缩放持久化、单实例
│  ├─ res/app.ico           应用图标
│  └─ webview2/             WebView2 SDK 1.0.4443.33（Core DLL + native loader，内嵌进 exe）
├─ web/
│  ├─ index.html / style.css / app.js    Live2D 页面、PIXI 舞台、气泡、点击/拖动/缩放、干饭表现
│  ├─ model/                c_0120 模型：moc3、2 张贴图、8 个动作、44 个表情、CDI/physics、原始 README 与 LICENSE
│  ├─ vendor/               live2dcubismcore.min.js、live2d-vendor.js、A8Chann 的 LICENSE/NOTICE
│  └─ assets/               图标等页面素材
├─ tools/build.ps1          唯一构建脚本：打包 web → csc 编译 → 内嵌资源
├─ assets/source.jpg        用户最初提供的 640×640 参考图
├─ docs/                    预览图 + 两份历史调研
├─ CHANGELOG.md / VERSION / AGENTS.md
```

- **窗口透明**：v1.3.0 没有用颜色键（颜色键的窗口会整体鼠标穿透），而是 `WS_EX_NOREDIRECTIONBITMAP` + WebView2 **CompositionController** + **DirectComposition** 把透明页面直接合成到窗口；因此透明区域能看见桌面，同时整块窗口都能接收点击、拖动和文件拖放。`WebView2` 的 `AllowExternalDrop=false`，文件拖放由 WinForms 的 OLE DropTarget 接收。透明合成不能在远程桌面/某些虚拟显卡环境保证效果，如遇黑底请更新显卡驱动或系统。
- **Live2D 运行时**：A8Chann 的 `live2d-vendor.js`（MIT）封装 PIXI + Cubism 4/5 框架；`live2dcubismcore.min.js` 取自 A8Chann 仓库的 `vendor/`（见其 NOTICE），**没有**在运行时从 CDN 加载。
- **动作/表情实现**：`window.pet.action(name)` 触发 7 个动作之一；表情由 `window.pet.expression(name)` 设置；Idle 时用模型自带的 idle 动作。干饭（端碗、筷子、米粒）由 `app.js` 的 DOM/CSS 叠加层和 Web Animations 在模型上完成，不新增模型文件。
- **文件拖放**：`Program.cs` 的 `WndProc` 处理 `WM_DROPFILES` 之外的 OLE 拖放；`GetFilesFromDrag` 只取实际存在的文件，随后在工作线程里调用 Shell 打开或移入回收站，结果通过 `postMessage` 回到页面弹气泡。
- **单实例与退出**：命名 Mutex；退出时停止动画、释放 DComp/WebView2、移除托盘图标。

### 从源码重建

需要 Windows + .NET Framework 4.x（系统自带，`csc.exe` 位于 `%WINDIR%\Microsoft.NET\Framework64\v4.0.30319`）；如果只重建壳、不改页面，无需其他工具。

```powershell
# 先退出正在运行的桌宠（exe 被占用时链接会失败）
powershell -ExecutionPolicy Bypass -File tools\build.ps1
# 仅重新编译、跳过 web 重新打包（web 没变时更快）
powershell -ExecutionPolicy Bypass -File tools\build.ps1 -SkipWebZip
```

脚本把 `web/` 压成 `build/web-assets.zip`，把 Core、Loader、zip、图标作为托管资源嵌进 `dist\大肥鱼桌宠.exe`（C# 5 + `/platform:anycpu`，使用系统自带的 `csc`）。输出文件大小和 SHA-256 会打印在控制台；发布时需同步更新本文与 CHANGELOG。修改 `web/` 后要重建 exe，再用下面命令生成新截图（需 Python 3 + Pillow，仅开发时）：

```powershell
# 截图脚本在 build/shots_live2d/（仓库外）；文档图由人工挑选后裁切拼图
```

> 说明：v1.2.0 及更早的 Win32/GDI+ 原生实现（`src/app.cpp`、旧气泡素材与 `make_*.py`）已在 v1.3.0 移除，历史版本可从 git 标签 `v1.2.0` 查看。

---

## 已知限制

- **不是所有环境都能透明**：依赖 DWM 合成和 WebView2 CompositionController；远程桌面、部分虚拟机/云桌面可能只能看到不透明或黑底窗口。本机 Windows 11 实测正常。
- **内存/CPU 取舍**：见上；如果只想要极小内存，可以检出 v1.2.0，但画面是平面贴图，没有真实 Live2D 动作。
- **未签名 exe**：首次运行可能触发 SmartScreen 提示；请核对上面的 SHA-256 后选择「仍要运行」。
- **回收站的限制**：从带 Low 完整性标签的目录运行、或回收站被策略禁用时，删除可能失败或降级为直接删除。请从 `%LOCALAPPDATA%\Programs\whale-pet\` 或普通目录运行；删除前会弹出确认菜单，不会在拖入时立即删除。
- **默认打开程序缺失**：本机 `.txt` 没有默认程序，会显示 Windows 的「打开方式」选择框；其他类型遵循系统默认关联。
- **多显示器**：缩放/Save 以当前显示器工作区为边界；跨不同 DPI 显示器迁移窗口未做逐显示器热切换，重启后会按启动时 DPI 生成。相对位置偏好不保存（每次启动在右下角），只保存大小和自动卖萌开关。
- **窗口始终置顶**：不提供取消置顶；全屏独占游戏或 DRM 视频之上可能被盖住，退出全屏即可。
- **表情一次一个**：菜单里的表情/装扮调用模型表情管理器，选中新的会替换旧的（不是多槽位同时叠加）；「恢复原样」可清除。
- **测试范围**：以上交互在本机（1920×1080、125% 缩放、WebView2 159.0.4402.78、Windows 11）实测；其他分辨率/DPI/Windows 版本未逐一验证。由于本会话没有可用的 GUI 自动化，交互测试采用 DPI-aware 屏幕抓拍 + 真实鼠标/键盘注入 + 应用日志 + 回收站实查完成。

---

## 版权与许可

本作是**非商业同人桌宠**，请先读这一节再分发或修改：

- **角色形象原作**：上善无形（原创 OC「溟月」）— [Pixiv](https://www.pixiv.net/users/62155430) · [Bilibili](https://b23.tv/8h5L4xz)
- **DeepSeek 女仆鲸鱼娘二次设计**：ZipZipPipe — [Pixiv](https://www.pixiv.net/users/18604994) · [Bilibili](https://b23.tv/Pnw6nG8)
- **Live2D 模型（绑定 / 动作 / 表情）**：氵六青 — [Bilibili](https://space.bilibili.com/11272072)
- **模型包来源**：[A8Chann/dsh-pet-live2d](https://github.com/A8Chann/dsh-pet-live2d) 的「DS鼠控版」，模型与全部美术素材采用 **[CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/deed.zh)**（署名 — 非商业性使用 — 相同方式共享）。模型作者已授权本项目转载与开源该模型，但不覆盖基础版权；商业使用需分别取得三位版权所有人授权。原始声明见 [`web/model/LICENSE`](web/model/LICENSE) 与 [`web/model/README.md`](web/model/README.md)。
- **A8Chann 的整合代码与渲染适配器**：MIT（Copyright (c) 2026 A8Chann），美术部分 CC BY-NC-SA 4.0；见 [`web/vendor/LICENSE-A8Chann.txt`](web/vendor/LICENSE-A8Chann.txt)、[`web/vendor/NOTICE-A8Chann.md`](web/vendor/NOTICE-A8Chann.md)。
- **Live2D Cubism Core**：`web/vendor/live2dcubismcore.min.js` 是 Live2D Inc. 的专有软件（© Live2D Inc.），按 [Live2D Proprietary Software License Agreement](https://www.live2d.com/eula/live2d-proprietary-software-license-agreement_en.html) 的 “Redistributable Code” 条款随本项目分发，**不是**开源代码，也不适用模型或 A8Chann 的许可。模型包自带的 `LICENSE` 写的是该模型包“不含 Core”，本仓库的独立 `web/vendor/` 另行内置了 Core，特此说明。
- **Microsoft WebView2**：SDK 程序集与 Runtime 归 Microsoft 所有，按 Microsoft 许可使用；见 `src/webview2/`。
- **本项目的宿主封装与界面交互代码**（`src/host/Program.cs`、`web/index.html`、`web/style.css`、`web/app.js` 中的自写部分）：MIT；与第三方代码/美术相互独立，不改变它们的许可。
- 本仓库对模型的使用方式：将公开的 c_0120 模型（moc3、贴图、动作、表情等）原样集成进桌面壳，没有修改骨骼、贴图或动作数据；新增的是窗口合成、输入、文件夹/消耗互动、缩放与页面 UI。角色与模型版权仍归原作者，若你二次分发或改编，请保留署名、注明修改、保持非商业与相同协议。

**图片来源**：用户最初提供的 640×640 同人参考图已保存为 `assets/source.jpg`，仅用于说明项目缘起；实际运行时显示的是上述 c_0120 Live2D 模型。

**参考与致谢**：模型与运行库来自 [A8Chann/dsh-pet-live2d](https://github.com/A8Chann/dsh-pet-live2d)；其他社区同款与建模数据考据见 [`docs/模型调研.md`](docs/模型调研.md)（含许可与来源链接），动作与缩放设计参考见 [`docs/动作与缩放调研.md`](docs/动作与缩放调研.md)。这两份文档记录的是 v1.0/v1.2 时期的调研过程，部分“原生实现”描述已过时，仅作历史存档。

---

## 更新记录

- **v1.3.0**（2026-12-28）：真 Live2D c_0120 模型、8 动作组 / 44 表情、透明组合式窗口、点击/拖动/Ctrl+滚轮自由缩放、文件拖入打开/回收站删除、5.2 秒干饭动画、本地全量运行时。破坏性变化：原生 GDI 实现移除，内存从 ~4 MB 升到 ~0.4 GB（详见 CHANGELOG 与“资源占用”）。完整说明见 [`CHANGELOG.md`](CHANGELOG.md)。
- v1.2.0：自然待机、8 种表演、自由缩放（原生版，历史版本）。
- v1.1.0：文件拖入、回收站删除与干饭动画。
- v1.0.0：首个原生桌宠版本。

维护与发布规则见 [`AGENTS.md`](AGENTS.md)。
