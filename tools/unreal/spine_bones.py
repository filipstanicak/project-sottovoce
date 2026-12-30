"""Let the figures' trunks bend along the small of the back. Run inside the editor:

    SV_PLUGINS=SkeletalMeshModelingTools,GeometryScripting .ci/run_unreal_script.sh spine_bones.py

A back bends in the five vertebrae between the hips and the ribs, a little in each. With one bone it folded
within a hand's breadth of the belt and was a board above it. `Loin` holds the small of the back and takes
half of what the trunk is bent and turned by; SvLimbs::ShareOut turns it.
"""
import os

import unreal

WHO = ("vetraio", "cantatrice", "lucerna", "pesatore", "cerusico", "giullare", "child", "fishwife", "mendicant", "porter", "watercarrier")
RIBS = (0.08, 0.50)  # Of the way from the hips to the neck: from here to there `Loin` hands over to `Spine`.
queries = unreal.GeometryScript_MeshQueries


def smooth(a, b, x):
    t = min(max((x - a) / (b - a), 0.0), 1.0)
    return t * t * (3.0 - 2.0 * t)


def share_out(mesh):
    bones = unreal.SkeletonModifier()
    bones.set_skeletal_mesh(mesh)
    low, high = (bones.get_bone_transform(b, True).translation.z for b in ("Hips", "Neck"))
    if "Loin" not in [str(b) for b in bones.get_all_bone_names()]:
        assert bones.add_bone("Loin", "Spine", unreal.Transform())
        bones.commit_skeleton_to_skeletal_mesh()
    shape, weights, moved = unreal.DynamicMesh(), unreal.SkinWeightModifier(), 0
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        mesh, shape, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    weights.set_skeletal_mesh(mesh)
    count = weights.get_num_vertices()
    assert count == queries.get_vertex_count(shape), "the two ways of reading this mesh count its points differently"
    for v in range(count):
        held = {str(b): w for b, w in weights.get_vertex_weights(v).items()}
        holds = held.pop("Spine", 0.0) + held.pop("Loin", 0.0)
        if holds < 0.005:
            continue
        p = queries.get_vertex_position(shape, v)
        p = p[0] if isinstance(p, tuple) else p
        ribs = smooth(RIBS[0], RIBS[1], (p.z - low) / (high - low))
        held.update({b: w * holds for b, w in (("Spine", ribs), ("Loin", 1.0 - ribs)) if w * holds > 0.002})
        weights.set_vertex_weights(v, held, True)
        moved += ribs < 1.0
    weights.commit_weights_to_skeletal_mesh()
    return moved


for who in WHO:
    if who in os.environ.get("SV_ONLY", who).split(","):
        home = "/Game/Cast/%s/%s/SkeletalMeshes/" % (who, who)
        figure = unreal.load_asset(home + who.capitalize())
        points = share_out(figure)
        for asset in (who.capitalize(), "Root_Skeleton"):
            unreal.EditorAssetLibrary.save_asset(home + asset, False)
        unreal.log("SVDONE %s: %d points on the small of the back" % (who, points))
