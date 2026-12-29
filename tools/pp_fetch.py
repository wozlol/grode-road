# Fetch poly.pizza search results: id, title, creator, licence, and download each glb into a folder of its own.
import sys, re, json, os, urllib.request, html
UA = {"User-Agent": "Mozilla/5.0"}
def get(u): return urllib.request.urlopen(urllib.request.Request(u, headers=UA), timeout=30).read()
out = sys.argv[1]; terms = sys.argv[2:]
os.makedirs(out, exist_ok=True)
idx = json.load(open(f"{out}/index.json")) if os.path.exists(f"{out}/index.json") else {}
for term in terms:
    q, _, n = term.partition(":"); n = int(n or 6)
    s = ""
    for _ in range(3):
        try: s = get(f"https://poly.pizza/search/{q}").decode("utf8", "replace"); break
        except Exception as e: print("  search retry", q, e, flush=True)
    hits = re.findall(r'"title":"([^"]{1,60})","alt":"[^"]*","creator":\{"username":"([^"]+)".{0,300}?"publicID":"([^"]+)","licence":"([^"]+)"', s)
    print(f"== {q}: {len(hits)} hits", flush=True)
    for title, crn, pid, lic in hits[:n]:
        if pid in idx: continue
        try: p = get(f"https://poly.pizza/m/{pid}").decode("utf8", "replace")
        except Exception as e: print("  page fail", pid, e); continue
        g = re.search(r'https://static\.poly\.pizza/([0-9a-f-]{36})\.glb', p)
        tr = re.search(r'"Tris":(\d+)', p)
        if not g: print("  no glb", pid); continue
        try: data = get(f"https://static.poly.pizza/{g.group(1)}.glb")
        except Exception as e: print("  fail", pid, e); continue
        fn = f"{q}_{pid}.glb"
        open(f"{out}/{fn}", "wb").write(data)
        idx[pid] = {"q": q, "title": html.unescape(title), "licence": lic, "creator": crn, "tris": int(tr.group(1)) if tr else 0, "file": fn, "url": f"https://poly.pizza/m/{pid}"}
        print(f"  {fn} {len(data)//1024} KB {lic} by {crn}, {idx[pid]['tris']} tris", flush=True)
    json.dump(idx, open(f"{out}/index.json", "w"), indent=1)
