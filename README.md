# 大肥鱼桌宠

![大肥鱼桌宠预览](docs/preview.png)

用一张 640×640 的 Q 版「大肥鱼」贴图做的 Windows 桌面宠物：蓝色长发的鲸鱼女仆，保留了原图的白色轮廓、金色光环和星星，去掉了底部的「鱼爱世人」字样并柔化了裙摆收尾。她没有用 Live2D/Electron，而是一个 **约 607 KB、单文件、双击即用** 的原生 Win32 小程序。

她不再一直摊手歪头：安静时会轻轻呼吸、慢摇、**自然眨眼和歪头张望**；会**吃一大碗米饭**，还会伸懒腰、转圈圈、跳舞、打盹、躲猫猫、蹦蹦跳、摇呀摇和东张西望共 8 种表演。把文件拖到她身上，她会问你要**打开**还是**移到回收站**；右键「大小」或在她身上按住 **Ctrl + 滚轮**，可以在 50%–200% 之间自由缩放并自动记住。动作见 [`docs/actions.jpg`](docs/actions.jpg)、[`docs/idle.jpg`](docs/idle.jpg)。

仓库里已经带了编译好的 [`dist/大肥鱼桌宠.exe`](dist/大肥鱼桌宠.exe)；仓库地址：<https://github.com/moyinxiaoku/whale-pet>。

**当前版本：v1.2.0**（2026-12-28）｜完整更新记录见 [`CHANGELOG.md`](CHANGELOG.md)。版本号遵循语义化版本；每次改动都会同步更新 `VERSION`、`CHANGELOG.md`，推送 `main` 并生成对应 tag 与 GitHub Release，维护约定见 [`AGENTS.md`](AGENTS.md)。

## 马上用

- **这台电脑**：直接双击桌面快捷方式 **大肥鱼桌宠**。它指向 `%LOCALAPPDATA%\Programs\whale-pet\大肥鱼桌宠.exe`（与仓库里的 [`dist/大肥鱼桌宠.exe`](dist/大肥鱼桌宠.exe) 是同一份文件，见下面的回收站说明）。
- **从 GitHub 下载**：把 [`dist/大肥鱼桌宠.exe`](dist/大肥鱼桌宠.exe) 下载到普通目录（下载、桌面、文档等），双击即可，绿色免安装；每个版本的 GitHub Release 都附带同一个成品（附件名为 `DaFeiYuPet.exe`，避免中文文件名在部分环境下载出错，内容与 `dist\大肥鱼桌宠.exe` 完全一致）。不需要 Python、Node、.NET 运行时或任何 VC 运行库；**只运行这一个 exe 就够了**，其余目录都是文档、源码和重建素材。
- 没有设置开机自启。需要的话，右键 exe →「创建快捷方式」，再把快捷方式复制到 `Win+R` → `shell:startup` 打开的文件夹里即可。
- 同一时间只开一只（单实例保护）；再次运行不会多开。
- 程序未做代码签名，首次运行若被 SmartScreen 拦下，点「更多信息 → 仍要运行」即可。

