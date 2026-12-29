# 更新日志

本项目从 v1.0.0 起，每次改动都按语义化版本发布；每个版本都对应 GitHub 上同名的 tag 与 Release。版本号规则和发布流程见 [`AGENTS.md`](AGENTS.md)。

## v1.5.2 — 2026-12-29

### 新增与变更

- **全新应用图标**：把原来的旧图标换成与当前 Live2D 模型一致的圆形蓝徽章头像（蓝发鲸鱼娘大头、白色女仆发饰、蓝底圆徽章，256×256 母版）。`src/res/app.ico` 含 16/24/32/48/64/128/256 七个尺寸帧，打包进 exe 后可作为桌面快捷方式、任务栏、托盘和窗口图标使用；`docs/icon.png` 同步导出一张 256×256 PNG 供 README 展示。图标画面取自 c_0120 模型预览，沿用模型整体 CC BY-NC-SA 4.0 的署名与非商业约定，未新增外部素材。
- **拖放菜单新增「压缩文件」**：把一个或多个文件/文件夹拖到桌宠上，菜单从「打开 / 删除」变为「打开 / 🗜️ 压缩文件 / 删除」。压缩在宿主线程池执行，不阻塞页面动画；压缩期间气泡显示「收到啦，正在打包压缩…」，完成后显示「压缩好啦：<压缩包名>（N 个文件，大小）」，失败时显示「压缩失败了…（短原因）」，不会把原始文件或文件夹删掉。
- **压缩规则**：ZIP 文件生成在**第一个被拖入项目所在的文件夹**里。单选文件时以文件名（去掉扩展名）命名，单选文件夹时以文件夹名命名；多选时以第一项命名。同名 `.zip` 已存在时自动改用 `name (2).zip`、`name (3).zip` 等，不覆盖旧文件。文件夹顶层保留自己的目录名，内部文件按原相对路径写入，**空目录也会保留**；隐藏文件会一并打包；不跟随符号链接/重解析点目录，防止误打包到目录外。同名文件条目会自动改名避免互相覆盖。ZIP 使用 UTF-8 文件名与 `CompressionLevel.Optimal`；不调用外部压缩程序、不联网、不加密、不删源文件。
- **失败清理与提示**：打不开、无权限、被其他程序占用、路径过长或写入失败等错误会清理未完成的 ZIP，并用简短中文提示（如「有文件正在被其他程序使用」），不会留下半截压缩包；`CompressFilesAsync` 的日志记录 `compress start` / `compress done` 的条目数、原始字节、ZIP 字节、耗时、输出路径与错误。删除与打开路径保持 v1.5.1 原样，回收站语义未改。
- **版本与文档**：`VERSION`、`src/host/Program.cs` 文件头与 `Version`、`web/app.js` 文件头、`tools/build.ps1` 构建注释统一升到 1.5.2；README 增加图标、拖放压缩说明、新的大小/哈希/资源数据与限制，`AGENTS.md` 增加图标与 ZIP 压缩维护约定。`docs/preview.png` 与 `docs/gallery.jpg` 的窗口内画面与 v1.5.0 相同，继续沿用暂停态实拍；本轮只新增 `docs/icon.png`。
- **本轮范围**：按用户 m07994 的长期规则，本次为 PATCH 更新 `+0.0.1`；用户 m08349 要求的「设计并更换图标、压缩文件/文件夹（低内存/省空间）」已完成。未处理“默认不戴墨镜”，未改音乐控制与播放逻辑；遵循用户 m07818 不再做放歌测试。

### 发布与验证

