#!/usr/bin/env python3
"""Writes every Glate mock page and the index. The screens are drawn in the browser by
gl/screens.js with the design system's mock kit (ds/, a copy of the studio's, never edited
here). This script holds each page's notes and its approval.
Run: python3 DOCS/mocks/build.py"""
import json
from pathlib import Path

OUT = Path(__file__).resolve().parent
ASK = '<span class="ask">Your call:</span> '
PRO_LABEL = ("<b>Changed 2026-12-31, at your word:</b> the Pro label shows only to people on Free, not in the first "
             "15 days and not once Pro is bought. The Plan switch above shows both.")
# file, the approved mock from before, title, what is on it, notes
PAGES = [
    ("main", "main-welcome.html", "Main window", "A translation, first start, empty, translating, reading, too long", [
        "<b>Changed 2026-12-31, at your word:</b> drawn for the new look, not after 4.6.1. The languages are on top, where you choose first. Each text is a card with its own tools at the foot, and Translate is a button with its name on it. Nothing lies over a text or a scroll bar.",
        "Line by line and History have words beside their icons. Help, Settings, Account and About move into one main menu, as in Omnidict.",
        "New: while a text is translated the last one stays, paler, and Translate shows a ring. Copy says it copied.",
        ASK + "a text over 5,000 characters is cut off silently today. Here a line says how much was left out, with a button that puts the rest in next.",
        ASK + "the icon and the name Glate leave the bar, since the title bar above says both. History and Line by line move to the left.",
        "<b>Changed 2026-12-31, approved:</b> the two language boxes get the soft fill and round ends of the Online mark. They stay a little taller than it, since they are used most, and get wider, so English (detected) is no longer cut off.",
        PRO_LABEL]),
    ("offline", "main-offline.html", "Online and offline", "The mark at the top, the switch on 429, a missing language, finding the language", [
        "<b>Added 2026-12-30, at your word:</b> an Online mark in the same place as the Offline one, so the top always says where translations are made.",
        ASK + "a click on the mark opens the choice, online or offline. Today a click on Offline opens the languages; that is now in the same menu.",
        "The line under an offline result stays as approved.",
        "New: Translate online in the question about a missing language, for this one text.",
        "<b>Added 2026-12-30, at your word:</b> Auto Detect works offline (the last three screens). Today Glate assumes the language you chose last, or asks you to choose one.",
        "The language is found on this computer. When a text is too short to tell, Glate asks and never guesses.",
        PRO_LABEL]),
    ("errors", "error.html", "When something fails", "Google limits requests, no internet, reading aloud", [
        ASK + "today every failure opens a window over the app. Here the reason stands where the translation would be, with Try again, and nothing has to be closed.",
        "Translate offline shows when both languages are downloaded, or offers the download."]),
    ("history", "", "History", "The list, search, clearing, empty", [
        "Both texts of an entry under each other, instead of side by side and cut in half.",
        "Clear history still asks first."]),
    ("line-by-line", "", "Line by line", "Each line beside its translation", [
        "One list with both languages in a row, instead of two lists and two boxes that repeat the chosen line. Copy and read are on the line itself."]),
    ("share", "", "Share or export", "Email, link, audio, text file", [
        "Each way to share is a row that says what it does. What happened shows on the same row instead of in a box at the bottom.",
        "The link row says that anyone with the link can read the text.",
        "<b>Changed 2026-12-31, at your word:</b> the text can be made taller, by a small handle at its lower edge. The same in Report a problem.",
        "<b>Changed 2026-12-31, after the audit:</b> a failed export says so in one line, since Try again stands beside it.",
        PRO_LABEL]),
    ("languages", "", "Offline languages", "Download, update, remove", [
        "The same list, with sizes, progress in MB, and an Update button. Today an update can only be had by removing the language first."]),
    ("settings", "settings.html", "Settings", "Translation, Quick Translate, Appearance, General", [
        "The shared Settings sheet: pages at the left, search, changes saved at once.",
        "New: a reading voice for each language (GitHub #6). One voice for every language, then exceptions you add.",
        "New: Size of text and controls, as in every Ktechpit app.",
        "On a processor without SSE4.1 offline translation is shown switched off, with the reason.",
        PRO_LABEL]),
    ("menus", "help-menu.html", "Menus", "Main menu and tray menu", [
        "One main menu in place of four buttons and the Help menu.",
        "<b>Changed 2026-12-31:</b> at the right of Account the menu says Free, Forever or Until a date. During the trial it says nothing: the days left are only in Account (your word)."]),
    ("account", "plans.html", "Account and Pro", "Trial, Free, Pro, what Pro adds, the questions", [
        "The shared Account sheet and wording. What Pro adds has two columns, Free and Pro; the trial is in Account.",
        "The trial stays 15 days, as now. Free reads 20 texts aloud a day, 6 until 4.6.1 (your word, 2026-12-31).",
        "<b>Changed 2026-12-31, at your word:</b> Account follows the studio standard. A plan that runs for a time, ends soon or has ended was missing. Ktechpit Pass is a quiet line in Account and in What Pro adds.",
        "New: one line above the texts, shown once, when the trial or a plan ends."]),
    ("tour", "", "Welcome tour", "What Glate can do, on one sheet", [
        "Until 4.6.1 the tour is nine slides that turn by themselves, with pictures of the old window. Here it is one sheet with five things Glate does.",
        ASK + "one sheet instead of slides. Each line has a button that goes to the place itself, and there are no pictures that grow old.",
        "<b>Changed 2026-12-31:</b> the first line says press Translate instead of press the arrow.",
        PRO_LABEL,
        "Your name, Donate and the other apps stay in About, as in every Ktechpit app."]),
    ("about", "about.html", "About, What's new, Report a problem, Shortcuts", "The sheets every Ktechpit app shares", [
        "The shared sheets. Credits and licences open from About.",
        "The notes in What's new are an example, not the final text for 4.7.0.",
        "<b>Changed 2026-12-31, after the audit:</b> Send by email reads Email it in Report a problem, so its buttons fit a small window with large text."]),
]
LATER = ("main", "share", "menus", "account", "about", "tour")
APPROVED: dict[str, str] = {p[0]: "2026-12-31" if p[0] in LATER else "2026-12-30" for p in PAGES}  # only with the owner's word: "yes approved", "approved"

