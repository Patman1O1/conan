from conan import ConanFile
from conan.tools.cmake import CMake, CMakeToolchain, CMakeDeps, cmake_layout
import os

class CContainers(ConanFile):
    name = "c_containers"
    version = "0.1.0"
    author = "Patman1O1"
    description = ""

    settings = ("os", "arch", "compiler", "build_type")
    exports_sources = ("CMakeLists.txt", "cmake/*", "include/*", "src/*", "tests/*")

    options = {
        "build_benchmarks": [True, False],
        "build_shared_libs": [True, False],
        "build_tests": [True, False]
    }

    default_options = {
        "build_benchmarks": False,
        "build_shared_libs": True,
        "build_tests": False
    }

    def build_requirements(self) -> None:
        self.tool_requires("cmake/[>=4.3.0]")
        if bool(self.options.build_benchmarks):
            self.test_requires("benchmark/[>=1.10.0]")
        if bool(self.options.build_tests):
            self.test_requires("gtest/[>=1.17.0]")

    def layout(self) -> None: cmake_layout(self)

    def generate(self) -> None:
        toolchain = CMakeToolchain(self)
        toolchain.variables["BUILD_BENCHMARKS"] = bool(self.options.build_benchmarks)
        toolchain.variables["BUILD_SHARED_LIBS"] = bool(self.options.build_shared_libs)
        toolchain.variables["BUILD_TESTS"] = bool(self.options.build_tests)
        toolchain.generate()
        CMakeDeps(self).generate()

    def build(self) -> None:
        cmake = CMake(self)
        cmake.configure()
        cmake.build()
        if bool(self.options.build_tests):
            cmake.ctest(cli_args=["--output-on-failure"])

    def package(self) -> None: CMake(self).install()

    def package_info(self) -> None:
        self.cpp_info.set_property("cmake_target_name", "c_containers::c_containers")
        self.cpp_info.libs = ["c_containers"]
        if not bool(self.options.build_shared_libs):
            self.cpp_info.defines = ["C_CONTAINERS_STATIC_DEFINE"]
