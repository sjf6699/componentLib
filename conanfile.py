from conan import ConanFile
from conan.tools.cmake import CMake, cmake_layout


class ComponentLib(ConanFile):
    name = "component_lib"
    version = "0.1.0"
    description = "Reusable Qt/C++ component library collection"
    settings = "os", "arch", "compiler", "build_type"
    generators = "CMakeToolchain", "CMakeDeps"
    no_copy_source = True
    options = {"tests": [True, False]}
    default_options = {"tests": False}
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
        # 把 conan option tests 映射到 CMake 的 COMP_BUILD_TESTS，
        # 用户用 -o component_lib/*:tests=True 即可让 conan build 编译各组件单测。
        cmake.configure(variables={"COMP_BUILD_TESTS": "ON" if self.options.tests else "OFF"})
        cmake.build()

    def package(self):
        cmake = CMake(self)
        cmake.install()

    def package_info(self):
        # 各组件独立导出；新增组件在此补充 components。
        self.cpp_info.components["loading_kit"].libs = ["loading_kit"]
        self.cpp_info.components["loading_kit"].requires = \
            ["Qt5::Core", "Qt5::Gui", "Qt5::Qml", "Qt5::Quick", "Qt5::Concurrent"]
        self.cpp_info.components["translator"].libs = ["translator"]
        self.cpp_info.components["translator"].requires = ["Qt5::Core", "Qt5::Qml"]
        self.cpp_info.components["memory_image_kit"].libs = ["memory_image_kit"]
        self.cpp_info.components["memory_image_kit"].requires = \
            ["Qt5::Core", "Qt5::Gui", "Qt5::Qml", "Qt5::Quick"]
