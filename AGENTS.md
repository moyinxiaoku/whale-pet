# whale_pet 维护约定

本文件是本项目对后续维护者（包括 AI 代理）的长期约定。只要改动本目录下的内容，就必须先读并遵守本文件。

## 铁律：每次改动都要上传到 GitHub 并排好版本号

- 项目地址：<https://github.com/moyinxiaoku/whale-pet>（公开仓库，默认分支 `main`，账号 `moyinxiaoku`）。
- **任何改动**（代码、素材、图标、文案、README、文档、构建脚本，哪怕只有一行）都必须在同一次工作中完成下面整套发布，不能只改本地：
  1. 按下面的规则递增 `VERSION` 里的版本号。
  2. 在 `CHANGELOG.md` 最上方新增对应 `vX.Y.Z — YYYY-MM-DD` 的条目，写明改动和验证结果。
  3. 如果改动影响 exe：用 `powershell -ExecutionPolicy Bypass -File tools\build.ps1` 重新编译，实测启动与交互，更新 `README.md` 中的大小和 SHA-256。仅文档/版本记录改动时不要改 exe。
  4. `git add -A` 并提交，创建 annotated tag `vX.Y.Z`。
  5. 推送 `main` 和标签：`git push origin main`、`git push origin vX.Y.Z`。
  6. 用 `gh release create vX.Y.Z "dist\大肥鱼桌宠.exe" --title "vX.Y.Z - 大肥鱼桌宠" --notes-file <对应更新说明> --verify-tag` 创建 GitHub Release，并附上 exe，确保每个版本都有可直接下载的成品。GitHub 会把中文附件名清洗为 `default.exe`；上传后请用 API 把附件重命名为 `DaFeiYuPet.exe`，并在 README 中写明附件名与哈希（v1.3.0 起）。
- **完成标准**：`git status` 干净、本地 `HEAD` 与 `origin/main` 一致、同名 tag 和 GitHub Release 均存在并指向该提交。以上任何一项未完成，都不能对用户说“已上传/已完成”。
- **禁止**：force push、移动或覆盖已经发布的 tag、把改动留在本地不推送、把任何 Token 或凭据写进仓库或提交历史。
- 如果当前环境没有可用的 Git 或 GitHub 认证：先请用户完成授权（浏览器设备码或可用的凭据），不要把“以后再推”当作完成；授权后可继续发布。

## 版本号规则（语义化版本）

- 格式：`MAJOR.MINOR.PATCH`；`VERSION` 文件只写数字（例如 `1.0.0`），Git 标签和 Release 名带前缀 `v`（例如 `v1.0.0`）。
- **PATCH +1**：缺陷修复、文案/文档/README 调整、小性能优化、不影响用法的维护改动（例如 `1.0.1`）。
- **MINOR +1**：新增向后兼容的用户可见功能、交互或素材，PATCH 归零（例如 `1.1.0`）。
- **MAJOR +1**：不兼容的改动，例如删除或改变已有操作方式、文件布局或配置约定（例如 `2.0.0`）。
- 每次递增只选其中一级，不能跳号；v1.0.0 是首个基线版本。
- **默认规则（v1.5.1 起）**：除非用户特别强调，每次更新只递增 PATCH（版本号加 `0.0.1`）；不要主动升 MINOR 或 MAJOR。用户明确要求跳跃版本号时以用户为准。

## 发布操作清单