> **关于回收站和本机的 `D:\Doubao`**：这是一个带 Low 完整性标签的沙箱工作区，在这里编译/保存出来的 exe 也带低完整性。低完整性进程调用 Windows 回收站会被静默拒绝（API 返回成功，文件却被直接永久删除）。所以本机的桌面快捷方式和实际运行副本放在 `%LOCALAPPDATA%\Programs\whale-pet\`，**请不要把 `D:\Doubao\whale_pet\dist\大肥鱼桌宠.exe` 当作本机的日常运行入口**。从 GitHub 下载到普通目录运行没有这个问题；本机用安装副本删除 `D:\Doubao` 里的文件也已实测能正常进入回收站。

## 怎么玩

| 操作 | 她会做什么 |
|---|---|
| 左键点她 | 摸摸头：跳一下，随机说 1 句（不会连着重复），冒出爱心、星星或小水泡 |
| 按住拖动 | 整只跟着鼠标走，身体会按拖动速度倾斜；松手后弹一下，说「飞起来啦～接住我！」 |
| **把文件拖到她身上** | 弹出菜单，可选择「打开文件」「删除文件（移到回收站）」或取消；见下文 |
| **Ctrl + 滚轮**（鼠标在她身上） | 每滚一格放大/缩小 5%，范围 50%–200%；鼠标指向的位置保持不动 |
| 右键她 | 打开菜单，见下；「大小」里可点选预设或 ±5% 微调 |
| 屏幕右下角待机 | 轻轻呼吸、缓慢重心摇摆、每隔几秒眨眼、不时歪头张望，默认总在其他窗口前面，但不会抢键盘焦点；空闲时还会自己表演 |

### 拖入文件：打开或移到回收站

- 从资源管理器（或桌面）把一个/多个文件拖到她身上，松手后会弹出菜单，顶部显示收到 1 个还是几个文件。
- **打开文件**：用系统默认程序逐个打开（`ShellExecuteW`）；菜单本身选择即确认。
- **删除文件（移到回收站）**：用 Windows Shell 的 `IFileOperation` 配合 `FOFX_RECYCLEONDELETE` 移到回收站；菜单选择即确认，没有第二层弹窗。删除成功她会端出大碗米饭吃光，并说「吃光啦！好满足～」。
- 支持一次最多 **20 个文件**；超过 20 个或拖入文件夹时会被拒绝并冒出对应气泡。多个文件只弹一次菜单。
- 打开和删除都在后台线程执行，不会卡住她的动画；文件操作进行中不会接收新的拖放。**删除后想找回，请到 Windows 回收站还原**；网络位置、部分可移动盘本身没有回收站，删除前请留意。
- 如从低完整性目录启动（见上面的提示），回收站可能失效，请改用普通目录里的副本/快捷方式。

### 表演时间

| 动作 | 她会做什么 |
|---|---|
| 伸个懒腰 | 身体拉长、手向两边伸开，再舒服地抖一下 |
| 转圈圈 | 快速转两圈，甩出小星星 |
| 跳个舞 | 左右摇摆打节拍，头上冒出音符 |
| 打个盹儿 | 放慢呼吸、闭眼浮窗，飘出 Zzz，几秒后醒来 |
| 躲猫猫 | 缩到小云朵后面只露眼睛，再探出来喊「找到你啦！」 |
| 蹦蹦跳 | 原地开心地连蹦两下，每次落地冒星星 |
| 摇呀摇 | 像海草一样慢慢地左右摇，节拍点冒音符；比跳舞更慢更松弛 |
| 东张西望 | 先往左探身张望，再转到右边，左右各冒一次小星星 |
| 干饭 | 只有拖文件删除成功后才触发：端起米饭碗，用筷子吃 5 口，约 8 秒 |

**安静待机**时她也不会僵着：呼吸是 3.8 秒一个周期；每 2.4–6.2 秒自然眨眼一次（约 18% 概率补一次连眨）；每 5.5–10.5 秒左右轮换着歪头张望 1.6–2.1 秒；身体还有两个不同周期的慢摇。点击、拖动、散步、吃饭、表演都会打断这些微动作，结束后重新计时。眨眼用一张 160×80 的闭眼覆盖层实现，张望是整体倾斜/位移，不新增逐帧图片。

这些动作和节奏参考了哪些同款桌宠、为什么选它们，记录在 [`docs/动作与缩放调研.md`](docs/动作与缩放调研.md)。

### 自由调整大小

- **右键 → 大小**：50%、75%、100%、125%、150%、200% 六个预设，以及「缩小 5%」「放大 5%」「恢复 100%」。当前档位会打勾，到 50%/200% 时对应方向置灰。
- **Ctrl + 滚轮**：鼠标停在桌宠上按住 Ctrl 滚动，每格变 5%，可连续细调到 50%–200% 之间的任意 5% 档；不按 Ctrl 的滚轮不会改变大小。
- **缩放锚点**：菜单预设保持脚底位置基本不动；Ctrl+滚轮时保持鼠标指向的那一点不动；缩放后的窗口会自动收进当前显示器的工作区。
- **记忆**：大小偏好只保存一个整数到 `HKCU\Software\DaFeiYuPet\Zoom`（DWORD，50–200，默认 100）；重启后自动恢复，删掉这个值就回到 100%。注册表里不会存任何别的设置。注意：本机沙箱 `D:\Doubao` 里的 exe 带 Low 完整性，写这个注册表值会被系统拒绝，这也是本机要运行 `%LOCALAPPDATA%\Programs\whale-pet\` 安装副本的另一个原因。
- 缩放不新增素材：只按新尺寸重建 DIB 画布，再把同一套贴图/粒子按比例绘制；实际像素 = 逻辑尺寸 × 系统 DPI × 偏好百分比 / 100。

右键菜单：

- **摸摸头**：跳一下并随机回一句。
- **送她一颗爱心**：比心 + 满屏小爱心。
- **去散散步**：自己沿屏幕底部走一段再停下，说「出去散散步，马上回来～」。
- **回到右下角**：飞回默认的家。
- **表演时间**：子菜单可点播「伸个懒腰」「转圈圈」「跳个舞」「打个盹儿」「躲猫猫」「蹦蹦跳」「摇呀摇」「东张西望」，底部是勾选项「自动表演」。自动表演默认开启，待机且没有气泡/粒子/拖动/干饭时每 **16–30 秒** 按权重随机挑一个表演，同一个动作不会连续出现两次，自动时有约 45% 概率配气泡；关闭后只在你点播时表演。干饭期间点播项会暂时置灰。
- **大小**：子菜单包含 50%–200% 预设和 ±5% 微调，见上文。
- **总在最前**：勾选状态表示当前置顶；取消后可以被其他窗口正常盖住。
- **关于**：显示形象来源、模型考据、新玩法和许可说明。
- **退出**：完全退出（不驻留后台）。

如果系统托盘允许，她会有一个小图标：左键点托盘图标 = 回到右下角，右键 = 打开菜单。受限的桌面环境里托盘图标可能不出现，这时直接右键她本人即可。

## 资源占用（本机实测）

| 项目 | 实测值 |
|---|---|
| 磁盘（全部运行时文件） | **621,056 字节 ≈ 606.5 KiB**（约 607 KB），只有一个 exe；整个项目目录（含文档、源码、原图，未压缩，不含 `.git` 与构建缓存）约 **2.4 MB**（2.32 MiB） |
| 空闲私有内存 | **≈ 4 MB**（最终版启动空闲实测 3.96 MB；连续互动/自动表演后实测约 4.2–4.7 MB） |
| 空闲工作集（任务管理器「内存」同量级） | **≈ 13.7 MB**（不同 DPI/会话下 13.4–15.0 MB） |
| 线程 / 句柄 | 2–5 个线程（系统按需创建工作线程）/ 约 168 个句柄 |
| 空闲 CPU | 约 **10–11% 单核**（最终版 15 个 1 秒样本中位数 10.9%、区间 4.7–12.5%，22 FPS 待机刷新；自动表演时会短暂升到约 17–27%；即约 1% 的 12 核总占用） |
| 互动时 CPU | 约 **0.3 核**（38 FPS 刷新，几秒后回到空闲水平；干饭/跳舞/转圈时因粒子较多会短暂更高） |
| 依赖 | 仅 Windows 自带系统 DLL（`GDI32`、`gdiplus`、`USER32`、`SHELL32`、`ole32`、`combase`、`IMM32`、`KERNEL32`、`msvcrt` 等），无第三方运行库 |
| 网络 / 注册表 / 安装 | 无网络请求、不装服务、不留配置文件；只在调整大小后写 `HKCU\Software\DaFeiYuPet\Zoom` 一个整数，不设开机自启 |

省资源的关键取舍：

- **不做 Live2D**：Live2D 模型和运行时本身就要几十 MB；原贴图也不是 Live2D 资产。直接用静态贴图 + 程序内的呼吸、眨眼、张望、跳跃、旋转、拖拽倾斜、粒子、29 句字体气泡和程序姿势/动作，保持很小。
- 只用 **GDI+ 解码内嵌 PNG**，绘制和合成都走纯 CPU 的预乘 alpha 位图；没有 GPU 依赖。
- 29 张气泡 PNG（含动作台词与缩放提示共 29 句）以小号压缩 PNG 按需解码，描边和字体只参与生成阶段；睡觉/自然眨眼复用一张 160×80 的闭眼浮层贴图。
- 待机时把刷新放慢到 22 FPS，有气泡/粒子/跳跃/表演/散步/拖动时才切回 38 FPS；自然待机只在同一张图上做整体呼吸、倾斜、位移和闭眼叠层，自动表演有 16–30 秒间隔且不连续重复，不会一直动。
- 用 `ImmDisableIME(-1)` 禁止输入法注入：桌宠不需要打字，禁用后避免了搜狗等输入法在窗口激活时注入 DLL 带来的额外内存。
- 启动时只尝试注册一次托盘图标，不做定时重试（实测重试会反复注入资源管理器托盘组件、把工作集撑大）。
- 文件操作交给系统 Shell 组件按需工作，自己只保留一个轻量工作线程和极小队列；打开/删除期间主循环持续渲染，不会被阻塞。

## 她的形象与「真实建模数据」

网上没有这张 Q 版贴纸的公开原始模型。它是社区二创的 **DeepSeek 鲸鱼娘** 同人 Q 版，不是 DeepSeek 官方立绘。可考的创作链是：

- 角色/形象原作：**上善无形**（DeepSeek 鲸鱼娘社区二创）；
- 女仆装二创：**ZipZipPipe**；
- 最知名的 Live2D 建模：B 站 **@氵六青**（即社区所称「DS鼠控版 c_0120」），**CC BY-NC-SA 4.0**；
- 本程序使用的是你发来的 Q 版贴图，按你的要求去掉「鱼爱世人」四字；未使用上述 Live2D 模型、贴图或动作文件。

**具体建模数据、同类模型对比与来源链接都整理在 [`docs/模型调研.md`](docs/模型调研.md)**，包括：

- `c_0120` 实测：1 个 `.moc3`（2,119,552 字节）、2 张贴图、247 个参数、28 个参数组、100 个部件、22 组物理、44 个表情、8 组动作；
- 其他公开的鲸鱼娘/大肥鱼模型：YJackie-Li 的 `DeepSeek-chan`、hzbill 的「大肥鱼」、guxixi278 的 Live2D、mefist 的代码绘制桌宠、richray666 的像素桌宠等，各自的分辨率、表情数、许可和再分发限制；
- 为什么没有直接跑现成项目：Electron 版运行时约 190 MB、Tauri/DSH 桌面壳版依赖 WebView2/DSH 且模型授权为 CC BY-NC-SA、有的仓库没有明确的再分发许可。

由最终 exe 离屏渲染的状态与动作图：[`docs/states.jpg`](docs/states.jpg)（待机、问好、被摸、比心）、[`docs/idle.jpg`](docs/idle.jpg)（安静待机、自然眨眼、歪头张望）、[`docs/actions.jpg`](docs/actions.jpg)（伸懒腰、转圈圈、跳舞、打盹、躲猫猫、蹦蹦跳、摇呀摇、东张西望、干饭九宫格）。

## 目录结构

```
whale_pet/
├─ AGENTS.md / CHANGELOG.md / VERSION  ← 维护约定、更新日志、当前版本
├─ .gitignore               ← 忽略 build/、assets/work/、日志
├─ dist/大肥鱼桌宠.exe      ← 交付物，唯一需要保留的运行时文件
├─ README.md                ← 你正在看的说明
├─ docs/
│  ├─ 模型调研.md            ← 建模数据、对比、来源
│  ├─ 动作与缩放调研.md      ← 同款桌宠动作/缩放机制与参考来源
│  ├─ preview.png           ← 预览图
│  ├─ states.jpg            ← 四种状态图
│  ├─ idle.jpg              ← 自然待机三联图
│  └─ actions.jpg           ← 八种表演 + 干饭九宫格
├─ src/
│  ├─ app.cpp               ← 全部程序逻辑（Win32 + GDI+ 解码 + 内嵌资源 + 文件操作 + 表演 + 缩放）
│  ├─ app.rc / resource.h   ← 资源脚本：PNG、ICO 资源
│  └─ res/                  ← 生成的内嵌素材（pet/fx/sleep/bubble_00..28/app.ico）
├─ tools/
│  ├─ build.ps1             ← 一键编译（可选 -RebuildAssets 连素材一起重建）
│  ├─ make_cutout.py        ← 从 assets/source.jpg 抠出透明贴图
│  ├─ make_assets.py        ← 缩放贴图、生成特效/29 句气泡/sleep.png/ICO
│  ├─ make_preview.py       ← 从 exe 取 19 帧离屏快照并拼文档预览图
│  └─ preview_raw.py        ← 把 DSHP 原始帧压到测试背景上
└─ assets/
   └─ source.jpg            ← 你提供的原图（640×640，仅重建素材时需要）
