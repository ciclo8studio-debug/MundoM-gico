# Look de linterna "charco de luz calido en la oscuridad" (referencia: juegos tipo Until Dawn / metro oscuro).
# Con Unreal CERRADO:
#   UnrealEditor-Cmd.exe <uproject> -run=pythonscript -script="<este archivo>" -unattended -nosplash -nullrhi -culture=en
# Cambiar PERFIL a "original" para volver a los valores de 0.3.134 o antes.
import unreal

PERFIL = "video"   # "video" | "referencia" | "original"

PERFILES = {
    "original": {
        "Linterna":    {"light_color": (255, 238, 221), "inner_cone_angle": 11.5, "outer_cone_angle": 23.0, "intensity": 7000.0},
        "LuzRelleno":  {"light_color": (255, 255, 255), "intensity": 14.0, "attenuation_radius": 320.0},
    },
    "video": {
        # tutorial "Ultimate Guide To A Realistic Flashlight" (UE5): SpotLight intensidad 12000, radio 2000; conos y color como "referencia"
        "Linterna":    {"light_color": (255, 214, 150), "inner_cone_angle": 5.0, "outer_cone_angle": 27.0, "intensity": 12000.0, "attenuation_radius": 2000.0},
        "LuzRelleno":  {"light_color": (255, 200, 150), "intensity": 3.0, "attenuation_radius": 260.0},
    },
    "referencia": {
        # charco calido, borde muy suave, casi nada de relleno alrededor del jugador
        "Linterna":    {"light_color": (255, 214, 150), "inner_cone_angle": 5.0, "outer_cone_angle": 27.0, "intensity": 7000.0},
        "LuzRelleno":  {"light_color": (255, 200, 150), "intensity": 3.0, "attenuation_radius": 260.0},
    },
}

bp = unreal.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter")
sub = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
hecho = set()
for h in sub.k2_gather_subobject_data_for_blueprint(bp):
    o = unreal.SubobjectDataBlueprintFunctionLibrary.get_object(unreal.SubobjectDataBlueprintFunctionLibrary.get_data(h))
    if not o:
        continue
    for nombre, props in PERFILES[PERFIL].items():
        if o.get_name().startswith(nombre) and "Light" in o.get_class().get_name():
            for k, v in props.items():
                if k == "light_color":
                    v = unreal.Color(v[0], v[1], v[2], 255)
                o.set_editor_property(k, v)
            hecho.add(nombre)
            unreal.log_warning("LINTERNA_OK %s -> %s" % (o.get_name(), PERFIL))
if len(hecho) == 2:
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    unreal.EditorAssetLibrary.save_loaded_asset(bp, False)
    unreal.log_warning("LINTERNA_GUARDADO")
else:
    unreal.log_warning("LINTERNA_FALTAN %s" % ({"Linterna", "LuzRelleno"} - hecho))
