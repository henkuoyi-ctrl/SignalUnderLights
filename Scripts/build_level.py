# Builds Content/Maps/L_Intersection: a ~20 m rainy-night corner with a lit 小卖部.
# Everything is engine BasicShapes + C++ actors + /Game/SUL/Materials colour planes.
import unreal, random

MAP = "/Game/Maps/L_Intersection"
M = "/Game/SUL/Materials/"
eal = unreal.EditorAssetLibrary
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)

CUBE = eal.load_asset("/Engine/BasicShapes/Cube")
CYL = eal.load_asset("/Engine/BasicShapes/Cylinder")
SPHERE = eal.load_asset("/Engine/BasicShapes/Sphere")
PLANE = eal.load_asset("/Engine/BasicShapes/Plane")
CONE = eal.load_asset("/Engine/BasicShapes/Cone")
_mats = {}


def log(m):
    unreal.log("[SULLVL] " + str(m))


def mat(name):
    if name not in _mats:
        _mats[name] = eal.load_asset(M + name)
        if _mats[name] is None:
            log("MISSING material " + name)
    return _mats[name]


def V(x, y, z):
    return unreal.Vector(x, y, z)


def R(pitch=0.0, yaw=0.0, roll=0.0):
    # NB: unreal.Rotator positional order is (roll, pitch, yaw)
    return unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw)


SHELTER = unreal.Name("SULShelter")


def shelter(a):
    a.set_editor_property("tags", [SHELTER])
    return a


def mesh(m, loc, scale, material, rot=(0, 0, 0), collide=True, shadow=True, label=None):
    a = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, V(*loc), R(rot[0], rot[1], rot[2]))
    smc = a.static_mesh_component
    smc.set_static_mesh(m)
    a.set_actor_scale3d(V(*scale))
    if material:
        smc.set_material(0, mat(material))
    if not collide:
        smc.set_collision_profile_name("NoCollision")
        smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    if not shadow:
        smc.set_editor_property("cast_shadow", False)
    if label:
        a.set_actor_label(label)
    return a