```

`research/` 里曾下载的 403 MB 原始仓库、压缩包和解压文件在调研结论写入文档后已清理，避免浪费磁盘；需要的出处和数字都在文档里。`build/` 和 `assets/work/` 是重建/生成预览时的临时目录，可随时删除。

## 重新编译 / 换素材

构建依赖（仅重建时需要，运行时不依赖）：

- MinGW-w64：`g++` + `windres`（本机在 `D:\w64devkit\bin`，脚本也会从 PATH 找）；
- 仅当使用 `-RebuildAssets` 时还需要 Python 3 + Pillow + numpy，以及 Windows 自带的 `STHUPO.TTF` 华文琥珀字体和微软雅黑字体。

```powershell
# 只重新编译 C++（约 2 秒）
powershell -ExecutionPolicy Bypass -File tools\build.ps1

# 从原图重抠像 → 重新生成全部内嵌素材 → 编译
powershell -ExecutionPolicy Bypass -File tools\build.ps1 -RebuildAssets
```

**重新编译前先退出正在运行的桌宠**：exe 正在被占用时链接器会报 `cannot open output file ... Permission denied`。退出方法：右键她 →「退出」。

构建只更新 `dist\大肥鱼桌宠.exe`。**这台电脑上**请再把新 exe 复制覆盖运行副本并重新启动（否则桌面快捷方式运行的还是旧副本）：

```powershell
$dst = Join-Path $env:LOCALAPPDATA 'Programs\whale-pet\大肥鱼桌宠.exe'
Copy-Item -LiteralPath 'dist\大肥鱼桌宠.exe' -Destination $dst -Force
Start-Process -FilePath $dst -WorkingDirectory (Split-Path $dst)
```

只重新生成 README 预览图（需要先有 `dist` 里的 exe 和带 Pillow 的 Python；脚本会让 exe 自己输出 19 帧离屏快照到 `build\snapshots`，再拼成 `docs/preview.png`、`docs/states.jpg`、`docs/idle.jpg`、`docs/actions.jpg`）。如果 `python` 不在 PATH，可用任意带 Pillow 的 Python；本机示例是 DSH 自带的解释器（`build.ps1 -RebuildAssets` 也会自动找到它）：

```powershell
& "$env:USERPROFILE\.dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe" tools\make_preview.py
```

自定义入口：

- 气泡文案与名字在 `tools/make_assets.py` 的 `PHRASES`；字体、尺寸、颜色也在该文件。
- 抠像阈值、底部裁切范围在 `tools/make_cutout.py` 的 `main()` 里。
- 动作幅度、待机 FPS、菜单、窗口尺寸在 `src/app.cpp`；`LOGICAL_W/LOGICAL_H` 为 400×366 逻辑窗口，默认偏好 100%，实际窗口再乘系统 DPI（本机 125% 缩放与 100% 偏好下为 500×458 像素）。`--snapshot`、`--shot 0..18` 是给 `make_preview.py` 用的离屏测试入口；`--zoom N` 可在测试时临时指定 50–200 的缩放偏好而不读注册表。

## 已知限制

- 她是静态 Q 版抠像 + 程序动画，**不是 Live2D**：没有参数化眼球追踪、口型、多套服装或动作捕捉；眨眼和打盹复用同一张闭眼浮层，张望/摇摆/蹦跳是整体变换加粒子，这是为了把单文件压到 0.61 MB 而做的取舍。缩放也只是按新尺寸重采样同一套贴图，放到最大时线条会比原生 4K 素材软。
- 文件打开/删除依赖 Windows Shell；删除只进回收站，不提供永久删除，也没有撤销按钮（请到回收站还原）。网络位置、部分可移动盘没有回收站；文件名过长或路径特殊时系统可能拒绝操作。以管理员身份运行的程序窗口不能把文件拖进普通权限的桌宠（Windows UIPI 限制）。
- **本机请运行快捷方式或 `%LOCALAPPDATA%\Programs\whale-pet\大肥鱼桌宠.exe`，不要直接双击 `D:\Doubao\whale_pet\dist` 里的 exe**：`D:\Doubao` 工作区带 Low 完整性标签，从那里运行时 Windows 会在文件删除时静默绕过回收站（界面提示成功但文件被永久删除），缩放偏好也写不进注册表。直接运行从 GitHub/普通目录下载的 exe 不受此影响。
- 默认置顶。全屏游戏、独占全屏播放器或 DRM 视频的置顶层可能盖住她（本机全屏播放爱奇艺时，屏幕抓取里就没有把桌宠叠上去；窗口命中测试显示她仍在最上层）。退出全屏、按 `Alt+Tab` 切回桌面，或在菜单里取消「总在最前」后再置顶，即可恢复可见。
- 屏幕分辨率或系统缩放比例在运行中改变时，窗口大小与位置不会自动重算；重启桌宠即可按新 DPI 生成窗口。桌宠自身的大小偏好（50%–200%）则随时生效，不受此限制。
- 未签名 exe 在别的电脑上可能触发 SmartScreen；从陌生位置拷贝运行时请确认文件哈希与本文档记录一致。
- 托盘图标依赖桌面会话是否允许 `Shell_NotifyIcon`；受限环境里可能不显示，右键桌宠本体仍可打开完整菜单。
- 字体使用系统的华文琥珀与微软雅黑；若要在缺少这些字体的 Windows 上**重建素材**，需要先改 `make_assets.py` 的字体路径。运行成品 exe 不需要字体文件，已全部烘焙为位图。
- 缩放注册表写入失败（例如被组策略限制、或像本机工作区副本那样处于 Low 完整性）时，本次运行内缩放仍有效，但不会跨重启保存；正常从 GitHub/桌面目录运行不受影响。
- 仅供个人非商业使用；角色与插画版权归原作者所有，本项目不包含任何 Live2D 模型文件或第三方运行时。

## 文件校验

最终 exe：`dist\大肥鱼桌宠.exe`，621,056 字节，SHA-256：

```
91744C112334578EE5924065ABC757C52079B2B8278C575EE239DE4F8F0CF810
```

## 来源链接

- [A8Chann/dsh-pet-live2d](https://github.com/A8Chann/dsh-pet-live2d) — DSH Web GUI Live2D 插件，附 DS鼠控版 c_0120
- [Andersen216/dsh-whale-girl-live2d](https://github.com/Andersen216/dsh-whale-girl-live2d)
- [qianqu99/whale-pet](https://github.com/qianqu99/whale-pet) — Electron 独立桌宠
- [readyplayer-qi/dsh-dafeiyu-hd](https://github.com/readyplayer-qi/dsh-dafeiyu-hd) — 1280×720 逐帧 HD 版
- [YJackie-Li/DeepSeek-chan](https://github.com/YJackie-Li/DeepSeek-chan) — 另一套 Live2D 鲸鱼娘
- [guxixi278/dafeiyu-live2d](https://github.com/guxixi278/dafeiyu-live2d)
- [TreapGoGo/deepseek-whale-girl](https://github.com/TreapGoGo/deepseek-whale-girl)
- [1190fasheqi/dafeiyu-pet](https://github.com/1190fasheqi/dafeiyu-pet)
- [GHSYES/dsh-whale-girl-pet](https://github.com/GHSYES/dsh-whale-girl-pet)

动作自然度与缩放机制的参考项目（仅参考设计与交互思路，没有复制代码或素材）：

- [gugugaga1919/dsh-pet-live2d-mod](https://github.com/gugugaga1919/dsh-pet-live2d-mod) — 多层呼吸、周期性张望的节奏
- [LorisYounger/VPet](https://github.com/LorisYounger/VPet) — 多状态/多动作桌宠养成的动作组织方式
- [ayangweb/BongoCat](https://github.com/ayangweb/BongoCat)、[Chingyim/Clack-Clack](https://github.com/Chingyim/Clack-Clack) — 节拍感摇摆与轻量反馈
- [CluelessCatBurger/wl_shimeji](https://github.com/CluelessCatBurger/wl_shimeji)、[Shijima-Qt/shijima-qt](https://github.com/Shijima-Qt/shijima-qt) — look / jump 等自然动作池
