#!/usr/bin/env python3
"""Writes every Glate mock page and the index. The screens are drawn in the browser by
gl/screens.js with the design system's mock kit (ds/, a copy of the studio's, never edited
here). This script holds each page's notes and its approval.
Run: python3 DOCS/mocks/build.py"""
import json
from pathlib import Path

OUT = Path(__file__).resolve().parent
PRO_LABEL = ("The Pro label shows only to people on Free, not in the first 15 days and not once Pro is bought. "
             "The Plan switch above shows both.")
# file, title, what is on it, notes
PAGES = [
    ("main", "Main window", "A translation, first start, empty, translating, reading, too long", [
        "The languages are on top, where you choose first. Their boxes are soft and round like the Online mark, and a little taller, since they are used most.",
        "Each text is a card with its own tools at the foot. Nothing lies over a text or a scroll bar.",
        "While a text is translated the last one stays, paler, and Translate shows a ring.",
        "A text over 5,000 characters: a line says how much was left out, with a button that puts the rest in next.",
        PRO_LABEL]),
    ("offline", "Online and offline", "The mark at the top, the switch on 429, a missing language, finding the language", [
        "The mark says where translations are made, and a click on it opens the choice.",
        "Auto Detect works offline: the language is found on this computer. When a text is too short to tell, Glate asks and never guesses.",
        "The question about a missing language offers to translate this one text online.",
        PRO_LABEL]),
    ("errors", "When something fails", "Google limits requests, no internet, reading aloud", [
        "The reason stands where the translation would be, with Try again, and nothing has to be closed.",
        "Translate offline shows when both languages are downloaded, or offers the download."]),
    ("history", "History", "The list, search, clearing, empty", [
        "Both texts of an entry stand under each other.",
        "Clear history asks first."]),
    ("line-by-line", "Line by line", "Each line beside its translation", [
        "One list with both languages in a row. Copy and read are on the line itself."]),
    ("share", "Share or export", "Email, link, audio, text file", [
        "Each way to share is a row that says what it does. What happened shows on the same row.",
        "The link row says that anyone with the link can read the text.",
        "The text can be made taller, by a small handle at its lower edge. The same in Report a problem.",
        PRO_LABEL]),
    ("languages", "Offline languages", "Download, update, remove", [
        "The list with sizes, progress in MB, and an Update button."]),
    ("settings", "Settings", "Translation, Quick Translate, Appearance, General", [
        "The shared Settings sheet: pages at the left, search, changes saved at once.",
        "One reading voice for every language, then exceptions you add. Add a language opens a list like the language boxes in the main window.",
        "On a processor without SSE4.1 offline translation is shown switched off, with the reason.",
        PRO_LABEL]),
    ("menus", "Menus", "Main menu and tray menu", [
        "At the right of Account the menu says Free, Forever or Until a date. During the trial it says nothing: the days left are only in Account."]),
    ("account", "Account and Pro", "Trial, Free, Pro, what Pro adds, the questions", [
        "The shared Account sheet and wording. What Pro adds has two columns, Free and Pro; the trial is in Account.",
        "The trial is 15 days. Free reads 20 texts aloud a day.",
        "Ktechpit Pass is a quiet line in Account and in What Pro adds.",
        "Choose a plan opens the checkout in the browser and leaves Account open here. Back in the window, Glate checks for the purchase by itself.",
        "One line above the texts, shown once, when the trial or a plan ends."]),
    ("tour", "Welcome tour", "What Glate can do, on one sheet", [
        "Five things Glate does. Each line has a button that goes to the place itself, and there are no pictures that grow old.",
        PRO_LABEL,
        "The owner's name, Donate and the other apps stay in About, as in every Ktechpit app."]),
    ("about", "About, What's new, Report a problem, Shortcuts", "The sheets every Ktechpit app shares", [
        "Credits and licences open from About.",
        "The notes in What's new are an example."]),
]
LATER = ("main", "share", "menus", "account", "about", "tour")
APPROVED: dict[str, str] = {p[0]: "2026-12-31" if p[0] in LATER else "2026-12-30" for p in PAGES}  # only with the owner's word: "yes approved", "approved"

# the sections that wait on a page approved before; a page not named here waits whole
CHANGED: dict[str, list[str]] = {}


def page(file: str, title: str, notes: list[str]) -> None:
    data = json.dumps({"screen": file, "title": title, "approved": APPROVED.get(file, ""), "notes": notes,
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


for file, title, _, notes in PAGES:
    page(file, title, notes)
waiting = [card(f, t, s) for f, t, s, _ in PAGES if f not in APPROVED]
done = [card(f, t, s) for f, t, s, _ in PAGES if f in APPROVED]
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
  <p>Every screen before it is coded, one theme at a time. Each page has switches for the theme, the desktop's text size, Size of text and controls, and a 1024 by 640 window.</p>
  {group("Waiting for your approval", waiting)}{group("Approved", done)}
</div></body></html>
""")
print(f"{len(PAGES)} pages, waiting for approval: {len(waiting)}")
