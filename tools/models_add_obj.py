# Adds the object models to tools/models.json: the Quaternius pack files, and every poly.pizza download under 5000 triangles.
import json, os
root = os.path.dirname(os.path.abspath(__file__)) + "/.."
p = f"{root}/tools/models.json"; c = json.load(open(p))
BUD = {"tree": 140, "pine": 100, "palm": 120, "cactus": 80, "rock": 50, "boulder": 50, "lamp": 80, "cone": 40, "logs": 60, "hydrant": 80, "mailbox": 60,
       "barrel": 60, "dumpster": 80, "umbr": 60, "tumble": 80, "fuel": 100, "hay": 50, "yucca": 100, "joshua": 120, "acacia": 140, "birch": 120, "autumn": 140}
Q = "assets_src/x/"
qs = [("tree", f"nature3/Nature pack vol.3/OBJ/Tree{i}.obj") for i in (1, 2, 3, 4)] + \
     [("palm", "desert/DesertPack/OBJ/BigPalmTree.obj"), ("palm", "desert/DesertPack/OBJ/SmallPalmTree.obj")] + \
     [("cactus", f"desert/DesertPack/OBJ/{n}.obj") for n in ("Cactus", "Cactus2", "Cactus3")] + \
     [(k, f"nature3/Nature pack vol.3/OBJ/Rock{i}.obj") for i in (1, 2, 3) for k in ("rock", "boulder")] + \
     [("cone", "transport/Public Transport/OBJ/TrafficCone.obj"), ("lamp", "street/Street Pack by @Quaternius/OBJ/Streetlight_Single.obj"), ("logs", "survival/Survival Pack - Sept 2020/OBJ/WoodLog.obj")]
KQ = {"pine%20tree": "pine", "birch%20tree": "birch", "autumn%20tree": "autumn", "acacia": "acacia", "joshua%20tree": "joshua", "yucca": "yucca", "hay%20bale": "hay",
      "fire%20hydrant": "hydrant", "mailbox": "mailbox", "barrel": "barrel", "dumpster": "dumpster", "beach%20umbrella": "umbr", "tumbleweed": "tumble",
      "gas%20pump": "fuel", "log%20pile": "logs", "rock": "rock", "tree": "tree", "street%20lamp": "lamp"}
have = {m["name"] for m in c["models"]}
skip = set(json.load(open(f"{root}/tools/models_skip.json"))) if os.path.exists(f"{root}/tools/models_skip.json") else set()
for k, f in qs:
    n = "o_" + k + "_" + os.path.splitext(os.path.basename(f))[0].lower()
    if n not in have and n not in skip: c["models"].append({"name": n, "kind": k, "file": "x/" + f, "obj": 1, "budget": BUD[k]}); have.add(n)
ip = f"{root}/assets_src/ppo/index.json"
for pid, e in (json.load(open(ip)).items() if os.path.exists(ip) else []):
    k = KQ.get(e["q"])
    n = "o_" + (k or "x") + "_" + pid.replace("-", "_")
    if not k or e["tris"] > 5000 or n in have or n in skip: continue
    c["models"].append({"name": n, "kind": k, "file": "ppo/" + e["file"], "obj": 1, "budget": BUD[k]}); have.add(n)
json.dump(c, open(p, "w"), indent=1)
print(len(c["models"]))
