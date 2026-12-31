# Writes MODEL_CREDITS.md from tools/models.json and the poly.pizza index files.
import json, os, sys
root = os.path.dirname(os.path.abspath(__file__)) + "/.."
cfg = json.load(open(f"{root}/tools/models.json"))
idx = {}
for d in ("pp", "ppo", "ppd", "ppn"):
    p = f"{root}/assets_src/{d}/index.json"
    if os.path.exists(p):
        for k, v in json.load(open(p)).items(): idx[f"{d}/{v['file']}"] = v
QP = {"animals2": ("Animal Pack Vol. 2 by Quaternius", "https://opengameart.org/sites/default/files/Animal%20Pack%20Vol.2%20by%20%40Quaternius.zip"),
      "farm": ("Farm Animals pack by Quaternius", "https://opengameart.org/content/lowpoly-animated-farm-animal-pack"),
      "nature3": ("Nature Pack Vol. 3 by Quaternius", "https://opengameart.org/content/lowpoly-nature-pack"),
      "desert": ("Desert Pack by Quaternius", "https://opengameart.org/content/low-poly-desert-assets"),
      "street": ("Street Pack by Quaternius", "https://opengameart.org/content/lowpoly-modular-street-pack"),
      "survival": ("Survival Pack by Quaternius", "https://opengameart.org/content/lowpoly-survival-pack"),
      "transport": ("Public Transport pack by Quaternius", "https://opengameart.org/content/lowpoly-public-transport"),
      "cars1": ("LowPoly Cars pack by Quaternius", "https://opengameart.org/content/lowpoly-cars"),
      "commercial": ("City Kit (Commercial) by Kenney", "https://opengameart.org/content/city-kit-commercial"),
      "suburban": ("City Kit (Suburban) by Kenney", "https://opengameart.org/content/city-kit-suburban"),
      "qbuild": ("Buildings pack by Quaternius", "https://opengameart.org/content/lowpoly-buildings")}
by, cc0 = [], []
for m in cfg["models"]:
    f = m["file"]
    if f in idx:
        e = idx[f]
        line = f"- {e['title']} by {e['creator']}, {e['licence']}, {e['url']}"
        (cc0 if e["licence"].startswith("CC0") else by).append(line)
    else:
        pack = f.split("/")[1]
        t, u = QP[pack]
        cc0.append(f"- {os.path.splitext(os.path.basename(f))[0].replace('_', ' ')} from the {t}, CC0, {u}")
with open(f"{root}/MODEL_CREDITS.md", "w") as o:
    o.write("# Model Credits\n\nThe animals, objects and many of the cars and buildings at Detail Medium and higher are made from these free models, reshaped and recolored for the game. Thanks to everyone who shared them.\n\n")
    o.write("## Creative Commons Attribution 3.0\n\nThese are used under CC-BY 3.0 (https://creativecommons.org/licenses/by/3.0/). Each was simplified, reshaped and recolored.\n\n" + "\n".join(sorted(set(by))) + "\n\n")
    o.write("## Public Domain (CC0)\n\nNo attribution is required for these. They are listed with thanks.\n\n" + "\n".join(sorted(set(cc0))) + "\n")
print(len(by), len(cc0))
