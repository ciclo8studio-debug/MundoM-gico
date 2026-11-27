# Tabla de viajes de mapa y cuelgues por log. Uso: python resumen_cuelgues.py [carpeta_logs]
import sys, re, os, glob
d = sys.argv[1] if len(sys.argv) > 1 else os.path.expandvars(r"%LOCALAPPDATA%\MundoMagico\Saved\Logs")
print("log | viajes | DEVICE_HUNG | ultima linea de viaje")
for f in sorted(glob.glob(os.path.join(d, "*.log")))[-15:]:
    t = open(f, encoding="utf-8", errors="ignore").read().splitlines()
    v = [l for l in t if "LogLoad: Game class is" in l or "Browse: " in l]
    h = [l for l in t if "DXGI_ERROR_DEVICE_HUNG" in l]
    print(f"{os.path.basename(f)} | {len(v)} | {len(h)} | {(v[-1][:70] if v else '-')}")
