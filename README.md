<picture>
   <img alt="Conan" src="https://raw.githubusercontent.com/patman1o1/conan/main/.github/conan-io.svg" width="25%">
</picture>

# Conan

My personal Conan package index. Conan is a package manager for C/C++ projects.
More information about Conan itself can be found below.

- Homepage: https://conan.io/
- Github: https://github.com/conan-io/conan

## `conan init`

A custom command that works like `cargo init`: it turns a directory into a C or
C++ project with CMake and Conan, without overwriting files that are already
there. Install it into your Conan home with:

```sh
conan config install https://github.com/Patman1O1/conan.git -sf extensions -tf extensions
```

Or, from a clone of this repository:

```sh
bin/install-extensions.sh          # keeps extensions that are already present
bin/install-extensions.sh --force  # overwrites them
```

Then run it in the project's directory:

```sh
conan init                          # C++ executable named after the directory
conan init --lib                    # C++ static library
conan init my-lib -l C -t shared    # C shared library in ./my-lib
```

`conan init -h` lists every option.
