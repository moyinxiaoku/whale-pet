# 大肥鱼桌宠 · DeepSeek 鲸鱼娘 Live2D

<p align="center"><img src="docs/preview.png" width="420" alt="透明窗口叠在桌面上的大肥鱼桌宠"></p>

一只住在 Windows 桌面上的 DeepSeek 鲸鱼娘「大肥鱼」。**v1.5.1** 保留 v1.5.0 的白板桌五只白瓷小碟音乐键（网易云音乐、QQ 音乐、上一首、播放/暂停、下一首）和右下角放大站位，并补上**文件/文件夹的回收站删除**与**锁屏/离开桌面自动休眠**；**v1.3.0 起是真正的 Live2D Cubism 5 模型 c_0120**：8 个动作组、44 个表情/装扮，会自己卖萌、回应点击、被拖着走；把文件或文件夹拖给她，可以选择打开或送进回收站，删除时会端出一大碗米饭吃掉；大小可在 50%–200% 之间自由调整并记住偏好。

> **非商业同人作品**。角色形象与 Live2D 模型版权归 **上善无形 / ZipZipPipe / 氵六青**，模型素材采用 **CC BY-NC-SA 4.0**，仅供个人非商业使用；本仓库不包含原始参考贴图之外的任何商业授权。详见 [版权与许可](#版权与许可)。

![功能拼图：白板小桌与五只瓷碟音乐键，展示待机、墨镜、爱心眼和挤番茄酱](docs/gallery.jpg)

> 拼图顺序：默认表情（左上）、墨镜（右上）、爱心眼（左下）、挤番茄酱动作（右下）；四格均为白板小桌 + 五只瓷碟按钮，QQ 音乐选中且处于暂停态。上方预览与拼图都是 1920×1080、125% 缩放下透明窗口叠在文档渐变布景上的屏幕实拍，裁去了左侧布景文字与任务栏；桌宠实际运行时透明区域直接露出你的桌面。

---

## 下载与运行

- **最新成品**：[GitHub Releases](https://github.com/moyinxiaoku/whale-pet/releases/latest)。v1.5.1 附件名为 `DaFeiYuPet.exe`，下载后即单文件成品；本仓库的 `dist/大肥鱼桌宠.exe` 与它是同一构建（GitHub 附件上传时使用了英文名）。
- **运行环境**：Windows 10 / 11 x64，系统自带 .NET Framework 4.x，以及 **Microsoft Edge WebView2 Runtime**（Windows 11 通常已自带；缺少时启动会弹窗提示，可从 [Microsoft WebView2 页面](https://developer.microsoft.com/microsoft-edge/webview2/) 安装）。不需要 Python、Node.js、Visual Studio 或管理员权限。
- **启动**：把 exe 放到一个**普通本地目录**（例如 `%LOCALAPPDATA%\Programs\whale-pet\`）后双击。首次启动会把内嵌的 WebView2 SDK、页面和模型解压到 `%LOCALAPPDATA%\DaFeiYuPet\`，之后直接复用；壳程序从该目录加载，不写注册表以外的全局内容。
- **不要放在带 Low 完整性标签的目录运行**（本次开发机的 `D:\Doubao` 就是这种目录）。在这种目录运行时，Windows 可能拒绝把文件移入回收站或降级处理；安装到 `%LOCALAPPDATA%\Programs\whale-pet\`（并从这里创建桌面快捷方式）即可正常工作。本机的桌面快捷方式「大肥鱼桌宠」已指向这个安装副本。
- 单实例运行；重复启动会直接退出，不会再开一只。启动后出现在主屏右下角并保持置顶。
- **不联网**：模型、Live2D 渲染库、Cubism Core、页面和图标全部在 exe 内，运行时不请求任何 CDN，也没有更新检查、统计或登录。

### 文件校验（v1.5.1）

```text
dist\大肥鱼桌宠.exe
大小：4,472,832 字节
SHA-256：18D2F7EF1A10A89CBA96D90BF78CE2F8F21948372F1DAA776FD830EF9993B639
```

Release 附件 `DaFeiYuPet.exe` 是同一个文件；下载后可对照哈希。

---

## 能做什么

### 真实的 Live2D，会自己换姿势

- 模型来自 A8Chann 仓库中的「DS鼠控版 · DS鲸鱼娘」**c_0120**：Cubism 5，247 个参数、100 个部件、8 个动作组、44 个表情/装扮（情绪 20、配件 9、道具 15）。
- **7 个动作**：锤子、吹泡泡糖、鲸鱼喷水、掏手机、自拍、快速自拍、挤番茄酱；加上 Idle 共 8 个动作组。动作由模型自带的 `.motion3.json` 驱动，结束后回到待机。
- **44 个表情/装扮文件**：包括脸红、星星眼、爱心眼、墨镜、圆眼镜、方眼镜、猫猫/兔兔贴纸、头顶鲸、冒爱心、问号等；右键菜单可直接点播其中 33 个常用项（都有中文名字），「恢复原样」清除当前表情；其余道具类表情随动作与自动卖萌出现。
- **自动卖萌**：默认开启。没有操作时每 13–22 秒来一次，约 26% 是动作、其余是表情/装扮，并配一句台词；不会连续重复同一个动作。可以在右键菜单里关掉（开关状态会被记住）。
- **点击互动**：左键点她会冒出一句台词、换一个反应表情并冒爱心；台词包括「嗯？怎么啦？」「再戳我就要脸红啦！」等。
- 菜单里的「打个招呼」「摸摸头」「随机卖萌」可以随时点播；「回到右下角」把跑偏的窗口收回来。
- 窗口始终置顶，不提供取消置顶的开关。

### 白板桌与五只瓷碟音乐键（v1.5.0 起）

- **白板小桌**：恢复 v1.3.0 的模型自带白板桌（白板 `Part18` 挂在桌布 `Part35` 下、按键底组 `Part112` 下是旧快捷图标 `Part114`）：白板、蓝色边线和左下角的巴菲杯（`Part109`）都随模型保留；白板上旧的快捷键图标组、点菜板图标、键盘桌等常驻部件已隐藏，动作里的手机、番茄酱瓶、锤子等道具和模型自带的瞬间装饰仍会正常出现。
- **五只白瓷小碟**：音乐键做成摆在小桌上的五只白瓷小碟，从左到右依次是「网易云音乐」（红色音符）、「QQ 音乐」（绿色音符）、「上一首」、「播放/暂停」、「下一首」。当前播放源的小碟带对应的品牌色圆环；播放时中间小碟显示暂停图标，暂停时显示播放图标；鼠标悬停有文字提示，按下和忙碌时带轻微动画。不再显示频谱和可见的播放状态文字（读屏仍可读到隐藏的状态标签）。
- **站位与大小**：窗口基准改为 388×344（按 DPI 与 50%–200% 缩放等比变化；v1.4.0 的基准是 400×468），启动时直接贴住当前显示器工作区的右下角。模型相对 v1.3.0 视觉上放大约 1.26 倍（`fit` 0.1070、位置 `(160, 180.9)` 逻辑像素），五只小碟与模型一起缩放，不新增窗口、不常驻后台进程。
- **网易云音乐**：本机已安装并运行的网易云音乐（`cloudmusic.exe`）通过它自己的 `--webcmd=...` 命令接收上一首/播放/暂停/下一首；播放状态读取本地 `cloudmusic.elog` 尾部的 `native播放state` 与 `onPlayEnd` 记录，所以暂停、自然播完与切歌都能反映到按钮上。若切换源或点播放时它还没运行，会以最小化方式启动它再发命令。
- **QQ 音乐**：通过 Windows 系统媒体传输控件（SMTC）控制 QQ 音乐（`QQMusic.exe`）；`scripts/qq_media.ps1` 会被打进 exe，运行时按需解压到 `%LOCALAPPDATA%\DaFeiYuPet\qq_media.ps1`，每次查询或操作约 0.8 秒，不轮询。需要冷启动时同样以最小化方式启动。
- **播放源记忆**：当前播放源保存在 `HKCU\Software\DaFeiYuPet\MusicSource`（`netease` 或 `qq`，默认 `netease`），重启后仍控制同一个播放器。切换播放源只改变控制对象，**不会自动暂停另一个播放器**；如果两个客户端都在放，需要先手动暂停其中一个。
- **不弹窗、不抢焦点**：发命令或启动客户端前记录当前前台窗口；宿主用并行保护线程在发送/启动后立即把目标客户端主窗保持最小化，并把前台窗口还给原来的窗口（通常是桌宠）。网易云和 QQ 音乐都按此处理；QQ 的桌面歌词窗口保持用户原来的显示状态。
- **实测（本机安装副本）**：真实鼠标点击验证了网易云音乐与 QQ 音乐的播放/暂停、上一首、下一首，以及两个播放源之间的切换；控制期间网易云与 QQ 音乐主窗口都保持最小化、前台始终是桌宠；在 85% 与 100% 缩放下五只小碟均可准确命中，不超出屏幕；切换播放源并重启后仍保持所选源。测试结束后按用户“不要再测试放歌”的要求把两路都暂停，最终预览与拼图均为暂停态。音乐键不显示歌名、进度和音量。

### 锁屏 / 离开桌面自动休眠（v1.5.1 新增）

- **什么时候休眠**：Windows 会话锁定、断开（含远程桌面断开）时立即休眠；没有键鼠输入超过 **300 秒**（默认阈值）时也会休眠。判断依据是 Windows 的会话通知和全系统最后输入时间，不要求桌宠失去焦点。
- **休眠时做什么**：先通知页面停掉动画计时器、结束当前动作、隐藏气泡和干饭层，再隐藏 WebView2 与窗体，并调用 `CoreWebView2.TrySuspendAsync()` 挂起页面；同时回收一次托管内存。桌宠进程、托盘图标和播放源记忆都保留，不新增进程。
- **怎么唤醒**：解锁/重新连接、任意键鼠活动（含桌面或托盘操作）后恢复：`Resume()` 页面、显示 WebView2 和原位置的窗体，页面重新启动计时器并补偿休眠期间流逝的时间，动画节奏不会因为长时间挂起而乱掉。
- **实测效果**：本机安装副本以 `WHALE_PET_IDLE_PAUSE_SECONDS=7` 实测“输入停止→休眠→鼠标活动→唤醒”，日志完整记录 `away sleep request: idle-7s` → `away suspended ok=True isSuspended=True` → `away wake request: activity` → `away resumed` → `away awake`，唤醒后待机计时与画面正常；用 `WM_WTSSESSION_CHANGE`（7 锁屏 / 8 解锁、断开/重连同理）模拟实测立即休眠与恢复。休眠期间页面的 `debugState().sleeping` 为 `true`，唤醒后回到 `false`。
- **省多少**：休眠主要省的是渲染/动画和挂起页面的活跃状态，不是把 WebView2 的几百 MB 全还给系统。一次 3 进程对照中私有内存约 **399.2 → 386.8 MB**、工作集约 **396.5 → 385.7 MB**（约少 10–13 MB）；恢复后回到约 397–399 MB 私有内存。
- **测试开关**：`WHALE_PET_IDLE_PAUSE_SECONDS` 可改写空闲阈值（设为 `0` 关闭空闲休眠，仅用于测试，不要写进快捷方式或注册表）；默认 300 秒。锁屏/断开事件不受该变量影响。

### 拖动、大小与位置

- 按住她拖到任意位置；拖动结束后自动停止，不会掉出屏幕。
- **大小 50%–200%**：右键「大小」里有 50/60/70/80/90/100/110/120/130/140/150/175/200% 预设和 ±5% 微调；鼠标在她身上按住 **Ctrl + 滚轮** 每格缩放 5%（不按 Ctrl 的滚轮不会缩放）。
- 缩放后窗口会被收进当前显示器工作区；偏好写入 `HKCU\Software\DaFeiYuPet\Zoom`，重启后保持；自动卖萌的开关写入 `HKCU\Software\DaFeiYuPet\Auto`；音乐播放源写入同键下的 `MusicSource`。删除整个 `HKCU\Software\DaFeiYuPet` 键即可恢复默认。
- 系统缩放变化会在下次启动时按新 DPI 重新计算；运行中改系统缩放不会即时重排窗口（重启即可）。

### 拖文件或文件夹：打开，或者「吃掉」

把一个或多个文件/文件夹拖到她身上，会弹出一个小菜单：

1. **打开**：文件用系统默认程序打开，文件夹用资源管理器打开（最多 20 项）。没有默认程序的文件类型（例如本机的 `.txt`）会弹出 Windows 的「打开方式」选择框。
2. **删除（送进回收站，喂大肥鱼）**：文件移入 Windows 回收站（`Microsoft.VisualBasic.FileIO.FileSystem.DeleteFile` 的 `SendToRecycleBin`），文件夹则整体移入回收站（`FileSystem.DeleteDirectory` 的 `SendToRecycleBin`，连同内部子文件/子目录）；随后她端出大碗米饭、拿筷子一口一口吃，5.2 秒后说「吃光啦！好满足～」。回收站里的文件/文件夹仍可还原。
3. 点菜单外任意处取消。

说明与限制：

- 文件和文件夹可以混合拖入；单次最多 20 项（一个文件夹按一项计，不拆开统计），超出会提示。
- 打开/删除都在工作线程执行，不阻塞动画；成功/失败会有气泡提示。
- 干饭期间不响应点击和右键。
- 删除文件夹是把整个目录送进回收站（不逐个删除内容）；从回收站还原时内部文件会一起恢复。仍需从普通完整性的安装副本运行，Low 完整性目录下回收站可能失效。
- 实测（本机安装副本，v1.5.1）：含子目录的 `v151_folder_recycle` 拖入后点删除，原目录消失、回收站中出现同名文件夹；`v151_folder_open` 点打开后资源管理器定位到该目录；单文件 `v151_single_file.txt` 删除后在回收站中、且成功触发「啊呜啊呜——干饭中！」吃米动画；一次删除的记录为 `delete done count=1 failed=0`。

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

v1.5.1 仍是**真正的 Live2D 模型 + Chromium 内核（WebView2）**，没有为了音乐控制键或自动休眠再引入常驻进程；v1.3.0 起不再是 v1.2.0 的 600 KB 原生 GDI 小壳。画面和动作真实了，但内存也回到「现代 Web 运行时」的量级。以下是本机实测，不美化：

| 项目 | v1.5.1 实测（本机） |
|---|---|
| exe | **4,472,832 字节（约 4.27 MB）**，单文件内嵌全部资源 |
| 首次运行后 `%LOCALAPPDATA%\DaFeiYuPet\` | 本机实测约 **41.2 MB / 352 个文件**（WebView2 profile 随使用增长；解压出的 `qq_media.ps1` 2,646 字节、`web-*` 目录 5.22 MB / 67 个文件与日志也在其中） |
| 安装副本目录 `%LOCALAPPDATA%\Programs\whale-pet\` | 约 **9.43 MB / 69 个文件**（exe 4.27 MB、WebView2 Loader、解压出的 67 个 web 文件 4.98 MB） |
| 仓库中的 `web/` 原始素材 | 5,224,612 字节 / 67 个文件（约 4.98 MB）；其中 `c_0120.moc3` 2.12 MB、两张贴图 1.77 MB + 90 KB、44 个表情、8 个动作、vendor 渲染库 801 KB + Cubism Core 207 KB |
| 稳态内存（宿主 + WebView2 全部进程） | 3 个进程合计：私有内存约 **399–401 MB**，工作集约 **203–396 MB**（随采样时刻/系统压力波动较大）；空闲挂起一次对照为私有约 **386.8 MB**、工作集约 **385.7 MB**，比睡前少约 10–13 MB |
| 稳态 CPU | 约 **1.3 个 CPU 核心**（v1.5.0 同配置样本为 1.29–1.37 核；本机无独显、软件渲染）；空闲挂起时页面计时器停止，但未单独测长时间 CPU 平均值；按需查询 QQ 音乐状态时会短暂启动一次 PowerShell（约 0.8 秒） |
| 进程数 | 3 个：宿主进程 + WebView2 浏览器进程 + 崩溃报告进程 |

> 对比：v1.2.0 原生版约 4 MB 私有内存、14 MB 工作集、几乎 0 CPU，但它只能显示 v1.0 的平面贴图，**无法播 c_0120 的骨骼动作和 44 个表情**。真实 Live2D 必须接受这套运行时开销；这是当前方案下测到的最低内存配置，不是「比原生版更省」。v1.5.1 新增的离开桌面休眠只停掉页面与挂起 WebView2，能少约 10–13 MB 私有内存、让闲置动画不再跑，但不会把几百 MB 运行时大幅释放；峰值仍主要来自 WebView2，偶尔启动的 QQ 音乐辅助 PowerShell 会带来短时峰值。

**已做的省内存措施**（都在 `src/host/Program.cs` / `web/app.js` 里）：

- WebView2 以 `--single-process --disable-gpu --enable-low-end-device-mode` 等参数启动，只保留一个浏览器进程，使用软件渲染；`MemoryUsageTargetLevel.Low`，JS 堆上限 16 MB。
- 页面渲染分辨率 `resolution: 1`，帧率限制 30 FPS；模型渲染缓冲区只分配 64 MB；页面不加载任何外部字体或网络资源。
- 全部资源打进 exe，按内容哈希只解压一次，旧版本目录启动时清理。
- 音乐控制不轮询、不新增常驻进程：网易云状态只在点按钮或页面初始化时读取一次日志尾部；QQ 状态只在点按钮后按需调用一次辅助脚本。网易云日志读取与命令发送都在宿主线程池完成，不阻塞页面和动画。
- 锁屏/断开或空闲 300 秒时进入休眠：页面先停掉 ticker、结束当前动作并隐藏叠加层，宿主隐藏 WebView2 与窗体后调用 `TrySuspendAsync()` 挂起页面，再触发一次垃圾回收；唤醒时恢复页面并让动画计时器跳过休眠时长。该机制不新增进程，也不改写用户偏好。

**要更低 CPU 的取舍**：若你的机器更在意 CPU 而不是内存，可用环境变量 `WHALE_PET_BROWSER_ARGS` **整体替换**默认 Chromium 参数。本机实测去掉单进程/禁用 GPU 后（多进程 + GPU，`--enable-low-end-device-mode --disable-dev-shm-usage --no-sandbox --js-flags=--max-old-space-size=16 --optimize-for-size --disable-background-networking --mute-audio`），总工作集约 618 MB、私有约 506 MB，但 CPU 降到约 25% 单核；默认值优先照顾内存，所以保留低内存配置。改这个变量后内存会明显上升，不想折腾就用默认。

---

## 怎么做的

```text
whale_pet/
├─ dist/大肥鱼桌宠.exe      单文件成品（由 tools/build.ps1 生成）
├─ src/
│  ├─ host/Program.cs       WinForms + WebView2 组合式渲染宿主：透明窗口、鼠标/滚轮/拖放（文件与文件夹）、菜单、托盘、缩放持久化、单实例、音乐控制（网易云 webcmd/elog、QQ SMTC）、锁屏/离开桌面休眠
│  ├─ res/app.ico           应用图标
│  └─ webview2/             WebView2 SDK 1.0.4443.33（Core DLL + native loader，内嵌进 exe）
├─ web/
│  ├─ index.html / style.css / app.js    Live2D 页面、PIXI 舞台、气泡、点击/拖动/缩放、干饭表现、白板桌与五只瓷碟音乐键、sleep/wake 休眠钩子
│  ├─ model/                c_0120 模型：moc3、2 张贴图、8 个动作、44 个表情、CDI/physics、原始 README 与 LICENSE
│  ├─ vendor/               live2dcubismcore.min.js、live2d-vendor.js、A8Chann 的 LICENSE/NOTICE
│  └─ assets/               图标等页面素材
├─ scripts/qq_media.ps1     QQ 音乐 SMTC 辅助脚本（纯 ASCII，构建时内嵌，运行时按需解压）
├─ tools/build.ps1          唯一构建脚本：打包 web → csc 编译 → 内嵌资源
├─ assets/source.jpg        用户最初提供的 640×640 参考图
├─ docs/                    预览图 + 两份历史调研
├─ CHANGELOG.md / VERSION / AGENTS.md
```

- **窗口透明**：v1.3.0 没有用颜色键（颜色键的窗口会整体鼠标穿透），而是 `WS_EX_NOREDIRECTIONBITMAP` + WebView2 **CompositionController** + **DirectComposition** 把透明页面直接合成到窗口；因此透明区域能看见桌面，同时整块窗口都能接收点击、拖动和文件拖放。`WebView2` 的 `AllowExternalDrop=false`，文件拖放由 WinForms 的 OLE DropTarget 接收。透明合成不能在远程桌面/某些虚拟显卡环境保证效果，如遇黑底请更新显卡驱动或系统。
- **Live2D 运行时**：A8Chann 的 `live2d-vendor.js`（MIT）封装 PIXI + Cubism 4/5 框架；`live2dcubismcore.min.js` 取自 A8Chann 仓库的 `vendor/`（见其 NOTICE），**没有**在运行时从 CDN 加载。
- **动作/表情实现**：`window.pet.action(name)` 触发 7 个动作之一；表情由 `window.pet.expression(name)` 设置；Idle 时用模型自带的 idle 动作。干饭（端碗、筷子、米粒）由 `app.js` 的 DOM/CSS 叠加层和 Web Animations 在模型上完成，不新增模型文件。
- **音乐控制**：网易云音乐没有可用的 Windows SMTC，宿主改为启动 `cloudmusic.exe --webcmd=orpheus://<base64(JSON)>` 发送 `play` / `pause` / `next` / `previous`，并从 `%LOCALAPPDATA%\NetEase\CloudMusic\cloudmusic.elog` 尾部解码 `native播放state` 与 `onPlayEnd handle reason` 判断真实状态（日志写入有延迟，所以命令后会短暂轮询到状态变化或超时）；QQ 音乐只使用 SMTC，通过内嵌的 `qq_media.ps1` 操作，不向网易云发送媒体键。两个客户端在命令期间都由并行保护线程保持最小化（冷启动也使用最小化方式），宿主记录并恢复先前的前台窗口；QQ 音乐的「播放/暂停」先读取当前状态再决定发 Play 还是 Pause，并在结果显示滞后时重试几次。
- **文件/文件夹拖放**：`Program.cs` 的 `WndProc` 处理 `WM_DROPFILES` 之外的 OLE 拖放；`GetFilesFromDrag` 接受实际存在的文件或目录，随后在工作线程里调用 Shell（文件默认程序/资源管理器）打开，或调用 `FileSystem.DeleteFile` / `FileSystem.DeleteDirectory` 的 `SendToRecycleBin` 移入回收站；结果通过 `postMessage` 回到页面弹气泡。
- **离开桌面休眠**：宿主在构造时注册 `WTSRegisterSessionNotification` 并启动 1 秒定时器；收到锁屏/断开通知立刻休眠，通过 `GetLastInputInfo` 判断键鼠空闲（默认 300 秒），启动和唤醒后有一个等于阈值的短暂宽限期。休眠/唤醒由后台串行循环执行：JS `sleep` → `CoreWebView2Controller.IsVisible = false` → `Hide()` → `TrySuspendAsync()`（最多等 1.5 秒）→ 一次 `GC.Collect()`；恢复时 `Show()` → `Resume()` → `IsVisible = true` → JS `wake`。锁屏/断开通知优先级高于空闲倒计时。
- **单实例与退出**：命名 Mutex；退出时停止动画、释放 DComp/WebView2、移除托盘图标。

### 从源码重建

需要 Windows + .NET Framework 4.x（系统自带，`csc.exe` 位于 `%WINDIR%\Microsoft.NET\Framework64\v4.0.30319`）；如果只重建壳、不改页面，无需其他工具。

```powershell
# 先退出正在运行的桌宠（exe 被占用时链接会失败）
powershell -ExecutionPolicy Bypass -File tools\build.ps1
# 仅重新编译、跳过 web 重新打包（web 没变时更快）
powershell -ExecutionPolicy Bypass -File tools\build.ps1 -SkipWebZip
```

脚本把 `web/` 压成 `build/web-assets.zip`，把 Core、Loader、zip、图标和 `scripts/qq_media.ps1` 作为托管资源嵌进 `dist\大肥鱼桌宠.exe`（C# 5 + `/platform:anycpu`，使用系统自带的 `csc`）。输出文件大小和 SHA-256 会打印在控制台；发布时需同步更新本文与 CHANGELOG。修改 `web/`、`src/` 或 `scripts/` 后要重建 exe；文档图由开发机上的 `build/docs_shot.ps1` 配合临时渐变布景抓拍、裁切和拼图（Python 3 + Pillow 仅用于这一步，不是构建依赖）：

```powershell
# 文档图用 build/docs_shot.ps1 抓拍 1920×1080 屏幕，再由人工挑选、裁切、拼图；build/ 不入库
```

> 说明：v1.2.0 及更早的 Win32/GDI+ 原生实现（`src/app.cpp`、旧气泡素材与 `make_*.py`）已在 v1.3.0 移除，历史版本可从 git 标签 `v1.2.0` 查看。

---

## 已知限制

- **不是所有环境都能透明**：依赖 DWM 合成和 WebView2 CompositionController；远程桌面、部分虚拟机/云桌面可能只能看到不透明或黑底窗口。本机 Windows 11 实测正常。
- **内存/CPU 取舍**：见上；如果只想要极小内存，可以检出 v1.2.0，但画面是平面贴图，没有真实 Live2D 动作。
- **音乐控制的范围**：五只瓷碟只面向 Windows 桌面版网易云音乐（`cloudmusic.exe`）和 QQ 音乐（`QQMusic.exe`），不显示歌名、进度与音量，也不能调节音量；网易云依赖 `--webcmd` 与本地 `cloudmusic.elog`（若你的客户端版本改了命令或日志格式、关闭了日志、或安装在非标准位置，可能无法识别状态）；QQ 音乐依赖系统 SMTC，某些版本或未登录状态可能不暴露媒体会话。切换播放源不会暂停另一个播放器；如果两个客户端同时在播放，两边的声音会同时响。宿主会把目标客户端主窗保持最小化，但个别客户端版本或系统策略在冷启动瞬间仍可能在任务栏显示按钮或短暂激活；本机实测不弹窗抢占前台。
- **未签名 exe**：首次运行可能触发 SmartScreen 提示；请核对上面的 SHA-256 后选择「仍要运行」。
- **回收站的限制**：从带 Low 完整性标签的目录运行、或回收站被策略禁用时，删除可能失败或降级为直接删除。请从 `%LOCALAPPDATA%\Programs\whale-pet\` 或普通目录运行；删除前会弹出确认菜单，不会在拖入时立即删除。
- **文件夹删除的限制**：文件夹是整体移入回收站（不拆开逐项删除），还原时内部内容一起恢复；单次最多 20 项（文件与文件夹合计）；网络上不存在的路径、只读/被占用导致回收站操作失败时会弹气泡提示，不会回退成永久删除。
- **离开桌面休眠的限制**：默认 300 秒空闲才触发；锁屏/断开事件依赖系统 `WM_WTSSESSION_CHANGE`，本机用发送会话消息模拟验证，未做一次真实的物理锁屏/远程断开全流程；休眠只少约 10–13 MB 私有内存，不会关闭 WebView2 的几百 MB 运行时；`WHALE_PET_IDLE_PAUSE_SECONDS` 仅用于测试，正常启动不要设置。
- **默认打开程序缺失**：本机 `.txt` 没有默认程序，会显示 Windows 的「打开方式」选择框；其他类型遵循系统默认关联。
- **多显示器**：缩放/Save 以当前显示器工作区为边界；跨不同 DPI 显示器迁移窗口未做逐显示器热切换，重启后会按启动时 DPI 生成。相对位置偏好不保存（每次启动在右下角），只保存大小、自动卖萌开关和音乐播放源。
- **窗口始终置顶**：不提供取消置顶；全屏独占游戏或 DRM 视频之上可能被盖住，退出全屏即可。
- **表情一次一个**：菜单里的表情/装扮调用模型表情管理器，选中新的会替换旧的（不是多槽位同时叠加）；「恢复原样」可清除。
- **测试范围**：以上交互在本机（1920×1080、125% 缩放、WebView2 159.0.4402.78、Windows 11）实测；其他分辨率/DPI/Windows 版本未逐一验证。交互测试采用 DPI-aware 屏幕抓拍 + 真实鼠标/键盘注入 + 应用日志 + 网易云日志/QQ SMTC 查询 + 回收站实查完成。v1.5.1 的休眠/唤醒用 `WHALE_PET_IDLE_PAUSE_SECONDS` 缩短阈值并发送 `WM_WTSSESSION_CHANGE` 模拟锁屏/解锁，文件夹删除与打开通过普通完整性目录中的拖放助手实测。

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
- **本项目的宿主封装、界面交互与音乐控制代码**（`src/host/Program.cs`、`web/index.html`、`web/style.css`、`web/app.js`、`scripts/qq_media.ps1` 中的自写部分）：MIT；与第三方代码/美术相互独立，不改变它们的许可。
- 本仓库对模型的使用方式：将公开的 c_0120 模型（moc3、贴图、动作、表情等）原样集成进桌面壳，没有修改骨骼、贴图或动作数据；新增的是窗口合成、输入、文件夹/消耗互动、缩放与页面 UI。角色与模型版权仍归原作者，若你二次分发或改编，请保留署名、注明修改、保持非商业与相同协议。

**图片来源**：用户最初提供的 640×640 同人参考图已保存为 `assets/source.jpg`，仅用于说明项目缘起；实际运行时显示的是上述 c_0120 Live2D 模型。

**参考与致谢**：模型与运行库来自 [A8Chann/dsh-pet-live2d](https://github.com/A8Chann/dsh-pet-live2d)；其他社区同款与建模数据考据见 [`docs/模型调研.md`](docs/模型调研.md)（含许可与来源链接），动作与缩放设计参考见 [`docs/动作与缩放调研.md`](docs/动作与缩放调研.md)。这两份文档记录的是 v1.0/v1.2 时期的调研过程，部分“原生实现”描述已过时，仅作历史存档。

---

## 更新记录

- **v1.5.1**（2026-12-28）：拖入的文件夹现在可以打开或整体送进回收站删除，单文件删除与干饭动画回归通过；锁屏/断开或空闲 300 秒自动休眠（停 ticker、隐藏 WebView2 与窗体、`TrySuspendAsync` 挂起页面），解锁/键鼠活动后恢复并补偿动画计时；默认版本号规则改为每次只加 `0.0.1`（用户 m07994 要求，“默认不戴墨镜”一项本轮未做）。完整说明见 [`CHANGELOG.md`](CHANGELOG.md)。
- **v1.5.0**（2026-12-28）：恢复 v1.3.0 的模型自带白板小桌与巴菲杯，把音乐控制改成摆在桌上的五只白瓷小碟（网易云音乐、QQ 音乐、上一首、播放/暂停、下一首）；窗口基准收紧到 388×344，模型保持右下角放大站位；网易云与 QQ 音乐在启动和播放控制期间保持最小化、把前台还给原窗口，不再弹出或恢复客户端窗口；内嵌版本号、README、预览图和拼图同步更新。完整说明见 [`CHANGELOG.md`](CHANGELOG.md)。
- **v1.4.0**（2026-12-28）：模型放大并贴住工作区右下角；旧白板学习桌替换为桌角音乐控制条，可切换网易云音乐 / QQ 音乐，支持上一首、播放/暂停、下一首，记住播放源；网易云用 `--webcmd` + `elog` 状态，最小化时控制后自动恢复前台与最小化；QQ 音乐用 SMTC 辅助脚本按需控制；补全 README、预览与拼图。完整说明见 [`CHANGELOG.md`](CHANGELOG.md)。
- **v1.3.0**（2026-12-28）：真 Live2D c_0120 模型、8 动作组 / 44 表情、透明组合式窗口、点击/拖动/Ctrl+滚轮自由缩放、文件拖入打开/回收站删除、5.2 秒干饭动画、本地全量运行时。破坏性变化：原生 GDI 实现移除，内存从 ~4 MB 升到 ~0.4 GB（详见 CHANGELOG 与“资源占用”）。完整说明见 [`CHANGELOG.md`](CHANGELOG.md)。
- v1.2.0：自然待机、8 种表演、自由缩放（原生版，历史版本）。
- v1.1.0：文件拖入、回收站删除与干饭动画。
- v1.0.0：首个原生桌宠版本。

维护与发布规则见 [`AGENTS.md`](AGENTS.md)。
