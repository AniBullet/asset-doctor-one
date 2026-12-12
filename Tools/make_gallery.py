# Copyright Bullet.S. MIT License.
#
# Fab gallery pictures: real editor captures (from the AssetDoctorOne.Gallery test) laid out on 1920x1080 cards
# with a caption, plus the HTML report and the command line output. Needs Python Playwright and Edge or Chrome.
#
#   python Tools/make_gallery.py <raw dir> [<out dir>]
#
# <raw dir> holds what `.\Dev.ps1 gallery` collected: results.png, fixed.png, rules.png, naming.png, report.html,
# cli.txt. Writes 01_cover.jpg ... 07_cli.jpg into <out dir> (default docs/fab/gallery) and checks Fab's limits:
# at least 1920x1080, each under 3 MB, all together under 25 MB.

import base64
import html
import sys
from pathlib import Path

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parent.parent
WIDTH, HEIGHT = 1920, 1080
MAX_FILE = 3 * 1024 * 1024
MAX_TOTAL = 25 * 1024 * 1024

STYLE = """
* { box-sizing: border-box; margin: 0; padding: 0; }
body { width: 1920px; height: 1080px; overflow: hidden; background: radial-gradient(ellipse at 20% 0%, #23313f 0%, #151515 55%);
       font-family: "Segoe UI", "Microsoft YaHei UI", sans-serif; color: #e8e8e8; }
.card { display: flex; height: 100%; padding: 72px 80px; gap: 64px; align-items: center; }
.text { flex: 0 0 480px; }
.kicker { color: #3fb950; font-size: 22px; font-weight: 600; letter-spacing: .08em; text-transform: uppercase; margin-bottom: 20px; }
h1 { font-size: 56px; line-height: 1.1; font-weight: 700; margin-bottom: 24px; }
.en { font-size: 26px; line-height: 1.45; color: #c9c9c9; margin-bottom: 18px; }
.zh { font-size: 24px; line-height: 1.5; color: #8f8f8f; }
.shot { flex: 1; display: flex; justify-content: center; }
.shot img { max-width: 100%; max-height: 936px; border-radius: 10px; border: 1px solid #3a3a3a;
            box-shadow: 0 24px 60px rgba(0,0,0,.55); }
.cover { flex-direction: column; justify-content: center; text-align: center; gap: 36px; padding-top: 56px; }
.brand { display: flex; align-items: center; gap: 28px; justify-content: center; }
.brand img { width: 112px; height: 112px; }
.brand h1 { font-size: 84px; margin: 0; }
.tag { font-size: 32px; color: #c9c9c9; }
.tag small { display: block; font-size: 26px; color: #8f8f8f; margin-top: 8px; }
.cover .shot img { max-height: 640px; }
pre { background: #0d1117; border: 1px solid #30363d; border-radius: 10px; padding: 28px 32px; font: 17px/1.65 "Cascadia Mono", Consolas, monospace;
      color: #c9d1d9; white-space: pre; max-height: 936px; overflow: hidden; box-shadow: 0 24px 60px rgba(0,0,0,.55); width: 100%; }
pre .p { color: #3fb950; } pre .n { color: #79c0ff; } pre .w { color: #d29922; } pre .e { color: #f85149; } pre .d { color: #8b949e; }
"""


def data_url(path):
    kind = "png" if path.suffix.lower() == ".png" else "jpeg"
    return "data:image/%s;base64,%s" % (kind, base64.b64encode(path.read_bytes()).decode())


def page(body):
    return "<!DOCTYPE html><html><head><meta charset='utf-8'><style>%s</style></head><body>%s</body></html>" % (STYLE, body)


def card(kicker, title, en, zh, shot_html):
    return page("""<div class="card"><div class="text"><div class="kicker">%s</div><h1>%s</h1><p class="en">%s</p><p class="zh">%s</p></div>
<div class="shot">%s</div></div>""" % (kicker, title, en, zh, shot_html))


def cli_block(text):
    """The command line as a terminal shows it: commands in green, the severity of each finding in its colour."""
    lines = []
    for line in html.escape(text).splitlines():
        if line.startswith("&gt; "):
            line = '<span class="p">%s</span>' % line
        elif line.startswith("Asset Doctor:"):
            line = '<span class="d">%s</span>' % line
        for tag, css in (("[error]", "e"), ("[warning]", "w"), ("[info]", "n")):
            line = line.replace(tag, '<span class="%s">%s</span>' % (css, tag))
        lines.append(line)
    return "<pre>%s</pre>" % "\n".join(lines)


