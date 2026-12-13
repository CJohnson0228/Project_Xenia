"""Shared helpers for the headless UE5 Python scripts (run through UnrealEditor-Cmd -run=pythonscript)."""
import os, unreal

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.normpath(os.path.join(HERE, "..", ".."))
ENV = os.path.join(PROJECT, "Modelling_WIP", "environments")
_log = None

def log(*a):
    global _log
    if _log is None:
        _log = open(os.path.join(HERE, "last_run.log"), "a")
    line = " ".join(str(x) for x in a)
    _log.write(line + "\n"); _log.flush()
    unreal.log(line)

AT = unreal.AssetToolsHelpers.get_asset_tools()
EAL = unreal.EditorAssetLibrary
MEL = unreal.MaterialEditingLibrary

def ensure_dir(path):
    if not EAL.does_directory_exist(path):
        EAL.make_directory(path)

def get_or_create(name, path, cls, factory):
    full = f"{path}/{name}"
    if EAL.does_asset_exist(full):
        return unreal.load_asset(full)
    return AT.create_asset(name, path, cls, factory)

def connect(a, a_out, b, b_in):
    """connect_material_expressions with output-name fallbacks across expression types"""
    for out in ([a_out] if a_out is not None else []) + ["", "RGB", "RGBA", "Result"]:
        try:
            if MEL.connect_material_expressions(a, out, b, b_in):
                return True
        except Exception:
            pass
    log("connect failed", a, a_out, b, b_in)
    return False

def to_prop(a, a_out, prop):
    for out in ([a_out] if a_out is not None else []) + ["", "RGB", "Result"]:
        try:
            if MEL.connect_material_property(a, out, prop):
                return True
        except Exception:
            pass
    log("property connect failed", a, a_out, prop)
    return False
