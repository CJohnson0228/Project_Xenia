"""Import the Claude environment kit into /Game/Xenia (textures, placeholder materials, meshes).
Re-runnable: textures/materials are reused, meshes are re-imported in place (keeps actor placements).
UnrealEditor-Cmd Project_Xenia.uproject -run=pythonscript -script=Tools/UE/import_kit.py -unattended -nullrhi
"""
import glob, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import unreal
from xue import *

log("==== import_kit")
# use the classic FBX importer: it understands UCX_ collision hulls and FbxImportUI options
unreal.SystemLibrary.execute_console_command(None, "Interchange.FeatureFlags.Import.FBX False")

ROOT = "/Game/Xenia"
TEXP, MATP, KITP = f"{ROOT}/Textures/Trims", f"{ROOT}/Materials", f"{ROOT}/Kit"
for p in (ROOT, TEXP, MATP, KITP):
    ensure_dir(p)

# ------------------------------------------------------------------ textures
tasks = []
for f in sorted(glob.glob(os.path.join(ENV, "textures", "trims", "T_*.png"))):
    t = unreal.AssetImportTask()
    t.filename = f; t.destination_path = TEXP; t.replace_existing = True; t.automated = True; t.save = False
    tasks.append(t)
AT.import_asset_tasks(tasks)
for f in sorted(glob.glob(os.path.join(ENV, "textures", "trims", "T_*.png"))):
    name = os.path.splitext(os.path.basename(f))[0]
    tex = unreal.load_asset(f"{TEXP}/{name}")
    if not tex:
        log("missing texture", name); continue
    suffix = name.rsplit("_", 1)[1]
    if suffix == "BC":
        tex.set_editor_property("srgb", True)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
    elif suffix == "N":
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    elif suffix in ("ORM", "M"):
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    elif suffix == "H":
        tex.set_editor_property("srgb", False)
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_GRAYSCALE)
    EAL.save_loaded_asset(tex)
log("textures", len(tasks))

# ------------------------------------------------------------------ materials
def new_material(name):
    full = f"{MATP}/{name}"
    if EAL.does_asset_exist(full):
        EAL.delete_asset(full)   # rebuilt from scratch so graph edits here always apply
    return AT.create_asset(name, MATP, unreal.Material, unreal.MaterialFactoryNew())

