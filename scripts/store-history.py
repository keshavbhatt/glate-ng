#!/usr/bin/env python3
"""Fills a scratch history for the store screenshots: scripts/store-history.py <folder>."""

import datetime
import json
import sys
from pathlib import Path

ROWS = [  # hours ago, from, to, offline, text, translation
    (2, "English", "Italian", False, "A table for two by the window, please.", "Un tavolo per due vicino alla finestra, per favore."),
    (5, "German", "English", True, "Der Zug nach Hamburg hat zehn Minuten Verspätung.", "The train to Hamburg is ten minutes late."),
    (20, "English", "French", False, "The museum opens at nine. Tickets are sold at the entrance.", "Le musée ouvre à neuf heures. Les billets sont vendus à l'entrée."),
    (26, "Spanish", "English", False, "El tren sale a las ocho y media desde el andén cuatro.", "The train leaves at half past eight from platform four."),
    (31, "English", "Hindi", False, "Thank you for your help.", "आपकी मदद के लिए धन्यवाद।"),
    (49, "English", "German", True, "How much luggage may I take on the train?", "Wie viel Gepäck darf ich im Zug mitnehmen?"),
    (52, "Portuguese", "English", False, "A praia fica a dez minutos a pé do hotel.", "The beach is a ten minute walk from the hotel."),
    (75, "English", "Japanese", False, "Where is the nearest pharmacy?", "一番近い薬局はどこですか？"),
    (98, "English", "Turkish", False, "Good luck with your exam tomorrow!", "Yarınki sınavında başarılar!"),
    (120, "French", "English", False, "Le marché a lieu tous les samedis matin.", "The market takes place every Saturday morning."),
]

folder = Path(sys.argv[1])
folder.mkdir(parents=True, exist_ok=True)
now = datetime.datetime.now(datetime.timezone.utc)
for number, (hours, source, target, offline, text, translation) in enumerate(ROWS):
    when = now - datetime.timedelta(hours=hours)
    row = {"date": when.strftime("%d-%m-%Y"), "time": when.strftime("%Y-%m-%dT%H:%M:%SZ"),
           "from": source, "to": target, "src1": text, "src2": translation}
    if offline:
        row["offline"] = True
    (folder / f"r{number}.json").write_text(json.dumps(row, ensure_ascii=False), encoding="utf-8")
