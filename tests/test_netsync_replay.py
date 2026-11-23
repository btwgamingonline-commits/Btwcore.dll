"""Replay actual BTW position code. Baseline may be the unmodified 190 ZIP or tree."""
import argparse
import csv
import json
import math
import os
from pathlib import Path
import shlex
import statistics
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]


def compile_replay(root, output, baseline=False, sanitize=False):
    source = root / "source/netsync"
    implementation = (source / "BTWNetSync.c").read_text()
    declarations = implementation[implementation.index("typedef struct {\n    float pos[3]"):
                                  implementation.index("static unsigned char *gHost")]
    settings = implementation[implementation.index("static int cfgCatchupMs"):
                              implementation.index("static int cfgVerbose")]
    helpers = implementation[implementation.index("static float f_abs"):
                             implementation.index("typedef struct { uint32_t h[8]")]
    movement = implementation[implementation.index("static void clear_state"):
                              implementation.index('#include "remote_movement53.h"')]
    unit = output.with_suffix(".c")
    unit.write_text("""
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
typedef unsigned long long ULONGLONG;
typedef unsigned int DWORD;
typedef void (*DedicatedMoveFn)(void *, float);
#define MAX_TRACKED 128u
#define AVG_WINDOW_MAX 8u
#define POSITION_OFF 0x027cu
#define DIRECTION_OFF 0x0294u
#define REFERENCE_OFF 0x17c0u
#define STATUS_ACTIVE 8u
#define STATUS_PREDICTING 16u
#define STATUS_FAILSAFE 0x80000000u
""" + declarations + """
static PlayerSmoothState gStates[MAX_TRACKED];
static BTWNetSyncStats gStats;
static unsigned gStatus;
#ifndef BASELINE_NETSYNC
static unsigned gRemoteRenderIndex[256];
static unsigned gGameplayThread, gInstalled, gEnabled;
static DedicatedMoveFn gUpdateOriginal;
static NetSyncRenderMoveFn gRenderMoveOriginal;
static NetSyncRenderRotateFn gRenderRotateOriginal;
#endif
""" + settings + helpers + movement + '\n#include "test_netsync_replay.c"\n')
    flags = ["-std=c11", "-O2", "-Wall", "-Wextra", "-Wno-unused-variable", "-Wno-unused-function"]
    if baseline:
        flags += ["-DBASELINE_NETSYNC"]
    if sanitize:
        flags += ["-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-fno-omit-frame-pointer",
                  "-fno-pie", "-no-pie"]
    subprocess.run([*shlex.split(os.environ.get("CC", "cc")), *flags, "-I", str(source),
                    "-I", str(ROOT / "tests"), str(unit), "-lm", "-o", str(output)], check=True)


def percentile(values, q):
    return sorted(values)[math.ceil(q * len(values)) - 1]


def metrics(executable, seed=17219):
    replay = subprocess.check_output([executable, str(seed)], text=True)
    groups = {}
    for name, t, x, y, cursor, predicted in csv.reader(replay.splitlines()):
        groups.setdefault(name, []).append((int(t), float(x), float(y), float(cursor), int(predicted)))
    result = {}
    for name, rows in groups.items():
        lags, speed_errors, backwards = [], [], []
        for (previous, previous_x, *unused), (t, x, y, cursor, predicted) in zip(rows, rows[1:]):
            if 2200 <= t < 3900:
                expected = 229.5 + 500. * (t - 1600) / 1000.
                lags.append((expected - x) * 2.)
                speed = (x - previous_x) * 1000. / (t - previous)
                speed_errors.append(abs(speed - 500.))
                backwards.append(max(0., previous_x - x))
        stop_error = max(math.hypot(x - 1159.5, y - 256.) for t, x, y, *_ in rows if 7600 <= t < 7900)
        result[name] = {
            "median_positional_lag_ms": round(statistics.median(lags), 2),
            "p95_positional_lag_ms": round(percentile(lags, .95), 2),
            "p95_speed_error_units_per_second": round(percentile(speed_errors, .95), 2),
            "max_backwards_step_during_forward_run": round(max(backwards), 5),
            "rest_error_units": round(stop_error, 6),
            "speculative_steps": rows[-1][-1],
        }
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", type=Path)
    parser.add_argument("--sanitize", action="store_true")
    parser.add_argument("--bench", action="store_true")
    parser.add_argument("--seeds", type=int, default=1)
    args = parser.parse_args()
    if args.seeds < 1:
        parser.error("--seeds must be positive")
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        versions = {"updated": ROOT}
        if args.baseline:
            baseline = args.baseline.resolve()
            if baseline.is_file():
                target = tmp / "baseline-source"
                tests = ("BTWNetSync.c", "netsync_timeline.h")
                with zipfile.ZipFile(baseline) as archive:
                    for name in tests:
                        member = f"source/netsync/{name}"
                        destination = target / member
                        destination.parent.mkdir(parents=True, exist_ok=True)
                        destination.write_bytes(archive.read(member))
                baseline = target
            versions["baseline"] = baseline
        output = {}
        for name, tree in versions.items():
            executable = tmp / name
            compile_replay(tree, executable, name == "baseline", args.sanitize)
            output[name] = {"replay": metrics(executable)}
            if args.seeds > 1:
                trials = [metrics(executable, 17219 + 2287 * i) for i in range(args.seeds)]
                output[name]["sweep"] = {
                    case: {metric: round(statistics.median(trial[case][metric] for trial in trials), 2)
                           for metric in results}
                    for case, results in trials[0].items()
                }
                if name == "updated":
                    for trial in trials:
                        for case, results in trial.items():
                            assert results["max_backwards_step_during_forward_run"] < 6., (case, results)
            if args.bench:
                runs = [subprocess.check_output([executable, "bench"], text=True).strip().split(",")
                        for _ in range(5)]
                output[name]["bytes_per_player_state"] = int(runs[0][0])
                output[name]["median_ns_per_player_update"] = statistics.median(float(row[1]) for row in runs)
        for name, result in output["updated"]["replay"].items():
            assert result["rest_error_units"] < .051, (name, result)
            assert result["max_backwards_step_during_forward_run"] < 6., (name, result)
        print(json.dumps(output, indent=2))


if __name__ == "__main__":
    main()
