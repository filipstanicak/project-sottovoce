"""Build /Game/Maps/Vetraio: the dressed district, its light and its sky. Run inside the editor by
.ci/build_unreal_map.sh, never by hand: the level it writes is generated, and lives in the content
repository beside the meshes it is made of.

NOTHING HERE COLLIDES. What a pawn walks into is the core's table (sv/vetraio.gen.h), so a mesh
moved for looks can never move a wall.
"""
import json
import math
import random
import re

import unreal

LEVEL = "/Game/Maps/Vetraio"
PLACE = unreal.Paths.project_content_dir() + "World/place.json"
LAYOUT = unreal.Paths.project_dir() + "../scripts/core/vetraio_layout.gd"
PARTS = ("ground", "water", "life", "market", "street", "buildings", "hangings", "horizon")
TAG = "SvDressing"
SUN = (-37.0, -36.0)  # Yaw and pitch, as the reference build has it.
CLIPS = {"": "Work", "talk": "Talk", "sit": "Sit", "point": "Talk", "cheer": "Work"}
LOOK = {
    # Eyes get used to the shade of an alley. The upper end, 0.5 under a bias of one stop, is the
    # exposure the district was lit at, so the sun stays as it is; the lower end is two stops more.
    "auto_exposure_method": unreal.AutoExposureMethod.AEM_HISTOGRAM,
    "auto_exposure_apply_physical_camera_exposure": False,
    "auto_exposure_bias": -1.0,
    "auto_exposure_min_brightness": 0.125,
    "auto_exposure_max_brightness": 0.5,
    "auto_exposure_speed_up": 4.0,
    "auto_exposure_speed_down": 2.0,
    "vignette_intensity": 0.0,
    "motion_blur_amount": 0.0,
    "bloom_intensity": 0.5,
    "film_grain_intensity": 0.0,
    "film_toe": 0.40,
    "film_slope": 0.90,
}

assets = unreal.EditorAssetLibrary
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def at(x, y, z):
    """The core's metres with y up, in Unreal's centimetres with z up (SvSpace.h)."""
    return unreal.Vector(x * 100, z * 100, y * 100)


def put(kind, where=(0, 0, 0)):
    return actors.spawn_actor_from_class(kind, at(*where), unreal.Rotator(0, 0, 0))


def tell(thing, **values):
    for name, value in values.items():
        thing.set_editor_property(name, value)


def light():
    yaw, pitch = (math.radians(a) for a in SUN)
    way = (-math.sin(yaw) * math.cos(pitch), math.sin(pitch), -math.cos(yaw) * math.cos(pitch))
    turn = unreal.MathLibrary.find_look_at_rotation(unreal.Vector(0, 0, 0), at(*way))
    lamp = put(unreal.DirectionalLight, (0, 50, 0))
    lamp.set_actor_rotation(turn, False)
    lamp.light_component.set_mobility(unreal.ComponentMobility.MOVABLE)
    lamp.light_component.set_light_color(unreal.LinearColor(1.0, 0.86, 0.68))
    tell(lamp.light_component, intensity=9.0, light_source_angle=0.8, atmosphere_sun_light=True)
    sky = put(unreal.SkyAtmosphere).get_component_by_class(unreal.SkyAtmosphereComponent)
    tell(sky, sky_luminance_factor=unreal.LinearColor(2.54, 2.4, 2.16, 1), mie_scattering_scale=0.012)
    glow = put(unreal.SkyLight, (0, 8, 0)).light_component
    glow.set_mobility(unreal.ComponentMobility.MOVABLE)
    tell(glow, real_time_capture=True, intensity=3.2)
    put(unreal.VolumetricCloud)
    haze = put(unreal.ExponentialHeightFog, (60, 0, -60)).component
    tell(haze, fog_density=0.012, fog_height_falloff=0.05, enable_volumetric_fog=True)
    tell(haze, volumetric_fog_scattering_distribution=0.6, fog_max_opacity=0.75)
    volume = put(unreal.PostProcessVolume)
    look = volume.get_editor_property("settings")
    for name, value in LOOK.items():
        tell(look, **{"override_" + name: True, name: value})
    tell(volume, unbound=True, settings=look)


