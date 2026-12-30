from __future__ import annotations

# Builtin Imports
import json
import re
import os
import shlex
from subprocess import run, CompletedProcess
import subprocess
from argparse import Namespace
from pathlib import Path
from typing import Any, Callable

# Third Party Imports
from conan.api.conan_api import ConanAPI
from conan.api.output import ConanOutput
from conan.cli.args import add_profiles_args
from conan.cli.exit_codes import SUCCESS
from conan.cli.command import ConanArgumentParser, ConanCommand, conan_subcommand
from conan.cli.commands.run import run as builtin_run
from conan.errors import ConanException

class CMakeProject:
    """A configured CMake build directory, read through CMake's file API."""
    _build_dir: Path
    build_type: str | None

    def __init__(self, build_dir: Path, build_type: str | None = None) -> None:
        self.build_type = build_type
        # Single-config builds usually have a folder per build type (build/Release).
        # Multi-config builds keep every build type in one folder (build).
        candidates = [build_dir / build_type, build_dir] if build_type else [build_dir]
        for candidate in candidates:
            if (candidate / "CMakeCache.txt").is_file():
                self.build_dir = candidate
                return
        raise ConanException(
            "No configured CMake build directory found. Looked in: "
            + ", ".join(f"'{c}'" for c in candidates)
        )

    # --- Paths --------------------------------------------------------------

    @property
    def build_dir(self) -> Path: return self._build_dir

    @build_dir.setter
    def build_dir(self, build_dir: Path) -> None:
        build_dir = build_dir.resolve()
        if not (build_dir / "CMakeCache.txt").is_file():
            raise ConanException(
                f"'{build_dir}' is not a configured CMake build directory"
            )
        self._build_dir = build_dir

    @property
    def api_dir(self) -> Path: return self.build_dir / ".cmake" / "api" / "v1"

    @property
    def reply_dir(self) -> Path: return self.api_dir / "reply"

    @property
    def cmake_cache_file(self) -> Path:
        return self.build_dir / "CMakeCache.txt"

    # --- Running CMake ------------------------------------------------------

    @property
    def cmake_command(self) -> str:
        """The cmake that configured this build directory."""
        cache: str = self.cmake_cache_file.read_text(
            encoding="utf-8",
            errors="replace"
        )

        match: re.Match[str] | None = re.search(
            r"^CMAKE_COMMAND:\w+=(.+)$", cache, re.MULTILINE
        )
        return match.group(1) if match else "cmake"

    def configure(self) -> None:
        result: CompletedProcess[str] = subprocess.run(
            [self.cmake_command, str(self.build_dir)],
            capture_output=True,
            text=True
        )

        if result.returncode != SUCCESS:
            raise ConanException(
                f"CMake failed to configure '{self.build_dir}':\n"
                f"{result.stderr}"
            )

    # --- File API -----------------------------------------------------------

    def request_codemodel(self) -> None:
        """Ask CMake to write a codemodel the next time it configures."""
        query_dir: Path = self.api_dir / "query"
        query_dir.mkdir(parents=True, exist_ok=True)
        (query_dir / "codemodel-v2").touch()

    def read_codemodel(self) -> dict[str, Any] | None:
        """Return CMake's codemodel, or None if CMake hasn't written one."""
        indexes: list[Path] = sorted(self.reply_dir.glob("index-*.json"))
        if not indexes:
            return None
        # CMake's docs: the index whose name sorts last is the current one
        entry = self._read_reply(indexes[-1].name)["reply"].get("codemodel-v2", {})
        return self._read_reply(entry["jsonFile"]) if "jsonFile" in entry else None

    def load_codemodel(self) -> dict[str, Any]:
        """Return CMake's codemodel, asking CMake to write one if needed."""
        model = self.read_codemodel()
        if model is None:  # nobody has asked CMake for this data yet
            self.request_codemodel()
            self.configure()
            model = self.read_codemodel()
        if model is None:
            raise ConanException(
                "CMake did not produce a codemodel reply (needs CMake 3.14+)"
            )
        return model

    def _read_reply(self, filename: str) -> dict[str, Any]:
        """Read one of the JSON files that CMake wrote."""
        return json.loads((self.reply_dir / filename).read_text(encoding="utf-8"))

    # --- Configurations and targets -----------------------------------------

    def find_configuration(self) -> dict[str, Any]:
        """Return the configuration that matches build_type."""
        by_name = {c["name"]: c for c in self.load_codemodel()["configurations"]}
        if self.build_type in by_name:
            return by_name[self.build_type]
        # Accept a lone configuration if there is nothing to compare: either no
        # build_type was given, or CMAKE_BUILD_TYPE isn't set (its name is "")
        if len(by_name) == 1 and (self.build_type is None or "" in by_name):
            return next(iter(by_name.values()))
        raise ConanException(
            f"'{self.build_dir}' has no '{self.build_type}' configuration. "
            f"Available: {', '.join(by_name)}"
        )

    def find_executable(self, name: str) -> Path:
        """Return the path of the named executable target."""
        # Each target's details are in a separate file
        targets = [self._read_reply(t["jsonFile"])
                   for t in self.find_configuration()["targets"]]
        exes = {t["name"]: t for t in targets if t["type"] == "EXECUTABLE"}
        if name not in exes:
            raise ConanException(
                f"No executable target '{name}'. Available: {', '.join(exes)}"
            )
        exe: Path = self.build_dir / exes[name]["artifacts"][0]["path"]
        if not exe.is_file():
            raise ConanException(f"'{exe}' does not exist; build target '{name}' first")
        return exe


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
def run_target(
    conan_api: ConanAPI, parser: ConanArgumentParser,
    subparser: ConanArgumentParser, *args: list[str]
) -> None:
    """
    Run a CMake executable target by name.
    """
    subparser.add_argument("target", help="CMake target name")
    subparser.add_argument(
        "-B",
        "--build-dir",
        default="build",
        help="CMake build directory"
    )
    subparser.add_argument("--config", help="Shorthand for -s build_type=CONFIG")
    subparser.add_argument(
        "--path",
        default=".",
        help="Folder containing the conanfile"
    )
    add_profiles_args(subparser)

    # Everything after "--" belongs to the program being run
    argv = list(args[0])
    program_args: list[str] = []
    if "--" in argv:
        i = argv.index("--")
        argv, program_args = argv[:i], argv[i + 1:]
    opts = parser.parse_args(argv)
    if opts.config:
        opts.settings_host = [*(opts.settings_host or []), f"build_type={opts.config}"]

    profile_host, _ = conan_api.profiles.get_profiles_from_args(opts)
    project = CMakeProject(
        Path(opts.build_dir),
        profile_host.settings.get("build_type")
    )
    exe = project.find_executable(opts.target)

    full_argv = [str(exe), *program_args]
    command = subprocess.list2cmdline(full_argv) if os.name == "nt" else shlex.join(
        full_argv
    )
    builtin_run.run(
        conan_api,
        [opts.path, command, "--context=host", *_profile_argv(opts)]
    )


def _profile_argv(opts: Namespace) -> list[str]:
    """Rebuild the profile arguments, to pass them on to the built-in command."""
    return [f"--{name}:{context}={value}"
        for name in ("profile", "settings", "options", "conf")
        for context in ("host", "build")
        for value in getattr(opts, f"{name}_{context}") or []]
