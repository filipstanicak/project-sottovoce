"""Let the figures' forearms turn along their whole length. Run inside the editor:

    SV_PLUGINS=SkeletalMeshModelingTools,GeometryScripting .ci/run_unreal_script.sh forearm_bones.py

A palm is turned by the two bones of the forearm going round each other: nothing of it is seen at the elbow
and all of it at the wrist. With one bone the sleeve wrings at the elbow. `Fore` holds the end at the elbow,
`Mid` the middle, and the arm's own bone keeps the wrist; SvLimbs::Unwind turns them.
"""
import os

import unreal

WHO = ("vetraio", "cantatrice", "lucerna", "pesatore", "cerusico", "giullare", "child", "fishwife", "mendicant", "porter", "watercarrier")
OURS = ("Elbow", "Fore", "Mid")
queries = unreal.GeometryScript_MeshQueries


def smooth(a, b, x):
    t = min(max((x - a) / (b - a), 0.0), 1.0)
    return t * t * (3.0 - 2.0 * t)


def add_bones(mesh):
    bones = unreal.SkeletonModifier()
    bones.set_skeletal_mesh(mesh)
    ends = {s: [bones.get_bone_transform(b + s, True).translation for b in ("Elbow", "Hand")] for s in "01"}
    if "Fore0" not in [str(b) for b in bones.get_all_bone_names()]:
        for s in "01":
            down = bones.get_bone_transform("Hand" + s, False).translation
            for name, part in (("Fore", 0.0), ("Mid", 0.5)):
                at = unreal.Transform(down * part, unreal.Rotator(), unreal.Vector(1, 1, 1))
                assert bones.add_bone(name + s, "Elbow" + s, at)
        bones.commit_skeleton_to_skeletal_mesh()
    return ends


def share_out(mesh, ends):
    shape, weights, moved = unreal.DynamicMesh(), unreal.SkinWeightModifier(), 0
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        mesh, shape, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    weights.set_skeletal_mesh(mesh)
    count = weights.get_num_vertices()
    assert count == queries.get_vertex_count(shape), "the two ways of reading this mesh count its points differently"
    for v in range(count):
        held = {str(b): w for b, w in weights.get_vertex_weights(v).items()}
        for s, (elbow, hand) in ends.items():
            holds = sum(held.get(b + s, 0.0) for b in OURS)
            if holds < 0.005:
                continue
            p = queries.get_vertex_position(shape, v)
            p = p[0] if isinstance(p, tuple) else p
            along = (p - elbow).dot(hand - elbow) / (hand - elbow).dot(hand - elbow)
            middle, wrist = smooth(0.05, 0.50, along), smooth(0.50, 0.95, along)
            new = {b: w for b, w in held.items() if b[:-1] not in OURS or b[-1] != s}
            new.update({b + s: w * holds for b, w in zip(OURS, (wrist, 1.0 - middle, middle - wrist)) if w * holds > 0.002})
            weights.set_vertex_weights(v, new, True)
            moved += 1
    weights.commit_weights_to_skeletal_mesh()
    return moved


for who in WHO:
    if who in os.environ.get("SV_ONLY", who).split(","):
        home = "/Game/Cast/%s/%s/SkeletalMeshes/" % (who, who)
        figure = unreal.load_asset(home + who.capitalize())
        points = share_out(figure, add_bones(figure))
        for asset in (who.capitalize(), "Root_Skeleton"):
            unreal.EditorAssetLibrary.save_asset(home + asset, False)
        unreal.log("SVDONE %s: %d points on the forearms" % (who, points))
