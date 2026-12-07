#!/usr/bin/env python3
"""
Genera arte de PRUEBA (no definitivo) para probar la carga de assets.

  python3 tools/generar_arte_prueba.py                 -> solo assets/caracoles/test/normal_0.png
  python3 tools/generar_arte_prueba.py --completo DIR  -> conjunto completo en DIR (carpeta "assets" de prueba)

Requiere Pillow (pip install pillow). Tus dibujos reemplazan estos archivos
con los mismos nombres. Para probar un conjunto completo sin tocar tu carpeta:
    CARACOL_ASSETS=DIR ./build/caracol        (Windows: set CARACOL_ASSETS=DIR)
"""
import math, os, sys
from PIL import Image, ImageDraw

SS = 4  # supersampling para bordes suaves

def canvas(w, h):
    return Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))

def finish(im, w, h):
    return im.resize((w, h), Image.LANCZOS)

def E(d, cx, cy, rx, ry, fill, outline=None, width=0):
    d.ellipse([(cx - rx) * SS, (cy - ry) * SS, (cx + rx) * SS, (cy + ry) * SS],
              fill=fill, outline=outline, width=width * SS)

def R(d, x0, y0, x1, y1, fill, r=0):
    box = [x0 * SS, y0 * SS, x1 * SS, y1 * SS]
    if r: d.rounded_rectangle(box, radius=r * SS, fill=fill)
    else: d.rectangle(box, fill=fill)

def P(d, pts, fill):
    d.polygon([(x * SS, y * SS) for x, y in pts], fill=fill)

def L(d, pts, fill, w):
    d.line([(x * SS, y * SS) for x, y in pts], fill=fill, width=int(w * SS), joint="curve")

# ---------------------------------------------------------------- caracol
def snail(shell=(214, 120, 60), orient="derecha", estado="normal", frame=0, w=512, h=384):
    im = canvas(w, h); d = ImageDraw.Draw(im)
    body = (226, 208, 160, 255); dark = (60, 44, 36, 255)
    shell_d = tuple(int(c * 0.72) for c in shell) + (255,); shell_l = tuple(min(255, int(c * 1.18)) for c in shell) + (255,)
    shell = shell + (255,)
    bob = 4 * math.sin(frame * math.pi)             # 2 fotogramas: respira
    squash = {"normal": 0, "esfuerzo": -10, "cansado": 14}[estado]
    gy = h - 18
    if orient == "derecha":
        R(d, 40, gy - 60 + squash * .3 + bob, 420, gy, body, 30)
        E(d, 410, gy - 56 + squash * .3, 44, 44, body)
        L(d, [(420, gy - 90), (448, gy - 150 + squash)], body, 12); L(d, [(396, gy - 92), (400, gy - 156 + squash)], body, 12)
        E(d, 448, gy - 152 + squash, 12, 12, (255, 255, 255, 255)); E(d, 450, gy - 152 + squash, 6, 6, dark)
        E(d, 400, gy - 158 + squash, 12, 12, (255, 255, 255, 255)); E(d, 402, gy - 158 + squash, 6, 6, dark)
        cx, cy, r = 210, gy - 150 + bob, 140
        E(d, cx, cy, r, r, shell); E(d, cx, cy, r * .72, r * .72, shell_d); E(d, cx, cy, r * .46, r * .46, shell); E(d, cx, cy, r * .22, r * .22, shell_l)
    elif orient == "frente":
        cx = w / 2
        E(d, cx, gy - 120 + bob, 150, 130, shell); E(d, cx, gy - 120 + bob, 100, 90, shell_d)
        R(d, cx - 120, gy - 70, cx + 120, gy, body, 36)
        L(d, [(cx - 40, gy - 70), (cx - 62, gy - 150 + squash)], body, 14); L(d, [(cx + 40, gy - 70), (cx + 62, gy - 150 + squash)], body, 14)
        for sx in (-62, 62):
            E(d, cx + sx, gy - 154 + squash, 14, 14, (255, 255, 255, 255)); E(d, cx + sx, gy - 152 + squash, 7, 7, dark)
    else:  # atras
        cx = w / 2
        R(d, cx - 130, gy - 50, cx + 130, gy, body, 28)
        E(d, cx, gy - 150 + bob, 160, 150, shell); E(d, cx, gy - 150 + bob, 112, 104, shell_d); E(d, cx, gy - 150 + bob, 60, 56, shell); E(d, cx, gy - 150 + bob, 24, 22, shell_l)
    if estado == "esfuerzo":
        E(d, 460 if orient == "derecha" else w / 2 + 120, 60, 9, 14, (120, 190, 230, 255))
    return finish(im, w, h)

# ---------------------------------------------------------------- gnomo
PANTS = [(86, 98, 150), (96, 130, 84), (140, 100, 70), (150, 86, 110)]
BEARD = [(240, 236, 226), (200, 200, 196), (170, 130, 90), (240, 236, 226)]

