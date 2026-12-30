"""Give the figures' hands fingers that bend: three bones for the four, one after the other, and one for
the thumb. Run inside the editor by .ci/add_unreal_fingers.sh; what it reads is written by sv-claude's
tools/blender/knuckles.py.

A hand that was sculpted round something it always carries stays shut and is left as it is. Run again
over a figure that has them, it only shares the hand out anew.
"""
import json
import math
import os

import unreal

SHUT = 1.0          # Curled as far as this, it was made round a pole or a strap.
SPREADS = 0.22      # Of a finger's bone to either side of a joint: skin that belongs to both.
FAR = 0.24          # Of a hand's length from every finger's middle: not a finger but a cuff.
maths, queries = unreal.MathLibrary, unreal.GeometryScript_MeshQueries


def vec(p):
    return unreal.Vector(*(100.0 * c for c in p))


def smooth(a, b, x):
    t = min(max((x - a) / (b - a), 0.0), 1.0)
    return t * t * (3.0 - 2.0 * t)


def unit(v):
    return v.normal()


def into_the_palm(way, wrist):
    """The way a finger closes: across its own length, toward the body."""
    inward = unreal.Vector(-math.copysign(1.0, wrist.x), 0.0, 0.0)
    return unit(inward - way * inward.dot(way))


def joints(hand):
    """Name, whose child, where, the axis about which it closes, and its own length."""
    wrist, chains = vec(hand["wrist"]), [[vec(p) for p in chain] for chain in hand["chains"]]
    out, parent = [], "Hand"
    for k, name in enumerate(("Fist", "Grip", "Tip")):
        at = sum((c[k] for c in chains[1:]), unreal.Vector()) * 0.25
        across = unit(chains[1][k] - chains[4][k])
        # Whichever way round the row of knuckles was read, a turn about it closes the hand.
        palm = into_the_palm(unit(chains[2][0] - wrist), wrist)
        along = unit(chains[2][0] - wrist)
        across = across if across.cross(along).dot(palm) > 0.0 else across * -1.0
        out.append((name, parent, at, across, along))
        parent = name
    root, tip = chains[0][0], chains[0][3]
    way = unit(tip - root)
    palm_middle = sum((c[0] for c in chains[2:4]), unreal.Vector()) * 0.5 + into_the_palm(unit(chains[2][0] - wrist), wrist) * 3.0
    goal = unit(palm_middle - root)
    out.append(("Thumb", "Hand", chains[0][1], unit(way.cross(goal)), way))
    return out


def whose(p, wrist, chains, size):
    """Which finger a point is on, how far along it, and how far from its middle."""
    best, finger, along = 1e9, 0, -1.0
    for i, chain in enumerate(chains):
        points = [wrist if i else wrist + (chain[0] - wrist) * 0.4, *chain]
        for k in range(4):
            a, ab = points[k], points[k + 1] - points[k]
            t = min(max((p - a).dot(ab) / max(ab.dot(ab), 1e-6), 0.0), 1.0 if k < 3 else 1.4)
            d = (p - a - ab * t).length()
            if d < best:
                best, finger, along = d, i, k - 1 + t
    return finger, along, best / size


def share(finger, along):
    """How much of the hand's hold on a point goes to each of its bones."""
    past = [smooth(k - SPREADS, k + SPREADS, along) for k in range(3)]
    if finger == 0:
        return {"Hand": 1.0 - past[1], "Thumb": past[1]}
    return {"Hand": 1.0 - past[0], "Fist": past[0] - past[1], "Grip": past[1] - past[2], "Tip": past[2]}


def add_bones(mesh, hands):
    skeleton = unreal.SkeletonModifier()
    skeleton.set_skeletal_mesh(mesh)
    have = [str(b) for b in skeleton.get_all_bone_names()]
    for side, hand in hands.items():
        if "Fist" + side in have:
            continue
        placed = {"Hand": skeleton.get_bone_transform("Hand" + side, True)}
        off = (placed["Hand"].translation - vec(hand["wrist"])).length()
        assert off < 0.5, "%s: the wrist is %.1f cm from where it was sculpted" % (mesh.get_name(), off)
        for name, parent, at, across, along in joints(hand):
            placed[name] = unreal.Transform(at, maths.make_rot_from_xy(across, along), unreal.Vector(1.0, 1.0, 1.0))
            local = maths.make_relative_transform(placed[name], placed[parent])
            assert skeleton.add_bone(name + side, parent + side, local), name + side
    return skeleton.commit_skeleton_to_skeletal_mesh()


def share_out(mesh, hands):
    dynamic = unreal.DynamicMesh()
    unreal.GeometryScript_AssetUtils.copy_mesh_from_skeletal_mesh(
        mesh, dynamic, unreal.GeometryScriptCopyMeshFromAssetOptions(), unreal.GeometryScriptMeshReadLOD())
    weights = unreal.SkinWeightModifier()
    weights.set_skeletal_mesh(mesh)
    count = weights.get_num_vertices()
    assert count == queries.get_vertex_count(dynamic), "the two ways of reading this mesh count its points differently"
    made = {s: (vec(h["wrist"]), [[vec(p) for p in c] for c in h["chains"]], 100.0 * h["size"]) for s, h in hands.items()}
    moved = 0
    for v in range(count):
        old = {str(b): w for b, w in weights.get_vertex_weights(v).items()}
        for side, (wrist, chains, size) in made.items():
            ours = [b for b in old if b[-1] == side and b[:-1] in ("Hand", "Fist", "Grip", "Tip", "Thumb")]
            holds = sum(old[b] for b in ours)
            if holds <= 0.0:
                continue
            at = queries.get_vertex_position(dynamic, v)
            at = at[0] if isinstance(at, tuple) else at
            finger, along, far = whose(at, wrist, chains, size)
            if far > FAR:
                continue
            new = {b: w for b, w in old.items() if b not in ours}
            new.update({b + side: w * holds for b, w in share(finger, along).items() if w * holds > 0.002})
            weights.set_vertex_weights(v, new, True)
            moved += any(b[:-1] != "Hand" for b in new if b[-1] == side and b[:-1] in ("Fist", "Grip", "Tip", "Thumb"))
    weights.commit_weights_to_skeletal_mesh()
    return moved


def main():
    with open(os.environ["SV_KNUCKLES"], encoding="utf8") as f:
        figures = json.load(f)
    for who, hands in figures.items():
        hands = {s: h for s, h in hands.items() if h["curl"] < SHUT}
        if not hands or who not in os.environ.get("SV_ONLY", who).split(","):
            continue
        home = "/Game/Cast/%s/%s/SkeletalMeshes/" % (who, who)
        mesh = unreal.load_asset(home + who.capitalize())
        add_bones(mesh, hands)
        moved = share_out(mesh, hands)
        unreal.EditorAssetLibrary.save_asset(home + who.capitalize(), False)
        unreal.EditorAssetLibrary.save_asset(home + "Root_Skeleton", False)
        unreal.log("SVDONE %s: hands %s, %d points on fingers" % (who, " ".join(hands), moved))


main()
