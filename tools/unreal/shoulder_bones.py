"""Let the figures' shoulders go up with a raised arm. Run inside the editor:

    SV_PLUGINS=SkeletalMeshModelingTools,GeometryScripting .ci/run_unreal_script.sh shoulder_bones.py

A third of an arm raised overhead is the shoulder blade: the whole corner of the trunk goes up towards the ear.
Ours stayed down and the arm folded up beside it. `Cap` holds that corner, what is above and round the joint and
belongs to the trunk; SvLimbs::ShareOut lifts it. The joint stays, so no hand leaves what it holds.
"""
import os

import unreal

WHO = ("vetraio", "cantatrice", "lucerna", "pesatore", "cerusico", "giullare", "child", "fishwife", "mendicant", "porter", "watercarrier")
ROUND = (0.18, 0.75)   # In lengths of an upper arm from the joint: from here on less, and there nothing.
ABOVE = (-0.22, 0.10)  # The same, up and down: the armpit stays.
queries = unreal.GeometryScript_MeshQueries


def smooth(a, b, x):
    t = min(max((x - a) / (b - a), 0.0), 1.0)
    return t * t * (3.0 - 2.0 * t)


def share_out(mesh):
    bones = unreal.SkeletonModifier()
    bones.set_skeletal_mesh(mesh)
    at = {b: bones.get_bone_transform(b, True).translation for b in ("Spine", "Shoulder0", "Shoulder1", "Elbow0", "Elbow1")}
    if "Cap0" not in [str(b) for b in bones.get_all_bone_names()]:
        for s in "01":
            assert bones.add_bone("Cap" + s, "Spine", unreal.Transform(at["Shoulder" + s] - at["Spine"], unreal.Rotator(), unreal.Vector(1, 1, 1)))
        bones.commit_skeleton_to_skeletal_mesh()
    long = (at["Elbow0"] - at["Shoulder0"]).length()
    shape, weights, moved = unreal.DynamicMesh(), unreal.SkinWeightModifier(), 0
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        mesh, shape, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    weights.set_skeletal_mesh(mesh)
    count = weights.get_num_vertices()
    assert count == queries.get_vertex_count(shape), "the two ways of reading this mesh count its points differently"
    for v in range(count):
        held = {str(b): w for b, w in weights.get_vertex_weights(v).items()}
        holds = held.pop("Spine", 0.0) + held.pop("Cap0", 0.0) + held.pop("Cap1", 0.0)
        if holds < 0.005:
            continue
        p = queries.get_vertex_position(shape, v)
        p = p[0] if isinstance(p, tuple) else p
        s = "0" if (p - at["Shoulder0"]).length() < (p - at["Shoulder1"]).length() else "1"
        off = p - at["Shoulder" + s]
        cap = (1.0 - smooth(ROUND[0], ROUND[1], off.length() / long)) * smooth(ABOVE[0], ABOVE[1], off.z / long)
        held.update({b: w * holds for b, w in (("Spine", 1.0 - cap), ("Cap" + s, cap)) if w * holds > 0.002})
        weights.set_vertex_weights(v, held, True)
        moved += cap > 0.0
    weights.commit_weights_to_skeletal_mesh()
    return moved


for who in WHO:
    if who in os.environ.get("SV_ONLY", who).split(","):
        home = "/Game/Cast/%s/%s/SkeletalMeshes/" % (who, who)
        figure = unreal.load_asset(home + who.capitalize())
        points = share_out(figure)
        for asset in (who.capitalize(), "Root_Skeleton"):
            unreal.EditorAssetLibrary.save_asset(home + asset, False)
        unreal.log("SVDONE %s: %d points round the shoulders" % (who, points))