def main():
    raw = Path(sys.argv[1]).resolve()
    out = Path(sys.argv[2]).resolve() if len(sys.argv) > 2 else ROOT / "docs" / "fab" / "gallery"
    out.mkdir(parents=True, exist_ok=True)
    icon = ROOT / "AssetDoctorOne" / "Resources" / "Icon128.png"

    with sync_playwright() as playwright:
        browser = None
        for channel in ("msedge", "chrome"):
            try:
                browser = playwright.chromium.launch(channel=channel)
                break
            except Exception:
                continue
        if browser is None:
            browser = playwright.chromium.launch()
        view = browser.new_page(viewport={"width": WIDTH, "height": HEIGHT})

        # The HTML report itself, as a browser shows it.
        view.set_viewport_size({"width": 1180, "height": 880})
        view.emulate_media(color_scheme="dark")
        view.goto((raw / "report.html").as_uri())
        view.wait_for_timeout(500)
        view.screenshot(path=str(raw / "report.png"))
        view.set_viewport_size({"width": WIDTH, "height": HEIGHT})

        def img(name):
            return '<img src="%s">' % data_url(raw / name)

        cards = {
            "01_cover": page("""<div class="card cover"><div class="brand"><img src="%s"><h1>Asset Doctor One</h1></div>
    <p class="tag">Find what breaks your conventions. Preview every fix. Apply in one click.<small>资产规范体检 · 预览新名字 · 一键修复</small></p>
    <div class="shot">%s</div></div>""" % (data_url(icon), img("results.png"))),
            "02_results": card("Scan", "One right-click,<br>every problem",
                               "Issues grouped by rule, each with its reason. Naming fixes show <b>old → new</b>, the changed characters highlighted.",
                               "右键一扫，按规则分组；命名问题显示“旧名 → 新名”，高亮改动。", img("results.png")),
            "03_fixed": card("Fix", "Fix what can be fixed",
                             "Rename everything ticked, set texture options right, delete empty folders. Redirectors are cleaned up, and Undo Renames is one click away.",
                             "勾选的一键修好，重定向器自动清理；剩下的写明怎么修。", img("fixed.png")),
            "04_rules": card("Rules", "Your rules, per folder",
                             "Switch rules on or off, set severity, and give a folder or asset type its own settings. Saved as a JSON file the team commits.",
                             "规则开关、严重级别、按文件夹 / 类型单独设置；存成项目里的 JSON，团队共用。", img("rules.png")),
            "05_naming": card("Naming", "Epic's names, or yours",
                              "Epic's recommended prefixes by default, the Allar style guide one click away, or your own prefix table.",
                              "默认 Epic 官方命名，可切 Allar 社区方案，或自定义前缀表。", img("naming.png")),
            "06_report": card("Report", "Share the result",
                              "Export an HTML report with a summary and every issue, or JSON for tools.",
                              "导出 HTML 报告或 JSON，发给团队或交给工具。", img("report.png")),
            "07_cli": card("CI & AI agents", "Runs in CI, too",
                           "A commandlet for CI with a baseline so only new issues fail, a Python / Blueprint API, MCP tools on UE 5.8+, and a skill for AI agents.",
                           "命令行可进 CI（带基线只拦新增），Python / 蓝图接口，UE 5.8+ 的 MCP 工具，附带 agent skill。",
                           cli_block((raw / "cli.txt").read_text(encoding="utf-8-sig"))),
        }

        total = 0
        problems = []
        for name, content in cards.items():
            view.set_content(content)
            view.wait_for_timeout(200)
            path = out / (name + ".jpg")
            view.screenshot(path=str(path), type="jpeg", quality=90)
            size = path.stat().st_size
            total += size
            print("[gallery] %s %dx%d %.0f KB" % (path.name, WIDTH, HEIGHT, size / 1024))
            if size >= MAX_FILE:
                problems.append("%s is %.1f MB (Fab: under 3 MB)" % (path.name, size / 1048576))
        browser.close()

    if total >= MAX_TOTAL:
        problems.append("all pictures are %.1f MB (Fab: under 25 MB)" % (total / 1048576))
    for problem in problems:
        print("[gallery] FAIL " + problem)
    print("[gallery] %d pictures, %.1f MB in %s" % (len(cards), total / 1048576, out))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
