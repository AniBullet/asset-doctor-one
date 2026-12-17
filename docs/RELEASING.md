# 发版流程

1. 本地全引擎编译：`.\BuildAllEngines.ps1`（只编装了的版本，可传 `-Versions 5.4,5.7`）。有失败不发版。
2. 自动化测试：`.\Dev.ps1 test`，或编辑器里 `工具 > Session Frontend > Automation` 勾 `AssetDoctorOne`。
3. 改 `AssetDoctorOne/AssetDoctorOne.uplugin`：`VersionName` 升版本，整数 `Version` 加一。
4. 在 `CHANGELOG.md` 顶部加小节，格式固定（见下面“改动记录格式”）。
5. 打包：`.\Package.ps1`（可传 `-Versions 5.7,5.8`）。产物在 `Packages/Release/`，结尾自动跑预检。
6. 合到 main：**Release** 工作流自动打包、预检并发布 GitHub Release。版本号对应的 tag 已存在时跳过，所以只有升了版本号才会发新版。CI 编不了引擎，第 1、2 步要在合并前做完。
7. 界面有变化时重新生成商品图：`.\Dev.ps1 gallery -Project <空项目>`，结果在 `docs/fab/gallery/`。
8. Fab：在商品的每个引擎版本下上传对应的 `NN_AssetDoctorOne_UE5.x.zip`。首次上架后把 Fab 链接填进 `.uplugin` 的 `MarketplaceURL`。商品页文案草稿在 [FAB_LISTING.md](FAB_LISTING.md)。

## 改动记录格式

发布说明原样取自这一节。分类照 [Keep a Changelog](https://keepachangelog.com/)。

```markdown
### vX.Y

#### 新增
- 贴图尺寸一键修复

#### 优化
- 扫描更快

#### 修复
- 改名后残留重定向器

---

#### Added
- One-click texture size fix

#### Changed
- Faster scan

#### Fixed
- Leftover redirectors after rename
```

条数、字数、分类、空行由 `Tools/preflight.py` 检查（CI 同跑）。只写用户能感知的变化，不写原因和实现。

## Fab 对代码插件压缩包的要求

来自 Fab 官方文档《Asset File Format and Structure Requirements in Fab》的 Unreal Engine Code Plugins 一节（2026-12 查阅）：

| 要求 | 这里怎么满足 |
|:---|:---|
| 上传 `.zip`，一个 zip 只含一个插件，不加密 | `Package.ps1` 每个 zip 里只有一个 `AssetDoctorOne/` 文件夹 |
| 通用文档列出 `.uplugin`、`Source`、`Content`、`Config` | 本插件没有内容资产，按 Fab 技术审核的明确要求省略空 `Content/` |
| 至少一个代码模块 | `AssetDoctorOne`（Editor） |
| Fab 会按你勾选的每个引擎版本自动编译；编译失败会退回草稿并给出日志 | 发版前 `BuildAllEngines.ps1` 全过；模块写了 `PlatformAllowList` |
| 不同引擎版本功能不同才需要分别上传 | 代码是同一份；仍按版本各出一个带 `EngineVersion` 的 zip，上传时不会选错 |

Fab 审核（TRC）要求每个源文件和头文件（含 `.inl`、`.Build.cs`）首行注明发行者和发布年份：`// Copyright (c) 2026 Bullet.S.`。打包时仅移除源码首行的 MIT 字样，仓库许可不变。商品描述和技术信息不得带外部许可说明。

没在官方文档里查到明确条文、但沿用老商城惯例一并检查的：文件和目录名只用英文字母数字、插件内路径不超过 170 字符。

**待确认**：同一份代码是否只传一个不带 `EngineVersion` 的 zip 就能让 Fab 编所有版本。首次上架时在上传页试一下，结论记到这里。

## 预检查什么

`python Tools/preflight.py [--zips Packages/Release]`，CI 每次提交都跑源码部分：

- `.uplugin`：必填字段、`Version` 是整数、模块有 `PlatformAllowList`、源码里不带 `EngineVersion`
- 模块的 `.Build.cs` 存在，`Config`、`Resources/Icon128.png` 存在，没有混入 `Binaries` / `Intermediate`
- 源文件是合法 UTF-8、首行有一致的版权声明、路径长度和命名合规
- 不用编译器也能查出的编译错误：`Printf` / `UE_LOG` 的格式串不是 `TEXT("...")` 字面量
- 给 agent 的 skill（`Skills/asset-doctor/`）：入口 `SKILL.md` 有 `name` / `description`、不超过 60 行，参考文件都被它链到，文档里没有抄规则清单，文档里写到的命令行选项、Python 函数、MCP 工具在代码里都有
- `CHANGELOG.md` 有当前版本的小节，且符合“改动记录格式”
- `README.md`：单行字数上限，中英结构一致
- zip：顶层只有插件文件夹、描述文件、Source、Config 齐全，无空或未使用的 Content 目录，源码首行只保留版权声明，无常见外部许可或行为准则文件、带 `Skills/asset-doctor/SKILL.md`、`EngineVersion` 和文件名一致、版本号和源码一致
