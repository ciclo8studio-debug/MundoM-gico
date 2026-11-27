# Imprime los N agentes con la actividad mas antigua (rotacion). Uso: python siguientes_agentes.py 4
import json, sys
from pathlib import Path
E = Path(__file__).resolve().parent.parent / "estudio_vivo" / "estado"
n = int(sys.argv[1]) if len(sys.argv) > 1 else 4
L = []
for f in E.glob("*.json"):
    d = json.loads(f.read_text(encoding="utf-8")); L.append((d.get("actualizado") or "0", d["agente"]))
for _, a in sorted(L)[:n]: print(a)
