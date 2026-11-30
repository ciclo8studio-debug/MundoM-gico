# Sala de Agentes v3 — Ciclo Studio Game. Uso: python herramientas/panel_estudio.py [--init]
# Lee estudio_vivo/estado/<agente>.json y genera estudio_vivo/panel.html (oficina visual, autorefresco 30 s).
import json, sys, datetime
from pathlib import Path
R = Path(__file__).resolve().parent.parent / "estudio_vivo"
E = R / "estado"; E.mkdir(parents=True, exist_ok=True)
DEPT = {
 "@tech-lead": ("🛡️", "Dirección y técnica", "#5b8def", "creative-director technical-director producer lead-programmer unreal-specialist engine-programmer performance-analyst devops-engineer"),
 "@gameplay-engineer": ("🕹️", "Mecánicas, IA y Blueprints", "#e0654f", "game-designer systems-designer gameplay-programmer ai-programmer ue-blueprint-specialist prototyper"),
 "@world-builder": ("🏚️", "Niveles, narrativa y arte", "#9b6bd6", "level-designer world-builder narrative-director writer art-director technical-artist"),
 "@ux-toolsmith": ("🎨", "UX, UI, audio y herramientas", "#2fb5a0", "ux-designer ui-programmer ue-umg-specialist accessibility-specialist tools-programmer audio-director sound-designer"),
 "@qa-publisher": ("🧪", "QA, publicación e idiomas", "#e0a030", "qa-lead qa-tester release-manager localization-lead"),
}
AV = {"creative-director":"🎬","technical-director":"🧠","producer":"📋","lead-programmer":"👨‍💻","unreal-specialist":"🔧","engine-programmer":"⚙️","performance-analyst":"📈","devops-engineer":"🚀","game-designer":"🎲","systems-designer":"🧮","gameplay-programmer":"🎮","ai-programmer":"🤖","ue-blueprint-specialist":"🧩","prototyper":"🧪","level-designer":"🗺️","world-builder":"🌍","narrative-director":"📖","writer":"✍️","art-director":"🖼️","technical-artist":"✨","ux-designer":"🧭","ui-programmer":"🖱️","ue-umg-specialist":"🪟","accessibility-specialist":"♿","tools-programmer":"🛠️","audio-director":"🎧","sound-designer":"🔊","qa-lead":"✅","qa-tester":"🐞","release-manager":"📦","localization-lead":"🌐"}
ROSTER = [(s, a) for s, v in DEPT.items() for a in v[3].split()]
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
agentes = []
for s, a in ROSTER:
    d = leer(a)
    agentes.append({"n": a, "s": s, "av": AV.get(a, "👤"), "estado": d.get("estado", "en espera"), "tarea": d.get("tarea", "—"),
                    "ciclos": d.get("ciclos", 0), "act": d.get("actualizado", ""), "ideas": d.get("ideas", [])})