- **构建**：最终 exe **4,651,008 字节**，SHA-256 `C22C8D543552BDCE5104E7296630D0513BA09D28DC165CEC8C7D722C59A6F614`，web zip 3,413,769 字节；安装副本 `%LOCALAPPDATA%\Programs\whale-pet\大肥鱼桌宠.exe` 与 dist 哈希一致。最终版以正常方式（不带测试环境变量、无 CDP 参数）启动成功，日志记录 `startup dpi=1.25 size=340x301 loc=1580,779` → `page ready` → `music qq query running=False playing=False`（PID 26132）；HKCU 偏好保持用户设置 `Zoom=70`、`Auto=0`、`MusicSource=qq`。
- **功能验证所用构建**：以下压缩与图标验证在最终版前的功能等价构建（4,651,008 字节，SHA-256 `CF99489CC3ACBEA102F4F3C8A4813761BA59A565E4F5196F2F4132AF1F64AE41`）上完成；最终构建相对它只改了 `web/app.js` 文件头版本注释并重建。更早一次构建发现压缩错误提示仍显示英文系统路径，已把 `FriendlyZipError` 移到压缩的 catch 并恢复删除路径原提示后重测通过。
- **图标验证**：`Icon.ExtractAssociatedIcon` 从最终 exe 提取 32×32 图标，与 `src/res/app.ico` 的 32 帧逐像素平均绝对差为 0.0；与旧图标预览差异 84.6，确认新图标已正确嵌入。新图标在 16/24/32/48/64/128/256 各帧预览可辨认。
- **文件夹与多选压缩实测**：`v152_mix` 文件夹（6 个文件含中文名/空文件/嵌套目录、空目录 `empty_sub`，共 1,468 字节）拖入后点菜单中间项，日志 `drop menu: compress` → `compress done ok=True files=6 src=1468 zip=1232 ms=24 path=...\v152_mix (3).zip`；Python `zipfile` 校验 `testzip None`，条目含顶层目录、空目录、`sub/` 与 `sub/深层/`，解压后 6 个文件 SHA-256 与源完全一致、空目录存在。预先放置同名 `v152_mix.zip` 与 `v152_mix (2).zip` 验证了自动 ` (3)` 不覆盖。多选 `dragger_multi.exe` 拖两个文件 → `v152_multi\first.zip`（2 条目）；两个目录中的同名 `same.txt` → `same.zip` 内为 `same.txt` 与 `same (2).txt`；文件夹+文件混合 → `v152_mix (4).zip`（11 条目，7 个文件）。失败气泡截图 `build\v152_compress_fail3.png`，成功气泡截图 `build\v152_compress_ok_final.png`。
- **单文件、空文件夹与失败清理实测**：`v152_single.txt` → `v152_single.zip`（158 字节，1 条目）；`v152_empty`（含 `nested_empty`）→ `v152_empty.zip`（244 字节，2 个目录项，files=0）；对独占锁定的 `v152_fail\locked.txt`（`CreateFileW` share=0）压缩 → `compress done ok=False files=0 src=0 zip=0 ms=7 path= err=有文件正在被其他程序使用`，失败后文件夹中只剩 `locked.txt`，无残留 ZIP。
- **测试方式与约束**：用普通完整性目录 `%TEMP%\whale_v152_test\helper\` 中的拖放助手（单文件用单路径助手、多选用 `dragger_multi.exe`）模拟真实 OLE 拖放，再用 DPI-aware 鼠标事件点击菜单；测试进程以 `WHALE_PET_IDLE_PAUSE_SECONDS=0` 与 CDP 调试参数启动，只用于截图/调试，最后已停止并以正常方式重启。音乐客户端未启动、未播放测试；v1.5.2 运行内存未重新做长样本采样（只新增压缩逻辑与图标，运行时仍是同一 WebView2 配置）。
- **磁盘占用实测（最终安装）**：安装副本目录 `%LOCALAPPDATA%\Programs\whale-pet\` 约 **9.61 MB / 69 个文件**；`%LOCALAPPDATA%\DaFeiYuPet\` 本机约 **36.8 MB / 351 个文件**（WebView2 profile 随使用变化）；仓库 `web/` 原始素材 5,226,093 字节 / 67 个文件（约 4.98 MB）。新增 ZIP 功能只在点压缩时使用 .NET 内置 `System.IO.Compression`，不新增常驻进程、不联网，常驻内存与 v1.5.1 同量级。

## v1.5.1 — 2026-12-28

### 新增与修复

- **拖入文件夹与整体回收站删除**：`GetFilesFromDrag` 现在同时接受文件与文件夹（`File.Exists` 或 `Directory.Exists`），拖入无有效项时提示“拖文件或文件夹给我吧～”。右键/拖放菜单的打开对文件夹使用资源管理器；删除对目录调用 `Microsoft.VisualBasic.FileIO.FileSystem.DeleteDirectory(..., UIOption.OnlyErrorDialogs, RecycleOption.SendToRecycleBin, UICancelOption.DoNothing)`，对整个目录连同内部内容送进回收站，仍可从回收站还原；文件继续用 `DeleteFile` 的回收站语义。气泡文案更新为“坏东西/东西”等不区分文件与文件夹的说法；删除后按 `File.Exists || Directory.Exists` 校验结果。单次上限仍为 20 项（文件和文件夹合计，文件夹按一项计）。
- **锁屏/离开桌面自动休眠**：宿主注册 `WTSRegisterSessionNotification` 并监听 `WM_WTSSESSION_CHANGE`，收到锁屏/断开/注销通知立即休眠；另用 `GetLastInputInfo` 判断全系统键鼠空闲，默认 300 秒（启动/唤醒后有同阈值宽限期）。休眠流程：页面 `sleep` 停掉 ticker、结束动作并隐藏气泡/干饭层 → 宿主隐藏 WebView2 与窗体 → `CoreWebView2.TrySuspendAsync()`（1.5 秒超时）→ 回收一次托管内存；唤醒：`Show()` → `Resume()` → 恢复 WebView2 可见 → 页面 `wake` 补偿计时并恢复 Idle/motion ticker。`WHALE_PET_IDLE_PAUSE_SECONDS`（仅测试用，0 关闭空闲休眠）与默认 300 秒阈值互不影响锁屏事件。测试发现页面 `state` 未初始化 `sleeping` 字段会导致空闲时 `debugState` 缺字段，已补 `sleeping:false, pausedAt:0`。
- **版本与规则**：`VERSION`、`src/host/Program.cs`（文件头、`Version`）、`web/app.js` 文件头、`tools/build.ps1` 构建注释统一升到 1.5.1；`AGENTS.md` 新增默认版本规则（除非用户特别要求，每次只递增 PATCH 即 `+0.0.1`，v1.5.1 起生效）、离开桌面休眠约定和文件/文件夹删除约定；README 更新功能、校验、资源、限制与更新记录。
- **本轮范围**：按用户 m07994 的要求，未处理“默认不戴墨镜，由用户选择才戴上”这一项；视觉布局、音乐键与播放逻辑未改，`docs/preview.png`、`docs/gallery.jpg` 沿用 v1.5.0 的暂停态实拍。

### 发布与验证

- **构建**：`tools/build.ps1` 重建成功。最终 exe **4,472,832 字节**，SHA-256 `18D2F7EF1A10A89CBA96D90BF78CE2F8F21948372F1DAA776FD830EF9993B639`，web zip 3,413,371 字节；安装副本 `%LOCALAPPDATA%\Programs\whale-pet\大肥鱼桌宠.exe` 与 dist 哈希一致，启动日志记录 `startup dpi=1.25 size=340x301 loc=1580,779` → `page ready` → `music netease query running=False playing=False`（PID 29584，正常无测试环境变量启动）。
- **空闲休眠/唤醒实测**：安装副本以 `WHALE_PET_IDLE_PAUSE_SECONDS=7` 运行，log 记录 `away sleep request: idle-7s` → `away enter: idle-7s` → `away suspended ok=True isSuspended=True`；休眠时 `CoreWebView2.IsSuspended` 为 `True`，页面 `window.pet.debugState().sleeping` 为 `true`；鼠标活动后记录 `away wake request: activity` → `away leave: activity` → `away resumed` → `away awake`，`sleeping` 回到 `false`，`startedAt` 在休眠期间未前进、唤醒后计时补偿正常；重复循环通过。
- **锁屏/解锁模拟实测**：用 `PostMessage(hwnd, 0x02B1, 7, 0)` / `(..., 8, 0)` 发送会话事件（本机未做真实物理锁屏），日志记录 `wts session change reason=7` → `away sleep request: session-7` → 挂起成功，窗口 `IsWindowVisible=False`；reason=8 后记录 `away leave: session-8` → `away resumed` → `away awake` → 窗口恢复可见。隐藏后 `Process.MainWindowHandle` 为 0，测试用 EnumWindows 查找窗口。
- **文件夹回收站实测**：从普通完整性目录 `%TEMP%\whale_v151_test\dragsrc` 启动拖放助手，拖入含 `inner.txt` 与 `sub\note.txt` 的 `v151_folder_recycle`；日志 `dragenter` → `dragdrop` → `drop menu at 1652,905 size=260x56`，点击删除 (1780,947) 后 `drop menu: delete` → `delete done count=1 failed=0 err=`；原目录已消失，回收站（Shell.Application Namespace(10)）中存在 `v151_folder_recycle`。删除前未出现永久删除。
- **文件夹打开实测**：拖入含 `readme.txt` 与 `sub` 的 `v151_folder_open`，菜单 `drop menu at 1643,905 size=269x56`；点击打开 (1777,919) 后日志 `drop menu: open` → `open done ok=1 failed=0`，Shell.Application 窗口列表出现资源管理器窗口 `C:\Users\moyin\AppData\Local\Temp\whale_v151_test\v151_folder_open`，随后手动关闭测试窗口。
- **单文件与干饭动画回归**：`v151_single_file.txt` 拖入后点删除，日志 `delete done count=1 failed=0`，文件从原路径消失并出现在回收站；1 秒后截图（`build\v151_file_eat_crop.png`）可见“啊呜啊呜——干饭中！”气泡、大碗米饭、筷子、芭菲与白板桌，5.2 秒干饭表现正常。
- **内存实测**：安装副本 3 个进程（宿主 + WebView2 浏览器 + 崩溃报告进程）；一次休眠前后对照为私有内存 **399.2 → 386.8 MB**、工作集 **396.5 → 385.7 MB**（约少 10–13 MB），唤醒后私有约 396.6 MB；正常稳定运行采样私有约 **399–401 MB**、工作集约 203–396 MB（工作集随系统压力波动较大）。结论是休眠主要停掉页面渲染/计时并挂起 WebView2，内存收益约 10–13 MB，不是大幅释放。
- **回归与未测范围**：音乐控制、白板与五只瓷碟、缩放、表情/动作、拖文件删除代码路径均未改动，按用户 m07818 要求未再做放歌测试；音乐客户端当前均未运行，`MusicSource` 保持用户设置未动。测试期间用户偏好 `Zoom=70`、`Auto=0`、`MusicSource=netease` 未被改写；最终已以不带 `WHALE_PET_IDLE_PAUSE_SECONDS` / CDP 参数的方式正常启动安装副本，恢复默认 300 秒空闲阈值。真实物理锁屏/远程断开、长期休眠后的长时间稳定性未实测。
- **资源与安装体积**：安装副本 `%LOCALAPPDATA%\Programs\whale-pet\` 约 9.43 MB / 69 个文件；仓库 `web/` 5,224,612 字节 / 67 个文件；`%LOCALAPPDATA%\DaFeiYuPet\` 本机实测约 41.2 MB / 352 个文件（WebView2 profile 会随使用增长；解压出的 `qq_media.ps1` 2,646 字节）。

## v1.5.0 — 2026-12-28

### 新增与变更

- **恢复白板小桌**：把 v1.4.0 隐藏掉的模型自带白板桌恢复回来，并保留左下角的巴菲杯（`Part109`）。白板本体是挂在桌布 `Part35` 下的 `Part18`，白板上的旧快捷图标组 `Part114` 挂在按键底组 `Part112` 下；只隐藏图标组与旧桌变体/点菜板/键盘桌等（`Part114`、`Part122`、`Part123`、`Part10`、`Part15`、`Part37`），不隐藏 `Part35`/`Part112` 父部件，动作里的番茄酱瓶、锤子、手机等道具仍正常出现。
- **五只白瓷小碟音乐键**：桌角控制条改为摆在白板桌上的五只白瓷小碟，从左到右为「网易云音乐」（红音符）、「QQ 音乐」（绿音符）、「上一首」、「播放/暂停」、「下一首」。当前播放源小碟带品牌色圆环；播放时中间碟显示暂停图标，暂停时显示播放图标；悬停有文字提示，按下/忙碌有轻微动画。移除可见的频谱与状态文字，状态标签保留给读屏使用。HTML/CSS 改成贴合白板透视的小碟排列，按钮命中区仍足够大。
- **布局收紧**：窗口基准从 400×468 改为 388×344（仍随 DPI 与 50%–200% 缩放等比变化，贴住工作区右下角）；模型位置改为 `(160, 180.9)`、`fit` 0.1070，保留 v1.4.0 放大约 1.26 倍的视觉比例并适配五只小碟。页面点击音乐区时仍不触发桌宠点击/拖动。
- **音乐控制不再弹出/恢复客户端窗口**：网易云与 QQ 音乐冷启动均改为最小化方式启动；命令发送与等待期间新增并行保护线程（`MusicGuard`），发现目标客户端主窗从最小化恢复就立即再最小化，并把先前的前台窗口还给原窗口（桌宠）；QQ 音乐只处理主窗，不改桌面歌词窗。网易云仍走 `--webcmd` + `elog` 状态，QQ 仍走 SMTC 辅助脚本；播放源记忆 `MusicSource` 不变。
- **版本与文档**：`src/host/Program.cs` 的 `Version` 与文件头、`web/app.js` 文件头、`tools/build.ps1` 构建注释统一升到 1.5.0；README 的功能、校验、资源、限制、更新记录与 `AGENTS.md` 的音乐控制约定同步更新；`docs/preview.png` 与 `docs/gallery.jpg` 换成白板 + 五只瓷碟的暂停态实拍。

### 发布与验证

- **构建**：`tools/build.ps1` 重新构建成功，exe **4,464,128 字节**，SHA-256 `1A1E658C6458610A5626F4B204950984D1FF0820CA8774E77A7668B8A5740A38`，web zip 3,412,973 字节；复制到 `%LOCALAPPDATA%\Programs\whale-pet\大肥鱼桌宠.exe` 后与 dist 哈希一致。
- **启动与画面**：安装副本启动 PID 28660，`last-run.log` 记录 `startup dpi=1.25 size=412x366 loc=1508,714` → `page ready` → `music qq query running=True playing=False`；窗口右/下边缘分别贴住 1920×1080 工作区的右/下边。1920×1080 实拍确认白板、蓝边、巴菲杯、五只白瓷小碟和模型正常显示；最终构建只比交互测试所用构建多改了版本字符串与注释。
- **交互实测**：在安装副本宿主 + 当前 `web/`（dev web 注入，CDP 仅用于截图与调试）上以真实鼠标点击验证：缩放 100% 时网易云播放/暂停、下一首、上一首；用户把缩放滚到 85% 后按新坐标继续验证网易云播放/暂停、切到 QQ 源、QQ 播放/暂停、下一首、上一首，全部生效；控制期间网易云与 QQ 音乐主窗保持最小化，前台始终是桌宠，未出现客户端窗口弹出；五只小碟位置与图标状态（播放/暂停、选中源）均正确。用户要求停止播歌测试后，用辅助脚本与 `--webcmd` 把两路都暂停，此后未再播放测试；最终 `Zoom=85`、`MusicSource=qq`，客户端暂停。
- **文档素材**：新 `docs/preview.png`（640×720，干净白板 + 五只小碟，待机态）与 `docs/gallery.jpg`（1040×1040，2×2：待机、墨镜、爱心眼、挤番茄酱，均带白板五盘、QQ 选中、暂停态）；四张图均为 1920×1080、125% 缩放实拍裁切。旧 v1.4.0 控制条图片已替换。
- **资源实测**：最终构建宿主 + WebView2 共 3 个进程；两次 6 秒样本工作集约 214–284 MB、私有内存约 402–413 MB、CPU 约 1.29–1.37 个核心（软件渲染）；安装副本 9.42 MB / 69 个文件，`%LOCALAPPDATA%\DaFeiYuPet\` 约 36–37 MB / 346–347 个文件，仓库 `web/` 原始素材 5,222,748 字节 / 67 个文件。未新增常驻进程，占用与 v1.4.0 同量级。
- **回归与未测范围**：文件拖放、打开与回收站删除未改动，本次未重测（沿用 v1.3.0 实测）；表情/动作/自动卖萌/点击逻辑未改，挤番茄酱、墨镜、爱心眼经截图确认与白板五盘无冲突。因用户要求不再播放测试，**播放器冷启动时的最小化保持**只完成代码实现与构建，未再做冷启动播放实测；桌面歌词窗未改动。已知限制（不显示歌名/进度/音量、切源不暂停另一播放器）已写入 README。

## v1.4.0 — 2026-12-28

### 新增与变更

- **桌角音乐控制条**：在右下角新增一块与模型一起缩放的媒体控制条，包含「网易云音乐」「QQ 音乐」两个播放源按钮、频谱装饰、播放状态文字，以及上一首 / 播放暂停 / 下一首三个按钮。页面初始加载时查询状态，点按钮时才发送命令；不新增常驻进程、不联网、不轮询。当前播放源保存在 `HKCU\Software\DaFeiYuPet\MusicSource`（`netease` / `qq`，默认 `netease`），重启后保持。
- **网易云音乐控制**：通过 `cloudmusic.exe --webcmd=orpheus://<base64(JSON)>` 发送 `next` / `previous` / `pause` / `resume`；播放状态从 `%LOCALAPPDATA%\NetEase\CloudMusic\cloudmusic.elog` 尾部按客户端自己的混淆规则解码，读取最新的 `native播放state` 与 `onPlayEnd handle reason` 判断播放、暂停与自然播完。未运行时切换源/点播放会尝试启动客户端。命令后若日志尚未刷新，会短暂轮询到状态变化或超时（最多约 2.5 秒），避免界面显示旧状态。
- **QQ 音乐控制**：通过 Windows SMTC 控制已运行的 QQ 音乐，新增纯 ASCII 辅助脚本 `scripts/qq_media.ps1`（构建时内嵌进 exe，运行时按需解压到 `%LOCALAPPDATA%\DaFeiYuPet\qq_media.ps1`），支持查询、播放/暂停、上一首、下一首。播放/暂停先读取当前状态再决定发 Play 还是 Pause；若结果显示滞后，会间隔 250 毫秒重查最多 4 次，避免“已暂停却仍显示在播放”。每次调用约 0.8 秒，只在点按钮时执行。
- **焦点保护与恢复**：网易云收到 `--webcmd` 后可能自行从最小化恢复并抢到前台。宿主在发命令前记录先前的前台窗口与网易云是否最小化；命令发出后等待其状态生效，再把前台还给原窗口；如果之前是最小化的，就把它重新最小化。实测最小化状态下点击「下一首」，网易云约 2.3 秒时短暂恢复并切歌，约 2.6 秒时重新最小化，前台始终回到桌宠。
- **布局与站姿**：模型视觉区域整体放大约 1.26 倍（`fit` 从 0.08522 调到 0.1070，位置改为 `(127, 287.5)` 逻辑像素，基准窗口仍为 400×468），启动位置改为直接贴住当前显示器工作区右下角（不再留 16px 边距）。旧白板学习桌常驻部件继续隐藏，但把手机、番茄酱瓶、锤子等动作道具从常隐名单移出；动作/表情带入的一次性桌面道具由 `PROP_ZERO` 与清理逻辑处理。Eat 干饭叠加层和文件拖放逻辑未改。
- **资源与取舍**：exe **4,463,104 字节**（单文件内嵌 WebView2 SDK、web/模型与 QQ 辅助脚本）；`%LOCALAPPDATA%\DaFeiYuPet\` 约 36.5 MB / 345 个文件；安装副本目录约 9.42 MB / 69 个文件；仓库 `web/` 原始素材 5,222,956 字节 / 67 个文件。默认 WebView2 参数不变（单进程、软件渲染、低端模式、JS 堆 16 MB、页面 resolution 1 / 30 FPS）。本机实测宿主 + WebView2 共 3 个进程：工作集约 **291–298 MB**、私有内存约 **422–425 MB**、CPU 约 **1.41 个核心**（10 秒样本 140.8% 单核）；内存与 CPU 与 v1.3.0 同量级，音乐控制没有引入常驻开销，只有查询 QQ 状态时短暂启动一次 PowerShell（约 0.8 秒）。
- **移除/修正**：修正旧版“音乐控制设想”中直接复用媒体键会误控播放器的风险；网易云与 QQ 音乐分别使用各自可行的通道。README 厘清了模型 44 个表情/装扮文件与右键菜单 33 个可直接点播项的区别。`AGENTS.md` 增加 `MusicSource` 与 `scripts/` 的维护约定；README、`docs/preview.png`、`docs/gallery.jpg` 全面更新到 v1.4.0。

### 发布与验证

- **构建**：`tools/build.ps1` 重新构建成功，exe **4,463,104 字节**，SHA-256 `F4A2E96D4EC0998D054DB5AA901C229AC29CBB7B8D72BA015AA551D5B00D5FFC`。复制到 `%LOCALAPPDATA%\Programs\whale-pet\大肥鱼桌宠.exe` 后大小与哈希一致；`VERSION`、README 与 CHANGELOG 已同步到 1.4.0。
- **启动与布局**：安装副本启动 PID 30016，`last-run.log` 记录 `startup dpi=1.25 size=500x585 loc=1420,495 screen={X=0,Y=0,Width=1920,Height=1080}` → `page ready` → `music netease query running=True playing=True`；窗口右边缘 1920、下边缘 1080，与工作区右下角对齐。1920×1080 屏幕实拍确认模型完整、旧白板桌隐藏、音乐条位于脚下且不遮挡表情。
- **网易云音乐实测**：真实鼠标点击播放/暂停、上一首、下一首均生效；播放时日志记录 `toggle → pause` 后界面先短暂等待再更新为暂停，再点恢复播放；连续点击下一首时曲目发生变化且按钮保持播放状态。读取 `cloudmusic.elog` 验证 `native播放state` 与 `onPlayEnd` 判定。页面初始化与每次操作后的状态均与客户端实际状态一致；发现并修复了“日志刷新滞后导致界面停在旧状态”的问题（改为短暂轮询）。
- **QQ 音乐实测**：切到 QQ 音乐后按钮变成绿色主题并显示 QQ 客户端状态；播放/暂停、上一首、下一首全部生效；连续切歌后播放状态保持 `playing=true`。修复了 `next` 后界面误显示为暂停的问题（操作后若不匹配预期则重查），并在修复后复测通过。状态查询耗时约 0.8 秒，且不常驻。两个播放器同时播放时切源不会互相暂停，README 已说明。
- **焦点保护实测**：网易云最小化时点击下一首，窗口约 2.3 秒后恢复、约 2.6 秒后重新最小化，`GetForegroundWindow` 始终是桌宠窗口；未最小化时不会额外改变网易云窗口状态。QQ 无窗口抢焦点问题。
- **回归**：右键动作菜单实测「吹泡泡糖」「挤番茄酱」「回到待机」；挤番茄酱时旧白板桌仍隐藏、番茄酱瓶与台词正常显示。缩放 50% 与 200% 下音乐条与模型一起缩放、按钮仍可点击并在屏幕内，随后恢复 100%。预览与拼图为 1920×1080、125% 缩放实拍裁切，`docs/preview.png`（640×720）与 `docs/gallery.jpg`（1040×1040）已替换；相关取舍（控制条不显示歌名/进度/音量、切源不暂停另一播放器）已写入 README 已知限制。
- **未改动范围**：文件拖放、打开与回收站删除沿用 v1.3.0 代码，本次未重测（v1.3.0 已实测通过）；多显示器热切换、登录自启、音乐客户端密码箱/非标准安装路径未验证。

## v1.3.0 — 2026-12-28

### 新增与变更

- **真正的 Live2D 模型**：桌宠换成来自 A8Chann「DS鼠控版」的真实 c_0120 模型（Cubism 5：247 个参数、100 个部件、8 个动作组、44 个表情/装扮）。不再显示平面贴图，也不再自己画手势；待机由模型 Idle 动作驱动，7 个表演（锤子、吹泡泡糖、鲸鱼喷水、掏手机、自拍、快速自拍、挤番茄酱）和 44 个表情/装扮由 `.motion3.json` / `.exp3.json` 播放，支持点击互动、拖动、随机卖萌、自动卖萌与右键点播。
- **透明组合式窗口**：改用 WebView2 `CompositionController` + DirectComposition + `WS_EX_NOREDIRECTIONBITMAP`，取代颜色键透明（颜色键会让整个窗口鼠标穿透）。页面使用 PIXI 渲染，Cubism Core 与渲染库全部本地打包，不联网。
- **完整交互**：左键点击 → 随机台词 + 反应表情/爱心；按住拖动；右键菜单（打招呼、摸摸头、动作、表情与装扮、随机卖萌、自动卖萌、回到右下角、大小、关于、退出）；托盘左键打招呼 / 右键菜单；单实例、始终置顶。
- **大小 50%–200%**：预设 50–200% 与 ±5% 微调，支持 `Ctrl + 滚轮` 以鼠标位置为锚点缩放；以脚底/鼠标为锚点收进当前显示器工作区，持久化到 `HKCU\Software\DaFeiYuPet\Zoom`。自动卖萌开关写入 `HKCU\Software\DaFeiYuPet\Auto`。
- **文件拖入**：拖入文件后弹出菜单，可选择「打开」（系统默认应用，最多 20 个）或「删除（送进回收站，喂大肥鱼）」；删除使用 `Microsoft.VisualBasic.FileIO.FileSystem.DeleteFile(...SendToRecycleBin)`，随后播放 5.2 秒的大碗米饭干饭动画与台词「吃光啦！好满足～」。文件夹会被提示「吃不下」，打开/删除在工作线程执行、不阻塞动画，干饭期间忽略点击与右键。
- **移除旧原生实现**：删除 `src/app.cpp`、`src/app.rc`、`src/resource.h`、旧气泡/平面素材与 `make_*.py` 素材脚本；仓库现在只有一个构建脚本 `tools/build.ps1`（.NET Framework `csc`，无需 MinGW / Python / Node），运行时要求 Windows 10/11 x64 + WebView2 Runtime。
- **资源与取舍**：exe 4,444,672 字节（单文件内嵌 WebView2 SDK、web 与模型）；`web/` 原始素材 5,208,931 字节 / 67 个文件；首次运行后 `%LOCALAPPDATA%\DaFeiYuPet\` 约 36.41 MB / 343 个文件；安装副本目录 9.39 MB / 69 个文件。默认 WebView2 参数优先省内存（单进程、软件渲染、低端模式、JS 堆 16 MB、页面 resolution 1 / 30 FPS）；实测空闲稳态所有进程工作集约 293–391 MB、私有内存约 404–415 MB、CPU 约 1.35–1.46 个核心。需要更低 CPU 时可用 `WHALE_PET_BROWSER_ARGS` 切换到多进程 + GPU 模式（本机约 618 MB 工作集 / 506 MB 私有 / 约 25% 单核）。**这是真实 Live2D 方案的运行时开销，内存比 v1.2.0 原生版高约两个数量级。**

### 发布与验证

- **构建**：`tools/build.ps1` 重新构建成功，无警告；exe 4,444,672 字节，SHA-256 `1F62F4D9284A19CA53795E623F5B008824A799393975860A92494EAA722D0402`。复制到 `%LOCALAPPDATA%\Programs\whale-pet\大肥鱼桌宠.exe` 后哈希一致。
- **启动与日志**：安装副本启动 PID 13304，`last-run.log` 记录 `startup dpi=1.25 size=500x585 loc=1400,475 screen={X=0,Y=0,Width=1920,Height=1080}` → `composition page navigating` → `page ready`。
- **真机交互**：DPI-aware 全屏 1920×1080 抓拍验证透明合成正确；真实鼠标点击 (1565,690) 后弹出新气泡并切换反应表情/动作，`docs/preview.png` 与 `docs/gallery.jpg` 为最终版实拍；右键菜单实测可打开并显示大小子菜单、动作与 44 个表情；`Ctrl + 滚轮` 实测 500×585 → 575×673、`Zoom=115`，再缩放可回 100%；拖动实测可跟随指针移动；`WM_DROPFILES`/OLE 拖放实测可弹出菜单并选择打开/删除。
- **文件操作实测**：从普通完整性目录（`%TEMP%` 中启动的拖放助手）向安装副本拖入文件，日志出现 `dragenter` / `dragdrop` / `drop menu` 记录；删除 `test6.txt` 后系统回收站中能找到该文件，干饭动画播放并自动回到待机；打开 `.txt` 时 Windows 弹出「打开方式」选择框（本机该类型无默认程序），打开 `.exe` 成功启动；多文件与取消菜单正常。
- **Live2D 验证**：逐个截图检查了 Idle、锤子、吹泡泡糖、鲸鱼喷水、掏手机、自拍、快速自拍、挤番茄酱、墨镜、脸红/爱心眼等表情；`Hammer` 动作中举锤与锤击声画同步；修正了表情管理器 elapsed 时间单位（毫秒）以及 44 个中文表情名到 `exp3` 文件的映射（此前「随机卖萌」找不到英文文件名，会提示「这个表情我还没准备好呢…」）。
- **性能实测**：见上「资源与取舍」；CPU 样本取 6 秒窗口，内存取安装副本稳定后全部宿主/WebView2 进程合计。
- **文档**：重写 README 为 v1.3.0；更新 `docs/preview.png`、新增 `docs/gallery.jpg`；删除旧原生 `docs/actions.jpg`、`docs/idle.jpg`、`docs/states.jpg`；两份历史调研文档顶部加上 v1.3.0 说明。
- **已知限制**：远程桌面/部分虚拟显卡可能无法透明；Windows 10 需另装 WebView2 Runtime；未签名 exe 可能触发 SmartScreen；不要从 Low 完整性目录运行（否则回收站可能失效），推荐安装到 `%LOCALAPPDATA%\Programs\whale-pet\`；运行时窗口始终置顶，不保存位置、只保存大小与自动开关注册表项；多显示器/不同 DPI 热切换未逐项验证。

## v1.2.0 — 2026-12-28

### 新增

- **更自然的安静待机**：呼吸（3.8 秒一个周期）、两个不同周期的慢摇、每 2.4–6.2 秒自然眨眼一次（约 18% 概率补一次连眨）、每 5.5–10.5 秒左右轮换歪头张望 1.6–2.1 秒（最多倾斜约 3.6°、平移约 7 逻辑像素）。不再一直摊手歪头；点击、拖动、散步、干饭和表演会打断并重新计时。眨眼复用一张 160×80 的闭眼浮层，不新增逐帧素材。
- **8 种表演**：在原有伸懒腰、转圈圈、跳舞、打盹、躲猫猫之外，新增**蹦蹦跳**（原地连蹦两下）、**摇呀摇**（慢速海草式摇摆带音符）、**东张西望**（先左后右探身张望）；表演菜单与 `--auto-test` 同步支持。自动表演节奏改为 16–30 秒一次、按权重抽取、同一个动作不连续重复，自动时约 45% 配气泡，并要求待机时没有气泡/粒子。新增 3 句气泡（`bubble_26..28.png`，共 29 句）。
- **自由调整大小**：右键「大小」提供 50% / 75% / 100% / 125% / 150% / 200% 预设与 ±5% 微调；鼠标在桌宠上按住 **Ctrl + 滚轮** 每格缩放 5%（不按 Ctrl 的滚轮不变）。菜单预设以脚底为锚点，滚轮以鼠标位置为锚点，缩放后收进当前显示器工作区；偏好只把 50–200 的整数写入 `HKCU\Software\DaFeiYuPet\Zoom` 并跨重启保留。缩放只重采样现有素材，不增加图片。
- 新增 `docs/动作与缩放调研.md`：记录 9 个参考项目的动作与缩放机制、采用的节奏和范围、未照搬的部分及来源链接；新增 `docs/idle.jpg` 展示安静待机、眨眼、张望，`docs/actions.jpg` 改为 8 种表演 + 干饭的 3×3 九宫格；`docs/preview.png` 更新为 19 帧离屏快照。

### 发布与验证

- 使用 `tools/build.ps1` 重建：exe 621,056 字节，SHA-256 `91744C112334578EE5924065ABC757C52079B2B8278C575EE239DE4F8F0CF810`。
- 安装副本实测：启动 trace `dpi=1.25 zoom=100 scale=1.250 canvas 500x458 tray ok=1`；普通滚轮不变，Ctrl+滚轮 5 格 → `625x572`、注册表 `Zoom=125`；`WM_COMMAND 1023` 恢复 `500x458`、`Zoom=100`；把偏好设为 125 重启后 trace `zoom=125 scale=1.562 canvas ok 625x572`（因调用方 96 DPI 虚拟化，GetWindowRect 显示为 400x366/500x458；真实窗口尺寸以 trace 为准）。
- 自动表演实测：安装副本 `--trace --auto-test` 连续 36 秒记录 9 次自动动作，类型 `5,2,8,6,8,2,3,7,3`（躲猫猫/转圈圈/东张西望/蹦蹦跳/东张西望/转圈圈/跳舞/摇呀摇/跳舞），无连续重复且进程存活；普通模式 24 秒 trace 记录首次自动动作 `kind=2 announce=1`。动作快照与九宫格均已逐张查看。
- 性能实测：空闲私有内存 3.96 MB、工作集 13.72 MB、168 个句柄、2–5 个线程；15 个 1 秒 CPU 样本中位数 10.9% 单核（4.7–12.5%，自动表演时短时升到 17.2–26.6%），与 v1.1.0 同一水平。
- 文档资源：`docs/preview.png` 362,968 字节、`docs/states.jpg` 195,463 字节、`docs/idle.jpg` 130,103 字节、`docs/actions.jpg` 422,305 字节；README 更新为 v1.2.0 并补全来源链接与 Low 完整性提示。

## v1.1.0 — 2026-12-28

### 新增

- **拖入文件**：把一个或多个文件拖到大肥鱼身上，弹出菜单可选择「打开文件」「删除文件（移到回收站）」或取消；单次最多 20 个，文件夹会提示吃不下。文件操作在工作线程执行，不阻塞动画。
- **干饭动画**：删除成功后她端出大碗米饭，拿着筷子一口一口吃光（约 8 秒，5 口），期间有米粒飞溅、鼓腮、咀嚼和满足气泡；吃完说「吃光啦！好满足～」。
- **表演时间**：新增伸懒腰、转圈圈、跳舞、打盹（闭眼浮窗）、躲猫猫（躲在云朵后探头）五种姿势/动作，配音符、Zzz 粒子和 7 句新气泡（共 26 句）。右键「表演时间」可点播，也可开关「自动表演」（默认开启，空闲时每 11–19 秒随机表演一次）。
- 新增 `src/res/sleep.png` 与 7 张气泡；`--snapshot` 增加 shot 5–12（干饭及五种表演、躲猫猫找到）；新增 `--file-action` 与 `--trace` 测试入口。

### 修复

- 修复在 `D:\Doubao` 这类带 Low 完整性标签的沙箱目录中运行时，Shell 回收站操作静默降级为永久删除的问题：删除改用 `IFileOperation` + `FOFX_RECYCLEONDELETE`，并确认文件确实进入回收站；本机快捷方式与运行副本安装到 `%LOCALAPPDATA%\Programs\whale-pet\大肥鱼桌宠.exe`。
- 「打开文件」改为独立线程 + `CoInitializeEx`/`ShellExecuteW`，避免 Shell 关联程序响应慢时卡住桌宠主循环。
- 文件拖放与菜单操作期间增加保护，避免重复触发删除/干饭；托盘与窗口消息处理保持原有行为。

### 发布与验证

- 使用 `tools/build.ps1` 重建并实测：exe 590,336 字节，SHA-256 `DAF61B122E8655BB4BD12018E2E97AA226EF3EEA74505577A52BD92E3C902092`。
- 用安装副本实测：启动、托盘、离屏快照（待机/问好/被摸/比心/干饭/五种表演/躲猫猫找到）正常；文件打开成功（`open opened=1 failed=0`）；删除测试文件 `del_med.txt` 已进入回收站，删除触发的干饭流程正常。
- 资源实测：空闲 8 秒私有内存 3.90 MB、工作集 13.68 MB、168 个句柄、5 个线程、CPU 约 9.6% 单核；exe 590,336 字节（约 577 KB）。
- 更新 `docs/preview.png`、`docs/states.jpg`，新增 `docs/actions.jpg`（伸懒腰/转圈/跳舞/打盹/躲猫猫/干饭）；README 更新为 v1.1.0。

## v1.0.0 — 2026-12-28

首个公开版本。

### 新增

- 原生 Win32 + GDI+ 桌面宠物「大肥鱼桌宠」：341,504 字节单文件 exe，不使用 Live2D、Electron 或 WebView2 运行时。
- 待机呼吸/浮动、左键摸头与随机气泡、按住拖动倾斜、比心、散步、回到右下角、总在最前开关、关于、退出。
- 13 句随机气泡、爱心/星星/水泡粒子、内嵌 PNG/ICO 资源、系统托盘（受限桌面环境自动降级为仅右键桌宠本体）。
- 从用户提供的 640×640 贴图抠像生成透明素材，去掉底部「鱼爱世人」字样并柔化裙摆收尾。

### 文档与工具

- `docs/模型调研.md`：社区形象源流、公开 Live2D 建模数据、许可与方案对比、来源链接。
- `README.md`、`docs/preview.png`、`docs/states.jpg`。
- `tools/build.ps1` 一键编译（`-RebuildAssets` 可从原图重建全部素材），以及裁切、素材生成和预览脚本。

### 发布与验证

- 资源实测（本机 Windows，125% 缩放）：运行文件 341,504 字节；空闲私有内存约 3.9 MB、工作集约 13.6 MB；已实测启动、摸头气泡、右键菜单和离屏截图。
- exe SHA-256：`811C6598511FEB16C548E76C524AACF951C0122E81EE751A80DB5D2C98CF9BCF`。
- 初始化 Git 仓库并公开到 <https://github.com/moyinxiaoku/whale-pet>，建立 `VERSION`、`AGENTS.md` 与语义化版本发布流程。
