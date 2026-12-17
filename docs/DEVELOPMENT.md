# 开发、调试、查 bug

## 日常循环

```powershell
.\Dev.ps1 link  -Project D:\Proj\Proj.uproject   # 一次：把插件链接进项目的 Plugins（不复制，改这里项目里即生效）
.\Dev.ps1 build                                  # 编译项目的编辑器（-Project 首次用过后会记住）
.\Dev.ps1 test                                   # 无界面跑插件的自动化测试，列出失败项
.\Dev.ps1 scan -Folder /Game/Env -Deep           # 命令行检查，输出 JSON
.\Dev.ps1 smoke                                  # 端到端冒烟：造几个命名错误的资产 → 扫描 → 一键修复 → 校验 → 清理
.\Dev.ps1 shot                                   # 规则页中英文截图 + 真实输入走一遍，离屏渲染到项目的 Saved\UiShot（不开窗口）
.\Dev.ps1 gallery -Project D:\Blank\Blank.uproject   # Fab 商品图（1920x1080）到 docs\fab\gallery，用空项目
.\Dev.ps1 open                                   # 开编辑器并打开插件的详细日志
.\Dev.ps1 log                                    # 打印上次编辑器日志里和插件有关的行
.\Dev.ps1 core                                   # 纯 C++ 核心测试（要 bash：Git for Windows 或 WSL）
```

| 改了什么 | 跑什么 |
|:---|:---|
| `Private/Core/` 里的判断逻辑 | `Dev.ps1 core`（或推上去让 CI 跑），再 `Dev.ps1 test` |
| 扫描器、面板等引擎侧代码 | `Dev.ps1 build`，编辑器里手点一遍 |
| 规则页的样子或交互 | `Dev.ps1 build` → `Dev.ps1 shot`，中英文两套图都看一遍 |
| 准备发版 | `BuildAllEngines.ps1` → `Package.ps1`（自带预检） |

`Dev.ps1` 在搭建环境里只做过语法检查，没在 Windows 上实跑过；第一次用如果报错，把输出贴出来改。

## 第一次在本地跑（按顺序）

1. `.\Dev.ps1 link -Project <你的 .uproject>`，再 `.\Dev.ps1 build`。有编译错误：只贴**第一条** error 和它前后几行。
2. `.\Dev.ps1 test`：引擎内跑命名用例（和 CI 上的主机测试是同一批），以及 `AssetDoctorOne.Panel.RulesPage`：无界面把规则页和整个面板真的构造出来，每个规范（含单独设置的页签、不检查的文件夹、更多）都选一遍，两种语言的文字引擎字体都画得出，改动写进 `Config/AssetDoctorOne/Profile.json` 再读回来。
3. `.\Dev.ps1 smoke`：主流程（扫描、建议名、改名、清重定向器、JSON）走一遍，每项一行 `ok` / `FAIL`。也可以在编辑器里 `工具 > 执行 Python 脚本` 选 `Tools/smoke_test.py`；把脚本里 `KEEP` 改成 `True` 会留下测试资产，方便在面板上手点。
   - UE 5.7 自身的坑（不装插件也复现）：同一次会话里先 `DeleteDirectory` 过一个文件夹，再用它强删新建的蓝图，会断言 `This->IsA(this)` 崩掉。脚本里删文件夹一律走 `delete_folder`：先单个删蓝图，再删文件夹。插件自己的修复只删空文件夹，不受影响。
4. 开面板手点一遍，对照 `docs/PLAN.md` 里“要顺带确认的假设”。
5. `.\BuildAllEngines.ps1`：装了的引擎版本各编一次。

每一步失败都把输出原样贴回来。冒烟脚本和 `Dev.ps1` 都没在真实引擎上跑过，第一次失败也可能是脚本本身的问题。

## 界面截图（`Dev.ps1 shot`）

改了界面（规则页的布局、文字、交互）后跑一次：`.\Dev.ps1 shot`。它用 `-RenderOffscreen` 跑自动化测试 `AssetDoctorOne.UiShot`（`Private/Tests/AssetDoctorUiShotTests.cpp`），把规则页离屏画出来，用页面自己的按钮和下拉走一遍主要操作（关规则、改严重级别、自定义参数和填错值、加单独设置、命名前缀表展开与筛选、窄窗口、不检查的文件夹、更多、恢复默认），每一步存一张 PNG，中文 `zh_*`、英文 `en_*`，在项目的 `Saved\UiShot\`。

- 每张图旁边有同名 `.txt`：图上每段文字和它画出来的宽高，找空标签、被截断的字、没翻译的字用它比看图快。
- 点击前先重画一次，再用命中网格判断这个控件能不能点到（被盖住、在窗口外、禁用都报错）。
- 背景应是编辑器面板色 `#242424`，日志里有 `[uishot] background` 一行；颜色发白或发黑说明伽马算了两次，见文件里 `FWidgetRenderer` 那段注释。
- 文件夹和类选择器是弹窗，点不到：测试通过友元 `FRulesPageShotAccess` 直接做它们选完后做的事。
- 测试会改、会删项目的 `Config/AssetDoctorOne/Profile.json`，结束时原样放回。`Dev.ps1 test`（`-nullrhi`）里它跳过自己。
- UiShot 画不出的（勾选框的对勾、悬停、弹出菜单、填错时的错误说明）由下面的 UiLive 管。

### 真实输入（`AssetDoctorOne.UiLive`）