def box(x0, x1, y0, y1, z0, z1, material, collide=True, shadow=True, label=None, rot=(0, 0, 0)):
    """Axis-aligned box from min/max corners (cm)."""
    return mesh(CUBE, ((x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2),
                (abs(x1 - x0) / 100, abs(y1 - y0) / 100, abs(z1 - z0) / 100), material, rot, collide, shadow, label)


def cls(path):
    c = unreal.load_class(None, path)
    if not c:
        log("MISSING class " + path)
    return c


def spawn(path, loc, yaw=0.0, props=None, label=None):
    a = actor_sub.spawn_actor_from_class(cls(path), V(*loc), R(0, yaw, 0))
    if a and props:
        for k, v in props.items():
            try:
                a.set_editor_property(k, v)
            except Exception as e:
                log("prop %s on %s: %s" % (k, path, e))
    if a and label:
        a.set_actor_label(label)
    return a


def srgb(hexs):
    r, g, b = [int(hexs[i:i + 2], 16) / 255.0 for i in (0, 2, 4)]
    f = lambda c: c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    return unreal.LinearColor(f(r), f(g), f(b), 1.0)


def light(kind, loc, rot, intensity, color, radius=1000.0, shadows=True, label=None, cone=None):
    c = {"point": unreal.PointLight, "spot": unreal.SpotLight, "rect": unreal.RectLight}[kind]
    a = actor_sub.spawn_actor_from_class(c, V(*loc), R(*rot))
    lc = a.get_component_by_class(unreal.LocalLightComponent)
    lc.set_mobility(unreal.ComponentMobility.MOVABLE)
    lc.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
    lc.set_intensity(intensity)
    lc.set_light_color(srgb(color))
    lc.set_attenuation_radius(radius)
    lc.set_cast_shadows(shadows)
    if cone and kind == "spot":
        lc.set_outer_cone_angle(cone[1])
        lc.set_inner_cone_angle(cone[0])
    if label:
        a.set_actor_label(label)
    return a


# ---------------------------------------------------------------------------

def open_map():
    if eal.does_asset_exist(MAP):
        level_sub.load_level(MAP)
    else:
        level_sub.new_level(MAP)
    for a in list(actor_sub.get_all_level_actors()):
        if a.get_class().get_name() in ("WorldSettings", "Brush", "DefaultPhysicsVolume", "GameplayDebuggerPlayerManager"):
            continue
        actor_sub.destroy_actor(a)


def ground():
    mesh(PLANE, (0, 0, 0), (140, 140, 1), "MI_Asphalt", label="Road")
    # north sidewalk (shop side) ends at the side street (x 1320..2020)
    box(-3600, 1300, -1700, -470, 0, 15, "MI_Sidewalk", label="SidewalkN")
    box(-3600, 1300, -470, -450, 0, 17, "MI_Curb", label="CurbN")
    box(1300, 1320, -3600, -450, 0, 17, "MI_Curb", label="CurbCorner")
    box(2020, 3800, -3600, -470, 0, 15, "MI_Sidewalk", label="SidewalkNE")
    box(2020, 3800, -470, -450, 0, 17, "MI_Curb")
    box(2000, 2020, -3600, -450, 0, 17, "MI_Curb")
    # south sidewalk (far side)
    box(-3600, 3800, 470, 1300, 0, 15, "MI_Sidewalk", label="SidewalkS")
    box(-3600, 3800, 450, 470, 0, 17, "MI_Curb", label="CurbS")
    # kerb joints: thin darker lines every 1.5 m read as construction
    for x in range(-3000, 1300, 150):
        box(x, x + 2, -1700, -470, 15, 15.4, "MI_ShutterLine", collide=False, shadow=False)
    for x in range(-3000, 3800, 150):
        box(x, x + 2, 470, 1300, 15, 15.4, "MI_ShutterLine", collide=False, shadow=False)

    # lane marks: dashed centre line, stop lines, crosswalk
    for x in range(-3600, 3600, 600):
        if -300 < x + 150 < 250:
            continue
        box(x, x + 300, -6, 6, 0, 0.6, "MI_LaneMark", collide=False, shadow=False)
    box(-330, -300, 0, 440, 0, 0.6, "MI_LaneMark", collide=False, shadow=False)
    box(200, 230, -440, 0, 0, 0.6, "MI_LaneMark", collide=False, shadow=False)
    y = -400
    while y < 420:
        box(-250, 150, y, y + 45, 0, 0.8, "MI_Zebra", collide=False, shadow=False, label="Zebra")
        y += 95


def shop():
    X0, X1, YF, YB, H = 250, 1050, -760, -1360, 360
    # shell
    box(230, X0, YB, YF, 0, H, "MI_ShopWall")                    # party wall
    box(X1, X1 + 20, YB, YF, 0, H, "MI_ShopWall", label="ShopCornerWall")
    box(X0, X1, YB, YB + 20, 0, H, "MI_InteriorWall")
    shelter(box(X0, X1, YB, YF, 340, 360, "MI_ShopWall", label="ShopRoof"))
    box(X0 + 5, X0 + 8, YB, YF - 10, 18, 335, "MI_InteriorWall", collide=False)
    box(X1 - 8, X1 - 5, YB, YF - 10, 18, 335, "MI_InteriorWall", collide=False)
    box(X0, X1, YB, YF - 10, 15, 18, "MI_ShopFloor", label="ShopFloor")
    box(X0, X1, YB, YF - 10, 335, 340, "MI_Ceiling", collide=False)
    for yy in (-1200, -980):
        box(350, 950, yy - 10, yy + 10, 331, 335, "MI_LightPanel", collide=False, shadow=False)
    # facade
    box(X0, 290, YF - 10, YF, 0, H, "MI_ShopWall")
    box(1010, X1, YF - 10, YF, 0, H, "MI_ShopWall")
    box(290, 840, YF - 10, YF, 0, 55, "MI_ShopFrame", label="KickPanel")
    for (a, b) in ((290, 296), (560, 568), (834, 842), (1002, 1010)):
        box(a, b, YF - 10, YF, 55, 250, "MI_ShopFrame")
    box(290, 1010, YF - 10, YF, 250, 262, "MI_ShopFrame")
    box(290, 1010, YF - 10, YF, 262, H, "MI_ShopWall")
    for (a, b) in ((296, 560), (568, 834)):
        g = box(a, b, YF - 7, YF - 5, 55, 250, None, label="Glazing")
        g.static_mesh_component.set_material(0, eal.load_asset(M + "M_SUL_Glass"))
        g.static_mesh_component.set_editor_property("cast_shadow", False)
    spawn("/Script/SignalUnderLights.SULShopDoor", (1002, YF - 6, 18), 90.0, {"width": 160.0, "height": 232.0}, "ShopDoor")
    # sign lightbox + face (taller so it reads in the wide shot)
    box(250, 1050, -760, -742, 262, 390, "MI_Awning", label="SignBox")
    face = None
    for r in (90, -90):
        f = mesh(PLANE, (650, -741.5, 326), (8.2, 1.2, 1), None, rot=(0, 0, r), collide=False, label="SignFace")
        up = f.get_actor_up_vector()
        log("sign roll %d up=(%.2f,%.2f,%.2f) right=%s" % (r, up.x, up.y, up.z, f.get_actor_right_vector()))
        if up.y > 0.9:
            face = f
            break
        actor_sub.destroy_actor(f)
    face.static_mesh_component.set_material(0, eal.load_asset(M + "M_SUL_Sign"))
    # awning, sloped toward the street — deep lip = Payphone-style whole-colour frame edge
    shelter(box(280, 1020, -760, -592, 238, 242, "MI_Awning", rot=(0, 0, 10), label="Awning"))
    box(280, 1020, -600, -588, 175, 228, "MI_Awning", collide=False, label="AwningValance")
    box(280, 1020, -592, -584, 238, 252, "MI_ShopFrame", collide=False, label="AwningLip")
    # thin curb rail along the shop front — another hard colour edge for framing
    for x in range(300, 1000, 90):
        box(x, x + 5, -724, -718, 15, 58, "MI_Metal", collide=False)
    box(300, 1000, -724, -718, 54, 60, "MI_Metal", collide=False, label="ShopCurbRail")

    # interior (warmer pools, darker ceiling / corners, quieter product glow)
    box(280, 1050, -1360, -760, 330, 355, "MI_Ceiling", collide=False, label="ShopCeiling")
    box(280, 320, -1360, -780, 18, 330, "MI_InteriorWall", collide=False, label="CornerFillL")
    box(1010, 1050, -1360, -780, 18, 330, "MI_InteriorWall", collide=False, label="CornerFillR")
    # hanging light panels = the only hard bright planes inside
    box(420, 500, -1120, -1040, 318, 328, "MI_LightPanel", collide=False, shadow=False, label="PanelA")
    box(800, 880, -1120, -1040, 318, 328, "MI_LightPanel", collide=False, shadow=False, label="PanelB")
    box(660, 760, -920, -860, 318, 326, "MI_LightPanel", collide=False, shadow=False, label="PanelCounter")
    S = "/Script/SignalUnderLights.SULShelfActor"
    spawn(S, (430, -1318, 18), 90.0, {"size": V(40, 300, 195), "levels": 5, "seed": 3, "product_glow": 0.01}, "ShelfBackA")
    spawn(S, (760, -1318, 18), 90.0, {"size": V(40, 300, 195), "levels": 5, "seed": 11, "product_glow": 0.01}, "ShelfBackB")
    spawn(S, (480, -1080, 18), 90.0, {"size": V(36, 280, 140), "levels": 4, "seed": 21, "product_glow": 0.008}, "IslandFront")
    spawn(S, (480, -1118, 18), -90.0, {"size": V(36, 280, 140), "levels": 4, "seed": 22, "product_glow": 0.008}, "IslandBack")
    spawn(S, (1022, -1100, 18), 180.0, {"size": V(44, 400, 200), "levels": 5, "seed": 31, "glow_top": True,
                                        "glow_strength": 1.2, "product_glow": 0.015,
                                        "palette": [srgb("7FB3B0"), srgb("EDE3CF"), srgb("9FC6E0"), srgb("F0C36A"), srgb("B8423A"), srgb("C9D9C8")]}, "Fridge")
    box(640, 840, -910, -850, 18, 108, "MI_CounterBody", label="Counter")
    box(635, 845, -915, -845, 108, 113, "MI_CounterTop")
    box(805, 832, -898, -878, 113, 128, "MI_Metal")       # till
    spawn("/Script/SignalUnderLights.SULCounterItem", (690, -880, 113), 0.0, None, "SoymilkWarmer")
    # clerk silhouette (static block figure)
    mesh(CYL, (740, -960, 18 + 62), (0.42, 0.34, 1.24), "MI_ClerkBody", collide=True)
    mesh(SPHERE, (740, -960, 18 + 124 + 16), (0.26, 0.26, 0.3), "MI_ClerkHead", collide=False)

    # outside the shop
    spawn("/Script/SignalUnderLights.SULUmbrellaStand", (800, -705, 15), 0.0, None, "UmbrellaStand")
    box(330, 530, -712, -688, 15, 58, "MI_Bench", label="Bench")
    box(330, 530, -712, -672, 58, 64, "MI_Bench")
    # end trigger inside
    spawn("/Script/SignalUnderLights.SULEndingTrigger", (650, -1060, 120), 0.0,
          {"condition": unreal.SULEndingCondition.STAY_IN_SHOP}, "EndingShop")
    t = actor_sub.get_selected_level_actors()


def upper_floors():
    # four storeys of flats above the shop + neighbour, construction readable
    X0, X1, YF, YB = -520, 1070, -760, -1360
    shelter(box(X0 - 20, X1, YB, YF, 360, 1560, "MI_Upper", label="FlatsAbove"))
    random.seed(4)
    cols = [-430, -130, 170, 470, 770]
    for f in range(4):
        z = 360 + f * 300
        box(X0 - 4, X1 + 4, YF - 4 + 8, YF + 6, z - 2, z + 14, "MI_UpperBand", collide=False)
        for i, cx in enumerate(cols):
            kind = random.random()
            m = "MI_WinDark"
            if kind < 0.28:
                m = "MI_WinWarm"
            elif kind < 0.36:
                m = "MI_WinCool"
            # punched: dark recess into the facade, lit pane set back
            box(cx, cx + 200, YF - 2, YF + 3, z + 80, z + 240, "MI_WinFrame", collide=False)
            box(cx + 8, cx + 192, YF - 16, YF - 4, z + 88, z + 232, "MI_WinRecess", collide=False, shadow=False)
            box(cx + 14, cx + 186, YF - 20, YF - 14, z + 94, z + 226, m, collide=False, shadow=False)
            box(cx + 98, cx + 102, YF - 13, YF - 3, z + 88, z + 232, "MI_WinFrame", collide=False)
            if random.random() < 0.55:   # AC units under windows
                box(cx + 20, cx + 100, YF + 6, YF + 40, z + 30, z + 78, "MI_AC", collide=False)
            if random.random() < 0.3:    # rails
                box(cx - 5, cx + 205, YF + 6, YF + 30, z + 78, z + 82, "MI_Metal", collide=False)
    box(X0 - 10, X1 + 10, YB - 10, YF + 10, 1560, 1600, "MI_UpperBand")
    # east face windows (side street)
    for f in range(4):
        z = 360 + f * 300
        for cy in (-1250, -950):
            box(X1 - 2, X1 + 3, cy, cy + 160, z + 80, z + 240, "MI_WinFrame", collide=False)
            box(X1 - 16, X1 - 4, cy + 8, cy + 152, z + 88, z + 232, "MI_WinRecess", collide=False, shadow=False)
            lit = "MI_WinWarm" if (f + cy) % 3 == 0 else "MI_WinDark"
            box(X1 - 20, X1 - 14, cy + 12, cy + 148, z + 94, z + 226, lit, collide=False, shadow=False)


def neighbour():
    # closed shop with rolling shutter
    box(-520, -500, -1360, -760, 0, 360, "MI_Neighbor")
    shelter(box(-500, 230, -1360, -780, 0, 360, "MI_Neighbor", label="NeighbourBody"))
    box(-500, 230, -775, -760, 0, 300, "MI_Shutter", label="Shutter")
    for z in range(12, 300, 14):
        box(-498, 228, -760, -757, z, z + 2, "MI_ShutterLine", collide=False, shadow=False)
    box(-500, 230, -770, -755, 300, 360, "MI_ShopFrame")       # blank header
    box(-470, 200, -755, -748, 305, 350, "MI_Neighbor", collide=False)
    # west block
    shelter(box(-2700, -540, -1700, -780, 0, 1500, "MI_Neighbor", label="WestBlock"))
    random.seed(9)
    for f in range(5):
        z = f * 300
        box(-2700, -540, -780, -772, z, z + 12, "MI_UpperBand", collide=False)
        if f == 0:
            box(-2400, -700, -780, -775, 20, 290, "MI_Shutter", collide=False)
            continue
        for cx in range(-2600, -700, 320):
            m = "MI_WinWarm" if random.random() < 0.22 else "MI_WinDark"
            box(cx, cx + 180, -780, -776, z + 80, z + 240, "MI_WinFrame", collide=False)
            box(cx + 8, cx + 172, -777, -773, z + 88, z + 232, m, collide=False, shadow=False)


def banded_block(x0, x1, y0, y1, h, seed=0, label=None):
    """Midnight Switchline: horizontal whole-plane colour bands + sparse warm windows."""
    random.seed(seed)
    # three stacked colour planes
    z0, z1, z2 = 0, int(h * 0.38), int(h * 0.72)
    a = box(x0, x1, y0, y1, z0, z1, "MI_FarBuilding", label=label)
    box(x0, x1, y0, y1, z1, z2, "MI_FarMid")
    box(x0, x1, y0, y1, z2, h, "MI_FarSkyline")
    # thin band edges so the layers read as construction
    box(x0, x1, y0 - 4, y0 + 2, z1 - 8, z1 + 8, "MI_FarBand", collide=False)
    box(x0, x1, y0 - 4, y0 + 2, z2 - 8, z2 + 8, "MI_FarBand", collide=False)
    box(x0 - 6, x1 + 6, y0 - 8, y0 + 4, h - 24, h, "MI_FarBand", collide=False)
    # few warm windows only on the mid band — life, not noise
    for cx in range(x0 + 120, x1 - 160, 380):
        if random.random() < 0.35:
            wz0 = z1 + 40 + random.randint(0, 40)
            box(cx, cx + 110, y0 - 2, y0 + 3, wz0, wz0 + 90, "MI_WinFrame", collide=False, shadow=False)
            box(cx + 6, cx + 104, y0 + 3, y0 + 6, wz0 + 6, wz0 + 84, "MI_WinWarm", collide=False, shadow=False)
    # one or two on the skyline band
    for cx in range(x0 + 200, x1 - 200, 520):
        if random.random() < 0.22:
            wz0 = z2 + 30
            box(cx, cx + 90, y0 - 2, y0 + 3, wz0, wz0 + 70, "MI_WinWarm", collide=False, shadow=False)
    return a


def far_side():
    # east: two stepped banded masses (silhouette first, windows secondary)
    shelter(banded_block(2080, 3000, -1900, -800, 1400, seed=13, label="EastBlockLow"))
    shelter(banded_block(2500, 3600, -1900, -1100, 2100, seed=14, label="EastBlockHigh"))

    # south: low wall, rail, hedge, flat canopy trees, banded flats behind
    box(-3600, 3800, 1250, 1280, 15, 85, "MI_LowWall", label="LowWall")
    for x in range(-3600, 3800, 200):
        box(x, x + 6, 1262, 1268, 85, 160, "MI_Metal", collide=False)
    box(-3600, 3800, 1262, 1268, 156, 162, "MI_Metal", collide=False)
    box(-3600, 3800, 1290, 1420, 15, 120, "MI_Hedge", collide=False)
    for x in (-1600, 600, 2400):
        box(x - 40, x + 40, 1080, 1160, 15, 16, "MI_Curb", collide=False)
        mesh(CYL, (x, 1120, 15 + 160), (0.18, 0.18, 3.2), "MI_Trunk", collide=False)
        mesh(SPHERE, (x, 1120, 420), (4.2, 3.6, 0.9), "MI_Leaves", collide=False)
        mesh(SPHERE, (x + 70, 1100, 460), (2.8, 2.4, 0.65), "MI_Leaves", collide=False)
        mesh(SPHERE, (x - 60, 1140, 390), (2.4, 2.2, 0.55), "MI_Leaves", collide=False)

    for i, (x0, x1, h, setback) in enumerate([
        (-3200, -1800, 1800, 0),
        (-1700, -200, 2400, 200),
        (0, 1400, 2100, 0),
        (1600, 3400, 1700, 120),
    ]):
        y0, y1 = 2200 + setback, 2900
        banded_block(x0, x1, y0, y1, h, seed=30 + i)
        # west end: one mid-band warm window only (readable from street_wide)
        wz = int(h * 0.45)
        box(x0 - 2, x0 + 3, y0 + 120, y0 + 220, wz, wz + 80, "MI_WinWarm", collide=False, shadow=False)

    # north-west skyline: pure horizontal bands, almost no windows
    banded_block(-1500, 400, -3200, -2500, 2200, seed=50)
    banded_block(200, 1800, -3100, -2400, 2800, seed=51)



def street_furniture():
    T = "/Script/SignalUnderLights.SULTrafficLightActor"
    spawn(T, (210, 520, 15), -90.0, {"drives_world_state": True, "lamp_emissive": 24.0, "spill_intensity": 2.8}, "SignalFar_Driver")
    spawn(T, (-300, -520, 15), 90.0, {"drives_world_state": False, "lamp_emissive": 24.0, "spill_intensity": 2.8}, "SignalNear")
    # street lamps: pole + arm + head + cold spot light
    for (x, y, d) in ((1000, 560, -1), (-1200, -560, 1)):
        mesh(CYL, (x, y, 400), (0.16, 0.16, 8.0), "MI_Metal")
        box(x - 6, x + 6, y, y + d * 170, 790, 802, "MI_Metal")
        box(x - 18, x + 18, y + d * 150 - 30, y + d * 150 + 30, 776, 790, "MI_LampHead", shadow=False)
        light("spot", (x, y + d * 150, 770), (-90, 0, 0), 160.0, "BFD0FF", 1800.0, True, "StreetLamp", cone=(30, 62))
    # utility pole + wires (thin construction lines across the sky)
    mesh(CYL, (-800, 1150, 520), (0.22, 0.22, 10.4), "MI_Trunk")
    box(-900, -700, 1144, 1156, 960, 972, "MI_Trunk")
    for (z, dy) in ((965, -10), (955, 12)):
        box(-3600, 3800, 1150 + dy - 1, 1150 + dy + 1, z, z + 2, "MI_Wire", collide=False, shadow=False)
    # wire from the pole to the flats across the road
    import math
    p0 = V(-800, 1150, 960); p1 = V(-200, -760, 1200)
    d = p1 - p0
    L = math.sqrt(d.x ** 2 + d.y ** 2 + d.z ** 2)
    yaw = math.degrees(math.atan2(d.y, d.x)); pitch = math.degrees(math.asin(d.z / L))
    mesh(CUBE, ((p0.x + p1.x) / 2, (p0.y + p1.y) / 2, (p0.z + p1.z) / 2), (L / 100, 0.02, 0.02), "MI_Wire",
         rot=(pitch, yaw, 0), collide=False, shadow=False)
    # bus stop shelter on the far side (cold lit panel faces the shop)
    bx0, bx1 = -720, -330
    for x in (bx0, bx1):
        box(x - 7, x + 7, 858, 870, 15, 258, "MI_Metal")
        box(x - 7, x + 7, 638, 650, 15, 258, "MI_Metal")
    shelter(box(bx0 - 20, bx1 + 20, 620, 880, 250, 258, "MI_StopRoof", label="BusStopRoof"))
    box(bx0, bx1, 862, 866, 40, 230, None, collide=True, label="BusStopGlass").static_mesh_component.set_material(0, eal.load_asset(M + "M_SUL_Glass"))
    box(bx0 + 20, bx0 + 150, 850, 860, 50, 230, "MI_AdPanel", shadow=False, label="AdPanel")
    box(bx0 + 160, bx1 - 20, 820, 850, 40, 46, "MI_Bench")
    light("point", (bx0 + 85, 800, 150), (0, 0, 0), 2.5, "D6E4FF", 450.0, False, "AdGlow")

    # bollards at crosswalk ends
    for x in (-280, 180):
        for y in (-500, 500):
            mesh(CYL, (x, y, 15 + 40), (0.14, 0.14, 0.8), "MI_Metal")


def puddles():
    # Soft, weather-driven, mostly at curb / crosswalk — no sticker-like patches mid-road.
    P = "/Script/SignalUnderLights.SULPuddleActor"
    warm = srgb("E08950")
    # Almost no emissive tint — wet darker gloss near curb / crosswalk only.
    data = [
        ((-40, 280, 0.3), (280, 70), 0.0, 0.0, 0),
        ((200, 250, 0.3), (140, 50), 0.0, 0.0, 6),
        ((690, -390, 0.3), (300, 75), 0.006, 0.0, 4),
        ((510, -615, 15.4), (150, 50), 0.008, 0.0, -6),
    ]
    for (loc, size, refl, tint, yaw) in data:
        spawn(P, loc, yaw, {"size": unreal.Vector2D(size[0], size[1]), "reflect_color": warm,
                            "reflect_strength": refl, "signal_tint": tint,
                            "water_color": unreal.LinearColor(0.004, 0.006, 0.012, 1.0),
                            "roughness": 0.18})

    # soft wet sheen along the zebra curb — signal rhythm on the ground, not stickers
    S = "/Script/SignalUnderLights.SULSignalSheenActor"
    spawn(S, (-50, 250, 0.4), 0.0, {"size": unreal.Vector2D(420.0, 26.0), "peak_strength": 0.05}, "SheenNear")
    spawn(S, (-50, 480, 0.4), 0.0, {"size": unreal.Vector2D(360.0, 22.0), "peak_strength": 0.04}, "SheenFar")
    spawn(S, (200, -480, 15.5), 90.0, {"size": unreal.Vector2D(180.0, 18.0), "peak_strength": 0.03}, "SheenShopCurb")


def lights_and_sky():
    # interior: pools under panels, darker corners (lower candelas + shorter radius)
    light("point", (460, -1080, 290), (0, 0, 0), 1.6, "FFB874", 700.0, True, "ShopLightA")
    light("point", (840, -1080, 290), (0, 0, 0), 1.6, "FFB874", 700.0, True, "ShopLightB")
    light("point", (710, -890, 250), (0, 0, 0), 1.1, "FFC090", 420.0, True, "CounterPool")
    # warm spill onto the wet pavement in front of the glazing
    light("point", (600, -640, 230), (0, 0, 0), 3.2, "FFAF6A", 650.0, False, "ShopSpill")
    # stronger wash so the taller sign reads in the wide shot
    light("spot", (650, -540, 500), (-55, -90, 0), 3.8, "FFE2B8", 750.0, False, "SignWash", cone=(28, 48))

    moon = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, V(0, 0, 1000), R(-35, 215, 0))
    mc = moon.get_component_by_class(unreal.DirectionalLightComponent)
    mc.set_mobility(unreal.ComponentMobility.MOVABLE)
    mc.set_intensity(0.12)
    mc.set_light_color(srgb("9DB2FF"))
    moon.set_actor_label("Moon")

    sky = actor_sub.spawn_actor_from_class(unreal.SkyLight, V(0, 0, 300))
    sc = sky.get_component_by_class(unreal.SkyLightComponent)
    sc.set_mobility(unreal.ComponentMobility.MOVABLE)
    sc.set_editor_property("real_time_capture", True)
    sc.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)
    sc.set_intensity(1.4)
    sc.set_editor_property("lower_hemisphere_color", srgb("1A2030"))

    s = mesh(SPHERE, (0, 0, 0), (1600, 1600, 1600), None, collide=False, shadow=False, label="SkyDome")
    s.static_mesh_component.set_material(0, eal.load_asset(M + "M_SUL_Sky"))

    fog = actor_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, V(0, 0, 0))
    fc = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fc.set_fog_density(0.02)
    fc.set_editor_property("fog_height_falloff", 0.05)
    fc.set_fog_inscattering_color(srgb("34446A"))
    fc.set_editor_property("fog_max_opacity", 0.9)
    fc.set_editor_property("start_distance", 300.0)
    fog.set_actor_label("Fog")

    pp = actor_sub.spawn_actor_from_class(unreal.PostProcessVolume, V(0, 0, 0))
    pp.set_editor_property("unbound", True)
    st = pp.get_editor_property("settings")
    def ov(name, val):
        st.set_editor_property("override_" + name, True)
        st.set_editor_property(name, val)
    ov("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL)
    ov("auto_exposure_apply_physical_camera_exposure", False)
    ov("auto_exposure_bias", 2.3)
    ov("bloom_intensity", 0.55)
    ov("vignette_intensity", 0.25)
    ov("motion_blur_amount", 0.0)
    ov("lens_flare_intensity", 0.0)
    ov("film_grain_intensity", 0.0)
    pp.set_editor_property("settings", st)
    pp.set_actor_label("PostProcess")

    rain = spawn("/Script/SignalUnderLights.SULRainActor", (0, 0, 0), 0.0, {"fog": fog}, "Rain")

    actor_sub.spawn_actor_from_class(unreal.PlayerStart, V(-700, -610, 120), R(0, 8, 0))
    spawn("/Script/SignalUnderLights.SULEndingTrigger", (-50, 760, 120), 0.0,
          {"condition": unreal.SULEndingCondition.CROSS_ON_GREEN_WITH_UMBRELLA}, "EndingCross")


def main():
    open_map()
    ground()
    shop()
    upper_floors()
    neighbour()
    far_side()
    street_furniture()
    puddles()
    lights_and_sky()
    world = unreal.EditorLevelLibrary.get_editor_world()
    gm = unreal.load_class(None, "/Script/SignalUnderLights.SULGameMode")
    if world and gm:
        world.get_world_settings().set_editor_property("default_game_mode", gm)
    level_sub.save_current_level()
    log("level built, actors=%d" % len(actor_sub.get_all_level_actors()))


main()
