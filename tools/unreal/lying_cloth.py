"""How coats, skirts and aprons lie when the one in them does. Run inside the editor:

    SV_PLUGINS=SkeletalMeshModelingTools,GeometryScripting .ci/run_unreal_script.sh lying_cloth.py

A skirt is stiff on its joints and stands open like a bowl round somebody on his back. `Lies` is the same
cloth sunk onto the legs, a second shape of the mesh; USvFigure blends it in as the body goes down. The
singer's gown brought hers from the bench (sv-claude's tools/blender/lying.py), and these take its measures.
"""
import math
import os

import unreal

WHO = ("vetraio", "lucerna", "pesatore", "cerusico", "fishwife", "mendicant")
KEY = "Lies"
NOT_CLOTH = ("Shoulder", "Elbow", "Hand", "Fist", "Grip", "Tip", "Thumb", "Tool", "Neck")
SKIN = (7.0, 12.0)      # Centimetres from the middle of a leg: the leg itself, and what is worn over it.
queries, edits = unreal.GeometryScript_MeshQueries, unreal.GeometryScript_MeshEdits
files = unreal.GeometryScript_AssetUtils


def smooth(a, b, x):
    t = min(max((x - a) / (b - a), 0.0), 1.0)
    return t * t * (3.0 - 2.0 * t)


def from_line(p, a, b):
    ab = b - a
    t = min(max((p - a).dot(ab) / ab.dot(ab), 0.0), 1.0)
    return (p - a - ab * t).length()


def sunk(p, tall, legs):
    """Where the cloth at `p` goes: down onto the legs from before and behind, and its hem off the feet."""
    z, forward = p.z / tall, legs[0][1].y
    ahead = p.y - forward
    deep = smooth(0.0, 0.42, z)
    thick = 8.5 + 5.5 * deep if ahead > 0.0 else 5.0 + 6.0 * deep
    flat = thick * ahead / math.hypot(thick, ahead) + 0.10 * ahead
    away = min(from_line(p, a, b) for leg in legs for a, b in zip(leg, leg[1:]))
    much = smooth(*SKIN, away)
    return unreal.Vector(0.0, (flat - ahead) * smooth(0.53, 0.40, z) * much, 13.0 * smooth(32.0, 0.0, p.z) * much)


def lay(mesh):
    bones = unreal.SkeletonModifier()
    bones.set_skeletal_mesh(mesh)
    at = lambda bone: bones.get_bone_transform(bone, True).translation  # noqa: E731
    legs = [[at("%s%d" % (j, side)) for j in ("Thigh", "Knee", "Foot")] for side in (0, 1)]
    tall = at("Neck").z / 0.86
    shape = unreal.DynamicMesh()
    files.copy_mesh_from_skeletal_mesh(mesh, shape, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    weights = unreal.SkinWeightModifier()
    weights.set_skeletal_mesh(mesh)
    count, moved = weights.get_num_vertices(), 0
    assert count == queries.get_vertex_count(shape), "the two ways of reading this mesh count its points differently"
    for v in range(count):
        p = queries.get_vertex_position(shape, v)
        p = p[0] if isinstance(p, tuple) else p
        if p.z > 0.54 * tall:
            continue
        held = {str(b): w for b, w in weights.get_vertex_weights(v).items()}
        if any(b.startswith(NOT_CLOTH) and w > 0.05 for b, w in held.items()):
            continue
        shift = sunk(p, tall, legs) * (1.0 - min(2.0 * sum(w for b, w in held.items() if b.startswith(("Foot", "Ball"))), 1.0))
        if shift.length() > 0.05:
            edits.set_vertex_position(shape, v, p + shift, True)
            moved += 1
    options = unreal.GeometryScriptCopyMorphTargetToAssetOptions()
    options.set_editor_property("overwrite_existing_target", True)
    files.copy_morph_target_to_skeletal_mesh(shape, mesh, KEY, options, unreal.GeometryScriptMeshWriteLOD())
    return moved


for who in WHO:
    if who not in os.environ.get("SV_ONLY", who).split(","):
        continue
    done = []
    for far in ("", "_L1", "_L2"):
        path = "/Game/Cast/%s/%s/SkeletalMeshes/%s%s" % (who, who, who.capitalize(), far)
        if unreal.EditorAssetLibrary.does_asset_exist(path):
            mesh = unreal.load_asset(path)
            done.append(str(lay(mesh)))
            unreal.EditorAssetLibrary.save_asset(path, False)
            done[-1] += "/%d" % len(mesh.get_editor_property("morph_targets"))
    unreal.log("SVDONE %s: points moved %s" % (who, ", ".join(done)))