`Dev.ps1 shot` 同时跑 `Private/Tests/AssetDoctorUiLiveTests.cpp`：把规则页放进一个真的 `SWindow`，用 `FSlateApplication::ProcessMouseMoveEvent` / `ProcessMouseButtonDownEvent` / `ProcessKeyCharEvent` 等合成鼠标键盘事件去点、去打字，用 `TakeScreenshot` 读窗口像素，截图 `live_*`。查的是：对勾画出来了、左栏悬停变亮、严重级别菜单弹出并选中后写进文件、自定义值填错回车后仍标红且不保存、“添加文件夹 / 添加类型”两个真弹窗能搜能选（类型里没有光照贴图和工厂类）、窄窗口里前缀表筛选时焦点留在搜索框且每行的“×”不出界。

- 只在 `-RenderOffscreen` 下跑：那时 Windows 上用的是 Null 平台应用，窗口是虚拟的，合成输入动不了真鼠标，也不抢屏幕。直接开着的编辑器里它跳过自己。
- 每步之后等几帧且至少 0.4 秒：离屏帧很快，搜索框要停顿一下才把文字交出去。
- 填错值弹出的错误说明也是一个子窗口，找菜单时跳过它。
- 测试用的编辑器开始时没加载 Content Browser（真编辑器早就加载了），测试先加载它；否则文件夹选择器第一次打开时加载模块，会把刚弹出的菜单关掉。
- 点击前先把光标移到按钮上停一下（像手那样），刚被重建掉的按钮不会吞掉下一次点击。

## 商品图（`Dev.ps1 gallery`）

用一个空项目跑：`Tools/gallery_content.py` 在 `/Game/Demo` 造一批典型错误（它只删自己造的 `/Game/Demo`，项目自己有这个文件夹就停下），导出 HTML 报告；再跑一次命令行，记下它真实打印的内容；然后 `AssetDoctorOne.Gallery`（`Private/Tests/AssetDoctorGalleryTests.cpp`）按 1.5 倍界面缩放把面板离屏画出来（1800×900）：扫描结果、修复后、规则页、自定义前缀表；最后 `Tools/make_gallery.py` 用浏览器把它们原尺寸贴到 1920×1080 的 PNG 上（上面一行标题，不缩放，缩放会糊），放进 `docs/fab/gallery/`，并检查 Fab 的限制（每张 < 3 MB，合计 < 25 MB）。图里的文字是英文。

## 调试手段

| 想知道 | 怎么看 |
|:---|:---|
| 插件做了什么、花了多久 | 输出日志里筛 `LogAssetDoctor`。每次扫描一行：资产数、问题数、耗时 |
| 每一条发现 | 启动参数 `-LogCmds="LogAssetDoctor Verbose"`，或控制台 `Log LogAssetDoctor Verbose` |
| 怀疑是界面的问题还是扫描的问题 | 控制台 `AssetDoctor.Scan /Game/Env`（加 `deep` 跑深度检查）：不经过面板，结果直接进日志 |
| 某个资产为什么报 / 不报 | Python：`unreal.AssetDoctorLibrary.suggest_name("/Game/Env/rock")`；规则匹配看 `Core/NameSolver.h` 的 `MatchRules` |
| 用户反馈的问题怎么复现 | 让对方在面板 `导出 → 复制诊断信息` 贴过来（引擎 / 插件版本、生效的检查配置文件、各规则命中数），再要一份 `导出 → JSON 文件` |
| 判断逻辑的 bug | 先在 `Tests/CoreTests.cpp` 或 `NameSolverCases.inl` 写一条会失败的用例，再改 `Core/` |

## 查 bug 的顺序

1. **先复现成一条命令**：能用 `AssetDoctor.Scan` 或 `suggest_name` 复现的，就不用开面板点。
2. **判断是哪一层**：`Core/`（纯逻辑，有主机测试）→ `AssetDoctorScanner`（读注册表、组装问题）→ `SAssetDoctorPanel`（显示和操作）。控制台命令结果对、面板不对，就是面板层。
3. **逻辑层的 bug 一律先补用例**再改，CI 会一直守着。
4. **编译错误**：只看第一条 error，后面的多半是连带的。跨版本的 API 差异用 `ENGINE_MAJOR_VERSION` / `ENGINE_MINOR_VERSION` 判断，写在用到的那一处，不要散成一堆宏。

## 注册表标签不确定时

好几条规则依赖资产注册表里的标签名和取值（`Dimensions`、`CompressionSettings`、`SRGB`、`Triangles`、`LODs`、`NaniteEnabled`）。怀疑某个版本对不上时，在编辑器 Python 里看实际值：

```python
import unreal
data = unreal.EditorAssetLibrary.find_asset_data("/Game/Env/T_Rock_N")
print(data.get_tag_value("CompressionSettings"), data.get_tag_value("SRGB"))
```

## macOS 验证

插件描述文件允许 Mac，但 Windows 编译、核心单测和源码评审不能代替 Mac 编辑器验证。没有实际跑过的引擎版本和架构，先不在 Fab 声明为已验证支持。

在装有兼容 Xcode 和 Unreal Engine 的 Mac 上，逐个验证计划发布的引擎版本：

```bash
./BuildMac.sh "/Users/Shared/Epic Games/UE_5.9"
```

脚本用 RunUAT BuildPlugin 编译 Mac 编辑器插件，保留引擎默认的 Unity Build 和 shadow 警告，并用 lipo 检查编辑器 dylib 同时包含 arm64 和 x86_64。输出与日志保存在脚本打印的临时目录，不覆盖 Fab 的源码 ZIP。UE 与 Xcode 版本搭配见 [Epic 的 macOS 开发要求](https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine)。

编译通过只说明二进制存在。要验证运行体验，另开临时项目：启用插件、从内容浏览器扫描、打开规则页并筛选命名表、保存并重读规则、导出 JSON/HTML。再试 ⌘F、剪贴板和打开 HTML；若宣称支持可选的 Python 或 MCP 功能，再在对应引擎版本实际跑一次。Fab 复审结果与编辑器测试分别记录。
