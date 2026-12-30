"""Overrides the built-in `conan run`, adding subcommands to it."""
import os
import shlex
import subprocess
import sys
from pathlib import Path

from conan.api.output import ConanOutput
from conan.cli.command import ConanCommand, conan_subcommand
from conan.cli.commands.run import run as builtin_run
from conan.errors import ConanException

VENDOR_DIR = Path(__file__).resolve().parent / "_vendor"


def _import_cmake_file_api():
    # Lazy, so a broken install only affects this subcommand, not `conan run`
    if str(VENDOR_DIR) not in sys.path:
        sys.path.append(str(VENDOR_DIR))
    try:
        import cmake_file_api
    except ImportError as e:
        raise ConanException(
            f"cannot import cmake_file_api ({e}). Reinstall this extension, or run:\n"
            f'  "{sys.executable}" -m pip install cmake-file-api')
    return cmake_file_api


class RunCommand(ConanCommand):
    """Handles registered subcommands; everything else goes to the built-in."""

    def run(self, conan_api, *args):
        argv = args[0]
        if argv and argv[0] in self._subcommands:
            return super().run(conan_api, *args)
        if argv and argv[0] in ("-h", "--help"):
            ConanOutput().info("Extra subcommands: " + ", ".join(self._subcommands))
        return builtin_run.run(conan_api, *args)


def _run(conan_api, parser, *args):
    """
    Run a command, or a CMake target, in the Conan environment.
    """


_run.__name__ = "run"  # ConanCommand takes the command name from here
run = RunCommand(_run, group="Consumer")


@conan_subcommand()
def run_target(conan_api, parser, subparser, *args):
    """
    Run a CMake executable target by name.
    """
    subparser.add_argument("target", help="CMake target name")
    subparser.add_argument("-B", "--build-dir", default="build", help="CMake build directory")
    subparser.add_argument("--config", help="Configuration, for multi-config generators")
    subparser.add_argument("--path", default=".", help="Folder containing the conanfile")

    # Everything after "--" belongs to the program being run
    argv = list(args[0])
    program_args = []
    if "--" in argv:
        i = argv.index("--")
        argv, program_args = argv[:i], argv[i + 1:]
    opts = parser.parse_args(argv)

    exe = _find_executable(Path(opts.build_dir).resolve(), opts.target, opts.config)
    command = [str(exe), *program_args]
    command = subprocess.list2cmdline(command) if os.name == "nt" else shlex.join(command)
    builtin_run.run(conan_api, [opts.path, command, "--context=host"])


def _find_executable(build_dir, name, config):
    cfa = _import_cmake_file_api()
    if not (build_dir / "CMakeCache.txt").is_file():
        raise ConanException(f"'{build_dir}' is not a configured CMake build directory")

    project = cfa.CMakeProject(build_dir)
    api = project.cmake_file_api
    kind = cfa.ObjectKind.CODEMODEL
    model = api.inspect(kind, 2) if api.find_index_path() else None
    if model is None:  # nobody has asked CMake for this data yet
        api.instrument(kind, 2)
        project.reconfigure(quiet=True)
        model = api.inspect(kind, 2)
    if model is None:
        raise ConanException("CMake did not produce a codemodel reply")

    configs = {c.name: c for c in model.configurations}
    if config is None and len(configs) == 1:
        config = next(iter(configs))
    if config not in configs:
        raise ConanException(f"Pass --config with one of: {', '.join(configs)}")

    exes = {t.name: t.target for t in configs[config].targets
            if t.target.type.value == "EXECUTABLE"}
    if name not in exes:
        raise ConanException(f"No executable target '{name}'. Available: {', '.join(exes)}")
    exe = build_dir / exes[name].artifacts[0]
    if not exe.is_file():
        raise ConanException(f"'{exe}' does not exist; build target '{name}' first")
    return exe