def scalar(m, name, val, x, y):
    e = MEL.create_material_expression(m, unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property("parameter_name", name); e.set_editor_property("default_value", val)
    return e

def vector(m, name, col, x, y):
    e = MEL.create_material_expression(m, unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property("parameter_name", name); e.set_editor_property("default_value", unreal.LinearColor(*col))
    return e

# M_Xenia_Surface: flat placeholder for every procedural slot (Chris builds the real shaders)
m = new_material("M_Xenia_Surface")
bc = vector(m, "BaseColor", (0.8, 0.81, 0.82, 1), -500, -200)
ro = scalar(m, "Roughness", 0.38, -500, 0)
me = scalar(m, "Metallic", 0.0, -500, 100)
em = vector(m, "Emissive", (0, 0, 0, 1), -500, 200)
to_prop(bc, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
to_prop(ro, "", unreal.MaterialProperty.MP_ROUGHNESS)
to_prop(me, "", unreal.MaterialProperty.MP_METALLIC)
to_prop(em, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
m.set_editor_property("used_with_skeletal_mesh", True)   # NPC tint uses it too
MEL.recompile_material(m); EAL.save_loaded_asset(m)

# M_Xenia_Glass
g = new_material("M_Xenia_Glass")
g.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
try:
    g.set_editor_property("translucency_lighting_mode", unreal.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
except Exception as e:
    log("glass lighting mode", e)
gbc = vector(g, "BaseColor", (0.55, 0.8, 0.85, 1), -500, -200)
gop = scalar(g, "Opacity", 0.28, -500, 0)
gro = scalar(g, "Roughness", 0.05, -500, 100)
gme = scalar(g, "Metallic", 0.3, -500, 200)
to_prop(gbc, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
to_prop(gop, "", unreal.MaterialProperty.MP_OPACITY)
to_prop(gro, "", unreal.MaterialProperty.MP_ROUGHNESS)
to_prop(gme, "", unreal.MaterialProperty.MP_METALLIC)
MEL.recompile_material(g); EAL.save_loaded_asset(g)

# M_Xenia_MeshDecal: masked layer over the base surface, driven by the trim/atlas texture set
d = new_material("M_Xenia_MeshDecal")
d.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
d.set_editor_property("opacity_mask_clip_value", 0.33)
def tex(name, x, y, sampler):
    e = MEL.create_material_expression(d, unreal.MaterialExpressionTextureSampleParameter2D, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("sampler_type", sampler)
    return e
tBC = tex("BC", -1100, -400, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
tN = tex("Normal", -1100, -100, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
tORM = tex("ORM", -1100, 200, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
tM = tex("Mask", -1100, 500, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
baseTint = vector(d, "BaseTint", (0.8, 0.81, 0.82, 1), -800, -550)
baseRough = scalar(d, "BaseRoughness", 0.38, -800, 150)
emitStr = scalar(d, "EmissiveStrength", 10.0, -800, 650)
lerpC = MEL.create_material_expression(d, unreal.MaterialExpressionLinearInterpolate, -500, -400)
connect(baseTint, "RGB", lerpC, "A"); connect(tBC, "RGB", lerpC, "B"); connect(tBC, "A", lerpC, "Alpha")
to_prop(lerpC, "", unreal.MaterialProperty.MP_BASE_COLOR)
to_prop(tN, "RGB", unreal.MaterialProperty.MP_NORMAL)
lerpR = MEL.create_material_expression(d, unreal.MaterialExpressionLinearInterpolate, -500, 150)
connect(baseRough, "", lerpR, "A"); connect(tORM, "G", lerpR, "B"); connect(tM, "R", lerpR, "Alpha")
to_prop(lerpR, "", unreal.MaterialProperty.MP_ROUGHNESS)
mulM = MEL.create_material_expression(d, unreal.MaterialExpressionMultiply, -500, 300)
connect(tORM, "B", mulM, "A"); connect(tM, "R", mulM, "B")
to_prop(mulM, "", unreal.MaterialProperty.MP_METALLIC)
to_prop(tORM, "R", unreal.MaterialProperty.MP_AMBIENT_OCCLUSION)
mulE = MEL.create_material_expression(d, unreal.MaterialExpressionMultiply, -500, 550)
connect(tBC, "RGB", mulE, "A"); connect(tM, "G", mulE, "B")
mulE2 = MEL.create_material_expression(d, unreal.MaterialExpressionMultiply, -300, 550)
connect(mulE, "", mulE2, "A"); connect(emitStr, "", mulE2, "B")
to_prop(mulE2, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mx = MEL.create_material_expression(d, unreal.MaterialExpressionMax, -500, 750)
connect(tM, "R", mx, "A"); connect(tBC, "A", mx, "B")
to_prop(mx, "", unreal.MaterialProperty.MP_OPACITY_MASK)
MEL.recompile_material(d); EAL.save_loaded_asset(d)

def mi(name, parent, vecs=None, scalars=None, texs=None):
    full = f"{MATP}/{name}"
    inst = unreal.load_asset(full) if EAL.does_asset_exist(full) else AT.create_asset(name, MATP, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    inst.set_editor_property("parent", parent)
    for k, v in (vecs or {}).items():
        MEL.set_material_instance_vector_parameter_value(inst, k, unreal.LinearColor(*v))
    for k, v in (scalars or {}).items():
        MEL.set_material_instance_scalar_parameter_value(inst, k, v)
    for k, v in (texs or {}).items():
        MEL.set_material_instance_texture_parameter_value(inst, k, unreal.load_asset(v))
    MEL.update_material_instance(inst); EAL.save_loaded_asset(inst)
    return inst

SLOT = {
    "M_base": mi("MI_Xenia_Base", m, {"BaseColor": (0.80, 0.81, 0.82, 1)}, {"Roughness": 0.38}),
    "M_secondary": mi("MI_Xenia_Secondary", m, {"BaseColor": (0.055, 0.06, 0.068, 1)}, {"Roughness": 0.42, "Metallic": 0.6}),
    "M_soil": mi("MI_Xenia_Soil", m, {"BaseColor": (0.09, 0.06, 0.04, 1)}, {"Roughness": 0.9}),
    "M_fabric": mi("MI_Xenia_Fabric", m, {"BaseColor": (0.22, 0.3, 0.36, 1)}, {"Roughness": 0.8}),
    "M_invader": mi("MI_Xenia_Invader", m, {"BaseColor": (0.02, 0.025, 0.03, 1)}, {"Roughness": 0.3, "Metallic": 0.7}),
    "M_glass": mi("MI_Xenia_Glass", g),
}
for sheet, slot in (("Trim_Hull_01", "MD_Trim_Hull_01"), ("Decal_Atlas_01", "MD_Decal_Atlas_01")):
    SLOT[slot] = mi(f"MI_{sheet}", d, {"BaseTint": (0.80, 0.81, 0.82, 1)}, {"BaseRoughness": 0.38},
                    {"BC": f"{TEXP}/T_{sheet}_BC", "Normal": f"{TEXP}/T_{sheet}_N", "ORM": f"{TEXP}/T_{sheet}_ORM", "Mask": f"{TEXP}/T_{sheet}_M"})
# extra placeholders used by the level (ground stand-ins, blockers)
mi("MI_Xenia_Water", m, {"BaseColor": (0.01, 0.08, 0.13, 1)}, {"Roughness": 0.06, "Metallic": 0.0})
mi("MI_Xenia_Sand", m, {"BaseColor": (0.62, 0.55, 0.4, 1)}, {"Roughness": 0.85})
mi("MI_Xenia_Lawn", m, {"BaseColor": (0.11, 0.22, 0.06, 1)}, {"Roughness": 0.9})
mi("MI_Xenia_Blocker", m, {"BaseColor": (0.3, 0.02, 0.02, 1), "Emissive": (2.0, 0.15, 0.1, 1)}, {"Roughness": 0.3})
log("materials ok")

# ------------------------------------------------------------------ meshes
fbx_root = os.path.join(ENV, "export", "claude_kit")
files = sorted(glob.glob(os.path.join(fbx_root, "*", "*.fbx")))
only = [a for a in sys.argv[1:] if a.startswith("SM_")]
tasks = []
for f in files:
    name = os.path.splitext(os.path.basename(f))[0]
    if only and name not in only: continue
    cat = os.path.basename(os.path.dirname(f))
    ui = unreal.FbxImportUI()
    ui.set_editor_property("import_mesh", True)
    ui.set_editor_property("import_as_skeletal", False)
    ui.set_editor_property("import_materials", False)
    ui.set_editor_property("import_textures", False)
    ui.set_editor_property("import_animations", False)
    ui.set_editor_property("automated_import_should_detect_type", False)
    ui.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    sm = ui.get_editor_property("static_mesh_import_data")
    sm.set_editor_property("combine_meshes", True)
    sm.set_editor_property("auto_generate_collision", False)
    sm.set_editor_property("generate_lightmap_u_vs", True)
    sm.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    sm.set_editor_property("remove_degenerates", True)
    t = unreal.AssetImportTask()
    t.filename = f; t.destination_path = f"{KITP}/{cat}"; t.destination_name = name
    t.replace_existing = True; t.automated = True; t.save = False; t.options = ui
    tasks.append(t)
AT.import_asset_tasks(tasks)

n = 0
for t in tasks:
    path = f"{t.destination_path}/{t.destination_name}"
    mesh = unreal.load_asset(path)
    if not mesh:
        log("IMPORT FAILED", path); continue
    mats = mesh.get_editor_property("static_materials")
    for i, smat in enumerate(mats):
        slot = str(smat.get_editor_property("material_slot_name"))
        key = next((k for k in SLOT if slot == k or slot.startswith(k + "_") or slot.startswith(k + ".")), None)
        if key:
            mesh.set_material(i, SLOT[key])
        else:
            log("unmapped slot", path, slot)
    # collision: hand hulls (UCX) stay simple; everything else collides per-poly so curbs/parapets/ramps are exact
    bs = mesh.get_editor_property("body_setup")
    has_hulls = bs and len(bs.get_editor_property("agg_geom").get_editor_property("convex_elems")) > 0
    if t.destination_name == "SM_stage_arch_30":
        unreal.EditorStaticMeshLibrary.add_simple_collisions(mesh, unreal.ScriptingCollisionShapeType.BOX)
    elif bs and not has_hulls:
        bs.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    EAL.save_loaded_asset(mesh)
    n += 1

w = unreal.load_asset(f"{KITP}/Architecture/SM_wall_ext_4m")
if w:
    b = w.get_bounding_box()
    log("wall bounds (cm)", b.min, b.max)
log("meshes imported", n, "of", len(tasks))