def gnome(kind, pose, variant, w=256, h=384):
    """kind: 'gradas' (mirando, espectante, depie, ap1, ap2) o 'carrera' (calculando, tirando, feliz, triste).
    Torso EXACTAMENTE #ff00ff (255,0,255)."""
    im = canvas(w, h); d = ImageDraw.Draw(im)
    key = (255, 0, 255, 255); skin = (232, 190, 150, 255); shoes = (70, 48, 36, 255)
    hat = (196, 52, 40, 255); dark = (40, 30, 28, 255); pants = PANTS[variant % 4] + (255,); beard = BEARD[variant % 4] + (255,)
    cx = w / 2
    lift = 28 if (kind == "gradas" and pose == "depie") else 0
    head_dy = 16 if (kind == "carrera" and pose == "triste") else 0
    sy = h - 200 - lift                                     # altura de hombros
    R(d, cx - 52, h - 118 - lift, cx + 52, h - 24, pants, 8)                        # pantalon
    R(d, cx - 58, h - 30, cx - 8, h - 8, shoes, 10); R(d, cx + 8, h - 30, cx + 58, h - 8, shoes, 10)
    R(d, cx - 56, sy, cx + 56, h - 118 - lift, key, 14)                              # TORSO #ff00ff
    R(d, cx - 56, h - 128 - lift, cx + 56, h - 116 - lift, dark)
    def arm(x1, y1, x2, y2):
        L(d, [(x1, y1), (x2, y2)], key, 26); E(d, x2, y2, 15, 15, skin)
    a = {"mirando": [(-60, 34), (60, 34)], "espectante": [(-34, -12), (34, -12)], "depie": [(-90, -76), (90, -76)],
         "ap1": [(-70, 26), (70, 26)], "ap2": [(-10, 34), (10, 34)],
         "calculando": [(-26, -34), (74, 50)], "tirando": [(-70, 60), (112, -44)], "feliz": [(-94, -66), (94, -66)],
         "triste": [(-70, 80), (70, 80)]}[pose]
    arm(cx - 56, sy + 14, cx + a[0][0], sy + 14 + a[0][1]); arm(cx + 56, sy + 14, cx + a[1][0], sy + 14 + a[1][1])
    if pose == "calculando": R(d, cx + 54, sy + 54, cx + 100, sy + 90, dark, 4)
    if pose == "tirando": R(d, cx + 96, sy - 82, cx + 128, sy - 50, (255, 255, 255, 255), 5); E(d, cx + 112, sy - 66, 5, 5, dark)
    hy = sy - 44 + head_dy
    P(d, [(cx - 46, hy + 6), (cx + 46, hy + 6), (cx, hy + 120)], beard)
    E(d, cx, hy, 46, 46, skin)
    P(d, [(cx - 44, hy + 10), (cx + 44, hy + 10), (cx, hy + 100)], beard)
    E(d, cx, hy + 6, 10, 9, (214, 140, 120, 255))
    E(d, cx - 18, hy - 10, 4, 4, dark); E(d, cx + 18, hy - 10, 4, 4, dark)
    sm = -1 if pose == "triste" else (0 if pose in ("espectante", "calculando") else 1)
    if sm: L(d, [(cx - 12, hy + (22 if sm > 0 else 28)), (cx, hy + (28 if sm > 0 else 22)), (cx + 12, hy + (22 if sm > 0 else 28))], dark, 3)
    P(d, [(cx - 52, hy - 22), (cx + 52, hy - 22), (cx + 12, hy - 150 + (0 if lift else 0))], hat)
    return finish(im, w, h)

# ---------------------------------------------------------------- escritura
def save(im, path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)

def main():
    args = sys.argv[1:]
    if args[:1] == ["--completo"] and len(args) > 1:
        root = args[1]
        shells = {"Turbo": (60, 180, 75), "Rayo": (50, 110, 230), "Chispa": (250, 210, 40),
                  "Bombon": (245, 140, 190), "Relampago": (230, 45, 50)}
        for nombre, col in shells.items():
            for orient in ("frente", "derecha", "atras"):
                for estado in ("normal", "esfuerzo", "cansado"):
                    for f in range(2):
                        save(snail(col, orient, estado, f), f"{root}/caracoles/{nombre}/{orient}/{estado}_{f}.png")
        for var, (w, h) in enumerate([(256, 384), (200, 300), (256, 384)], start=1):
            for pose in ("mirando", "espectante", "depie", "ap1", "ap2"):
                save(gnome("gradas", pose, var - 1, w, h), f"{root}/duendes/gradas/variante_{var}/{pose}.png")
        for pose in ("calculando", "tirando", "feliz", "triste"):
            save(gnome("carrera", pose, 0), f"{root}/duendes/carrera/variante_1/{pose}.png")
        print("Arte de prueba completo en", root)
    else:
        save(snail((214, 120, 60), "derecha", "normal", 0), os.path.join(os.path.dirname(__file__), "..", "assets", "caracoles", "test", "normal_0.png"))
        print("Creado assets/caracoles/test/normal_0.png")

main()
