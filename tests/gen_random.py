"""Random input generator (fuzz tests + demo datasets).

usage: python gen_random.py SEED OUT.txt [--students N] [--sections N] [--events N]
"""
import argparse
import random

LEVELS = ["Freshman", "Sophomore", "Junior", "Senior"]
SLOT_STARTS = [480, 570, 660, 750, 840, 930, 1020]  # minutes from midnight
SLOT_LENGTHS = [50, 75, 90]


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("seed", type=int)
    ap.add_argument("out")
    ap.add_argument("--courses", type=int, default=10)
    ap.add_argument("--sections", type=int, default=16)
    ap.add_argument("--students", type=int, default=40)
    ap.add_argument("--events", type=int, default=200)
    ap.add_argument("--timesteps", type=int, default=40)
    a = ap.parse_args()
    rng = random.Random(a.seed)

    courses = [f"C{100 + 10 * i}" for i in range(a.courses)]
    edges = set()
    for v in range(1, a.courses):  # DAG: prerequisites always point forward
        for u in rng.sample(range(v), k=min(v, rng.choice([0, 0, 1, 1, 2]))):
            edges.add((courses[u], courses[v]))

    sections = []
    for i in range(a.sections):
        cid = courses[i % a.courses] if i < a.courses else rng.choice(courses)
        start = rng.choice(SLOT_STARTS)
        sections.append((f"SEC{i + 1}", cid, rng.randint(1, 4), start, start + rng.choice(SLOT_LENGTHS)))

    students = []
    for i in range(a.students):
        done = rng.sample(courses[: a.courses // 2], k=rng.randint(0, a.courses // 2))
        students.append((f"S{101 + i}", rng.choice(LEVELS), round(rng.uniform(2.0, 4.0), 2), rng.choice([9, 12, 15, 18]), done))

    # Events are generated in time order and remember earlier requests, so drops and
    # swaps usually target real enrollments and seats keep changing hands.
    sids = [s[0] for s in students]
    secs = [s[0] for s in sections]
    course_of = {s[0]: s[1] for s in sections}
    prereqs = {c: {u for u, v in edges if v == c} for c in courses}
    done_of = {sid: set(done) for sid, _, _, _, done in students}
    requested = []
    events = []
    extra = 0
    for ts in sorted(rng.randint(1, a.timesteps) for _ in range(a.events)):
        r = rng.random()
        if r < 0.55:
            sid = rng.choice(sids)
            ok = [s for s in secs if prereqs.get(course_of[s], set()) <= done_of[sid]]
            sec = rng.choice(ok) if ok and rng.random() < 0.85 else rng.choice(secs)
            requested.append((sid, sec))
            events.append(f"E {ts} {sid} {sec}")
        elif r < 0.75:
            sid, sec = rng.choice(requested) if requested and rng.random() < 0.85 else (rng.choice(sids), rng.choice(secs))
            events.append(f"D {ts} {sid} {sec}")
        elif r < 0.88:
            sid, frm = rng.choice(requested) if requested else (rng.choice(sids), rng.choice(secs))
            same = [s for s in secs if course_of[s] == course_of[frm] and s != frm]
            to = rng.choice(same) if same and rng.random() < 0.6 else rng.choice(secs)
            requested.append((sid, to))
            events.append(f"S {ts} {sid} {frm} {to}")
        elif r < 0.96:
            if rng.random() < 0.6:
                sec = rng.choice(sections)
                events.append(f"O {ts} {sec[0]} {sec[1]} {sec[2] + rng.randint(0, 3)} {sec[3]} {sec[4]}")
            else:
                extra += 1
                start = rng.choice(SLOT_STARTS)
                new, cid = f"NEW{extra}", rng.choice(courses)
                secs.append(new)
                course_of[new] = cid
                events.append(f"O {ts} {new} {cid} {rng.randint(1, 3)} {start} {start + 75}")
        elif ts > a.timesteps // 2:
            events.append(f"X {ts} {rng.choice(secs)}")
        if rng.random() < 0.02:
            events.append(f"E {ts} GHOST {rng.choice(secs)}")

    lines = [f"{a.courses} {a.students}", str(len(edges))]
    lines += [f"{u} {v}" for u, v in sorted(edges)]
    lines.append(str(len(sections)))
    lines += [f"{s} {c} {cap} {st} {en}" for s, c, cap, st, en in sections]
    lines += [f"{sid} {lvl} {gpa} {mx} {len(done)} {' '.join(done)}".rstrip() for sid, lvl, gpa, mx, done in students]
    lines.append(str(len(events)))
    lines += events
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
