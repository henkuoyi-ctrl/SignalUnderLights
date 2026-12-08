import unreal

MAP = "/Game/Maps/L_Intersection"

def log(msg):
    unreal.log("[SUL] " + str(msg))

def ensure_map():
    if not unreal.EditorAssetLibrary.does_directory_exist("/Game/Maps"):
        unreal.EditorAssetLibrary.make_directory("/Game/Maps")
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if unreal.EditorAssetLibrary.does_asset_exist(MAP):
        level_sub.load_level(MAP)
        log("loaded existing map")
    else:
        ok = level_sub.new_level(MAP)
        log("new_level -> " + str(ok))
        level_sub.load_level(MAP)

def spawn_mesh(actor_sub, mesh_path, loc, scale, rot=None):
    if rot is None:
        rot = unreal.Rotator(0, 0, 0)
    mesh = unreal.EditorAssetLibrary.load_asset(mesh_path)
    actor = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, loc, rot)
    if not actor:
        return None
    smc = actor.static_mesh_component
    smc.set_static_mesh(mesh)
    actor.set_actor_scale3d(scale)
    return actor

def spawn_class(actor_sub, class_path, loc, rot=None):
    if rot is None:
        rot = unreal.Rotator(0, 0, 0)
    cls = unreal.load_class(None, class_path)
    if not cls:
        log("MISSING " + class_path)
        return None
    return actor_sub.spawn_actor_from_class(cls, loc, rot)

def clear_basic(actor_sub):
    for a in list(actor_sub.get_all_level_actors()):
        name = a.get_name()
        if a.get_class().get_name() in ("StaticMeshActor", "PlayerStart", "PointLight", "DirectionalLight", "SkyAtmosphere", "SkyLight", "ExponentialHeightFog", "SULTrafficLightActor", "SULUmbrellaPickup"):
            actor_sub.destroy_actor(a)

def build():
    log("build start")
    ensure_map()
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    clear_basic(actor_sub)

    spawn_mesh(actor_sub, "/Engine/BasicShapes/Plane", unreal.Vector(0, 0, 0), unreal.Vector(35, 35, 1))
    spawn_mesh(actor_sub, "/Engine/BasicShapes/Cube", unreal.Vector(0, -750, 12), unreal.Vector(28, 5, 0.25))
    spawn_mesh(actor_sub, "/Engine/BasicShapes/Cube", unreal.Vector(650, -980, 160), unreal.Vector(7, 6, 3.2))  # shop
    spawn_mesh(actor_sub, "/Engine/BasicShapes/Cube", unreal.Vector(650, -740, 300), unreal.Vector(7.2, 2.2, 0.18))  # awning
    for x in range(-10, 11):
        spawn_mesh(actor_sub, "/Engine/BasicShapes/Cube", unreal.Vector(x * 80, -580, 18), unreal.Vector(0.7, 0.35, 0.35))

    actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-250, -150, 110), unreal.Rotator(0, 100, 0))
    spawn_class(actor_sub, "/Script/SignalUnderLights.SULTrafficLightActor", unreal.Vector(180, -560, 0))
    spawn_class(actor_sub, "/Script/SignalUnderLights.SULUmbrellaPickup", unreal.Vector(480, -800, 45))

    light = actor_sub.spawn_actor_from_class(unreal.PointLight, unreal.Vector(650, -960, 260))
    if light:
        try:
            light.set_editor_property("intensity", 12000.0)
        except Exception as e:
            log(e)
    sun = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 400), unreal.Rotator(-50, 20, 0))
    try:
        actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0))
        actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 0))
        fog = actor_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0))
    except Exception as e:
        log(e)

    world = unreal.EditorLevelLibrary.get_editor_world()
    if world:
        ws = world.get_world_settings()
        gm = unreal.load_class(None, "/Script/SignalUnderLights.SULGameMode")
        if gm:
            ws.set_editor_property("default_game_mode", gm)
            log("game mode set")

    unreal.EditorLevelLibrary.save_current_level()
    unreal.EditorAssetLibrary.save_directory("/Game/Maps")
    log("SUL greybox L_Intersection saved")

build()
