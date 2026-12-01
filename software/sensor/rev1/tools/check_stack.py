"""ANA-004 static worst-case stack estimate from SDCC assembly; not a measured high-water mark."""

import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import uuid

ROOT = Path(__file__).resolve().parents[1]
LIBRARY = Path("/usr/share/sdcc/lib/src/stm8")
LIBRARY_C = Path("/usr/share/sdcc/lib/src")
STACK_BYTES = 256
INTERRUPT_FRAME = 9
CALL_FRAME = 2
NUMBER = re.compile(r"#(0x[0-9a-fA-F]+|\d+)")
LABEL = re.compile(r"^(_\w+):$")
CODE_AREAS = {"CODE", "HOME", "GSINIT", "GSFINAL"}
RETURN_THROUGH_REGISTER = re.compile(r"jp\s+\([xy]\)")
# SDCC does not emit these C leaf routines from source here; the bound is an assumption.
ASSUMED_LEAF = {"_memset": 8, "_memcmp": 8}


def number(text):
    return int(NUMBER.search(text).group(1), 0)


def parse(path, functions):
    area = None
    name = None
    for raw in path.read_text(errors="replace").splitlines():
        line = raw.split(";", 1)[0].strip()
        if not line:
            continue
        if line.startswith(".area"):
            area = line.split()[1]
            name = None
        elif line.startswith("."):
            continue
        elif LABEL.match(line):
            name = LABEL.match(line).group(1) if area in CODE_AREAS else None
            if name and name not in functions:
                functions[name] = {"file": path.name, "lines": []}
            elif name:
                name = None
        elif name:
            functions[name]["lines"].append(line)


def cleanup_bytes(function):
    lines = function["lines"]
    frame = sum(number(line) for line in lines if re.match(r"sub\s+sp,", line))
    cleanup = 0
    for index, line in enumerate(lines[:-2]):
        if (re.match(r"ldw\s+[xy],\s*\(", line) and re.match(r"addw\s+sp,", lines[index + 1])
                and RETURN_THROUGH_REGISTER.match(lines[index + 2])):
            cleanup = max(cleanup, number(lines[index + 1]) - frame - CALL_FRAME)
    return max(cleanup, 0)


def profile_function(function, cleanups, known):
    depth = peak = 0
    calls = []
    unresolved = []
    for line in function["lines"]:
        op = line.split(None, 1)[0]
        if op == "sub" and line.startswith("sub") and re.match(r"sub\s+sp,", line):
            depth += number(line)
        elif op == "addw" and re.match(r"addw\s+sp,", line):
            depth -= number(line)
        elif op == "push":
            depth += 1
        elif op == "pushw":
            depth += 2
        elif op == "pop":
            depth -= 1
        elif op == "popw":
            depth -= 2
        elif op == "ldw" and re.match(r"ldw\s+sp,", line):
            unresolved.append("stack pointer load")
        elif op in ("call", "callr", "jp", "jpf") and not RETURN_THROUGH_REGISTER.match(line):
            target = line.split(None, 1)[1].strip()
            if target.startswith("("):
                unresolved.append("indirect call: " + line)
            elif target.startswith("_"):
                if op in ("call", "callr"):
                    calls.append((target, depth, True))
                    depth -= cleanups.get(target, 0)
                else:
                    calls.append((target, depth, False))
        peak = max(peak, depth)
    return peak, calls, unresolved


def stack_of(name, functions, cleanups, memo, trail, missing):
    if name in memo:
        return memo[name]
    if name in trail:
        raise ValueError("Recursion: " + " -> ".join(trail + [name]))
    if name not in functions:
        if name in ASSUMED_LEAF:
            memo[name] = (ASSUMED_LEAF[name], [name + " (assumed leaf)"])
        else:
            missing.add(name)
            memo[name] = (0, [name + " (unresolved)"])
        return memo[name]
    peak, calls, unresolved = profile_function(functions[name], cleanups, functions)
    if unresolved:
        raise ValueError(name + ": " + "; ".join(unresolved))
    best, path = peak, [name]
    for target, depth, returns in calls:
        below, chain = stack_of(target, functions, cleanups, memo, trail + [name], missing)
        total = depth + (CALL_FRAME if returns else 0) + below
        if total > best:
            best, path = total, [name] + chain
    memo[name] = (best, path)
    return memo[name]


def recompile_library(name, functions):
    stem = name.lstrip("_")
    for candidate in (LIBRARY_C / (stem + ".c"), LIBRARY_C / ("_" + stem + ".c")):
        if not candidate.is_file():
            continue
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory) / (candidate.stem + ".asm")
            done = subprocess.run(["sdcc", "-mstm8", "-S", "-o", str(output), str(candidate)],
                                  capture_output=True, text=True, timeout=60)
            if done.returncode == 0 and output.is_file():
                parse(output, functions)
                return True
    return False


