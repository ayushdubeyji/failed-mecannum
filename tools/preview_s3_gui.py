#!/usr/bin/env python3
"""Offline visual preview renderer simulating ui_theme.h + display_ui.cpp layout."""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

OUT = Path(r"C:\Users\dell\.gemini\antigravity-cli\brain\fe41dae8-04be-4af2-a1ab-dfbf7a644198\scratch")

THEMES = {
    "OBSIDIAN": {"bg": (9,12,17), "bg2": (14,19,28), "card": (20,27,39), "card_sel": (26,38,56),
                 "border": (38,50,70), "grid": (30,42,60), "text": (241,245,249), "sub": (168,184,204),
                 "muted": (100,116,139), "acc": (56,189,248), "ok": (16,185,129), "warn": (245,158,11),
                 "strip": (6,9,13), "scard": (16,22,33), "sw": [(15,21,31),(56,189,248),(16,185,129)]},
    "TITANIUM": {"bg": (16,18,22), "bg2": (23,26,33), "card": (29,34,43), "card_sel": (44,34,30),
                 "border": (54,62,74), "grid": (40,46,56), "text": (248,250,252), "sub": (203,213,225),
                 "muted": (113,126,145), "acc": (255,92,26), "ok": (34,197,94), "warn": (245,158,11),
                 "strip": (11,13,16), "scard": (24,28,35), "sw": [(29,34,43),(255,92,26),(203,213,225)]},
    "AMBER NV": {"bg": (11,8,5), "bg2": (18,13,8), "card": (25,18,11), "card_sel": (44,30,14),
                 "border": (64,46,22), "grid": (42,30,15), "text": (255,234,194), "sub": (225,182,112),
                 "muted": (145,110,62), "acc": (255,176,0), "ok": (163,230,53), "warn": (251,146,60),
                 "strip": (7,5,3), "scard": (22,16,10), "sw": [(25,18,11),(255,176,0),(255,234,194)]},
    "DAYLIGHT": {"bg": (236,240,245), "bg2": (224,231,239), "card": (255,255,255), "card_sel": (219,234,254),
                 "border": (198,210,224), "grid": (206,216,228), "text": (15,23,42), "sub": (51,65,85),
                 "muted": (100,116,139), "acc": (2,132,199), "ok": (5,150,105), "warn": (217,119,6),
                 "strip": (220,227,236), "scard": (255,255,255), "sw": [(255,255,255),(2,132,199),(15,23,42)]},
}

F_MIC = ImageFont.truetype(r"C:\Windows\Fonts\bahnschrift.ttf", 10)
F_UI = ImageFont.truetype(r"C:\Windows\Fonts\bahnschrift.ttf", 12)
F_BLD = ImageFont.truetype(r"C:\Windows\Fonts\segoeuib.ttf", 13)
F_MON = ImageFont.truetype(r"C:\Windows\Fonts\consolab.ttf", 15)

def draw_sample(name, mode="map"):
    t = THEMES[name]
    im = Image.new("RGB", (240, 240), t["bg"])
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 239, 17], fill=t["card"])
    d.line([0, 17, 239, 17], fill=t["border"])
    d.rounded_rectangle([4, 4, 6, 13], 1, fill=t["acc"])
    d.text((10, 2), "2WD SLAM" if mode == "map" else "CFG 2/18", fill=t["text"], font=F_UI)
    d.text((151, 3), "OK", fill=t["ok"], font=F_MIC)
    d.text((210, 2), "4.1V", fill=t["sub"], font=F_UI)

    if mode == "map":
        d.rounded_rectangle([4, 20, 139, 141], 6, fill=t["card"], outline=t["border"])
        d.ellipse([72-52, 81-52, 72+52, 81+52], outline=t["grid"])
        d.ellipse([72-26, 81-26, 72+26, 81+26], outline=t["grid"])
        d.polygon([(72, 72), (66, 86), (78, 86)], fill=t["ok"])
        d.rounded_rectangle([144, 20, 235, 38], 8, fill=t["card_sel"], outline=t["acc"])
        d.text((158, 22), "AUTO MAP", fill=t["acc"], font=F_UI)
        d.rounded_rectangle([144, 42, 235, 85], 5, fill=t["card"], outline=t["border"])
        d.text((150, 45), "CH01 LIVE", fill=t["ok"], font=F_MIC)
        d.text((150, 56), "TOF  64cm", fill=t["ok"], font=F_UI)
        d.text((150, 71), "HDG 141°", fill=t["sub"], font=F_MIC)
        d.rounded_rectangle([144, 89, 235, 141], 5, fill=t["card"], outline=t["border"])
        d.text((150, 93), "X+0.3 Y-0.2", fill=t["text"], font=F_MIC)
        d.text((150, 105), "L+24 R+17", fill=t["acc"], font=F_MIC)
    else:
        labels = ["Target Device", "UI Theme", "2WD Mode", "2WD ToF View", "2WD Max PWM"]
        vals = ["2WD ROVER", name, "AUTO MAP", "3D 64-RAY", "85%"]
        for r, (lbl, val) in enumerate(zip(labels, vals)):
            y = 21 + r * 26
            sel = (r == 1)
            d.rounded_rectangle([4, y, 229, y + 22], 5, fill=t["card_sel"] if sel else t["card"], outline=t["acc"] if sel else t["border"])
            if sel:
                d.rectangle([6, y + 5, 7, y + 17], fill=t["acc"])
            d.text((13, y + 5), lbl, fill=t["text"] if sel else t["sub"], font=F_UI)
            if r == 1:
                d.text((134, y + 4), val, fill=t["acc"], font=F_BLD)
                for s, sc in enumerate(t["sw"]):
                    d.rounded_rectangle([200 + s * 9, y + 6, 206 + s * 9, y + 16], 2, fill=sc, outline=t["acc"])
            else:
                d.text((160, y + 5), val, fill=t["acc"], font=F_UI)

    d.line([0, 156, 239, 156], fill=t["acc"])
    d.rectangle([0, 157, 239, 239], fill=t["strip"])
    dock = [("AUTO MAP   CH01 OK", t["ok"]), ("TOF: 64cm HDG141°", t["acc"]), ("SPD+0.34m/s P: 85%", t["text"])]
    for i, (txt, col) in enumerate(dock):
        y = 159 + i * 26
        d.rounded_rectangle([4, y, 235, y + 22], 4, fill=t["scard"], outline=t["border"])
        d.rounded_rectangle([6, y + 3, 8, y + 19], 1, fill=col)
        d.text((15, y + 4), txt, fill=col, font=F_MON)

    safe = name.replace(" ", "_").lower()
    im.resize((480, 480), Image.Resampling.NEAREST).save(OUT / f"s3_preview_{mode}_{safe}.png")

for nm in THEMES:
    draw_sample(nm, "map")
draw_sample("OBSIDIAN", "menu")
draw_sample("DAYLIGHT", "menu")
print("PREVIEWS_SAVED")