def silent(component):
    component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)


def dress(pieces):
    """Every piece where the art was photographed. The street's one mesh carries another name."""
    used, made = set(), 0
    for part in PARTS:
        for path in assets.list_assets("/Game/World/" + part):
            mesh = unreal.load_asset(path)
            if not isinstance(mesh, unreal.StaticMesh):
                continue
            name = mesh.get_name()
            name = name if name in pieces else {"street": "street_StreetLife"}.get(part, name)
            used.add(name)
            for spot, turn, size in pieces.get(name, []):
                piece = put(unreal.StaticMeshActor, spot)
                piece.static_mesh_component.set_static_mesh(mesh)
                quat = unreal.Quat(-turn[0], -turn[2], -turn[1], turn[3])
                piece.set_actor_rotation(quat.rotator(), False)
                piece.set_actor_scale3d(unreal.Vector(size[0], size[2], size[1]))
                piece.set_editor_property("tags", [TAG])
                piece.set_folder_path("World/" + part)
                silent(piece.static_mesh_component)
                made += 1
    missing = sorted(set(pieces) - used)
    if missing:
        raise RuntimeError("no mesh for %s" % missing)
    return made


def cast_of(who):
    clips, near = {}, []
    for path in assets.list_assets("/Game/Cast/" + who):
        asset = unreal.load_asset(path)
        name = asset.get_name()
        if isinstance(asset, unreal.AnimSequence):
            clips[name[len(who):]] = asset
        elif isinstance(asset, unreal.SkeletalMesh) and name.endswith("_L1"):
            near.append(asset)
    return clips, near


def on_a_bench(x, z):
    """Those are the round's: whoever sits there gets up again, and can be struck (ADR-0040)."""
    with open(LAYOUT, encoding="utf-8") as source:
        table = re.search(r"(?ms)^const BENCHES: Array = \[(.+?)^\]", source.read()).group(1)
    rows = [[float(n) for n in row] for row in re.findall(r'\["\w+", ([\d.]+), ([\d.]+), ([\d.]+), ([\d.]+),', table)]
    return any(left - 0.5 < x < left + wide + 0.5 and back - 0.5 < z < back + deep + 0.5 for left, back, wide, deep in rows)


def people(folk):
    """STAND-INS, until the crowd itself is carried over (UNREAL_MIGRATION step 5): at work, in talk
    or seated, and nobody who walks, because a walk on the spot says something false."""
    dice, cast, made = random.Random(7), {}, 0
    for name, x, y, z, turn in folk:
        who, act = (name.lower().split("_") + [""])[:2]
        if act not in CLIPS or (act == "sit" and on_a_bench(x, z)):
            continue
        cast[who] = cast.get(who) or cast_of(who)
        clips, near = cast[who]
        clip = clips.get(CLIPS[act]) or clips["Idle"]
        when = dice.random() * clip.get_play_length()
        for mesh in near:
            body = put(unreal.SkeletalMeshActor, (x, y, z))
            body.skeletal_mesh_component.set_skinned_asset_and_update(mesh)
            body.set_actor_rotation(unreal.Rotator(roll=0, pitch=0, yaw=-math.degrees(turn)), False)
            body.set_folder_path("People")
            body.skeletal_mesh_component.override_animation_data(clip, True, True, when, 1.0)
            silent(body.skeletal_mesh_component)
        made += 1
    return made


def main():
    with open(PLACE, encoding="utf-8") as source:
        place = json.load(source)
    if not levels.new_level(LEVEL):
        raise RuntimeError("the level could not be made")
    light()
    made = dress(place["pieces"])
    folk = people(place["people"])
    if not levels.save_current_level():
        raise RuntimeError("the level could not be saved")
    unreal.log("SVMAP built %s: %d pieces, %d figures" % (LEVEL, made, folk))


main()
