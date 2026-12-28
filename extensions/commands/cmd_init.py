# ── Imports ──────────────────────────────────────────────────────────────────
# Builtin Imports
from dataclasses import dataclass
from datetime import date
from pathlib import Path
from typing import Final
import getpass
import os
import re
import shutil
import subprocess

# Pip Imports
from conan.api.output import ConanOutput
from conan.cli.command import conan_command
from conan.errors import ConanException
from jinja2 import Environment, FileSystemLoader, StrictUndefined

# ── Constants ────────────────────────────────────────────────────────────────
# Conan names a command '<folder>:<command>' when its file is in a subfolder of
# extensions/commands, so only the templates are kept in 'init/'.
TEMPLATES_DIR: Final[Path] = Path(__file__).resolve().parent / "init" / "templates"
COMMON_DIR: Final[str] = "common"

CMAKE_VERSION: Final[str] = "4.3.0"

PROJECT_TYPES: Final[dict[str, str]] = {
    "executable": "Executable",
    "static": "Static Library",
    "shared": "Shared Library",
    "interface": "Interface Library",
}

# Template paths (top-level directories, or full paths relative to the
# templates directory) that a project type does not use.
CCI_TEST_PACKAGE: Final[str] = \
    "conan-center/recipes/{{ project.name }}/all/test_package"
SKIPPED: Final[dict[str, set[str]]] = {
    "Executable": {
        "include",
        "test_package",
        f"{CCI_TEST_PACKAGE}/CMakeLists.txt.j2",
        f"{CCI_TEST_PACKAGE}/test_package{{{{ language.src_ext }}}}.j2",
    },
    "Interface Library": {"src"},
}

# Files that mean a directory is already a Conan project
CONANFILES: Final[tuple[str, ...]] = ("conanfile.py", "conanfile.txt")

# Target names that CMake keeps for itself
RESERVED_NAMES: Final[set[str]] = {
    "all", "clean", "edit_cache", "help", "install", "package",
    "package_source", "rebuild_cache", "test",
}

WORD_PATTERN: Final[re.Pattern[str]] = re.compile(
    r"[A-Z]+(?=[A-Z][a-z])|[A-Z]?[a-z]+|[A-Z]+|[0-9]+"
)
NAME_PATTERN: Final[re.Pattern[str]] = re.compile(r"[a-z][a-z0-9_]{1,100}")
VERSION_PATTERN: Final[re.Pattern[str]] = re.compile(r"[0-9]+(\.[0-9]+){0,3}")


# ── Formatting ───────────────────────────────────────────────────────────────
def to_snake_case(string: str) -> str:
    return "_".join(WORD_PATTERN.findall(string)).lower()


def to_screaming_case(string: str) -> str:
    return "_".join(WORD_PATTERN.findall(string)).upper()


def to_pascal_case(string: str) -> str:
    return "".join(map(str.capitalize, WORD_PATTERN.findall(string)))


def escape(string: str) -> str:
    """Escapes text for a quoted string in both Python and CMake."""
    return string.replace("\\", "\\\\").replace('"', '\\"')


# ── Models ───────────────────────────────────────────────────────────────────
@dataclass(frozen=True)
class Language:
    name: str
    hdr_ext: str
    src_ext: str
    std: int


LANGUAGES: Final[dict[str, Language]] = {
    "C": Language("C", ".h", ".c", 23),
    "C++": Language("C++", ".hpp", ".cpp", 26),
}


@dataclass(frozen=True)
class Project:
    """The values that the templates read as 'project'."""
    name: str
    package_name: str
    type: str
    author: str
    namespace: str
    version: str
    description: str


# ── Helpers ──────────────────────────────────────────────────────────────────
def _git(*args: str, cwd: Path) -> subprocess.CompletedProcess[str]:
    return subprocess.run(["git", *args], cwd=cwd, capture_output=True,
                          text=True, check=False)


def default_author() -> str:
    """Returns git's user.name, falling back to the login name."""
    if shutil.which("git"):
        name: str = _git("config", "user.name", cwd=Path.cwd()).stdout.strip()
        if name:
            return name
    return getpass.getuser()


