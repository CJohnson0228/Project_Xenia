import unreal, os
_f=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),"probe.out"),"w")
def print(*a):
    _f.write(" ".join(str(x) for x in a)+"\n"); _f.flush()
print("XPROBE engine", unreal.SystemLibrary.get_engine_version())
m = unreal.load_asset("/Game/Characters/Mannequins/Materials/M_Mannequin")
print("XPROBE mannequin vec params", [str(p) for p in unreal.MaterialEditingLibrary.get_vector_parameter_names(m)])
bp = unreal.load_asset("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter")
cdo = unreal.get_default_object(bp.generated_class())
for prop in ("draw_weapon_action", "jump_action"):
    try: print("XPROBE", prop, cdo.get_editor_property(prop))
    except Exception as e: print("XPROBE err", prop, e)
imc = unreal.load_asset("/Game/Input/IMC_Default")
try:
    for mp in imc.get_editor_property("default_key_mappings").get_editor_property("mappings"):
        print("XPROBE map", mp.action.get_name() if mp.action else None, mp.key.key_name)
except Exception as e:
    print("XPROBE imc err", e)
print("XPROBE classes", unreal.load_class(None, "/Script/Project_Xenia.XeniaNPC"), unreal.load_class(None, "/Script/Project_Xenia.XeniaGameMode"))