1. 修改 `VERSION` 和 `CHANGELOG.md`；若涉及成品，运行 `tools\build.ps1` 并确认 exe 可启动、交互正常。
2. 检查 `git diff`，保证没有把 `build/`、`assets/work/`、临时日志、凭据或 token 带进提交；`dist/` 的成品 exe 按既有约定随仓库跟踪。
3. 提交（示例）：`git add -A; git commit -m "release: v1.0.1 ..."`。
4. 打标签并推送：`git tag -a v1.0.1 -m "v1.0.1"`，然后 `git push origin main`、`git push origin v1.0.1`。
5. 创建 Release：标题用 `v1.0.1 - 大肥鱼桌宠`，说明用该版本在 `CHANGELOG.md` 中的条目，附件为 `dist\大肥鱼桌宠.exe`。
6. 验证远端：`git ls-remote --tags origin`、`gh release view v1.0.1`，并确认 `origin/main` 指向刚推送的提交。
7. 本机已配置持久的 Git / GitHub 工具和登录，**发布完成后不要撤销登录或删除工具**；见下面「其他约定」。

## 其他约定

- 运行环境以 Windows 为准；`tools/build.ps1` 为兼容 Windows PowerShell 5.1 保持纯 ASCII，修改时不要引入无 BOM 的非 ASCII 字符。
- 本机运行与重建依赖：v1.3.0 起只用 Windows 自带的 .NET Framework 4.x（`csc.exe`）重建；运行需要 Microsoft Edge WebView2 Runtime。不再需要 MinGW-w64；Python 3 + Pillow 仅用于可选的文档截图/拼图，不是构建依赖。
- 重新编译前先退出桌宠，避免 exe 被占用导致链接失败。
- 本机 GitHub 工具（持久保留）：`C:\Users\moyin\AppData\Local\Programs\GitHubTools\git\cmd\git.exe` 和 `C:\Users\moyin\AppData\Local\Programs\GitHubTools\gh\bin\gh.exe`；登录已保存在 Windows 凭据管理器（`gh auth status` 可查），不要撤销。若登录失效，用 `gh auth login --web` 按浏览器设备码重新授权。
- 本机运行入口：桌面快捷方式 **大肥鱼桌宠** 指向安装副本 `%LOCALAPPDATA%\Programs\whale-pet\大肥鱼桌宠.exe`。因为 `D:\Doubao` 带 Low 完整性标签，从该工作区的 `dist` 直接运行会导致回收站失效（API 成功但文件被永久删除）；重新构建后请把新的 `dist\大肥鱼桌宠.exe` 复制覆盖安装副本并重启，不要改回直接运行 `dist`。
- 缩放偏好只保存在 `HKCU\Software\DaFeiYuPet\Zoom`（DWORD，50–200，默认 100），自动卖萌开关同键下的 `Auto`（DWORD，0/1，默认 1），白板五只瓷碟音乐键的当前播放源同键下的 `MusicSource`（字符串 `netease` 或 `qq`，默认 `netease`）；改动缩放/自动/音乐源逻辑时不要新增配置文件或联网同步。仅调整文档/版本时不必重建 exe；如果改了 `web/`（页面、模型、素材、vendor）、`src/`、`scripts/` 或 `tools/build.ps1`，必须重建 exe、重新安装副本并实测，更新 README 中的大小与 SHA-256；改动了交互或视觉后最好同时更新 `docs/preview.png`、`docs/gallery.jpg` 与 CHANGELOG，让 README 与 Release 附件保持同步。
- 音乐控制键（v1.5.0 起是白板桌上的五只瓷碟）不新增常驻进程、不联网：网易云音乐通过 `cloudmusic.exe --webcmd=...` 发送命令并读取其本地 `cloudmusic.elog` 尾部状态；QQ 音乐通过 Windows SMTC 控制，`scripts/qq_media.ps1` 是内嵌进 exe、运行时按需解压到 `%LOCALAPPDATA%\DaFeiYuPet\` 的纯 ASCII 辅助脚本，每次查询/操作约 0.8 秒，不轮询。启动与命令期间必须让目标客户端窗口保持最小化（冷启动用最小化方式，并用保护线程在命令后保持最小化、恢复先前前台窗口），不得弹出或恢复客户端主窗；不要把某一平台的媒体键方案套到另一平台。
- 离开桌面休眠（v1.5.1 起）：锁屏/断开或空闲超过阈值（默认 300 秒）时，宿主先调用页面 `sleep` 停掉 ticker、隐藏 WebView2、隐藏窗体并 `TrySuspendAsync`；恢复时 `Resume`、显示 WebView2 与窗体并调用 `wake` 补偿计时。测试可用环境变量 `WHALE_PET_IDLE_PAUSE_SECONDS`（0 关闭空闲休眠，仅测试用，不要写进安装入口或用户偏好）；改动这段逻辑时不要修改用户 HKCU 里的缩放/自动卖萌/音乐源偏好。
- 文件与文件夹删除（v1.5.1 起）：拖放同时接受文件与文件夹；删除沿用 `Microsoft.VisualBasic.FileIO` 的回收站语义（目录用 `DeleteDirectory`，文件用 `DeleteFile`），只允许在普通完整性安装副本里执行，不能改回永久删除，也不能在 `D:\Doubao` 的 Low 完整性目录直接运行。
- ZIP 压缩（v1.5.2 起）：拖放菜单顺序固定为「打开 → 🗜️ 压缩文件 → 删除」，压缩只作为菜单里的一个动作，不改变打开/删除/干饭路径。使用 .NET 内置 `System.IO.Compression` 在线程池生成标准 `.zip`，不调用外部程序、不联网、不加密、不删除源文件。默认输出到第一个被拖入项目所在目录：单选文件以文件名去扩展名命名、单选文件夹以文件夹名命名、多选取第一项；目标已存在时自动 `name (2).zip`、`name (3).zip`，绝不覆盖旧压缩包；文件夹保留顶层目录名、相对路径和空目录，跳过重解析点目录；同名文件条目加 ` (2)`；失败必须清理未完成 ZIP，并用 `FriendlyZipError` 给用户短中文原因（不要把带完整路径的系统异常直接暴露到气泡）。改这段时同时保留 `CompressFilesAsync` / `CreateZipArchive` 的日志（`compress start` / `compress done`）与 `web/app.js` 的 `compressStart` / `compressResult` 气泡处理。
- 应用图标（v1.5.2 起）：`src/res/app.ico` 是圆形蓝徽章头像的多尺寸 ICO（16/24/32/48/64/128/256 帧），由 `src/host/Program.cs` 以 `/win32icon` 编入 exe，并在窗体/托盘/快捷方式使用；`docs/icon.png` 是同一 256×256 母版的 PNG，只用于文档展示。图标画面来自 c_0120 模型预览，沿用模型 CC BY-NC-SA 4.0，不要替换成未授权素材；更换图标后必须重建 exe、重新复制安装副本，并更新 README 的新大小与 SHA-256（生成脚本、候选图与拼图留在不入库的 `build/` 下，不提交临时脚本和候选素材）。
- 白板桌恢复约束：模型自带白板是 `Part18`（父部件 `Part35` 桌布），旧快捷图标组是 `Part114`（父部件 `Part112` 按键）；常隐部件列表只能隐藏 `Part114`/`Part122`/`Part123`/`Part10`/`Part15`/`Part37` 等，不能隐藏 `Part35`/`Part112`/`Part18`，否则白板会消失。桌面巴菲 `Part109` 要保留；`Part119`/`Part121`/`Part162` 是动作道具，不能进常隐列表。
- Live2D 许可边界：`web/model/**` 是 CC BY-NC-SA 4.0（上善无形 → ZipZipPipe → 氵六青），`web/vendor/live2d-vendor.js` 来自 A8Chann（代码 MIT），`web/vendor/live2dcubismcore.min.js` 是 Live2D Inc. 的专有 Redistributable Code（仅可整体随应用分发，不得改许可或拆出单独售卖）；不要把这些文件错误标注为 MIT；不要新增未经授权的模型、贴图或动作。
- 仓库是公开的：README 保留了“仅供个人非商业使用、角色与插画版权归原作者”的说明；不要新增未经授权的素材，也不要擅自更改许可声明。
