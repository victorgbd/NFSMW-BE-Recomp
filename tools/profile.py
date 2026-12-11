"""Names the stacks of uwp/profiler_uwp.cpp's profile.txt from the linker map.

    python tools/profile.py <profile.txt> [out/build/xbox-uwp/mostwanted.map] [--top N] [--under NAME]

Per thread: the functions the samples were in (self) and the functions on the stack (inclusive, once a sample);
another module's frames are that module's name. Names are demangled by llvm-cxxfilt when it is found. --under: the
time of the functions whose mangled name holds NAME, split by what they called (or "self").
"""
import bisect
import glob
import os
import subprocess
import sys
from collections import Counter, defaultdict

IMAGE_BASE = 0x140000000


def load_map(path):
    syms = []
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            parts = line.split()
            # " 0001:00024ca0       ?Name 0000000140025ca0     obj"
            if len(parts) >= 3 and parts[0].startswith("0001:") and len(parts[2]) == 16:
                try:
                    va = int(parts[2], 16)
                except ValueError:
                    continue
                if va >= IMAGE_BASE:
                    syms.append((va - IMAGE_BASE, parts[1]))
    syms.sort()
    return [s[0] for s in syms], [s[1] for s in syms]


def demangler():
    found = glob.glob(r"C:\Program Files*\Microsoft Visual Studio\*\*\VC\Tools\Llvm\x64\bin\llvm-cxxfilt.exe")
    return found[0] if found else None


def demangle(names):
    tool = demangler()
    if not tool or not names:
        return {n: n for n in names}
    out = subprocess.run([tool], input="\n".join(names), capture_output=True, text=True).stdout.splitlines()
    return {n: (o if o else n) for n, o in zip(names, out)}


def short(name, width=110):
    # drop argument lists and anonymous namespaces, keep it on a line
    name = name.replace("(anonymous namespace)::", "").replace("`anonymous namespace'::", "")
    return name if len(name) <= width else name[: width - 3] + "..."


def main():
    argv = sys.argv[1:]
    top, under = 30, None
    if "--top" in argv:
        i = argv.index("--top")
        top = int(argv[i + 1])
        del argv[i : i + 2]
    if "--under" in argv:
        i = argv.index("--under")
        under = argv[i + 1]
        del argv[i : i + 2]
    args = argv
    prof = args[0]
    mp = args[1] if len(args) > 1 else os.path.join("out", "build", "xbox-uwp", "mostwanted.map")
    addrs, names = load_map(mp)
    threads, modules, stacks = {}, {}, []
    seconds = 0.0
    with open(prof, encoding="utf-8", errors="replace") as f:
        for line in f:
            p = line.split()
            if not p:
                continue
            if p[0] == "seconds":
                seconds = float(p[1])
            elif p[0] == "thread":
                threads[int(p[1])] = " ".join(p[2:])
            elif p[0] == "module":
                modules[int(p[1])] = p[2]
            elif p[0] == "stack":
                count, thread = int(p[1]), int(p[2])
                frames = []
                for fr in p[3:]:
                    m, off = fr.split(":")
                    frames.append((int(m), int(off, 16)))
                stacks.append((count, thread, frames))
    exe = next((i for i, n in modules.items() if n.lower() == "mostwanted.exe"), None)

    def name_of(frame):
        m, off = frame
        if m == exe:
            i = bisect.bisect_right(addrs, off) - 1
            return names[i] if i >= 0 else "exe+%X" % off
        return "[%s]" % modules.get(m, "?")

    self_c = defaultdict(Counter)
    incl_c = defaultdict(Counter)
    under_c = defaultdict(Counter)
    total = Counter()
    for count, thread, frames in stacks:
        total[thread] += count
        if not frames:
            continue
        if under:
            # the outermost frame matching, and the frame it called
            for i in range(len(frames) - 1, -1, -1):
                if under in name_of(frames[i]):
                    under_c[thread][name_of(frames[i - 1]) if i > 0 else "self"] += count
                    break
        self_c[thread][name_of(frames[0])] += count
        seen = set()
        for fr in frames:
            n = name_of(fr)
            if n not in seen:
                seen.add(n)
                incl_c[thread][n] += count
    allnames = set()
    for t in threads:
        allnames.update(n for n, _ in under_c[t].most_common(top) if n != "self")
        allnames.update(n for n, _ in self_c[t].most_common(top))
        allnames.update(n for n, _ in incl_c[t].most_common(top))
    dm = demangle(sorted(n for n in allnames if not n.startswith("[")))
    print("profile over %.1f s" % seconds)
    for t, tname in sorted(threads.items()):
        n = total[t]
        if not n:
            continue
        print("\n=== %s: %d samples" % (tname, n))
        print("-- self")
        for name, c in self_c[t].most_common(top):
            print("%5.1f%%  %s" % (100.0 * c / n, short(dm.get(name, name))))
        print("-- inclusive")
        for name, c in incl_c[t].most_common(top):
            print("%5.1f%%  %s" % (100.0 * c / n, short(dm.get(name, name))))
        if under and under_c[t]:
            print("-- under %s, by callee" % under)
            for name, c in under_c[t].most_common(top):
                print("%5.1f%%  %s" % (100.0 * c / n, short(dm.get(name, name))))


if __name__ == "__main__":
    main()