def check_name(kind: str, value: str, hint: str = "") -> str:
    """Returns 'value' in snake case, or raises if it can't be used."""
    name: str = to_snake_case(value)
    if not NAME_PATTERN.fullmatch(name):
        raise ConanException(
            f"Invalid {kind} {value!r}: it must start with a letter and have "
            f"at least two letters or digits{hint}"
        )
    return name


def render_project(project: Project, language: Language) -> dict[Path, bytes]:
    """
    Renders the templates that 'project' uses. Files ending in '.j2' are
    rendered with Jinja and lose the suffix, and all others are kept as they
    are. Returns the contents by path relative to the project's root.
    """
    if not TEMPLATES_DIR.is_dir():
        raise ConanException(f"Templates not found in '{TEMPLATES_DIR}'")

    env: Environment = Environment(loader=FileSystemLoader(TEMPLATES_DIR),
                                   undefined=StrictUndefined,
                                   keep_trailing_newline=True,
                                   trim_blocks=True,
                                   lstrip_blocks=True)
    env.filters["to_screaming_case"] = to_screaming_case
    env.filters["to_pascal_case"] = to_pascal_case

    context: dict[str, object] = {
        "project": project,
        "language": language,
        "cmake_version": CMAKE_VERSION,
        "year": date.today().year,
    }
    skipped: set[str] = SKIPPED.get(project.type, set())

    files: dict[Path, bytes] = {}
    for path in sorted(TEMPLATES_DIR.rglob("*")):
        rel: Path = path.relative_to(TEMPLATES_DIR)
        if (not path.is_file() or rel.parts[0] in skipped
                or rel.as_posix() in skipped):
            continue

        # Files in common/ go to the root of the project
        parts: tuple[str, ...] = \
            rel.parts[1:] if rel.parts[0] == COMMON_DIR else rel.parts
        dest: Path = Path(*(env.from_string(part).render(context)
                            for part in parts))

        if path.suffix == ".j2":
            template = env.get_template(rel.as_posix())
            files[dest.with_suffix("")] = \
                template.render(context).encode("utf-8")
        else:
            files[dest] = path.read_bytes()

    return files


def merge_gitignore(path: Path, content: bytes) -> bool:
    """
    Adds the patterns that an existing .gitignore lacks to its end. Returns
    whether there were any.
    """
    existing: str = path.read_text(encoding="utf-8")
    known: set[str] = {line.strip() for line in existing.splitlines()}
    missing: list[str] = [
        line for line in content.decode("utf-8").splitlines()
        if line.strip() and not line.startswith("#")
        and line.strip() not in known
    ]
    if not missing:
        return False

    if existing and not existing.endswith("\n"):
        existing += "\n"
    if existing:
        existing += "\n"
    existing += "\n".join(["# Added by conan init", *missing]) + "\n"
    path.write_text(existing, encoding="utf-8")
    return True


def write_project(dest_dir: Path, files: dict[Path, bytes]) -> None:
    """Writes 'files' to 'dest_dir' without replacing any that exist."""
    # Check first, so that a failure doesn't leave half of a project behind
    for parent in {parent for rel in files for parent in rel.parents}:
        path: Path = dest_dir / parent
        if os.path.lexists(path) and not path.is_dir():
            raise ConanException(f"'{path}' must be a directory")

    output: ConanOutput = ConanOutput()
    for rel, content in files.items():
        path = dest_dir / rel
        if rel == Path(".gitignore") and path.is_file():
            if merge_gitignore(path, content):
                output.info("Updated .gitignore")
        elif os.path.lexists(path):
            output.warning(f"Kept the existing {rel.as_posix()}")
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(content)


def init_git_repo(dest_dir: Path) -> None:
    """
    Initializes a git repository in 'dest_dir' unless it is already in one.
    Problems are reported as warnings since the project itself was created.
    """
    if shutil.which("git") is None:
        ConanOutput().warning("git not found, skipping repository setup")
        return
    if _git("rev-parse", "--is-inside-work-tree",
            cwd=dest_dir).stdout.strip() == "true":
        return

    result = _git("init", "--quiet", cwd=dest_dir)
    if result.returncode != 0:
        ConanOutput().warning(f"'git init' failed: {result.stderr.strip()}")


