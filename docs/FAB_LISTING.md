# Fab 上架资料

上架时照着填。Fab 的规格（2026-12 查阅）在下面的“Fab 规格”一节，带出处；图在 `docs/fab/gallery/`，由 `.\Dev.ps1 gallery` 重新生成。

## 基本信息

| 字段 | 填什么 |
|:---|:---|
| 标题 | `Asset Doctor One`（16 个字符，Fab 建议 30 以内） |
| 类别 | Tools & Plugins → Engine Tools |
| 许可 | Standard，免费（Personal、Professional 两档都设 Free） |
| 分发方式 | Engine Plugin（代码插件） |
| 引擎版本 | 5.1–5.9 全部在本地编译通过（零警告）。先选 5.7、5.8、5.9（Fab 默认只编最新三个大版本）；5.1–5.6 在提交后找 Fab 支持开 |
| 开发平台 | Windows |
| 目标平台 | Win64（插件只有 Editor 模块，不进游戏包） |
| 第三方软件 | 无 |
| 文档链接 | https://github.com/AniBullet/asset-doctor-one#english |
| 标签 | `naming convention` `asset validation` `linter` `batch rename` `editor tool` `pipeline` `content browser` `automation` |

## 短描述（Short Description）

Find assets that break your naming and setup conventions, preview every new name, and fix them in one click.

## 长描述（Long Description）

参考 Language One 的格式：每节一个小标题（中英同一行），每条一句话，先英文后中文。不用 emoji。

```
Asset Doctor One | 资产医生
A health check for your Content folder: right-click a folder, see every asset that breaks your conventions, and fix them in one go.
给项目资产做体检：右键文件夹，查出不合规范的资产，勾选后一键修复。

One Right-Click Scan | 右键一扫
• Content Browser → right-click → Check with Asset Doctor. Results are grouped by rule, each with a one-line reason.
• Reads the Asset Registry only: a scan of thousands of assets takes about a second and loads nothing.
• 内容浏览器右键即查，按规则分组，每条写明原因；只读资产注册表，不加载资产。

See the Fix Before You Apply It | 先看结果再修
• Every naming issue shows old name → new name, with the changed characters highlighted.
• Edit a suggestion in place, find and replace across many, untick what you want to keep, then press Fix.
• Redirectors left behind are cleaned up; Undo Renames puts the old names back.
• 每行显示“旧名 → 新名”并高亮改动；可直接改、可批量替换，修完自动清理重定向器，可一键撤销。

What It Checks | 检查什么
• Naming: type prefix / suffix (Blueprints by parent class), capitalized words, separators, non-English characters
• Folders & paths: illegal characters, casing, disallowed names, empty folders, paths too long, assets in the root, levels outside Maps
• Textures: not a power of two, too large, normal map compression, sRGB on data textures (one-click fix)
• Meshes: dense meshes without LODs or Nanite
• Deep scan (optional): Blueprint compile state, loose nodes, oversized functions, lightmap UVs, sound sample rates
• 命名、文件夹与路径、贴图尺寸与设置、网格 LOD；可选深度检查覆盖蓝图、光照 UV、音频采样率。

Your Rules, Shared With the Team | 规则随项目走
• Naming defaults to Epic's recommended conventions; switch to Epic + Allar (Gamemakin) or edit your own prefix table.
• Turn rules on or off, set severity, give a folder or asset type its own settings — all in the Rules page.
• Saved as Config/AssetDoctorOne/Profile.json: commit it, review changes as a text diff, checked out automatically.
• 默认 Epic 官方命名，可切 Allar 社区方案或自定义前缀表；规则页里开关、改级别、按文件夹 / 类型单独设置；存成项目里的 JSON 文件，团队共用。

For CI and AI Agents | 给 CI 和 AI 用
• Command line: -run=AssetDoctor /Game -Json -FailOn=warning, with a baseline so only new issues fail
• Python / Blueprint API, JSON and HTML reports; MCP tools on UE 5.8+ when the engine's MCP plugin is on
• Ships a short agent skill: check, fix, and derive a profile from the project's existing names
• 命令行（可带基线只拦新增问题）、Python / 蓝图接口、JSON / HTML 报告，UE 5.8+ 提供 MCP 工具，附带给 agent 的 skill。

English & Chinese UI | 中英双语界面
• Follows the editor language. 跟随编辑器语言。

Note | 说明
• Commit to source control before a large batch rename. 批量改名前请先提交版本控制。
• This plugin was developed with AI assistance. 本插件使用 AI 辅助开发。
```

## 技术信息（Technical Information）

在 Fab 的 Unreal Engine 格式中逐项填写。若界面提供独立字段，按字段拆填。保存后重新打开，确认 Technical Information 显示以下内容。

```
Features:
- Scan folders or assets against naming, folder, path, texture and mesh conventions
- Preview and batch-fix names (old → new, highlighted), fix texture settings, delete empty folders
- Rules page: per-rule on/off and severity, per-folder / per-type overrides, custom prefix table
- Command line (-run=AssetDoctor), Python / Blueprint API, JSON and HTML reports, MCP tools (UE 5.8+)

Code Modules:
- AssetDoctorOne (Editor)

Requirements and Plugin Dependencies:
- Unreal Editor on Windows (Win64). Enable Asset Doctor One and restart the editor.
- No additional plugins or third-party software are required for the editor UI or command line.
- Optional: Enable the built-in Model Context Protocol engine plugin on UE 5.8+ to use the MCP tools.
- Optional: Enable the built-in Python Editor Script Plugin to use the Python API.

Number of Blueprints: 0
Number of C++ Classes: 3 UObject classes (Blueprint / Python library, commandlet, editor preferences) plus Slate widgets
Network Replicated: No
Supported Development Platforms: Windows
Supported Target Build Platforms: Win64 (editor only, nothing is packaged into the game)
Documentation: https://github.com/AniBullet/asset-doctor-one#english
Example Project: None. Use an existing project and right-click a folder in the Content Browser.
Important / Additional Notes:
- A default scan reads the Asset Registry only and loads no assets; the optional deep scan loads them.
- Commit to source control before a large batch rename.
- Developed with AI assistance.
```

