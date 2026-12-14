# Copyright (c) 2026 Bullet.S. MIT License.
#
# Fab gallery pictures: real editor captures (from the AssetDoctorOne.Gallery test, drawn at 1.5x) placed 1:1 on
# 1920x1080 cards under a one-line title, plus the HTML report and the command line output. Needs Python Playwright
# and Edge or Chrome.
#
#   python Tools/make_gallery.py <raw dir> [<out dir>]
#
# <raw dir> holds what `.\Dev.ps1 gallery` collected: results.png, fixed.png, rules.png, naming.png, report.html,
# cli.txt. Writes 01_cover.png ... 07_cli.png into <out dir> (default docs/fab/gallery) and checks Fab's limits:
# at least 1920x1080, each under 3 MB, all together under 25 MB.
#
# Nothing is scaled: a screenshot larger than its frame is cropped, never shrunk, so the editor's text stays sharp.

import base64
import importlib.util
import html
import sys
from pathlib import Path

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parent.parent
WIDTH, HEIGHT = 1920, 1080
SHOT_W, SHOT_H = 1800, 900   # the frame under the title; the editor window is captured at this size
MAX_FILE = 3 * 1024 * 1024
MAX_TOTAL = 25 * 1024 * 1024

STYLE = """
* { box-sizing: border-box; margin: 0; padding: 0; }
body { width: 1920px; height: 1080px; overflow: hidden; background: #161616;
       font-family: "Segoe UI", "Microsoft YaHei UI", sans-serif; color: #f0f0f0; }
.head { height: 180px; display: flex; flex-direction: column; justify-content: center; padding: 0 60px; }
h1 { font-size: 54px; font-weight: 700; line-height: 1.1; }
h1 em { font-style: normal; color: #3fb950; }
.zh { font-size: 28px; color: #9a9a9a; margin-top: 10px; }
.frame { width: 1800px; height: 900px; margin: 0 auto; overflow: hidden; border-radius: 10px 10px 0 0;
         border: 1px solid #3a3a3a; border-bottom: none; background: #1a1a1a; }
.frame img { display: block; }
.cover .head { flex-direction: row; align-items: center; justify-content: flex-start; gap: 28px; }
.cover .head img { width: 96px; height: 96px; }
pre { font: 26px/1.6 "Cascadia Mono", Consolas, monospace; color: #c9d1d9; background: #0d1117; height: 100%;
      padding: 36px 44px; white-space: pre; }
.poster { position: relative; width: 1920px; height: 1080px; overflow: hidden;
          background: radial-gradient(circle at 18% 40%, #123322 0%, #161616 55%); }
.poster .side { position: absolute; left: 120px; top: 0; bottom: 0; width: 760px; display: flex;
                flex-direction: column; justify-content: center; }
.poster .side img { width: 200px; height: 200px; margin-left: -12px; }
.poster h1 { font-size: 84px; margin-top: 36px; letter-spacing: -1px; }
.poster .en { font-size: 38px; line-height: 1.35; color: #d8d8d8; margin-top: 28px; }
.poster .en em { font-style: normal; color: #3fb950; }
.poster .zh { font-size: 34px; margin-top: 18px; }
.poster .tags { display: flex; gap: 16px; margin-top: 56px; }
.poster .tags span { font-size: 26px; padding: 8px 22px; border-radius: 22px; border: 1px solid #3fb950; color: #3fb950; }
.poster .tags span + span { border-color: #4a4a4a; color: #b0b0b0; }
.poster .shot { position: absolute; left: 980px; top: 170px; width: 1020px; height: 740px; overflow: hidden;
                border-radius: 12px; border: 1px solid #3a3a3a; box-shadow: 0 30px 80px rgba(0, 0, 0, 0.6); }
.poster .shot img { display: block; margin: -170px 0 0 0; }
pre .p { color: #3fb950; } pre .n { color: #79c0ff; } pre .w { color: #d29922; } pre .e { color: #f85149; } pre .d { color: #8b949e; }
"""


def data_url(path):
    return "data:image/png;base64," + base64.b64encode(path.read_bytes()).decode()


def page(body):
    return "<!DOCTYPE html><html><head><meta charset='utf-8'><style>%s</style></head><body>%s</body></html>" % (STYLE, body)


def card(title, zh, inner):
    return page('<div class="head"><h1>%s</h1><div class="zh">%s</div></div><div class="frame">%s</div>' % (title, zh, inner))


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
    for old in out.glob("*.jpg"):
        old.unlink()
    # The cover needs the icon far larger than Icon128.png: draw it at size from the same geometry.
    spec = importlib.util.spec_from_file_location("make_icon", ROOT / "Tools" / "make_icon.py")
    make_icon = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(make_icon)
    icon = raw / "icon200.png"
    make_icon.write_png(icon, size=200, margin=8)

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

        # The HTML report as a browser shows it, at the same 1.5x as the editor captures.
        report = browser.new_page(viewport={"width": SHOT_W * 2 // 3, "height": SHOT_H * 2 // 3}, device_scale_factor=1.5,
                                  color_scheme="dark")
        report.goto((raw / "report.html").as_uri())
        report.wait_for_timeout(500)
        report.screenshot(path=str(raw / "report.png"))

        def img(name):
            return '<img src="%s">' % data_url(raw / name)

        cards = {
            "01_cover": page('<div class="poster"><div class="side"><img src="%s"><h1>Asset Doctor One</h1>'
                             '<div class="en">Check asset naming and setup.<br><em>Fix it in one click.</em></div>'
                             '<div class="zh">虚幻引擎资产规范检查，一键修复</div>'
                             '<div class="tags"><span>UE 5.1 – Latest</span><span>Editor plugin</span><span>CLI · CI · AI agents</span></div></div>'
                             '<div class="shot">%s</div></div>' % (data_url(icon), img("results.png"))),
            "02_results": card("See every new name <em>before</em> renaming", "先看新名字，再改", img("results.png")),
            "03_fixed": card("Fix in one click, <em>undo</em> in one click", "一键修复，一键撤销", img("fixed.png")),
            "04_rules": card("Rules per folder and asset type", "按文件夹、按资产类型设置规则", img("rules.png")),
            "05_naming": card("Epic naming, or <em>your own</em> prefixes", "Epic 官方命名，或自定义前缀", img("naming.png")),
            "06_report": card("Share an HTML report", "导出 HTML 报告", img("report.png")),
            "07_cli": card("Runs in <em>CI</em> and for AI agents", "命令行、CI、AI agent 都能用",
                           cli_block((raw / "cli.txt").read_text(encoding="utf-8-sig"))),
        }

        view = browser.new_page(viewport={"width": WIDTH, "height": HEIGHT})
        total = 0
        problems = []
        for name, content in cards.items():
            view.set_content(content)
            view.wait_for_timeout(200)
            path = out / (name + ".png")
            view.screenshot(path=str(path))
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
