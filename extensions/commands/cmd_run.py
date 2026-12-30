"""Overrides the built-in `conan run`, adding subcommands to it."""
from __future__ import annotations

import json
import os
import re
import shlex
import subprocess
from pathlib import Path
from typing import Any, Callable

from conan.api.conan_api import ConanAPI
from conan.api.output import ConanOutput
from conan.cli.command import ConanArgumentParser, ConanCommand, conan_subcommand
from conan.cli.commands.run import run as builtin_run
from conan.errors import ConanException


class RunCommand(ConanCommand):
    """Handles registered subcommands; everything else goes to the built-in."""

    def run(self, conan_api: ConanAPI, *args: list[str]) -> None:
        argv = args[0]
        if argv and argv[0] in self._subcommands:
            super().run(conan_api, *args)
            return
        if argv and argv[0] in ("-h", "--help"):
            ConanOutput().info("Extra subcommands: " + ", ".join(self._subcommands))
        builtin_run.run(conan_api, *args)


def run_command(group: str | None = None) -> Callable[[Callable[..., Any]], RunCommand]:
    return lambda f: RunCommand(f, group=group)


@run_command(group="Consumer")
def run(conan_api: ConanAPI, parser: ConanArgumentParser, *args: list[str]) -> None:
    """
    Run a command, or a CMake target, in the Conan environment.
    """


@conan_subcommand()
def run_target(conan_api: ConanAPI, parser: ConanArgumentParser,
               subparser: ConanArgumentParser, *args: list[str]) -> None:
    """
    Run a CMake executable target by name.
    """
    subparser.add_argument("target", help="CMake target name")
    subparser.add_argument("-B", "--build-dir", default="build", help="CMake build directory")
    subparser.add_argument("--config", help="Configuration, for multi-config generators")
    subparser.add_argument("--path", default=".", help="Folder containing the conanfile")

    # Everything after "--" belongs to the program being run
    argv = list(args[0])
    program_args: list[str] = []
    if "--" in argv:
        i = argv.index("--")
        argv, program_args = argv[:i], argv[i + 1:]
    opts = parser.parse_args(argv)

    build_dir = Path(opts.build_dir).resolve()
    configurations = _load_configurations(build_dir)
    configuration = _select_configuration(configurations, opts.config)
    exe = _find_executable(build_dir, configuration, opts.target)

    full_argv = [str(exe), *program_args]
    command = subprocess.list2cmdline(full_argv) if os.name == "nt" else shlex.join(full_argv)
    builtin_run.run(conan_api, [opts.path, command, "--context=host"])


# --- Part 1: CMake file API -------------------------------------------------

def _api_dir(build_dir: Path) -> Path:
    return build_dir / ".cmake" / "api" / "v1"


def _read_reply(build_dir: Path, filename: str) -> dict[str, Any]:
    """Read one of the JSON files that CMake wrote."""
    return json.loads((_api_dir(build_dir) / "reply" / filename).read_text(encoding="utf-8"))


def _load_configurations(build_dir: Path) -> list[dict[str, Any]]:
    """Return CMake's build configurations, asking CMake for them if needed."""
    if not (build_dir / "CMakeCache.txt").is_file():
        raise ConanException(f"'{build_dir}' is not a configured CMake build directory")

    model = _read_codemodel(build_dir)
    if model is None:  # nobody has asked CMake for this data yet
        _request_codemodel(build_dir)
        model = _read_codemodel(build_dir)
    if model is None:
        raise ConanException("CMake did not produce a codemodel reply (needs CMake 3.14+)")
    return model["configurations"]


def _read_codemodel(build_dir: Path) -> dict[str, Any] | None:
    """Return CMake's codemodel, or None if CMake hasn't written one."""
    indexes = sorted((_api_dir(build_dir) / "reply").glob("index-*.json"))
    if not indexes:
        return None
    # CMake's docs: the index whose name sorts last is the current one
    entry = _read_reply(build_dir, indexes[-1].name)["reply"].get("codemodel-v2", {})
    return _read_reply(build_dir, entry["jsonFile"]) if "jsonFile" in entry else None


def _request_codemodel(build_dir: Path) -> None:
    """Ask CMake for the codemodel, then reconfigure so that it writes one."""
    query_dir = _api_dir(build_dir) / "query"
    query_dir.mkdir(parents=True, exist_ok=True)
    (query_dir / "codemodel-v2").touch()

    # Use the same cmake that configured this build directory
    cache = (build_dir / "CMakeCache.txt").read_text(encoding="utf-8", errors="replace")
    match = re.search(r"^CMAKE_COMMAND:\w+=(.+)$", cache, re.MULTILINE)
    cmake = match.group(1) if match else "cmake"
    result = subprocess.run([cmake, str(build_dir)], capture_output=True, text=True)
    if result.returncode != 0:
        raise ConanException(f"CMake failed to reconfigure '{build_dir}':\n{result.stderr}")


# --- Part 2: configurations -------------------------------------------------

def _select_configuration(configurations: list[dict[str, Any]],
                          name: str | None) -> dict[str, Any]:
    """Return the named configuration, or the only one if no name is given."""
    if name is None and len(configurations) == 1:
        return configurations[0]
    by_name = {c["name"]: c for c in configurations}
    if name not in by_name:
        raise ConanException(f"Pass --config with one of: {', '.join(by_name)}")
    return by_name[name]


# --- Part 3: targets --------------------------------------------------------

def _find_executable(build_dir: Path, configuration: dict[str, Any], name: str) -> Path:
    """Return the path of the named executable target."""
    # Each target's details are in a separate file
    targets = [_read_reply(build_dir, t["jsonFile"]) for t in configuration["targets"]]
    exes = {t["name"]: t for t in targets if t["type"] == "EXECUTABLE"}
    if name not in exes:
        raise ConanException(f"No executable target '{name}'. Available: {', '.join(exes)}")
    exe = build_dir / exes[name]["artifacts"][0]["path"]
    if not exe.is_file():
        raise ConanException(f"'{exe}' does not exist; build target '{name}' first")
    return exe