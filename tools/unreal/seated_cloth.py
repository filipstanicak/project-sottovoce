"""How the singer's gown falls when she sits. Run inside the editor:

    SV_PLUGINS=SkeletalMeshModelingTools,GeometryScripting .ci/run_unreal_script.sh seated_cloth.py

A bell of skirts is stiff on the thighs and tips up before her like an umbrella when those go level.
`Sits` is the same cloth over the lap, down from the knees to the ground, and gathered on the bench beside
and behind her. Where it should be is known of the seated body alone, so every point is taken back through
its own joints to where it has to be before they bend. USvFigure blends it in as she sits down.
"""
import math

import unreal

KEY = "Sits"
HOME = "/Game/Cast/cantatrice/cantatrice/SkeletalMeshes/"
MOMENT = 0.0
NOT_CLOTH = ("Shoulder", "Elbow", "Hand", "Fist", "Grip", "Tip", "Thumb", "Neck")
SKIN = (7.0, 12.0)              # Centimetres from the middle of a leg: the leg itself, and what is worn over it.
LAP = (33.0, 52.0, 24.0)        # From her middle to the edge of her lap: aside, ahead and behind.
BENCH, EDGE = 46.5, -36.0       # How high it is, and where it begins (tools/blender/seated.py, on the bench).
FLARES = 0.13
queries, edits = unreal.GeometryScript_MeshQueries, unreal.GeometryScript_MeshEdits
files, maths = unreal.GeometryScript_AssetUtils, unreal.MathLibrary


def smooth(a, b, x):
    t = min(max((x - a) / (b - a), 0.0), 1.0)
    return t * t * (3.0 - 2.0 * t)


def from_line(p, a, b):
    ab = b - a
    t = min(max((p - a).dot(ab) / ab.dot(ab), 0.0), 1.0)
    return (p - a - ab * t).length()


def seated(bones, clip):
    """Every joint, standing as it was built and as she sits."""
    stands, sits = {}, {}
    for bone in bones.get_all_bone_names():
        parent = str(bones.get_parent_name(bone))
        here = unreal.AnimationLibrary.get_bone_pose_for_time(clip, bone, MOMENT, False)
        stands[str(bone)] = bones.get_bone_transform(bone, True)
        sits[str(bone)] = maths.compose_transforms(here, sits[parent]) if parent in sits else here
    return stands, sits


def back_through(want, held, stands, sits):
    """Where a point has to be for its joints to bring it to `want`."""
    rows = [[0.0] * 4 for _ in range(3)]
    for bone, w in held.items():
        o = unreal.Vector(0, 0, 0)
        at = lambda v: sits[bone].transform_location(maths.inverse_transform_location(stands[bone], v))  # noqa: E731
        zero = at(o)
        for c, axis in enumerate((unreal.Vector(1, 0, 0), unreal.Vector(0, 1, 0), unreal.Vector(0, 0, 1))):
            d = at(axis) - zero
            for r, much in enumerate((d.x, d.y, d.z)):
                rows[r][c] += w * much
        for r, much in enumerate((zero.x, zero.y, zero.z)):
            rows[r][3] += w * much
    b = [want.x - rows[0][3], want.y - rows[1][3], want.z - rows[2][3]]
    m = [row[:3] for row in rows]
    det = lambda a: (a[0][0] * (a[1][1] * a[2][2] - a[1][2] * a[2][1]) - a[0][1] * (a[1][0] * a[2][2] - a[1][2] * a[2][0]) + a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]))  # noqa: E731
    whole = det(m)
    if abs(whole) < 0.05:
        return None
    return unreal.Vector(*[det([[b[r] if c == k else m[r][c] for c in range(3)] for r in range(3)]) / whole for k in range(3)])


def path(s, waist, lap, top, edge):
    """`s` centimetres down the cloth from the waist: how far out, and how high."""
    out = math.hypot(lap - waist, top - edge)
    if s < out:
        return waist + (lap - waist) * s / out, top + (edge - top) * s / out
    return lap + FLARES * (s - out), edge - (s - out)