# ── Commands ─────────────────────────────────────────────────────────────────
@conan_command(group="Creator")
def init(conan_api, parser, *args):
    """
    Create a C or C++ project in an existing directory.

    Works like 'cargo init': the project is named after the directory, and
    files that are already there are never overwritten.
    """
    parser.add_argument("path", nargs="?", default=".",
                        help="Directory to create the project in. It is "
                             "created if it doesn't exist. Defaults to the "
                             "current directory.")
    parser.add_argument("--name",
                        help="Project name. Defaults to the directory's name.")
    parser.add_argument("-l", "--language", type=str.upper,
                        choices=list(LANGUAGES), default="C++",
                        help="The language the project will be in. Defaults "
                             "to C++.")

    types = parser.add_mutually_exclusive_group()
    types.add_argument("-t", "--type", type=str.lower,
                       choices=list(PROJECT_TYPES), default="executable",
                       help="The type of project that will be created. "
                            "Defaults to executable.")
    types.add_argument("--bin", dest="type", action="store_const",
                       const="executable", help="Same as '--type executable'.")
    types.add_argument("--lib", dest="type", action="store_const",
                       const="static", help="Same as '--type static'.")

    parser.add_argument("-a", "--author",
                        help="Project author. Defaults to git's user.name.")
    parser.add_argument("-n", "--namespace",
                        help="Namespace applied to CMake targets and the "
                             "directory all header files are under. Defaults "
                             "to the project name.")
    parser.add_argument("--version", default="0.1.0",
                        help="Initial project version. Defaults to 0.1.0.")
    parser.add_argument("-d", "--description", default="",
                        help="Short project description.")
    parser.add_argument("--vcs", choices=["git", "none"], default="git",
                        help="Initialize a git repository, unless the "
                             "directory is already in one, or 'none' to skip "
                             "that and .gitignore. Defaults to git.")
    args = parser.parse_args(*args)

    dest_dir: Path = Path(args.path).resolve()
    if dest_dir.exists() and not dest_dir.is_dir():
        raise ConanException(f"'{dest_dir}' is not a directory")
    for conanfile in CONANFILES:
        if os.path.lexists(dest_dir / conanfile):
            raise ConanException("'conan init' cannot be run on existing "
                                 f"Conan projects ('{dest_dir / conanfile}' "
                                 "exists)")

    name: str = check_name("project name", args.name or dest_dir.name,
                           "" if args.name else ". Use --name to set one")
    if name in RESERVED_NAMES:
        raise ConanException(f"Invalid project name {name!r}: CMake reserves "
                             "it. Use --name to set another")
    if not VERSION_PATTERN.fullmatch(args.version):
        raise ConanException(f"Invalid version {args.version!r}: CMake needs "
                             "one to four numbers separated by dots")
    if len(args.description.splitlines()) > 1:
        raise ConanException("The description must be a single line")

    project: Project = Project(
        name=name,
        package_name=to_pascal_case(name),
        type=PROJECT_TYPES[args.type],
        author=escape(args.author or default_author()),
        namespace=(check_name("namespace", args.namespace)
                   if args.namespace else name),
        version=args.version,
        description=escape(args.description),
    )
    files: dict[Path, bytes] = render_project(project,
                                              LANGUAGES[args.language])
    files[Path("README.md")] = \
        f"# {name}\n\n{args.description}\n".encode("utf-8")
    if args.vcs == "none":
        del files[Path(".gitignore")]

    try:
        dest_dir.mkdir(parents=True, exist_ok=True)
        write_project(dest_dir, files)
    except (OSError, UnicodeDecodeError) as e:
        raise ConanException(f"Couldn't create the project: {e}") from e

    if args.vcs == "git":
        init_git_repo(dest_dir)

    ConanOutput().success(f"Created {args.language} {project.type.lower()} "
                          f"'{name}' in {dest_dir}")
