from conan import ConanFile
from conan.tools.cmake import CMake, cmake_layout


class ComponentLib(ConanFile):
    name = "component_lib"
    version = "0.1.0"
    description = "Reusable Qt/C++ component library collection"
    settings = "os", "arch", "compiler", "build_type"
    generators = "CMakeToolchain", "CMakeDeps"
    no_copy_source = True
    # Qt 通过系统安装路径 / CMAKE_PREFIX_PATH 提供，不在 conan 里声明依赖；
    # 如需用 conan 管理 Qt，可在此 self.requires("qt/5.15.x@...")

    # 顶层 CMake 负责按选项编译各组件；默认全开。
    exports_sources = "CMakeLists.txt", "components/*", "cmake/*"

    def layout(self):
        cmake_layout(self)

    def configure(self):
        self.options["*"].shared = False

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        cmake = CMake(self)
        cmake.install()

    def package_info(self):
        # 默认导出 loading_kit；新增组件在此补充 libs 与 requires。
        self.cpp_info.libs = ["loading_kit"]
        self.cpp_info.requires = ["Qt5::Core", "Qt5::Gui", "Qt5::Qml",
                                  "Qt5::Quick", "Qt5::Concurrent"]
