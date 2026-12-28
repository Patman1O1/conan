#!/usr/bin/env bash
#
# Installs this repository's Conan extensions into the Conan home directory.
# Run with --help for the options.

set -euo pipefail

# ── Constants ────────────────────────────────────────────────────────────────
PROJECT_ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
readonly PROJECT_ROOT
readonly SOURCE_DIR="$PROJECT_ROOT/extensions"

# ── Functions ────────────────────────────────────────────────────────────────
usage() {
    cat <<USAGE
Usage: ${0##*/} [-f | --force] [-h | --help]

Installs the extensions in '$SOURCE_DIR'
into the 'extensions' directory of your Conan home.

Files that are already installed are kept unless --force is given. Files that
are only in your Conan home are never changed or deleted.

Options:
  -f, --force  Overwrite extensions that are already installed
  -h, --help   Show this message and exit
USAGE
}

die() {
    printf 'error: %s\n' "$1" >&2
    exit "${2:-1}"
}

# Prints the Conan home. Conan is asked first, because a .conanrc file can move
# it. If Conan is not on the PATH, its default locations are used.
conan_home() {
    if command -v conan >/dev/null; then
        conan config home
    else
        printf '%s\n' "${CONAN_HOME:-$HOME/.conan2}"
    fi
}

# Copies $1 to $2. The copy is moved into place, so that an interrupted run
# never leaves half a file and a symlink is replaced instead of followed.
install_file() {
    local temp="$2.tmp.$$"

    mkdir -p -- "$(dirname -- "$2")"
    if ! { cp -- "$1" "$temp" && mv -f -- "$temp" "$2"; }; then
        rm -f -- "$temp"
        die "could not install '$2'"
    fi
}

# ── Main ─────────────────────────────────────────────────────────────────────
force=false
while (($# > 0)); do
    case "$1" in
        -f | --force) force=true ;;
        -h | --help) usage; exit 0 ;;
        *) usage >&2; die "unknown argument '$1'" 2 ;;
    esac
    shift
done

[[ -d "$SOURCE_DIR" ]] || die "'$SOURCE_DIR' not found"

home="$(conan_home)" || die "'conan config home' failed"
[[ "$home" == /* ]] || die "the Conan home '$home' is not an absolute path"
target_dir="$home/extensions"

printf "Installing extensions into '%s'\n" "$target_dir"

installed=0
overwritten=0
unchanged=0
skipped=0
while IFS= read -r -d '' source; do
    name="${source#"$SOURCE_DIR"/}"
    target="$target_dir/$name"

    if [[ -d "$target" ]]; then
        die "'$target' is a directory, but a file must go there"
    elif [[ ! -e "$target" && ! -L "$target" ]]; then
        install_file "$source" "$target"
        printf '  installed    %s\n' "$name"
        installed=$((installed + 1))
    elif cmp -s -- "$source" "$target"; then
        unchanged=$((unchanged + 1))
    elif "$force"; then
        install_file "$source" "$target"
        printf '  overwritten  %s\n' "$name"
        overwritten=$((overwritten + 1))
    else
        printf '  skipped      %s (already present)\n' "$name"
        skipped=$((skipped + 1))
    fi
done < <(find "$SOURCE_DIR" -name __pycache__ -prune -o \
    -type f ! -name '*.pyc' ! -name .DS_Store -print0)

printf '%d installed, %d overwritten, %d already up to date, %d skipped\n' \
    "$installed" "$overwritten" "$unchanged" "$skipped"
if ((skipped > 0)); then
    printf 'Skipped files differ from this repository. Use --force to overwrite them.\n'
fi