def analyse_build(build):
    functions = {}
    for path in sorted(build.glob("CMakeFiles/**/*.asm")):
        if "probe" not in str(path) and "CompilerId" not in path.name:
            parse(path, functions)
    if LIBRARY.is_dir():
        for path in sorted(LIBRARY.glob("*.s")):
            parse(path, functions)
    isrs = sorted(name for name in functions if re.fullmatch(r"_\w+_isr", name))
    tried = set()
    while True:
        cleanups = {name: cleanup_bytes(function) for name, function in functions.items()}
        memo, missing = {}, set()
        foreground, foreground_path = stack_of("_main", functions, cleanups, memo, [], missing)
        interrupts = {}
        for name in isrs:
            depth, path = stack_of(name, functions, cleanups, memo, [], missing)
            interrupts[name] = {"bytes": depth + INTERRUPT_FRAME, "path": path}
        pending = missing - tried
        tried |= pending
        if not any(recompile_library(name, functions) for name in sorted(pending)):
            break
    worst = max((item["bytes"] for item in interrupts.values()), default=0)
    return {
        "foreground_bytes": foreground, "foreground_path": foreground_path,
        "interrupts": interrupts, "worst_interrupt_bytes": worst,
        "worst_case_bytes": foreground + worst, "reservation_bytes": STACK_BYTES,
        "margin_bytes": STACK_BYTES - foreground - worst,
        "unresolved_routines": sorted(missing),
        "assumed_leaf_routines": ASSUMED_LEAF,
        "recompiled_library_routines": sorted(name for name in tried if name in functions),
    }


def self_test():
    sources = {
        "_leaf": [".area CODE", "_leaf:", "sub sp, #4", "addw sp, #4", "ret"],
        "_user": [".area CODE", "_user:", "push a", "call _leaf", "pop a", "ret"],
        "_callee": [".area CODE", "_callee:", "sub sp, #2", "ldw x, (3, sp)", "addw sp, #8", "jp (x)"],
        "_caller": [".area CODE", "_caller:", "pushw x", "pushw x", "call _callee", "ret"],
        "_loop": [".area CODE", "_loop:", "call _loop", "ret"],
    }
    functions = {}
    with tempfile.TemporaryDirectory() as directory:
        for name, lines in sources.items():
            path = Path(directory) / (name + ".asm")
            path.write_text("\n".join(lines) + "\n")
            parse(path, functions)
    cleanups = {name: cleanup_bytes(function) for name, function in functions.items()}
    expected = {"_leaf": 4, "_user": 7, "_caller": 8}
    for name, value in expected.items():
        got = stack_of(name, functions, cleanups, {}, [], set())[0]
        if got != value or cleanups["_callee"] != 4:
            raise ValueError(f"Stack self-test {name}: expected {value}, got {got}")
    try:
        stack_of("_loop", functions, cleanups, {}, [], set())
    except ValueError:
        return
    raise ValueError("Stack self-test did not detect recursion")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--release", type=Path, default=ROOT / "build/firmware")
    parser.add_argument("--debug", type=Path, default=ROOT / "build/firmware-debug")
    parser.add_argument("--output", type=Path, default=ROOT / "build/evidence" /
                        ("ana-004-stack-" + datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ-") +
                         uuid.uuid4().hex[:8]))
    args = parser.parse_args()
    self_test()
    if args.self_test:
        print("PASS: stack arithmetic self-test")
        return 0
    summary = {
        "test_id": "ANA-004", "outcome": "FAIL",
        "scope": "static estimate from generated assembly, SDCC stm8 library assembly and "
                 "library C routines recompiled with -mstm8; not a measured high-water mark (task 6.6)",
        "assumptions": [
            "interrupts do not nest (no ITC software-priority changes in the sources)",
            "each interrupt costs 9 hardware-saved bytes plus its handler chain",
            "a call costs 2 bytes; push, pushw, sub sp and addw sp are simulated linearly per function",
            "library C routines are recompiled with default SDCC options, not the library build flags",
            "startup code before main is not analysed",
        ],
        "profiles": {},
    }
    try:
        for profile, build in (("Release", args.release), ("Debug", args.debug)):
            result = analyse_build(build.resolve())
            result["outcome"] = "PASS" if result["margin_bytes"] > 0 and not result["unresolved_routines"] else "REVIEW"
            summary["profiles"][profile] = result
        if all(item["outcome"] == "PASS" for item in summary["profiles"].values()):
            summary["outcome"] = "PASS-WITH-ASSUMPTIONS"
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
        summary["reason"] = str(error)
    args.output.mkdir(parents=True, exist_ok=False)
    (args.output / "summary.json").write_text(json.dumps(summary, indent=2) + "\n")
    keys = ("foreground_bytes", "worst_interrupt_bytes", "worst_case_bytes", "margin_bytes",
            "unresolved_routines", "recompiled_library_routines")
    brief = {profile: {key: item[key] for key in keys} for profile, item in summary["profiles"].items()}
    print(json.dumps({"outcome": summary["outcome"], "profiles": brief,
                      "reason": summary.get("reason")}, indent=2))
    print("Evidence: " + str(args.output / "summary.json"))
    return 0 if summary["outcome"].startswith("PASS") else 1


if __name__ == "__main__":
    sys.exit(main())