# the sections that wait on a page approved before; a page not named here waits whole
CHANGED: dict[str, list[str]] = {}


def page(file: str, before: str, title: str, notes: list[str]) -> None:
    data = json.dumps({"screen": file, "title": title, "before": before, "approved": APPROVED.get(file, ""), "notes": notes,
                       "changed": CHANGED.get(file, [])},
                      ensure_ascii=False).replace("</", "<\\/")
    (OUT / f"{file}.html").write_text(f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><title>Glate mock: {title}</title>
<link rel="stylesheet" href="ds/ds.css"><link rel="stylesheet" href="gl/gl.css">
<script src="ds/icons.js"></script><script src="gl/icons.js"></script><script src="ds/ds.js"></script><script src="gl/screens.js"></script></head>
<body><script>gl.page({data});</script></body></html>
""")


def card(file: str, title: str, desc: str) -> str:
    mark = f'<em class="ok">Approved {APPROVED[file]}</em>' if file in APPROVED else '<em class="wait">Unapproved</em>'
    return f'<a href="{file}.html"><b>{title}</b><span>{desc}</span>{mark}</a>'


def group(title: str, cards: list[str]) -> str:
    return f'<h2>{title}</h2><div class="grid">{"".join(cards)}</div>' if cards else ""


for file, before, title, _, notes in PAGES:
    page(file, before, title, notes)
waiting = [card(f, t, s) for f, _, t, s, _ in PAGES if f not in APPROVED]
done = [card(f, t, s) for f, _, t, s, _ in PAGES if f in APPROVED]
(OUT / "index.html").write_text(f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><title>Glate mocks</title><style>
  body {{ margin: 0; background: #EEF0F3; color: #16181C; font: 14px/1.5 system-ui, "Noto Sans", sans-serif; }}
  .idx {{ max-width: 1040px; margin: 0 auto; padding: 32px 24px 80px; }}
  h1 {{ font-size: 26px; margin: 0; }} h2 {{ font-size: 18px; margin: 28px 0 0; }} p {{ color: #555D6A; max-width: 90ch; }}
  .grid {{ display: grid; grid-template-columns: repeat(auto-fill, minmax(280px, 1fr)); gap: 12px; margin-top: 12px; }}
  .grid a {{ display: block; padding: 14px 16px; border-radius: 12px; background: #fff; border: 1px solid #DDE0E6; color: inherit; text-decoration: none; }}
  .grid a:hover {{ background: #F7F8FA; }} .grid b {{ display: block; margin-bottom: 2px; }} .grid span {{ color: #555D6A; font-size: 12px; display: block; }}
  .grid em {{ font-style: normal; font-size: 11px; display: block; margin-top: 6px; font-weight: 600; }} em.wait {{ color: #8A4A05; }} em.ok {{ color: #19753A; }}
</style></head><body><div class="idx">
  <h1>Glate mocks</h1>
  <p>Every screen before it is coded, one theme at a time. Each page has switches for the theme, the desktop's text size, Size of text and controls, and a 1024 by 640 window. Notes marked "Your call" need an answer.</p>
  {group("Waiting for your approval", waiting)}{group("Approved", done)}
  <h2>Before the design system</h2>
  <p>The approved mocks that Glate 4.6 is built from: <a href="v1/index.html">v1/index.html</a>.</p>
</div></body></html>
""")
print(f"{len(PAGES)} pages, waiting for approval: {len(waiting)}")
