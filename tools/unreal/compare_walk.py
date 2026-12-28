"""How far apart two pawns were after the same steps. See .ci/compare_unreal_walk.sh."""
import math
import sys

# Out of a corner, where it touches two walls at once, Godot's body starts one step later than ours.
# The next turn makes that lead a distance that stays, and a step at a sprint is 0.103 m.
ALLOWED = 0.105


def read(path):
    with open(path, encoding="utf-8") as lines:
        return [[float(word) for word in line.split()] for line in lines]


def main():
    here, there = read(sys.argv[1]), read(sys.argv[2])
    if len(here) != len(there) or not here:
        raise SystemExit("walk: %d steps in Godot, %d in Unreal" % (len(here), len(there)))
    far = [math.dist(a[:3], b[:3]) for a, b in zip(here, there)]
    way = sum(min(math.dist(a[:3], b[:3]), 1.0) for a, b in zip(here, here[1:]))
    states = sum(a[3:] != b[3:] for a, b in zip(here, there))
    worst = max(far)
    print("walk: %d steps, %.0f m, at most %.1f mm apart, %d steps in another state" % (len(far), way, worst * 1000, states))
    if worst > ALLOWED or states:
        first = next(i for i, f in enumerate(far) if f > ALLOWED or here[i][3:] != there[i][3:])
        raise SystemExit("walk: FAILED, first at step %d: %s there, %s here" % (first, here[first], there[first]))


main()
