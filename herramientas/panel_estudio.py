# Sala de Agentes — Ciclo Studio Game. Uso: python herramientas/panel_estudio.py [--init]
# Lee estudio_vivo/estado/<agente>.json y genera estudio_vivo/panel.html (auto-refresco 30 s).
import json, sys, html, datetime
from pathlib import Path
R = Path(__file__).resolve().parent.parent / "estudio_vivo"
E = R / "estado"; E.mkdir(parents=True, exist_ok=True)
SUPER = {
 "@tech-lead": ("🛡️", "creative-director technical-director producer lead-programmer unreal-specialist engine-programmer performance-analyst devops-engineer"),
 "@gameplay-engineer": ("🕹️", "game-designer systems-designer gameplay-programmer ai-programmer ue-blueprint-specialist prototyper"),
 "@world-builder": ("🏚️", "level-designer world-builder narrative-director writer art-director technical-artist"),
 "@ux-toolsmith": ("🎨", "ux-designer ui-programmer ue-umg-specialist accessibility-specialist tools-programmer audio-director sound-designer"),
 "@qa-publisher": ("🧪", "qa-lead qa-tester release-manager localization-lead"),
}
ROSTER = [(s, a) for s, (_, l) in SUPER.items() for a in l.split()]
def leer(a):
    f = E / f"{a}.json"
    if f.exists():
        try: return json.loads(f.read_text(encoding="utf-8"))
        except Exception: pass
    return {"agente": a, "estado": "en espera", "tarea": "—", "ciclos": 0, "ideas": [], "actualizado": ""}
if "--init" in sys.argv:
    for s, a in ROSTER:
        if not (E / f"{a}.json").exists():
            d = leer(a); d["super"] = s
            (E / f"{a}.json").write_text(json.dumps(d, ensure_ascii=False, indent=1), encoding="utf-8")
cards, tot_i, act = [], 0, 0
col = {"trabajando": "#e0a030", "propuesta": "#4fb86a", "en espera": "#667", "bloqueado": "#d45050"}
for s, a in ROSTER:
    d = leer(a); n = len(d.get("ideas", [])); tot_i += n
    act += d["estado"] == "trabajando"
    ideas = "".join(f"<li><b>{html.escape(i.get('titulo',''))}</b> <i>[{html.escape(i.get('impacto','?'))}]</i><br>{html.escape(i.get('detalle',''))}</li>" for i in d.get("ideas", [])[-5:][::-1])
    cards.append(f"<div class=c data-s='{s}'><div class=h><span class=dot style='background:{col.get(d['estado'],'#667')}'></span><b>{a}</b><small>{s}</small></div>"
                 f"<div class=t>{html.escape(d['estado'])} · ciclos {d.get('ciclos',0)} · {html.escape(d.get('actualizado','') or 'sin actividad')}</div>"
                 f"<div class=k>{html.escape(d.get('tarea','—'))}</div><ul>{ideas}</ul></div>")
secs = ""
for s, (ic, l) in SUPER.items():
    ag = l.split()
    secs += f"<h2>{ic} {s}</h2><div class=g>" + "".join(c for c, (ss, a) in zip(cards, ROSTER) if ss == s) + "</div>"
now = datetime.datetime.now().strftime("%d-%m-%Y %H:%M")
out = f"""<!doctype html><meta charset=utf-8><meta http-equiv=refresh content=30><title>Sala de Agentes — Ciclo Studio</title>
<style>body{{background:#0d0f14;color:#dde;font:14px system-ui;margin:20px}}h1{{margin:0}}h2{{margin:22px 0 8px;color:#9ab}}
.g{{display:grid;grid-template-columns:repeat(auto-fill,minmax(310px,1fr));gap:10px}}.c{{background:#161a22;border:1px solid #262c38;border-radius:8px;padding:10px}}
.h{{display:flex;gap:8px;align-items:center}}.h small{{margin-left:auto;color:#789}}.dot{{width:10px;height:10px;border-radius:50%}}
.t{{color:#789;font-size:12px;margin:4px 0}}.k{{margin:4px 0}}ul{{margin:6px 0 0 16px;padding:0;font-size:12.5px;color:#bcd}}li{{margin-bottom:6px}}</style>
<h1>🎛️ Sala de Agentes — Mundo Mágico: Turno Nocturno</h1>
<p>{len(ROSTER)} agentes · {act} trabajando ahora · {tot_i} ideas · actualizado {now} · <a style=color:#7ad href=ideas_resumen.md>ideas_resumen.md</a></p>{secs}"""
(R / "panel.html").write_text(out, encoding="utf-8")
print(f"panel.html: {len(ROSTER)} agentes, {tot_i} ideas")
