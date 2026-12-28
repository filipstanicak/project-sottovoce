"""How far apart two pawns were after the same steps. See .ci/compare_unreal_walk.sh."""
import collections
import math
import sys

STEPS = 180  # tools/walk_export.gd's, for one walk.
# Out of a corner, where it touches two walls at once, Godot's body starts one step later than
# ours. That stays a constant distance, and a step at a sprint is 0.103 m. Nothing else is allowed:
# measured, the rest of a walk agrees to a millimetre or two.
ALLOWED = 0.105
# A landing on the very rim of a box, or a way that ends inside one, is pushed out by each engine
# in its own direction, and from there on the two walk elsewhere. Measured: 2 of 104, both of these.
ANOTHER_WAY = 2
NAMES = {1: "idle", 2: "blend-walk", 3: "stroll", 4: "run", 5: "sprint", 6: "climb", 7: "vault", 8: "drop"}


def read(path):
    with open(path, encoding="utf-8") as lines:
        return [[float(word) for word in line.split()] for line in lines]


def fault(here, there):
    """The first step this walk went another way, or None. A landing may fall a step apart."""
    for i, (a, b) in enumerate(zip(here, there)):
        beside = [there[j][3:] for j in (i - 1, i, i + 1) if 0 <= j < len(there)]
        if math.dist(a[:3], b[:3]) > ALLOWED or a[3:] not in beside:
            return i
    return None


def main():
    here, there = read(sys.argv[1]), read(sys.argv[2])
    if len(here) != len(there) or not here or len(here) % STEPS:
        raise SystemExit("walk: %d steps in Godot, %d in Unreal" % (len(here), len(there)))
    entered, wrong, worst = collections.Counter(), 0, []
    for start in range(0, len(here), STEPS):
        a, b = here[start:start + STEPS], there[start:start + STEPS]
        worst.append(max(math.dist(p[:3], q[:3]) for p, q in zip(a, b)))
        entered.update(NAMES.get(int(q[3]), "?") for p, q in zip(a, a[1:]) if p[3] != q[3])
        at = fault(a, b)
        if at is not None:
            wrong += 1
            print("walk %d, step %d: %s there, %s here" % (start // STEPS, at, a[at], b[at]))
    exact = sum(w < 0.005 for w in worst)
    print("walk: %d walks, %d within 5 mm, at most %.0f mm apart" % (len(worst), exact, max(worst) * 1000))
    print("walk: entered " + ", ".join("%s %d" % pair for pair in entered.most_common()))
    missing = {"climb", "vault", "drop"} - set(entered)
    if wrong > ANOTHER_WAY or missing:
        raise SystemExit("walk: FAILED, %d walks went another way, never met: %s" % (wrong, sorted(missing)))


main()
