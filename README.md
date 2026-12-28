# 大肥鱼桌宠

![大肥鱼桌宠预览](docs/preview.png)

用一张 640×640 的 Q 版「大肥鱼」贴图做的 Windows 桌面宠物：蓝色长发的鲸鱼女仆，保留了原图的白色轮廓、金色光环和星星，去掉了底部的「鱼爱世人」字样并柔化了裙摆收尾。她没有用 Live2D/Electron，而是一个 **341 KB、单文件、双击即用** 的原生 Win32 小程序。

仓库里已经带了编译好的 [`dist/大肥鱼桌宠.exe`](dist/大肥鱼桌宠.exe)；制作这台电脑上也已启动验证，并放好了桌面快捷方式（快捷方式不在仓库中，需要时按下面的方法自己创建即可）。仓库地址：<https://github.com/moyinxiaoku/whale-pet>。

**当前版本：v1.0.0**（2026-12-28）｜完整更新记录见 [`CHANGELOG.md`](CHANGELOG.md)。版本号遵循语义化版本；每次改动都会同步更新 `VERSION`、`CHANGELOG.md`，推送 `main` 并生成对应 tag 与 GitHub Release，维护约定见 [`AGENTS.md`](AGENTS.md)。

## 马上用

- 直接双击仓库里的 [`dist/大肥鱼桌宠.exe`](dist/大肥鱼桌宠.exe)（本机已放在 `D:\Doubao\whale_pet\dist\`，桌面上也有快捷方式 **大肥鱼桌宠**）。
- 没有设置开机自启。需要的话，右键 `dist\大肥鱼桌宠.exe` →「创建快捷方式」，再把快捷方式复制到 `Win+R` → `shell:startup` 打开的文件夹里即可。
- 绿色免安装，不需要 Python、Node、.NET 运行时或任何 VC 运行库；**只运行这一个 exe 就够了**，其余目录都是文档、源码和重建素材。
- 同一时间只开一只（单实例保护）；再次运行不会多开。
- 程序未做代码签名，首次运行若被 SmartScreen 拦下，点「更多信息 → 仍要运行」即可。

## 怎么玩

| 操作 | 她会做什么 |
|---|---|
| 左键点她 | 摸摸头：跳一下，随机说 1 句（不会连着重复），冒出爱心、星星或小水泡 |
| 按住拖动 | 整只跟着鼠标走，身体会按拖动速度倾斜；松手后弹一下，说「飞起来啦～接住我！」 |
| 右键她 | 打开菜单，见下 |
| 屏幕右下角待机 | 轻轻上下浮动、呼吸起伏，默认总在其他窗口前面，但不会抢键盘焦点 |

右键菜单：

- **摸摸头**：跳一下并随机回一句。
- **送她一颗爱心**：比心 + 满屏小爱心。
- **去散散步**：自己沿屏幕底部走一段再停下，说「出去散散步，马上回来～」。
- **回到右下角**：飞回默认的家。
- **总在最前**：勾选状态表示当前置顶；取消后可以被其他窗口正常盖住。
- **关于**：显示形象来源、模型考据和许可说明。
- **退出**：完全退出（不驻留后台）。

如果系统托盘允许，她会有一个小图标：左键点托盘图标 = 回到右下角，右键 = 打开菜单。受限的桌面环境里托盘图标可能不出现，这时直接右键她本人即可。

## 资源占用（本机实测）

| 项目 | 实测值 |
|---|---|
| 磁盘（全部运行时文件） | **341,504 字节 ≈ 333.5 KiB**，只有一个 exe；整个项目目录（含文档、源码、原图，未压缩）约 **1.27 MB** |
| 空闲私有内存 | **≈ 3.9 MB**（初始空闲多次读数 3.85–4.0 MB；连续互动后实测会到 4.3–4.7 MB） |
| 空闲工作集（任务管理器「内存」同量级） | **≈ 13.6 MB**（不同 DPI/会话下 13.4–15.0 MB） |
| 线程 / 句柄 | 2–5 个线程（系统按需创建工作线程）/ 168 个句柄 |
| 空闲 CPU | 约 **11% 单核**（复测 10.7–10.9%，22 FPS 待机刷新；即约 1% 的 12 核总占用） |
| 互动时 CPU | 约 **0.3 核**（38 FPS 刷新，几秒后回到空闲水平） |
| 依赖 | 仅 Windows 自带的 8 个系统 DLL：`GDI32`、`gdiplus`、`IMM32`、`KERNEL32`、`msvcrt`、`ole32`、`SHELL32`、`USER32` |
| 网络 / 注册表 / 安装 | 无网络请求、不写注册表、不装服务、不留配置文件 |

省资源的关键取舍：

- **不做 Live2D**：Live2D 模型和运行时本身就要几十 MB；原贴图也不是 Live2D 资产。直接用静态贴图 + 程序内的呼吸、跳跃、旋转、拖拽倾斜、粒子与 13 句字体气泡，保持很小。
- 只用 **GDI+ 解码内嵌 PNG**，绘制和合成都走纯 CPU 的预乘 alpha 位图；没有 GPU 依赖。
- 13 张气泡 PNG（含问好共 13 句）以小号压缩 PNG 按需解码，描边和字体只参与生成阶段。
- 待机时把刷新放慢到 22 FPS，有气泡/粒子/跳跃/散步/拖动时才切回 38 FPS。
- 用 `ImmDisableIME(-1)` 禁止输入法注入：桌宠不需要打字，禁用后避免了搜狗等输入法在窗口激活时注入 DLL 带来的额外内存。
- 启动时只尝试注册一次托盘图标，不做定时重试（实测重试会反复注入资源管理器托盘组件、把工作集撑大）。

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

四张状态图（由最终 exe 离屏渲染）：[`docs/states.jpg`](docs/states.jpg)。包含：待机、问好、被摸、比心。

## 目录结构

```
whale_pet/
├─ AGENTS.md / CHANGELOG.md / VERSION  ← 维护约定、更新日志、当前版本
├─ dist/大肥鱼桌宠.exe      ← 交付物，唯一需要保留的运行时文件
├─ README.md                ← 你正在看的说明
├─ docs/
│  ├─ 模型调研.md            ← 建模数据、对比、来源
│  ├─ preview.png           ← 预览图
│  └─ states.jpg            ← 四种状态图
├─ src/
│  ├─ app.cpp               ← 全部程序逻辑（Win32 + GDI+ 解码 + 内嵌资源）
│  ├─ app.rc / resource.h   ← 资源脚本：PNG、ICO 资源
│  └─ res/                  ← 生成的内嵌素材（pet/fx/bubble_00..12/app.ico）
├─ tools/
│  ├─ build.ps1             ← 一键编译（可选 -RebuildAssets 连素材一起重建）
│  ├─ make_cutout.py        ← 从 assets/source.jpg 抠出透明贴图
│  ├─ make_assets.py        ← 缩放贴图、生成特效/13 句气泡文案/ICO
│  ├─ make_preview.py       ← 从 exe 取离屏快照并拼文档预览图
│  └─ preview_raw.py        ← 把 DSHP 原始帧压到测试背景上
└─ assets/
   └─ source.jpg            ← 你提供的原图（640×640，仅重建素材时需要）
