from conan import ConanFile
from conan.tools.cmake import CMake, CMakeToolchain, CMakeDeps, cmake_layout
from conan.tools.files import copy
import os

class Ctmpl(ConanFile):
    name = "ctmpl"
    version = "0.1.0"
    author = "Patman1O1"
    description = "Macros for writing generic data structures in C"

    settings = ("os", "arch", "compiler", "build_type")
    exports_sources = ("CMakeLists.txt", "LICENSE", "cmake/*", "include/*", "tests/*")

    options = {
        "build_tests": [True, False]
    }

    default_options = {
        "build_tests": False
    }

    def configure(self) -> None:
        if self.settings.build_type == "Debug":
            # Debug builds always build the tests. Setting .value bypasses
            # Conan's check that stops configure() changing an option.
            self.options.build_tests.value = True

    def build_requirements(self) -> None:
        self.tool_requires("cmake/[>=4.3.0]")
        if bool(self.options.build_tests):
            self.test_requires("gtest/1.17.0")

    def layout(self) -> None: cmake_layout(self)

    def generate(self) -> None:
        toolchain = CMakeToolchain(self)
        toolchain.variables["BUILD_TESTS"] = bool(self.options.build_tests)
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

    def package(self) -> None:
        CMake(self).install()
        # The headers are derived from STC, whose license notice must stay
        # with them.
        copy(self, "LICENSE", self.source_folder,
             os.path.join(self.package_folder, "licenses"))

    def package_info(self) -> None:
        self.cpp_info.set_property("cmake_target_name", "ctmpl::ctmpl")
        self.cpp_info.bindirs = []
        self.cpp_info.libdirs = []