## 图（gallery）

`docs/fab/gallery/`，全部 1920×1080 PNG，每张不到 3 MB，合计不到 25 MB（`.\Dev.ps1 gallery` 结尾会检查）。第一张是封面，Fab 用它生成缩略图。每张只有一行标题；编辑器按 1.5 倍界面缩放画，原尺寸贴进图里，不缩放，所以字是清楚的。

| 文件 | 内容 |
|:---|:---|
| `01_cover.png` | 封面：大图标、名字、一句话（中英）、UE 5.1 – Latest（只写起点版本，出新引擎包括 UE 6 都不用改图），右边是扫描结果实拍的局部 |
| `02_results.png` | 扫描结果：按规则分组、`旧名 → 新名` 高亮 |
| `03_fixed.png` | 修复后：结果条，剩下的手动问题带“怎么修” |
| `04_rules.png` | 规则页：规范列表、开关、严重级别、单独设置 |
| `05_naming.png` | 规则页：命名方案与自定义前缀表 |
| `06_report.png` | HTML 报告 |
| `07_cli.png` | 命令行与 JSON 输出（CI / AI agent） |

## Fab 规格（2026-12 查阅）

| 项 | 要求 | 出处 |
|:---|:---|:---|
| 图 | 至少 1920×1080，JPEG / PNG，每张 < 3 MB，所有 2D 图合计 < 25 MB | [Fab 技术要求](https://dev.epicgames.com/documentation/en-us/fab/asset-file-format-and-structure-requirements-in-fab) |
| 视频（可选） | 1920×1080，≤ 300 MB，MP4 / MOV / WEBM | 同上 |
| 缩略图 | Fab 从第一张图（或视频第一帧）生成 | [发布商品](https://dev.epicgames.com/documentation/en-us/fab/publishing-assets-for-sale-or-free-download-in-fab) |
| 标题 | 准确简短，建议 30 字符以内 | 同上 |
| 压缩包 | 一个 zip 一个插件，不加密；含 `.uplugin`、`Source/`、`Config/`（按技术审核 省略空 `Content/`），至少一个代码模块；不含 `Binaries/`、`Intermediate/` | [技术要求](https://dev.epicgames.com/documentation/en-us/fab/asset-file-format-and-structure-requirements-in-fab)、[编译排错](https://support.fab.com/s/article/Fab-Plugin-Compilation-Troubleshooting?language=en_US) |
| 每个引擎版本 | 各传一个 zip，Fab 自己编；编不过退回草稿并附日志 | [发布商品](https://dev.epicgames.com/documentation/en-us/fab/publishing-assets-for-sale-or-free-download-in-fab) |
| 引擎范围 | 默认编最新三个大版本，更老的要申请；已上架的版本不能改，只能加 | [编译环境](https://support.fab.com/s/article/Fab-Plugin-Compilation-Environment?language=en_US)、[Fab 更新说明](https://forums.unrealengine.com/t/fab-release-notes/2106369/15) |
| 模块平台 | 每个模块写 `PlatformAllowList` / `PlatformDenyList` | [编译环境](https://support.fab.com/s/article/Fab-Plugin-Compilation-Environment?language=en_US) |
| 大小与命名 | 解压前 ≤ 15 GB；文件和目录名只用英文字母数字 | [技术要求](https://dev.epicgames.com/documentation/en-us/fab/asset-file-format-and-structure-requirements-in-fab) |
| 文档 | 必须有：免费、英文，网页 / txt / pdf / 视频都行 | 同上 |
| 许可与价格 | Standard（可免费）或 CC-BY（仅免费）；Standard 的 Personal / Professional 两档都要设 | [许可与定价](https://dev.epicgames.com/documentation/en-us/fab/licenses-and-pricing-in-fab) |

文件数量 Fab 没有公开上限，只限总大小。`.uplugin` 的 `MarketplaceURL` 上架后由 Fab 回填（Fab 安装的插件里是 `com.epicgames.launcher://ue/Fab/product/<id>`），首发时留空；文档里没有 `FabURL` 字段，论坛有人说审核会要，审核提了再加。

## 提交前

- `.\BuildAllEngines.ps1` 全过
- `.\Package.ps1` 结尾预检通过，`Packages/Release/` 里每个版本一个 zip
- `.\Dev.ps1 gallery` 重新生成图，结尾的尺寸 / 大小检查通过
- 只勾实际编过的引擎版本和平台

## 复提核对

1. 在所有语言的长描述、短描述和技术信息中清除外部许可声明，保留 AI 辅助说明。检查技术信息、文档链接和可选依赖在保存后仍可见。
2. 每个已选 UE 版本都换成新包链接。如果仍使用 v0.1 同名附件的链接，先确认该链接下载到的是新包。匿名下载各链接，用 `Get-FileHash` 与本地同版本 zip 比对 SHA-256。
3. 确认以上操作完成后，可在审核备注中填写以下内容。

> We completed the Technical Information section with features, documentation and optional plugin dependencies, including Model Context Protocol for UE 5.8+. We removed the empty Content folder from every submitted archive. Source headers retain the publisher and year only. We removed external licensing references from the listing and verified that the archives contain no external license, EULA or code of conduct files.