def lay(mesh, clip):
    bones = unreal.SkeletonModifier()
    bones.set_skeletal_mesh(mesh)
    stands, sits = seated(bones, clip)
    legs = [[stands["%s%d" % (j, side)].translation for j in ("Thigh", "Knee", "Foot")] for side in (0, 1)]
    tall, middle = stands["Neck"].translation.z / 0.86, legs[0][0].y
    begins = 0.60 * tall
    hips = sits["Hips"].translation
    knees = max(sits["Knee0"].translation.z, sits["Knee1"].translation.z) + 9.0
    shape = unreal.DynamicMesh()
    files.copy_mesh_from_skeletal_mesh(mesh, shape, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    weights = unreal.SkinWeightModifier()
    weights.set_skeletal_mesh(mesh)
    count, moved, worst = weights.get_num_vertices(), 0, 0.0
    assert count == queries.get_vertex_count(shape), "the two ways of reading this mesh count its points differently"
    points, widest = [], {}
    for v in range(count):
        p = queries.get_vertex_position(shape, v)
        p = p[0] if isinstance(p, tuple) else p
        if p.z > begins:
            continue
        held = {str(b): w for b, w in weights.get_vertex_weights(v).items()}
        if any(b.startswith(NOT_CLOTH) and w > 0.05 for b, w in held.items()):
            continue
        points.append((v, p, held))
        slot = (int(p.z / 6.0), int((math.atan2(p.x, p.y - middle) + math.pi) * 2.0))
        widest[slot] = max(widest.get(slot, 0.0), math.hypot(p.x, p.y - middle))
    for v, p, held in points:
        out = max(math.hypot(p.x, p.y - middle), 0.1)
        aside, ahead = p.x / out, (p.y - middle) / out
        layer = out / widest[(int(p.z / 6.0), int((math.atan2(p.x, p.y - middle) + math.pi) * 2.0))]
        lap = 1.0 / math.hypot(aside / LAP[0], ahead / (LAP[1] if ahead > 0.0 else LAP[2])) * (0.86 + 0.14 * layer)
        front = smooth(-0.1, 0.5, ahead)
        edge = BENCH + 7.0 + (knees - BENCH - 7.0) * front - 2.0 * (1.0 - layer)
        s = (begins - p.z) * 1.06
        far = high = 0.0
        for off in (-6.0, -3.0, 0.0, 3.0, 6.0):       # A knee is round, and so is what lies on it.
            f, h = path(max(s + off, 0.0), 14.0, lap, hips.z + begins - stands["Hips"].translation.z, edge)
            far, high = far + f / 5.0, high + h / 5.0
        y = hips.y + ahead * far
        ground = BENCH + (1.0 - BENCH) * smooth(EDGE - 2.0, EDGE + 5.0, y)
        want = unreal.Vector(hips.x + aside * far, y, max(high, ground + 0.6 * layer))
        to = back_through(want, held, stands, sits)
        away = min(from_line(p, a, b) for leg in legs for a, b in zip(leg, leg[1:]))
        much = smooth(begins, 0.52 * tall, p.z) * smooth(*SKIN, away)
        if to is None or much <= 0.0:
            continue
        shift = (to - p) * much
        worst = max(worst, shift.length())
        edits.set_vertex_position(shape, v, p + shift, True)
        moved += 1
    options = unreal.GeometryScriptCopyMorphTargetToAssetOptions()
    options.set_editor_property("overwrite_existing_target", True)
    files.copy_morph_target_to_skeletal_mesh(shape, mesh, KEY, options, unreal.GeometryScriptMeshWriteLOD())
    return "%d points, at most %.0f cm" % (moved, worst)


sitting = unreal.load_asset(HOME + "cantatriceSits")
for far in ("", "_L1", "_L2"):
    path_of = HOME + "Cantatrice" + far
    if unreal.EditorAssetLibrary.does_asset_exist(path_of):
        whole = unreal.load_asset(path_of)
        says = lay(whole, sitting)
        unreal.EditorAssetLibrary.save_asset(path_of, False)
        unreal.log("SVDONE %s: %s, shapes %s" % (path_of[-12:], says, [str(m.get_name()) for m in whole.get_editor_property("morph_targets")]))
