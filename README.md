<a id="readme-top"></a>

<div align="center">

# AssetDoctorOne

**虚幻引擎资产规范体检与一键修复**<br>
Unreal Engine Asset Convention Checker & Batch Fixer

[![Release](https://img.shields.io/github/v/release/AniBullet/asset-doctor-one)](https://github.com/AniBullet/asset-doctor-one/releases/latest)
[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.1%2B-313131?logo=unrealengine)](https://www.unrealengine.com/)
[![License](https://img.shields.io/github/license/AniBullet/asset-doctor-one)](LICENSE)

[中文](#中文) | [English](#english) | [更新日志](CHANGELOG.md)

![扫描结果](docs/fab/gallery/02_results.png)

</div>

## 中文

### 功能

| 功能 | 说明 |
|:---|:---|
| 命名 | 前缀、后缀、大小写，一键改名可撤销 |
| 文件夹 | 非法字符、路径过长、位置不对 |
| 贴图 | 尺寸和设置检查，一键修复 |
| 网格与清理 | 缺 LOD、空文件夹、重定向器、失效引用 |
| 深度检查 | 蓝图、光照 UV、音频（可选） |
| 收尾 | HTML 报告、忽略列表 |
| 自动化 | 命令行、Python、蓝图、JSON |
| AI Agent | MCP（UE 5.8+）、[skill](AssetDoctorOne/Skills/asset-doctor/SKILL.md) |

### 安装

从 [Releases](https://github.com/AniBullet/asset-doctor-one/releases/latest) 下载，解压到项目 `Plugins` 目录，重启编辑器。

### 使用

1. 右键文件夹或资产 → `用 Asset Doctor 检查`
2. 核对新名，取消不想改的
3. 点 `修复`

> 批量改名前先提交版本控制。撤销改名不恢复已删的空文件夹。

### 配置

- 项目规则：`Config/AssetDoctorOne/Profile.json`，随项目入库
- 个人偏好：面板右上角 `偏好`
- 命名方案：默认 Epic，可选 [Allar 或自定义](docs/NAMING_RULES.md)

## English

### Features

| Feature | What it does |
|:---|:---|
| Naming | Prefix, suffix, casing; rename with undo |
| Folders | Illegal characters, long paths, wrong location |
| Textures | Size and setting checks, one-click fix |
| Meshes & cleanup | Missing LODs, empty folders, redirectors, broken references |
| Deep scan | Blueprints, lightmap UVs, audio (optional) |
| Wrap-up | HTML report, ignore list |
| Automation | Command line, Python, Blueprint, JSON |
| AI agents | MCP (UE 5.8+), [skill](AssetDoctorOne/Skills/asset-doctor/SKILL.md) |

### Install

Download from [Releases](https://github.com/AniBullet/asset-doctor-one/releases/latest), unzip into `Plugins`, restart the editor.

### Usage

1. Right-click assets → `Check with Asset Doctor`
2. Review new names, untick exceptions
3. Click `Fix`

> Commit before bulk renames. Undo does not restore deleted folders.

### Configuration

- Project rules: `Config/AssetDoctorOne/Profile.json`, versioned with the project
- Preferences: `Editor Preferences > Plugins > Asset Doctor One`
- Naming: Epic by default, [Allar or custom](docs/NAMING_RULES.md)

## CLI / Python

```bat
UnrealEditor-Cmd.exe Proj.uproject -run=AssetDoctor /Game -Json -FailOn=warning
```

```python
unreal.AssetDoctorLibrary.scan_to_json(["/Game/Env"], False)
unreal.AssetDoctorLibrary.fix_naming(["/Game/Env"])
```

## 开发 / Development

```bash
./Tests/run.sh          # tests, no engine needed
.\Dev.ps1 build         # build, test, scan
.\BuildAllEngines.ps1   # UE 5.1-5.9
.\Package.ps1           # Fab zips
```

[AGENTS.md](AGENTS.md) · [开发 / Dev](docs/DEVELOPMENT.md) · [规划 / Plan](docs/PLAN.md) · [界面 / UI](docs/design/ui-v2.html)

## 许可 / License

- [MIT](LICENSE)
- 命名参考 / Naming: [Allar UE5 Style Guide](https://github.com/Allar/ue5-style-guide), Epic
- 插件使用 AI 辅助编写 / This plugin is AI-assisted.

---

<sub>© Bullet.S · [X / Twitter](https://x.com/aniBulletCom) · [回到顶部 / Top](#readme-top)</sub>
