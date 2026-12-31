import os
import re

from conan.api.output import ConanOutput
from conan.cli.command import conan_subcommand
from conan.cli.commands.profile import profile  # reuse the built-in command
from conan.errors import ConanException

CONF_KEYS = {
    "host": ("core:default_profile", "CONAN_DEFAULT_PROFILE"),
    "build": ("core:default_build_profile", "CONAN_DEFAULT_BUILD_PROFILE"),
}


@conan_subcommand()
def profile_set_default(conan_api, parser, subparser, *args):
    """
    Set the default host and/or build profile in global.conf.
    """
    subparser.add_argument("name", help="Profile name, as shown by 'conan profile list'")
    subparser.add_argument("-cx", "--context", choices=["host", "build"],
                           help="Only change this context (changes both if omitted)")
    args = parser.parse_args(*args)

    if args.name not in conan_api.profiles.list():
        raise ConanException(f"Profile '{args.name}' not found in the Conan cache")

    path = os.path.join(conan_api.home_folder, "global.conf")
    lines = []
    if os.path.exists(path):
        with open(path, encoding="utf-8") as f:
            lines = f.read().splitlines()

    out = ConanOutput()
    for context in [args.context] if args.context else ["host", "build"]:
        key, env_var = CONF_KEYS[context]
        # Drop any existing assignment, leaving comments and other settings alone
        lines = [li for li in lines if not re.match(rf"\s*{re.escape(key)}\s*=", li)]
        lines.append(f"{key}={args.name}")
        out.success(f"Default {context} profile set to '{args.name}'")
        if os.environ.get(env_var) is not None:
            out.warning(f"{env_var} is set and overrides this setting")

    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")