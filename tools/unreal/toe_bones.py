"""Give the figures' feet a ball to roll over: a bone for the toes, and a mark at their tip. Run inside
the editor:

    SV_PLUGINS=SkeletalMeshModelingTools,GeometryScripting .ci/run_unreal_script.sh toe_bones.py

A shoe that does not bend leaves the ground like a board. Where the ball is, is read from the foot itself.
"""
import os

import unreal

WHO = ("vetraio", "cantatrice", "lucerna", "pesatore", "cerusico", "giullare", "child", "fishwife", "mendicant", "porter", "watercarrier")
BALL = 0.70         # Of the foot's length, from the heel: where the first toe begins.
SPREADS = 0.07      # Of its length to either side: the crease in the leather.
HIGH = 0.10         # Of its length above the sole: the joint is in the foot and not under it.
queries = unreal.GeometryScript_MeshQueries


def smooth(a, b, x):
    t = min(max((x - a) / (b - a), 0.0), 1.0)
    return t * t * (3.0 - 2.0 * t)


def feet(mesh):
    """Of each side its points, with what holds them: {side: [(vertex, place, {bone: weight})]}."""
    shape, weights = unreal.DynamicMesh(), unreal.SkinWeightModifier()
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        mesh, shape, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    weights.set_skeletal_mesh(mesh)
    count, out = weights.get_num_vertices(), {"0": [], "1": []}
    assert count == queries.get_vertex_count(shape), "the two ways of reading this mesh count its points differently"
    for v in range(count):
        held = {str(b): w for b, w in weights.get_vertex_weights(v).items()}
        for side, those in out.items():
            if held.get("Foot" + side, 0.0) + held.get("Ball" + side, 0.0) > 0.02:
                p = queries.get_vertex_position(shape, v)
                those.append((v, p[0] if isinstance(p, tuple) else p, held))
    return weights, out


def measures(points):
    """Heel and toe along the foot, and the sole: of what the foot alone holds."""
    own = [p for _, p, held in points if max(held.values()) > 0.9 and max(held, key=held.get)[:4] in ("Foot", "Ball")]
    ys, zs = sorted(p.y for p in own), sorted(p.z for p in own)
    xs = [p.x for p in own if p.y > ys[0] + BALL * (ys[-1] - ys[0])]
    return ys[0], ys[-1], zs[0], sum(xs) / len(xs)


def bend(mesh):
    weights, sides = feet(mesh)
    sizes = {side: measures(points) for side, points in sides.items()}
    bones = unreal.SkeletonModifier()
    bones.set_skeletal_mesh(mesh)
    if "Ball0" not in [str(b) for b in bones.get_all_bone_names()]:
        for side, (heel, toe, sole, middle) in sizes.items():
            long = toe - heel
            ankle = bones.get_bone_transform("Foot" + side, True)
            ball = unreal.Transform(unreal.Vector(middle, heel + BALL * long, sole + HIGH * long), unreal.Rotator(), unreal.Vector(1, 1, 1))
            tip = unreal.Transform(unreal.Vector(0.0, (1.0 - BALL) * long, 0.0), unreal.Rotator(), unreal.Vector(1, 1, 1))
            assert bones.add_bone("Ball" + side, "Foot" + side, unreal.MathLibrary.make_relative_transform(ball, ankle))
            assert bones.add_bone("Toe" + side, "Ball" + side, tip)
        bones.commit_skeleton_to_skeletal_mesh()
        weights, sides = feet(mesh)
    for side, points in sides.items():
        heel, toe, _, _ = sizes[side]
        for v, p, held in points:
            holds = held.pop("Foot" + side, 0.0) + held.pop("Ball" + side, 0.0)
            past = smooth(BALL - SPREADS, BALL + SPREADS, (p.y - heel) / (toe - heel))
            held.update({b + side: w * holds for b, w in (("Foot", 1.0 - past), ("Ball", past)) if w * holds > 0.002})
            weights.set_vertex_weights(v, held, True)
    weights.commit_weights_to_skeletal_mesh()
    return sizes


for who in WHO:
    if who in os.environ.get("SV_ONLY", who).split(","):
        home = "/Game/Cast/%s/%s/SkeletalMeshes/" % (who, who)
        found = bend(unreal.load_asset(home + who.capitalize()))
        for asset in (who.capitalize(), "Root_Skeleton"):
            unreal.EditorAssetLibrary.save_asset(home + asset, False)
        unreal.log("SVDONE %s: %s" % (who, " | ".join("%s heel %.1f toe %.1f sole %.1f middle %.1f" % ((s, *m)) for s, m in found.items())))
