from conan import ConanFile
from conan.tools.cmake import CMake, CMakeToolchain, CMakeDeps, cmake_layout
import os

class Collections(ConanFile):
    name = "collections"
    version = "0.1.0"
    author = "Patman1O1"
    description = ""

    settings = ("os", "arch", "compiler", "build_type")
    exports_sources = ("CMakeLists.txt", "cmake/*", "include/*", "tests/*")

    options = {
        "build_all": [True, False],
        "build_benchmarks": [True, False],
        "build_tests": [True, False]
    }

    default_options = {
        "build_all": False,
        "build_benchmarks": False,
        "build_tests": False
    }

    def configure(self) -> None:
        if bool(self.options.build_all):
            self.options.build_tests = True
            self.options.build_benchmarks = True

    def build_requirements(self) -> None:
        self.tool_requires("cmake/[>=4.3.0]")
        if bool(self.options.build_tests):
            self.test_requires("gtest/1.17.0")

    def requirements(self) -> None:
        if bool(self.options.build_benchmarks):
            self.requires("benchmark/[>=1.10.0]")

    def layout(self) -> None: cmake_layout(self)

    def generate(self) -> None:
        toolchain = CMakeToolchain(self)

        toolchain.variables["BUILD_BENCHMARKS"] = \
            bool(self.options.build_benchmarks)

        toolchain.variables["BUILD_TESTS"] = \
            bool(self.options.build_tests)

        toolchain.generate()
        CMakeDeps(self).generate()

    def build(self) -> None:
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
        if bool(self.options.build_tests):
            # Runs ctest directly. CMake.test would hand these
            # arguments to 'cmake --build'. Skip with
            # -c tools.build:skip_test=True
            cmake.ctest(cli_args=["--output-on-failure"])

    def package(self) -> None: CMake(self).install()

    def package_info(self) -> None:
        self.cpp_info.set_property("cmake_target_name", "collections::collections")
        self.cpp_info.bindirs = []
        self.cpp_info.libdirs = []