```

`research/` 里曾下载的 403 MB 原始仓库、压缩包和解压文件在调研结论写入文档后已清理，避免浪费磁盘；需要的出处和数字都在文档里。`build/` 和 `assets/work/` 是重建/生成预览时的临时目录，可随时删除；当前已清空。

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

**重新编译前先退出正在运行的桌宠**：exe 正在被占用时链接器会报 `cannot open output file ... Permission denied`。退出方法：右键她 →「退出」。修改源码或素材后重新构建会覆盖 `dist\大肥鱼桌宠.exe`，桌面快捷方式不需要重建。

只重新生成 README 预览图（需要先有 `dist` 里的 exe 和带 Pillow/numpy 的 Python；脚本会让 exe 自己输出 5 帧离屏快照到 `build\snapshots`，再拼图）。如果 `python` 不在 PATH，可用任意带 Pillow/numpy 的 Python；本机示例是 DSH 自带的解释器（`build.ps1 -RebuildAssets` 也会自动找到它）：

```powershell
& "$env:USERPROFILE\.dsh\dsh-runtimes\dsh-primary-runtime\dependencies\python\python.exe" tools\make_preview.py
```

自定义入口：

- 气泡文案与名字在 `tools/make_assets.py` 的 `BUBBLES`；字体、尺寸、颜色也在该文件。
- 抠像阈值、底部裁切范围在 `tools/make_cutout.py` 的 `main()` 里。
- 动作幅度、待机 FPS、菜单、窗口尺寸在 `src/app.cpp`；`LOGICAL_W/LOGICAL_H` 为 400×366 逻辑窗口，`--snapshot`、`--shot 0..4` 是给 `make_preview.py` 用的离屏测试入口。

## 已知限制

- 她是静态 Q 版抠像 + 程序动画，**不是 Live2D**：没有参数化眨眼、眼球追踪、多套服装或动作捕捉，只有呼吸浮动、跳跃、拖动倾斜、散步和粒子效果；这是为了压缩到 0.34 MB 而做的取舍。
- 默认置顶。全屏游戏、独占全屏播放器或 DRM 视频的置顶层可能盖住她（本机全屏播放爱奇艺时，屏幕抓取里就没有把桌宠叠上去；窗口命中测试显示她仍在最上层）。退出全屏、按 `Alt+Tab` 切回桌面，或在菜单里取消「总在最前」后再置顶，即可恢复可见。
- 屏幕分辨率或缩放比例在运行中改变时，窗口大小与位置不会自动重算；重启桌宠即可按新 DPI 生成窗口。
- 未签名 exe 在别的电脑上可能触发 SmartScreen；从陌生位置拷贝运行时请确认文件哈希与本文档记录一致。
- 托盘图标依赖桌面会话是否允许 `Shell_NotifyIcon`；受限环境里可能不显示，右键桌宠本体仍可打开完整菜单。
- 字体使用系统的华文琥珀与微软雅黑；若要在缺少这些字体的 Windows 上**重建素材**，需要先改 `make_assets.py` 的字体路径。运行成品 exe 不需要字体文件，已全部烘焙为位图。
- 仅供个人非商业使用；角色与插画版权归原作者所有，本项目不包含任何 Live2D 模型文件或第三方运行时。

## 文件校验

最终 exe：`dist\大肥鱼桌宠.exe`，341,504 字节，SHA-256：

```
811C6598511FEB16C548E76C524AACF951C0122E81EE751A80DB5D2C98CF9BCF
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
