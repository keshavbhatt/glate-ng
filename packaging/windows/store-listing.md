# Microsoft Store listing (en-us)

Written by `studio/scripts/msstore_listing.py glate` from the metainfo and `packaging/windows/msstore.json`: change those and run it again, not this file. Pasted into Partner Center by hand (Glate, Store ID 9NL566B4CWKS (reserved, not live yet)). Release text rules apply: nothing about accounts, licences, plans or checkout. Every claim is something the Windows build does; what only Linux does is left out by the spec.

## Product name

Glate: Offline Translator & Text to Speech

## Short title (up to 50 characters)

Glate: Offline Translator & Text to Speech

## Short description (270 characters or fewer)

Glate is a translator for Windows with built-in text to speech. Translate text between more than 100 languages online with Google Translate, or use it as an offline translator that works on your own computer without internet, then listen to the translation read aloud.

## Description

Glate is a translator for Windows with built-in text to speech. Translate text between more than 100 languages online with Google Translate, or use it as an offline translator that works on your own computer without internet, then listen to the translation read aloud.

LANGUAGE TRANSLATOR: TRANSLATE TEXT BETWEEN 100+ LANGUAGES
• Online translator with Google Translate: translate sentences, single words and whole paragraphs, up to 5,000 characters at a time
• Language detection: detect the language of a foreign text when you do not know it, online and offline
• Translate from and to English, Spanish, German, French, Italian, Portuguese, Russian, Arabic, Hindi, Chinese, Japanese, Korean and many more
• Side by side: the text and its translation next to each other, with one click to swap the languages, paste from the clipboard or copy
• Line by line translation to check a long text sentence by sentence, useful for language learning
• Translation history you can search, to open, copy or remove earlier translations

OFFLINE TRANSLATOR: TRANSLATE WITHOUT INTERNET
• Translate offline in nearly 60 languages with Mozilla's Firefox translation models, the machine translation of the Firefox browser
• Local translation: in offline mode your text stays on your computer
• Download only the languages you need, once each; other pairs go through English
• Detect language offline: Glate finds the language of a text on your computer, and asks when it is too short to tell
• Online or offline at a glance: a mark at the top says where you translate and lets you switch

TEXT TO SPEECH (TTS): HEAR THE PRONUNCIATION
• Text reader: read aloud the text, its translation or only the part you select
• A voice for each language: female or male, with accents such as British, American, Canadian or Brazilian
• Text to MP3: save the speech as an MP3, WAV, FLAC or AAC audio file, with bitrate, sample rate and volume options

QUICK TRANSLATE: TRANSLATE COPIED TEXT FROM ANY APP
• Copy text anywhere and translate it with a global keyboard shortcut
• System tray: keep the translator ready in the background, or quit when you close it
• Share a translation by email or a paste link, or save it as a text file

ON YOUR WINDOWS DESKTOP
• Light and dark theme, or follow the system, with text and controls up to 150% in size
• Interface languages: English, German, French, Italian and Brazilian Portuguese
• Report a bug from the app, with the system details filled in for you

## Product features (up to 20, 200 characters each)

1. Online translator with Google Translate: translate sentences, single words and whole paragraphs, up to 5,000 characters at a time
2. Translate offline in nearly 60 languages with Mozilla's Firefox translation models, the machine translation of the Firefox browser
3. Text reader: read aloud the text, its translation or only the part you select
4. Copy text anywhere and translate it with a global keyboard shortcut
5. Light and dark theme, or follow the system, with text and controls up to 150% in size
6. Language detection: detect the language of a foreign text when you do not know it, online and offline
7. Local translation: in offline mode your text stays on your computer
8. A voice for each language: female or male, with accents such as British, American, Canadian or Brazilian
9. System tray: keep the translator ready in the background, or quit when you close it
10. Interface languages: English, German, French, Italian and Brazilian Portuguese
11. Translate from and to English, Spanish, German, French, Italian, Portuguese, Russian, Arabic, Hindi, Chinese, Japanese, Korean and many more
12. Download only the languages you need, once each; other pairs go through English
13. Text to MP3: save the speech as an MP3, WAV, FLAC or AAC audio file, with bitrate, sample rate and volume options
14. Share a translation by email or a paste link, or save it as a text file
15. Report a bug from the app, with the system details filled in for you
16. Side by side: the text and its translation next to each other, with one click to swap the languages, paste from the clipboard or copy
17. Detect language offline: Glate finds the language of a text on your computer, and asks when it is too short to tell
18. Line by line translation to check a long text sentence by sentence, useful for language learning
19. Online or offline at a glance: a mark at the top says where you translate and lets you switch
20. Translation history you can search, to open, copy or remove earlier translations

## Keywords (up to 7, 40 characters each, 21 words in all)

A tag box under Additional information: type each, press Enter, save, then reload the listing
and check they are all there.

offline translator
language translator
translate offline
text to speech
text translator
read aloud
text to mp3

## Other fields

- Copyright and trademark info: (c) 2026 Keshav Bhatt (Ktechpit)
- Developed by: Keshav Bhatt (Ktechpit)
- Website: https://ktechpit.com/USS/public/product.php?slug=glate
- Support contact: connect@ktechpit.com
- Privacy policy (Properties page): https://ktechpit.com/USS/public/privacy.php
- Category (Properties page): Productivity

## Pictures

<!-- store-pictures:begin -->
Made by `studio/scripts/store_pictures.py` from `packaging/store-pictures.json`; edit the
words there, not here. Files in `dist/screenshots/msstore/`, uploaded in this order with these captions:

1. `01-translate.png`: The text and its translation side by side: online in more than 100 languages, with the language detected for you.
2. `02-offline.png`: Offline translation runs on your own computer, in nearly 60 languages, and says so under the result.
3. `03-line-by-line.png`: Line by line: each line next to its translation, to copy or hear on its own, useful for checking a text or learning a language.
4. `04-languages.png`: Offline languages: download the ones you need, see their size and remove them again.
5. `05-history.png`: The translation history, with search: open an earlier translation again, or remove it.
6. `06-share.png`: Share a translation by email or as a link, or save it as a text file or as speech in an MP3, WAV, FLAC or M4A file.
7. `07-settings.png`: Settings: offline translation, a reading voice for every language, the keys of Quick Translate and the light or dark look.

Partner Center takes one file per upload: add them one at a time, in order.

Store images, from the same folder: `hero-1920x1080.png`, `app-tile-300x300.png`.
<!-- store-pictures:end -->

## Notes for a submission

- The package is `Glate-<version>-x64.msix` from the windows workflow run of the tagged commit.
- The name was reserved on 2026-12-31 (Store ID 9NL566B4CWKS): a first submission is due before the end of March 2027, or the name is lost.
- Why this name (US Store search, 2026-12-31): "offline translator" and "translate offline" return one app named Offline Translator among mail, reader and video apps, and titles decide the ranking. The name carries translator, offline and text to speech; the keywords the remaining searches.
- `runFullTrust` needs its one-line reason in the submission: "A classic desktop (Win32) app."
