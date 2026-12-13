#!/usr/bin/env python3
"""Synchronous fsync-backed hardware step tracer for fermi_drv (zero GPU I/O)."""
import datetime
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LOG_DIR = os.path.join(ROOT, "logs")
LOG_PATH = os.path.join(LOG_DIR, "hw_trace.log")


def _fsync_dir(path: str) -> None:
    fd = os.open(path, os.O_RDONLY)
    try:
        os.fsync(fd)
    finally:
        os.close(fd)


def trace_step(tag: str, message: str, log_path: str = LOG_PATH) -> str:
    """Append a timestamped record and physically fsync it to SSD before returning."""
    log_dir = os.path.dirname(log_path)
    os.makedirs(log_dir, exist_ok=True)
    ts = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S.%f")[:-3]
    line = f"[{ts}] [pid={os.getpid()}] [{tag}] {message}\n"
    is_new = not os.path.exists(log_path)
    fd = os.open(log_path, os.O_WRONLY | os.O_CREAT | os.O_APPEND, 0o644)
    try:
        os.write(fd, line.encode("utf-8"))
        os.fsync(fd)
    finally:
        os.close(fd)
    if is_new:
        _fsync_dir(log_dir)
    return line


def traced_run(label: str, cmd: list[str], log_path: str = LOG_PATH) -> int:
    """fsync BEGIN -> execute cmd -> fsync END rc."""
    trace_step("BEGIN", f"{label} :: {' '.join(cmd)}", log_path=log_path)
    r = subprocess.run(cmd)
    trace_step("END", f"{label} :: rc={r.returncode}", log_path=log_path)
    return r.returncode


def main(argv: list[str]) -> int:
    if len(argv) < 2:
        print("Usage: hw_trace.py {mark <msg> | run <label> -- <cmd...> | tail [N]}", file=sys.stderr)
        return 2
    sub = argv[1]
    if sub == "mark" and len(argv) >= 3:
        sys.stdout.write(trace_step("MARK", " ".join(argv[2:])))
        return 0
    if sub == "run" and "--" in argv:
        sep = argv.index("--")
        label = " ".join(argv[2:sep]).strip() or "step"
        cmd = argv[sep + 1 :]
        if not cmd:
            return 2
        return traced_run(label, cmd)
    if sub == "tail":
        n = int(argv[2]) if len(argv) >= 3 else 30
        if not os.path.isfile(LOG_PATH):
            print(f"(no log yet at {LOG_PATH})")
            return 0
        lines = open(LOG_PATH, encoding="utf-8").read().splitlines()
        for ln in lines[-n:]:
            print(ln)
        return 0
    print(f"Unknown arguments: {argv[1:]}", file=sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
