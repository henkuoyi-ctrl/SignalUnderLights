# Creates the few base materials + colour-plane instances for 《信号灯下》.
# Run headless: UnrealEditor-Cmd.exe <uproject> -ExecutePythonScript=<this file> -unattended -nop4 -nosplash
import unreal, os

MAT_DIR = "/Game/SUL/Materials"
TEX_DIR = "/Game/SUL/Textures"
PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())

mel = unreal.MaterialEditingLibrary
eal = unreal.EditorAssetLibrary
at = unreal.AssetToolsHelpers.get_asset_tools()


def log(m):
    unreal.log("[SULMAT] " + str(m))


def srgb(hexs):
    hexs = hexs.lstrip("#")
    r, g, b = [int(hexs[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    f = lambda c: c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    return unreal.LinearColor(f(r), f(g), f(b), 1.0)


def fresh(name, cls, factory, folder=MAT_DIR):
    """Reuse the asset if it exists (keeps references from the map valid), else create it."""
    path = folder + "/" + name
    if eal.does_asset_exist(path):
        a = eal.load_asset(path)
        if isinstance(a, unreal.Material):
            mel.delete_all_material_expressions(a)
        return a
    return at.create_asset(name, folder, cls, factory)


def vparam(m, name, default, x, y):
    e = mel.create_material_expression(m, unreal.MaterialExpressionVectorParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", default)
    return e


def sparam(m, name, default, x, y):
    e = mel.create_material_expression(m, unreal.MaterialExpressionScalarParameter, x, y)
    e.set_editor_property("parameter_name", name)
    e.set_editor_property("default_value", default)
    return e


def mul(m, a, b, x, y):
    e = mel.create_material_expression(m, unreal.MaterialExpressionMultiply, x, y)
    mel.connect_material_expressions(a, "", e, "A")
    mel.connect_material_expressions(b, "", e, "B")
    return e


def build_flat():
    m = fresh("M_SUL_Flat", unreal.Material, unreal.MaterialFactoryNew())
    col = vparam(m, "Color", unreal.LinearColor(0.5, 0.5, 0.5, 1), -600, -200)
    mel.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    r = sparam(m, "Roughness", 0.8, -600, 0)
    mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    sp = sparam(m, "Specular", 0.35, -600, 100)
    mel.connect_material_property(sp, "", unreal.MaterialProperty.MP_SPECULAR)
    em = vparam(m, "Emissive", unreal.LinearColor(0, 0, 0, 1), -800, 250)
    es = sparam(m, "EmissiveStrength", 0.0, -800, 400)
    mel.connect_material_property(mul(m, em, es, -500, 300), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


def build_unlit_translucent(name, opacity, bright, color):
    m = fresh(name, unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("used_with_instanced_static_meshes", True)
    col = vparam(m, "Color", color, -600, -100)
    br = sparam(m, "Brightness", bright, -600, 50)
    mel.connect_material_property(mul(m, col, br, -350, 0), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    op = sparam(m, "Opacity", opacity, -600, 200)
    mel.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


def build_sky():
    m = fresh("M_SUL_Sky", unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m.set_editor_property("two_sided", True)
    m.set_editor_property("is_sky", True)
    wp = mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -1000, 0)
    mask = mel.create_material_expression(m, unreal.MaterialExpressionComponentMask, -800, 0)
    mask.set_editor_property("r", False); mask.set_editor_property("g", False)
    mask.set_editor_property("b", True); mask.set_editor_property("a", False)
    mel.connect_material_expressions(wp, "", mask, "")
    h = sparam(m, "GradientHeight", 30000.0, -800, 150)
    div = mel.create_material_expression(m, unreal.MaterialExpressionDivide, -600, 0)
    mel.connect_material_expressions(mask, "", div, "A")
    mel.connect_material_expressions(h, "", div, "B")
    sat = mel.create_material_expression(m, unreal.MaterialExpressionSaturate, -450, 0)
    mel.connect_material_expressions(div, "", sat, "")
    lo = vparam(m, "Horizon", srgb("31416B"), -450, -250)
    hi = vparam(m, "Zenith", srgb("161C30"), -450, -100)
    lerp = mel.create_material_expression(m, unreal.MaterialExpressionLinearInterpolate, -250, -100)
    mel.connect_material_expressions(lo, "", lerp, "A")
    mel.connect_material_expressions(hi, "", lerp, "B")
    mel.connect_material_expressions(sat, "", lerp, "Alpha")
    br = sparam(m, "Brightness", 0.3, -250, 100)
    mel.connect_material_property(mul(m, lerp, br, -100, 0), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)


def import_texture(file_name):
    src = os.path.join(PROJECT, "Scripts", "art", file_name)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", src)
    task.set_editor_property("destination_path", TEX_DIR)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    at.import_asset_tasks([task])
    path = TEX_DIR + "/" + os.path.splitext(file_name)[0]
    log("imported " + path + " exists=" + str(eal.does_asset_exist(path)))
    return eal.load_asset(path)


def build_sign(tex):
    m = fresh("M_SUL_Sign", unreal.Material, unreal.MaterialFactoryNew())
    t = mel.create_material_expression(m, unreal.MaterialExpressionTextureSampleParameter2D, -700, 0)
    t.set_editor_property("parameter_name", "Tex")
    if tex:
        t.set_editor_property("texture", tex)
    mel.connect_material_property(t, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    es = sparam(m, "EmissiveStrength", 0.55, -700, 250)
    mel.connect_material_property(mul(m, t, es, -400, 200), "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    r = sparam(m, "Roughness", 0.6, -700, 400)
    mel.connect_material_property(r, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(m)
    eal.save_loaded_asset(m)
    return m


# name: (hex, roughness, emissive hex or None, emissive strength)
PALETTE = {
    "Asphalt":      ("29303B", 0.42, None, 0),
    "LaneMark":     ("B8B3A4", 0.55, None, 0),
    "Zebra":        ("D6D1C2", 0.5, None, 0),
    "Sidewalk":     ("847A6D", 0.65, None, 0),
    "Curb":         ("A39A8B", 0.65, None, 0),
    "ShopWall":     ("A99E89", 0.8, None, 0),
    "ShopFrame":    ("2B3236", 0.6, None, 0),
    "Awning":       ("7A2E36", 0.75, None, 0),
    "InteriorWall": ("A89478", 0.85, None, 0),
    "ShopFloor":    ("9C8468", 0.5, None, 0),
    "Ceiling":      ("7A6E5A", 0.85, None, 0),
    "LightPanel":   ("FFF3E0", 0.5, "FFE6C4", 0.85),
    "CounterBody":  ("2F5C5E", 0.6, None, 0),
    "CounterTop":   ("EDE4D0", 0.5, None, 0),
    "Upper":        ("7A736A", 0.85, None, 0),
    "UpperBand":    ("948C80", 0.85, None, 0),
    "WinFrame":     ("1E2328", 0.6, None, 0),
    "WinDark":      ("10151D", 0.25, None, 0),
    "WinWarm":      ("E9A867", 0.4, "FFB065", 0.22),
    "WinCool":      ("8FA6DA", 0.4, "8FAAF5", 0.12),
    "Shutter":      ("55606B", 0.6, None, 0),
    "ShutterLine":  ("39424B", 0.6, None, 0),
    "Neighbor":     ("626A72", 0.8, None, 0),
    "Metal":        ("2C343C", 0.55, None, 0),
    "LampHead":     ("D8E4FF", 0.5, "D8E6FF", 3.0),
    "Trunk":        ("2E2A28", 0.9, None, 0),
    "Leaves":       ("1A332F", 0.95, None, 0),
    "Hedge":        ("22403A", 0.9, None, 0),
    "LowWall":      ("6B6E70", 0.8, None, 0),
    "AC":           ("BDB8AD", 0.6, None, 0),
    "FarBuilding":  ("222936", 0.92, None, 0),
    "FarBand":      ("2E3748", 0.9, None, 0),
    "FarSkyline":   ("1A2030", 0.95, None, 0),
    "FarMid":       ("3A4558", 0.9, None, 0),
    "WinRecess":    ("0A0C12", 0.4, None, 0),
    "AdPanel":      ("C9D8EA", 0.5, "BFD3F0", 0.4),
    "StopRoof":     ("3A4650", 0.6, None, 0),
    "Wire":         ("14171B", 0.6, None, 0),
    "Bench":        ("6D4A36", 0.7, None, 0),
    "ClerkBody":    ("4E6E74", 0.8, None, 0),
    "ClerkHead":    ("D9AE8A", 0.8, None, 0),
}


def build_instances(flat):
    for name, (hx, rough, ehx, es) in PALETTE.items():
        mi = fresh("MI_" + name, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
        mel.set_material_instance_parent(mi, flat)
        mel.set_material_instance_vector_parameter_value(mi, "Color", srgb(hx))
        mel.set_material_instance_scalar_parameter_value(mi, "Roughness", rough)
        if ehx:
            mel.set_material_instance_vector_parameter_value(mi, "Emissive", srgb(ehx))
            mel.set_material_instance_scalar_parameter_value(mi, "EmissiveStrength", es)
        mel.update_material_instance(mi)
        eal.save_loaded_asset(mi)


def main():
    for d in (MAT_DIR, TEX_DIR):
        if not eal.does_directory_exist(d):
            eal.make_directory(d)
    flat = build_flat()
    build_unlit_translucent("M_SUL_Glass", 0.10, 0.22, srgb("FFD7A8"))
    build_unlit_translucent("M_SUL_Rain", 0.45, 0.10, srgb("B9C8E6"))
    build_sky()
    tex = import_texture("T_SUL_Sign.png")
    build_sign(tex)
    build_instances(flat)
    log("materials done")


main()
