# Adds the second batch of poly.pizza models (assets_src/ppn) to tools/models.json. Left out on purpose: copies of real makes of
# car, army vehicles, and anything with a red cross. New buildings go in as their own kinds so the numbers of earlier ones never change.
import json, os
root = os.path.dirname(os.path.abspath(__file__)) + "/.."
p = f"{root}/tools/models.json"; c = json.load(open(p)); c["models"] = [m for m in c["models"] if not m["name"].startswith("n_")]; have = {m["name"] for m in c["models"]}
idx = json.load(open(f"{root}/assets_src/ppn/index.json"))
CAR = {"budget": 700, "most": 1100, "colors": 8}
def obj(b, m=None, col=6): return {"obj": 1, "budget": b, "most": m or int(b * 1.6), "colors": col}
BL = obj(1500, 2600, 8)
N = [
 ("car_sedan", CAR, "dVLJ5CjB0h@180 taxi:x43IOScTpN taxi:fet47VieV0L taxi:coQbjlCqWY9 taxi:u5PhZQ35XG"),
 ("car_hatch", CAR, "75h3mi6uHuC BG0KAhmGDt unqqkULtRU"), ("car_wagon", CAR, "vTTTjDoxhV"), ("car_suv", CAR, "xsMtZhBkxL"), ("car_jeep", CAR, "36sY8cTSgKL"),
 ("car_sport", CAR, "OyqKvX9xNh 1mkmFkAz5v Gzj704DXdr"), ("car_coupe", CAR, "dggOiBLYyuR"), ("car_mini", CAR, "1RjuCX8gI9w"), ("car_pickup", CAR, "qn4grQgHm8 cPVFA5uTr9l"),
 ("car_van", CAR, "aT_24cDaW1a 9hUUD2DWk1v@180 BbRojf2v3H akcsFuPMt3b"), ("car_box", CAR, "41Rsh7ds1om cXw6oiFtZ8 Fy3WI3uXNQ"), ("car_rv", CAR, "zrqfTP5xNh"),
 ("car_bus", CAR, "4CPpvEmrMoF bsvS0E1eo4R fFCCghvRlmG school:8xacyNqdJ3t school:9Rj7a89ypPQ@180"), ("car_police", CAR, "0-j0ksmXXtz Uj7i2vlmir BwwnUrWGmV 3oBDp9Z3OFH@180"),
 ("car_ambul", CAR, "beDwEv9UB7x 8NOFImgkI5N"), ("car_fire", CAR, "7iHJ519SwxG@180 P4XkeNmBLj"),
 ("bldg_city2", BL, "ppwtREejXg@180 yKo7F36Qk2@180 7zyZfQrt3ZP qOhhGLftam sxXonOmtct@180 AVCS8jUd2I gyjF60t7CG@180 xa9HeFAahI ZSYgIuHfYb XST1j6kYsL@180 c-5balfj4bu 7WF09z31G_v obYD8hWLTZ@180 fuAgJIuDLwx 5mOW8KZSHtU PsPe0MzK0E@180 6BGhNQlUzRR 5w9AlhTCLMS@180 otRsYa6pan T3oyvK6VEU dtVrmnnCZn bbH2Bg73qM dIsZyy2FUY-"),
 ("bldg_house2", BL, "bHyQe5jzdiQ 75V_MLvKMqM bnZkUs4qEdG BH2XHWUNmF YDGLLT0emC RSwoYSLblu 053kskrV4U_@180 fdaqERLQCc 6ufSK2nQBc6"),
 ("cabin", obj(700, 1200, 8), "f7uccD5iyz0 et0OmFeZVkb@180 HTx7PZt6Zm 5xIi1AZx7tL@180 dTSrDa0oz0a 1Gpgtl-C05M"), ("shack", obj(400, 700), "3OlnbRfwPLc@180 oZDPz5saXE 5KNeQg_znOu@180"),
 ("barn", obj(900, 1500), "vSqQNA7ez6 q1N3xn2SpC 5GDbUJV2vQb ZIdWHxYsUv 0QTh_KUZRYE aTcDP7UERC 9QaU_A9Ac88 8n7KSxtET9J"),
 ("silo", obj(400, 700), "5GhLrv5Ce3 ZgstejsAcN 3MY8xY_m2Yz 8UPiiP129yz eJMQ9JILdN6 9ula4286qq1"), ("wtower", obj(450, 800), "tMK8bhapAK 3YJwqg2HC6k XVB8vUbnZb"),
 ("parkboat", {"lie": 1, "budget": 500, "most": 800, "colors": 6}, "9WWwpqIkuc- Bkd4KKQA4O e02dSDtIoo1 7AOnch2wREC 5u49Hzbo5WH 6okvxHsSdzO BgSZXwmm7k"), ("windmill", obj(350, 600), "ctlRaIM3zXu 9BIMVqxyHV 8Tke6WIyZtg 6I2DF2AZDgB WUbU1Nct2W 4Y4tjjVXFFD b7ELInwTfKn 3JKnKecvdMI"), ("lifeg", obj(500, 800), "eTXK45QuLQT"),
 ("planter", obj(160), "wn85Xr9lM3 PbjJ35eNTs 7ig0HcyfT93"), ("logs", obj(120), "8K4i-xjd8Ep"), ("barrel", obj(100), "orjMeJQfFD 22QmtJi62zQ TLsXd9efLC"),
 ("cone", obj(90), "eFQ60hneKwL IAx8JytxGD aDIrUbMbW3 WoXpAJT0oD ZPhinXAGtY"), ("hydrant", obj(120), "thffn9bO75 0unWL7hBRn9 EzcO4t5S6O"), ("dumpster", obj(120), "PKsbolkZSr 3F0yCeWeTZP"),
 ("mailbox", obj(120), "9XFgEPWpVFC VIxwPqpKSZ 9gbHIg1IlY FCuds5nBko"), ("umbr", obj(120), "1BLLDjRdxoa FLEbO2jIuO 6x1EOUoapv3"),
 ("tree", obj(180), "MSuchZNT2G cRipmFHCEVU 6pwiq7hSrHr 0bUFnd68NWH 2paAm1ja4w 9nvGuZIbpE 68OOL4zL6Co"), ("pine", obj(140), "BiWaLAItBx fCT73jIf5jN 3pWKPFASEn- 7y-42gTB94n fRcggl3-3Rn 7rTNpk6j01O"),
 ("palm", obj(200), "A6cKJYFsIb DsrrAYmucG 2RUnO1Yi99P bjGeBbKhAVN P0tgwyXBgr bXUTyfiwqBb 3vvQFrjtYWb nr1B5DbICA"),
 ("cactus", obj(140), "9UCcI_W0Xq3 2Kng1KnfMEc HsEJgRLQWX 5-hrumGDq1K 47Af27jQemx fu1amh1xdGK 8rSaubjT4uM Da39rzd54k 6qrk3I7aXC7 fr1vXosiRgr"),
 ("rock", obj(70), "4MUaQTcDdc 3a0ubCurnwU 54jZKTAt5p dmRuyy1VXEv Z6M4GNkgWt s1OJ3bBzqc 94w1VXmnB6 50q_bJkLcuq R2UjZAX3By"), ("boulder", obj(70), "V7cYy0T56b 6cytS1cPiL KZdEP3uUpa 4FHNRpc8qH dJvxGOx16m0 3jql0qtape- pRY9BCFbmQ"),
]
files = {}
for pid, e in idx.items(): files[pid] = e["file"]
def find(i):
    if i in files: return i
    q = lambda s: s.lower().replace("i", "l").replace("0", "o").replace("1", "l")
    m = [k for k in files if q(k) == q(i)]
    return m[0] if len(m) == 1 else None
miss = []
for kind, opt, ids in N:
    for t in ids.split():
        tag, _, r = t.rpartition(":"); i, _, yaw = r.partition("@"); k = find(i)
        if not k: miss.append(i); continue
        n = f"n_{kind}_{tag + '_' if tag else ''}{k.replace('-', '_')}"
        if n in have: continue
        m = {"name": n, "kind": kind, "file": "ppn/" + files[k], **opt}
        if i == "bnZkUs4qEdG": m["drop_ground"] = 0.03   # without its lawn
        if yaw: m["yaw"] = int(yaw)
        c["models"].append(m); have.add(n)
for m in c["models"]:   # budgets for the first batch: buildings, animals and cars get what they need to stay whole, plants stay light
    if m["name"].startswith("n_"): continue
    k = m["kind"]
    if k.startswith("bldg"): m["budget"], m["most"] = 1500, 2600
    elif k.startswith("car_"): m["budget"], m["most"] = 700, 1100
    elif m.get("obj"): m["budget"], m["most"] = max(m["budget"], 60), int(max(m["budget"], 60) * 1.6)
    else: m["budget"], m["most"] = 520, 800
json.dump(c, open(p, "w"), indent=1); print(len(c["models"]), "missing", miss)