depts = {s: {"ic": v[0], "nombre": v[1], "color": v[2]} for s, v in DEPT.items()}
data = json.dumps({"agentes": agentes, "depts": depts, "ahora": datetime.datetime.now().strftime("%d-%m-%Y %H:%M")}, ensure_ascii=False)
HTML = r"""<!doctype html><html lang=es><meta charset=utf-8><meta name=viewport content="width=device-width,initial-scale=1">
<title>Sala de Agentes — Ciclo Studio</title>
<style>
:root{--bg:#07090f;--p:#111624;--p2:#171d2e;--b:#252d44;--t:#e8ebf5;--m:#8b94b0;--ok:#4fd47a;--wk:#ffb347;--bad:#e05a5a}
*{box-sizing:border-box}html{scroll-behavior:smooth}
body{margin:0;color:var(--t);font:14px/1.45 system-ui,"Segoe UI",sans-serif;background:
 radial-gradient(900px 500px at 10% -10%,#1b2650 0,transparent 60%),radial-gradient(800px 500px at 100% 0,#2a1740 0,transparent 55%),var(--bg) fixed}
header{padding:22px 28px 8px;display:flex;flex-wrap:wrap;gap:18px;align-items:center}
.logo{width:46px;height:46px;border-radius:14px;display:grid;place-items:center;font-size:26px;background:linear-gradient(135deg,#5b8def,#9b6bd6);box-shadow:0 6px 24px #5b8def55}
h1{margin:0;font-size:24px;letter-spacing:.2px}h1 small{display:block;color:var(--m);font-size:12px;font-weight:400;margin-top:2px}
.live{display:inline-flex;align-items:center;gap:6px;font-size:11px;color:var(--ok)}.live:before{content:"";width:8px;height:8px;border-radius:50%;background:var(--ok);animation:blink 1.6s infinite}
@keyframes blink{50%{opacity:.25}}
.stats{display:flex;gap:10px;margin-left:auto;flex-wrap:wrap}
.st{background:linear-gradient(180deg,var(--p2),var(--p));border:1px solid var(--b);border-radius:14px;padding:9px 16px;min-width:104px;display:flex;gap:10px;align-items:center}
.st i{font-style:normal;font-size:22px}.st b{display:block;font-size:22px;line-height:1}.st span{font-size:11px;color:var(--m)}
.ticker{margin:10px 28px 0;border:1px solid var(--b);border-radius:12px;background:#0c1120;overflow:hidden;white-space:nowrap;position:relative}
.ticker div{display:inline-block;padding:8px 0;animation:tick 70s linear infinite}.ticker:hover div{animation-play-state:paused}
.ticker span{margin:0 26px;font-size:12.5px;color:#cfd6ea}.ticker b{color:#fff}
@keyframes tick{from{transform:translateX(0)}to{transform:translateX(-50%)}}
.bar{padding:14px 28px 6px;display:flex;gap:8px;flex-wrap:wrap;align-items:center;position:sticky;top:0;z-index:5;background:linear-gradient(var(--bg) 70%,transparent)}
.chip{background:var(--p);border:1px solid var(--b);color:var(--t);border-radius:999px;padding:6px 13px;cursor:pointer;font-size:12px;transition:.15s;user-select:none}
.chip:hover{border-color:#5b8def}.chip.on{background:#2b3a66;border-color:#5b8def;box-shadow:0 0 14px #5b8def44}
input{background:var(--p);border:1px solid var(--b);color:var(--t);border-radius:999px;padding:7px 15px;min-width:230px;outline:0}input:focus{border-color:#5b8def}
main{display:grid;grid-template-columns:1fr 330px;gap:18px;padding:8px 28px 50px}
@media(max-width:1050px){main{grid-template-columns:1fr}}
.room{border:1px solid var(--b);border-radius:20px;margin-bottom:20px;overflow:hidden;position:relative;
 background:linear-gradient(var(--c)0d,transparent 120px),repeating-linear-gradient(0deg,transparent 0 31px,#ffffff06 31px 32px),repeating-linear-gradient(90deg,transparent 0 31px,#ffffff06 31px 32px),var(--p);box-shadow:0 10px 40px #0007}
.room:before{content:"";position:absolute;left:0;right:0;top:0;height:3px;background:linear-gradient(90deg,var(--c),transparent);box-shadow:0 0 18px var(--c)}
.rh{display:flex;align-items:center;gap:12px;padding:14px 18px 10px}
.rh .ic{width:42px;height:42px;border-radius:12px;display:grid;place-items:center;font-size:23px;background:var(--c)22;border:1px solid var(--c)66}
.rh b{font-size:16px}.rh small{display:block;color:var(--m);font-size:12px}
.occ{margin-left:auto;text-align:right;font-size:11px;color:var(--m)}.occ .bars{display:flex;gap:3px;align-items:flex-end;height:24px;justify-content:flex-end;margin-bottom:3px}
.occ i{width:7px;background:var(--c);border-radius:2px;opacity:.9}
.desks{display:grid;grid-template-columns:repeat(auto-fill,minmax(258px,1fr));gap:12px;padding:6px 16px 18px}
.d{background:linear-gradient(180deg,var(--p2),#131928);border:1px solid var(--b);border-radius:14px;padding:12px;cursor:pointer;transition:.18s;position:relative;overflow:hidden}
.d:hover{transform:translateY(-3px);border-color:var(--c);box-shadow:0 10px 26px #0008,0 0 0 1px var(--c)55}
.d.trabajando{border-color:#ffb34777}.d.propuesta:after{content:"";position:absolute;right:-30px;top:-30px;width:80px;height:80px;background:radial-gradient(#4fd47a33,transparent 70%)}
.mon{position:absolute;right:12px;top:12px;width:34px;height:24px;border-radius:5px;border:2px solid #39425e;background:#0a0e1a;display:grid;place-items:center}
.mon:after{content:"";width:60%;height:3px;border-radius:2px;background:#39425e;box-shadow:0 5px 0 #39425e,0 -5px 0 #39425e}
.trabajando .mon{border-color:var(--wk);box-shadow:0 0 12px #ffb34777}.trabajando .mon:after{background:var(--wk);box-shadow:0 5px 0 var(--wk),0 -5px 0 var(--wk);animation:type 1s steps(3) infinite}
.propuesta .mon{border-color:var(--ok)}.propuesta .mon:after{background:var(--ok);box-shadow:0 5px 0 var(--ok),0 -5px 0 var(--ok)}
@keyframes type{50%{width:30%}}
.top{display:flex;gap:11px;align-items:center;padding-right:44px}
.av{width:46px;height:46px;border-radius:50%;display:grid;place-items:center;font-size:24px;flex:none;background:radial-gradient(circle at 30% 25%,#232c47,#0b0f1c);border:3px solid #4a5270;position:relative}
.av:after{content:"";position:absolute;right:-2px;bottom:-2px;width:13px;height:13px;border-radius:50%;background:#6c7592;border:2px solid #131928}
.av.trabajando{border-color:var(--wk);animation:bob 1.4s ease-in-out infinite}.av.trabajando:after{background:var(--wk);animation:blink 1s infinite}
.av.propuesta{border-color:var(--ok)}.av.propuesta:after{background:var(--ok)}.av.bloqueado{border-color:var(--bad)}.av.bloqueado:after{background:var(--bad)}
@keyframes bob{50%{transform:translateY(-3px)}}
.nm b{display:block;font-size:13.5px}.nm span{font-size:11px;color:var(--m)}
.bub{margin-top:10px;background:#0b101d;border:1px solid #1f2740;border-radius:11px;padding:8px 10px;font-size:12px;color:#d3d9ec;position:relative;min-height:38px}
.bub:before{content:"";position:absolute;top:-6px;left:20px;border:6px solid transparent;border-bottom-color:#1f2740;border-top:0}
.dots i{display:inline-block;width:6px;height:6px;border-radius:50%;background:var(--wk);margin-right:4px;animation:dot 1s infinite}.dots i:nth-child(2){animation-delay:.2s}.dots i:nth-child(3){animation-delay:.4s}
@keyframes dot{50%{transform:translateY(-4px);opacity:.4}}
.tag{display:inline-block;font-size:10px;padding:1px 7px;border-radius:999px;margin-right:5px;font-weight:700;text-transform:uppercase;letter-spacing:.4px}
.alto{background:#e0505033;color:#ff8d8d}.medio{background:#e0a03033;color:#ffcf7a}.bajo{background:#4fd47a22;color:#8ee6a9}
.foot{display:flex;gap:8px;align-items:center;margin-top:9px;font-size:11px;color:var(--m)}
.pill{background:#0b101d;border:1px solid #1f2740;border-radius:999px;padding:1px 8px}.foot .sp{flex:1}
aside .box{background:linear-gradient(180deg,var(--p2),var(--p));border:1px solid var(--b);border-radius:18px;padding:14px 16px;margin-bottom:18px;position:sticky;top:64px;max-height:calc(100vh - 90px);overflow:auto}
aside h3{margin:0 0 10px;font-size:14px}.f{padding:9px 0;border-bottom:1px solid var(--b);font-size:12.5px;cursor:pointer}.f:last-child{border:0}.f:hover b{color:#8fb2ff}.f small{color:var(--m)}
.hid{display:none!important}
#dr{position:fixed;top:0;right:0;bottom:0;width:min(460px,100vw);background:#0d1220;border-left:1px solid var(--b);z-index:20;transform:translateX(105%);transition:.25s;overflow:auto;padding:22px;box-shadow:-20px 0 60px #000a}
#dr.on{transform:none}#dr h2{margin:0 0 2px;font-size:19px}#dr .x{position:absolute;right:16px;top:14px;cursor:pointer;font-size:20px;color:var(--m)}
#dr .it{background:var(--p2);border:1px solid var(--b);border-radius:12px;padding:11px 13px;margin:10px 0}#dr .it b{display:block;margin:4px 0}
#ov{position:fixed;inset:0;background:#0008;z-index:19;display:none}#ov.on{display:block}
@media(prefers-reduced-motion:reduce){*{animation:none!important;transition:none!important}}
</style>
<header><div class=logo>🎛️</div><h1>Sala de Agentes<small>Mundo Mágico: Turno Nocturno · Ciclo Studio Game · <span class=live>en vivo</span> · <span id=ah></span></small></h1>
<div class=stats id=stats></div></header>
<div class=ticker id=tk></div>
<div class=bar id=bar></div>
<main><section id=rooms></section><aside><div class=box><h3>🔥 Ideas de alto impacto</h3><div id=feed></div></div></aside></main>
<div id=ov onclick="cl()"></div><div id=dr></div>
<script>
const D=__DATA__;document.getElementById('ah').textContent=D.ahora;
const S=JSON.parse(localStorage.getItem('sa2')||'{"imp":"todos","est":"todos","q":""}');
const esc=s=>String(s||'').replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const A=D.agentes,all=A.flatMap(a=>a.ideas.map(i=>({...i,a:a.n,av:a.av})));
const cnt=(a,k)=>a.ideas.filter(i=>i.impacto==k).length;
const st=[['🧑‍💼','Agentes',A.length],['⏳','Trabajando',A.filter(a=>a.estado=='trabajando').length],['💡','Con ideas',A.filter(a=>a.ideas.length).length],['📝','Ideas',all.length],['🔴','Alto impacto',all.filter(i=>i.impacto=='alto').length]];
document.getElementById('stats').innerHTML=st.map(x=>`<div class=st><i>${x[0]}</i><div><b>${x[2]}</b><span>${x[1]}</span></div></div>`).join('');
const tk=all.filter(i=>i.impacto=='alto').slice(-14).reverse().map(i=>`<span>${i.av} <b>${esc(i.a)}</b> · ${esc(i.titulo)}</span>`).join('');
document.getElementById('tk').innerHTML=tk?`<div>${tk}${tk}</div>`:'<div><span>Aún no hay actividad.</span></div>';
const chips=[['imp','todos','Todos'],['imp','alto','🔴 Alto'],['imp','medio','🟠 Medio'],['imp','bajo','🟢 Bajo'],['est','trabajando','⏳ Trabajando'],['est','propuesta','💡 Con propuesta']];
function bar(){document.getElementById('bar').innerHTML=chips.map(c=>`<span class="chip ${S[c[0]]==c[1]?'on':''}" onclick="S['${c[0]}']=S['${c[0]}']=='${c[1]}'&&'${c[1]}'!='todos'?'todos':'${c[1]}';save()">${c[2]}</span>`).join('')+`<input id=q placeholder="Buscar agente o idea…" value="${esc(S.q)}" oninput="S.q=this.value;localStorage.setItem('sa2',JSON.stringify(S));draw()">`}
function save(){localStorage.setItem('sa2',JSON.stringify(S));bar();draw()}
function match(a){if(S.est!='todos'&&a.estado!=S.est)return false;const q=S.q.toLowerCase();
 const ideas=a.ideas.filter(i=>S.imp=='todos'||i.impacto==S.imp);if(S.imp!='todos'&&!ideas.length)return false;
 return !q||(a.n+a.tarea+JSON.stringify(a.ideas)).toLowerCase().includes(q)}
function draw(){let h='';for(const[k,d]of Object.entries(D.depts)){const ag=A.filter(a=>a.s==k&&match(a));if(!ag.length)continue;
 const tot=A.filter(a=>a.s==k);const mx=Math.max(1,...tot.map(a=>a.ideas.length));const wk=tot.filter(a=>a.estado=='trabajando').length;
 h+=`<div class=room style="--c:${d.color}"><div class=rh><div class=ic>${d.ic}</div><div><b>${k}</b><small>${d.nombre}</small></div><div class=occ><div class=bars>${tot.map(a=>`<i title="${a.n}: ${a.ideas.length}" style="height:${5+19*a.ideas.length/mx}px"></i>`).join('')}</div>${tot.length} agentes · ${wk} trabajando</div></div><div class=desks>`;
 for(const a of ag){const e=a.estado.replace(' ','');const last=a.ideas[a.ideas.length-1];
  const body=e=='trabajando'?`<span class=dots><i></i><i></i><i></i></span> ${esc(a.tarea)}`:(last?`<span class="tag ${last.impacto}">${last.impacto}</span>${esc(last.titulo)}`:esc(a.tarea));
  h+=`<div class="d ${e}" style="--c:${d.color}" onclick="op('${a.n}')"><div class=mon></div><div class=top><div class="av ${e}">${a.av}</div><div class=nm><b>${a.n}</b><span>${a.estado} · ${esc(a.act)||'sin actividad'}</span></div></div>
  <div class=bub>${body}</div><div class=foot><span class=pill>💡 ${a.ideas.length}</span>${['alto','medio','bajo'].map(k=>cnt(a,k)?`<span class="tag ${k}">${cnt(a,k)}</span>`:'').join('')}<span class=sp></span><span>ciclo ${a.ciclos}</span></div></div>`}
 h+='</div></div>'}
 document.getElementById('rooms').innerHTML=h||'<p style="color:var(--m)">Nada coincide con el filtro.</p>';
 document.getElementById('feed').innerHTML=all.filter(i=>i.impacto=='alto').slice(-12).reverse().map(i=>`<div class=f onclick="op('${i.a}')">${i.av} <b>${esc(i.titulo)}</b><br><small>${i.a}</small> — ${esc(i.detalle)}</div>`).join('')||'<small>Aún no hay.</small>'}
function op(n){const a=A.find(x=>x.n==n);const d=D.depts[a.s];
 document.getElementById('dr').innerHTML=`<span class=x onclick="cl()">✕</span><div style="font-size:42px">${a.av}</div><h2>${a.n}</h2><small style="color:var(--m)">${d.ic} ${a.s} · ${d.nombre}<br>${a.estado} · ciclo ${a.ciclos} · ${esc(a.act)||'sin actividad'}</small>
 <p style="color:#cfd6ea"><em style="color:var(--m);font-style:normal">Última revisión:</em> ${esc(a.tarea)}</p>${a.ideas.map(i=>`<div class=it><span class="tag ${i.impacto}">${i.impacto}</span><b>${esc(i.titulo)}</b>${esc(i.detalle)}</div>`).join('')||'<small>Sin ideas todavía.</small>'}`;
 document.getElementById('dr').classList.add('on');document.getElementById('ov').classList.add('on')}
function cl(){document.getElementById('dr').classList.remove('on');document.getElementById('ov').classList.remove('on')}
document.addEventListener('keydown',e=>{if(e.key=='Escape')cl();if(e.key=='/'&&document.activeElement.tagName!='INPUT'){e.preventDefault();document.getElementById('q').focus()}});
bar();draw();setTimeout(()=>location.reload(),30000);
</script></html>"""
(R / "panel.html").write_text(HTML.replace("__DATA__", data), encoding="utf-8")
print(f"panel.html v3: {len(agentes)} agentes, {sum(len(a['ideas']) for a in agentes)} ideas")
