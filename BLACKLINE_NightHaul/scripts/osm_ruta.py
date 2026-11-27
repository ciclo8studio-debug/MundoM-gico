#!/usr/bin/env python3
"""Blackline: baja la Ruta 5 de Chile desde OpenStreetMap (Overpass) y genera un CSV
con el mismo formato que DT_ChileWaypoints (Name, ZoneId, LatDeg, LonDeg, ElevationM, Biome).

Uso:  python scripts/osm_ruta.py [--tol 0.4] [--bin 1.0]
Salida: Content/Data/DT_ChileWaypoints_OSM.csv   (NO pisa el CSV actual)
Datos (c) OpenStreetMap contributors, licencia ODbL: dar credito en los creditos del juego.
Altura y bioma se interpolan por latitud desde los waypoints actuales (OSM no trae altura).
"""
import time, argparse, csv, json, math, os, urllib.request, urllib.parse

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CSV_IN = os.path.join(ROOT, "Content", "Data", "DT_ChileWaypoints.csv")
CSV_OUT = os.path.join(ROOT, "Content", "Data", "DT_ChileWaypoints_OSM.csv")
CACHE = os.path.join(ROOT, "Saved", "osm_ruta5.json")
LAT_MAX, LAT_MIN = -18.4, -41.5   # Arica a Puerto Montt (la ruta sigue en Chiloe, fuera de la zona 6)
QUERY = """[out:json][timeout:240];
way["ref"~"^(5|5;.*|.*;5|.*;5;.*)$"]["highway"~"^(motorway|trunk|primary)$"](-41.6,-75,-18.3,-69);
out geom;"""
MIRRORS = ["https://overpass-api.de/api/interpreter", "https://overpass.kumi.systems/api/interpreter",
           "https://overpass.private.coffee/api/interpreter"]

def fetch():
    if os.path.exists(CACHE):
        return json.load(open(CACHE, encoding="utf-8"))
    data = None
    for url in MIRRORS * 2:
        try:
            req = urllib.request.Request(url, data=urllib.parse.urlencode({"data": QUERY}).encode(),
                                         headers={"User-Agent": "blackline-route-tool/1.0"})
            data = json.load(urllib.request.urlopen(req, timeout=300)); break
        except Exception as e:
            print("fallo", url, e); time.sleep(5)
    if data is None: raise SystemExit("Overpass no responde; reintenta mas tarde.")
    os.makedirs(os.path.dirname(CACHE), exist_ok=True)
    json.dump(data, open(CACHE, "w", encoding="utf-8"))
    return data

def hav(a, b):
    p = math.pi / 180
    h = math.sin((b[0]-a[0])*p/2)**2 + math.cos(a[0]*p)*math.cos(b[0]*p)*math.sin((b[1]-a[1])*p/2)**2
    return 12742 * math.asin(math.sqrt(h))

def xy(p, lat0):  # km, equirectangular
    return (p[1]*111.32*math.cos(lat0*math.pi/180), p[0]*110.57)

def dp(pts, tol):  # Douglas-Peucker iterativo
    keep = [False]*len(pts); keep[0] = keep[-1] = True
    stack = [(0, len(pts)-1)]
    while stack:
        a, b = stack.pop()
        ax, ay = xy(pts[a], pts[a][0]); bx, by = xy(pts[b], pts[a][0])
        dx, dy = bx-ax, by-ay; n = math.hypot(dx, dy) or 1e-9
        best, bi = -1, -1
        for i in range(a+1, b):
            px, py = xy(pts[i], pts[a][0])
            d = abs(dy*(px-ax) - dx*(py-ay)) / n
            if d > best: best, bi = d, i
        if best > tol:
            keep[bi] = True; stack += [(a, bi), (bi, b)]
    return [p for p, k in zip(pts, keep) if k]

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--tol", type=float, default=0.4, help="tolerancia de simplificacion (km)")
    ap.add_argument("--spacing", type=float, default=8.0, help="separacion pareja entre waypoints (km); 0 = solo simplificar. Pareja evita que el spline del motor se infle")
    ap.add_argument("--bin", type=float, default=1.0, help="ancho de franja en latitud (km): fusiona calzadas paralelas")
    a = ap.parse_args()

    pts = []
    for w in fetch().get("elements", []):
        g = [(n["lat"], n["lon"]) for n in w.get("geometry", [])]
        for p, q in zip(g, g[1:]):  # densifica a ~0.5 km
            k = max(1, int(hav(p, q)/0.5))
            pts += [(p[0]+(q[0]-p[0])*i/k, p[1]+(q[1]-p[1])*i/k) for i in range(k)]
        if g: pts.append(g[-1])
    pts = [p for p in pts if LAT_MIN <= p[0] <= LAT_MAX]
    if len(pts) < 50: raise SystemExit("OSM devolvio muy pocos puntos (%d). Revisa la consulta." % len(pts))

    bw = a.bin / 110.57; bins = {}
    for la, lo in pts: bins.setdefault(round(la / bw), []).append((la, lo))
    line = [(sum(p[0] for p in v)/len(v), sum(p[1] for p in v)/len(v)) for _, v in sorted(bins.items(), reverse=True)]
    if a.spacing > 0:  # waypoints a distancia pareja a lo largo de la linea densa (fiel a las curvas, sin segmentos muy desiguales)
        simp = [line[0]]; acc = 0.0
        for p0, p1 in zip(line, line[1:]):
            acc += hav(p0, p1)
            if acc >= a.spacing:
                simp.append(p1); acc = 0.0
        if simp[-1] != line[-1]: simp.append(line[-1])
    else:
        simp = dp(line, a.tol)

    ref = [(float(r["LatDeg"]), float(r["ElevationM"]), r["Biome"], int(r["ZoneId"])) for r in csv.DictReader(open(CSV_IN, encoding="utf-8"))
           if int(r["ZoneId"]) <= 3]
    ref.sort(key=lambda r: -r[0])
    z_edges = {z: [r[0] for r in ref if r[3] == z] for z in (1, 2, 3)}

    def interp(lat):
        for (l0, e0, b0, _), (l1, e1, b1, _) in zip(ref, ref[1:]):
            if l0 >= lat >= l1:
                t = (l0-lat)/(l0-l1 or 1); return e0+(e1-e0)*t, (b0 if t < .5 else b1)
        return (ref[0][1], ref[0][2]) if lat > ref[0][0] else (ref[-1][1], ref[-1][2])

    def zone(lat):
        return 1 if lat > (min(z_edges[1])+max(z_edges[2]))/2 else (2 if lat > (min(z_edges[2])+max(z_edges[3]))/2 else 3)

    counts = {1: 0, 2: 0, 3: 0}; rows = []
    for la, lo in simp:
        z = zone(la); counts[z] += 1; el, bi = interp(la)
        rows.append((f"Z{z}_{counts[z]:04d}", f"Ruta5 km{rows and 0 or 0}", z, la, lo, round(el), bi))
    with open(CSV_OUT, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f); w.writerow(["---", "Name", "ZoneId", "LatDeg", "LonDeg", "ElevationM", "Biome"])
        d = 0.0
        for i, (k, _, z, la, lo, el, bi) in enumerate(rows):
            if i: d += hav((rows[i-1][3], rows[i-1][4]), (la, lo))
            w.writerow([k, f"Ruta5 km{d:.0f}", z, f"{la:.5f}", f"{lo:.5f}", el, bi])
    print(f"{len(pts)} puntos OSM -> {len(line)} franjas -> {len(simp)} waypoints. Zonas: {counts}. Largo ~{d:.0f} km")
    print("Salida:", CSV_OUT)

if __name__ == "__main__":
    main()
