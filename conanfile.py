from conan import ConanFile
from conan.tools.cmake import CMake, cmake_layout
from conan.tools.files import load


class PendulumConan(ConanFile):
    name = "pendulum"

    license = "MIT"
    author = "IDA Kenichiro"
    url = "https://github.com/rinatz/pendulum-cpp"
    description = "Pendulum C++ is a simple wrapper around date inspired by Pendulum that is beautiful Python library."
    topics = ("datetime",)

    package_type = "header-library"
    settings = "os", "compiler", "build_type", "arch"
    generators = "CMakeToolchain", "CMakeDeps"

    # Use the time zone database of the system instead of downloading it at run time
    default_options = {"date/*:tz_db": "system"}

    exports_sources = (
        "pendulum/*",
        "test/*",
        "CMakeLists.txt",
        "version.h.in",
        "VERSION",
    )

    def set_version(self):
        self.version = load(self, "VERSION").strip()

    def requirements(self):
        self.requires("date/3.0.5")  # type: ignore[reportOptionalCall]
        self.requires("tl-optional/1.1.0")  # type: ignore[reportOptionalCall]
        self.requires("gtest/1.10.0", test=True)  # type: ignore[reportOptionalCall]

    def layout(self):
        cmake_layout(self)

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        cmake = CMake(self)
        cmake.install()

    def package_id(self):
        self.info.settings.clear()  # type: ignore[reportOptionalMemberAccess]

    def package_info(self):
        self.cpp_info.bindirs = []
        self.cpp_info.libdirs = []
