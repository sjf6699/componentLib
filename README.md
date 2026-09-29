# ComponentLib

![CI](https://github.com/sjf6699/componentLib/actions/workflows/ci.yml/badge.svg)

可复用 Qt/C++ 组件库集合。每个组件独立目录，自带 CMake、示例 app 与文档；顶层 CMake 按开关选择编译哪些组件。

## 组件清单

| 组件 | 目录 | 功能简介 | 状态 |
|---|---|---|---|
| **LoadingKit** | [components/loading_kit](components/loading_kit) | 全局 Loading 控件 + RAII 自动管理 + 异步任务执行器。key 计数防并发误关、200ms 防闪烁、5min 超时兜底；三范式覆盖阻塞取值/真异步/QML 手动。 | ✅ 可用 |
| **Translator** | [components/translator](components/translator) | 基于 CSV 的多语言翻译组件（`Tool::Trans`），继承 `QTranslator`。C++ `trans()` + QML `qsTr()` 双路径，全语言内存零 IO 切换，目录扫描 + 手动追加，缺 key/重复 key 告警，运行时热加载，读写锁线程安全。 | ✅ 可用 |
| **MemoryImageKit** | [components/memory_image_kit](components/memory_image_kit) | 内存图 id + QML 绘制。`MemoryManager` 按 int 存堆对象，`ImageStore` 深拷入库，`ImageSourceAdapter` 再 copy 后交给 `ImagePainterItem` 走 Scene Graph；灰度图上传前转 RGB32。 | ✅ 可用 |

> 新增组件时在此表格追加一行，并在顶层 `CMakeLists.txt` 增加 `option(COMP_BUILD_XXX ...)` 与 `add_subdirectory`。

## 目录结构

```
componentLib/
├── CMakeLists.txt                 # 顶层：组件选择开关 + 状态汇总
├── README.md                      # 本文件：组件索引
├── conanfile.py                   # conan2 构建/打包
└── components/
    └── loading_kit/               # 每个组件一个目录
        ├── CMakeLists.txt         # 组件入口：build lib + 可选 example
        ├── README.md              # 组件文档
        ├── src/                   # 库源码 + qml 资源
        └── example/               # 示例 app（自带 CMake）
```

## 构建

依赖：Qt 5.15、CMake ≥ 3.16、Conan 2（可选）。

### 选择编译哪些组件

通过 CMake option 控制（默认全开）：

```bash
cmake -B build \
  -DCMAKE_PREFIX_PATH=/opt/Qt5.15.2/5.15.2/gcc_64 \
  -DCOMP_BUILD_LOADING_KIT=ON \
  -DCOMP_BUILD_EXAMPLES=ON
cmake --build build -j$(nproc)
```

| Option | 默认 | 说明 |
|---|---|---|
| `COMP_BUILD_LOADING_KIT` | ON | 编译 LoadingKit 组件 |
| `COMP_BUILD_TRANSLATOR` | ON | 编译 Translator 组件 |
| `COMP_BUILD_MEMORY_IMAGE_KIT` | ON | 编译 MemoryImageKit 组件 |
| `COMP_BUILD_EXAMPLES` | ON | 编译各组件的示例 app |
| `COMP_BUILD_TESTS` | OFF | 编译各组件单测 |

### 纯 CMake
```bash
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt5.15.2/5.15.2/gcc_64
cmake --build build -j$(nproc)
```

### Conan
```bash
conan build . -pr:b default -s build_type=Debug
```

## 新增组件流程

1. 在 `components/` 下新建目录，如 `components/xxx/`。
2. 按 `loading_kit` 的结构建：`CMakeLists.txt`（入口）、`README.md`、`src/`、`example/`。
3. 顶层 `CMakeLists.txt` 增加：
   ```cmake
   option(COMP_BUILD_XXX "编译 XXX 组件" OFF)
   if(COMP_BUILD_XXX)
       add_subdirectory(components/xxx)
       list(APPEND COMP_ENABLED_COMPONENTS xxx)
   endif()
   ```
4. 顶层 `README.md` 组件清单表格追加一行。
5. `conanfile.py` 的 `package_info` 补充新组件的 libs/requires（如需 conan 打包）。

## 组件规范

- 每个组件**独立可编译**：`src/CMakeLists.txt` 产出库，`example/CMakeLists.txt` 产出示例，互不依赖其他组件。
- 组件入口 `CMakeLists.txt` 只做 `add_subdirectory(src)` + 条件 `add_subdirectory(example)`。
- 命名空间隔离：组件库目标名加组件前缀，避免跨组件冲突（如 `loading_kit`）。
- Qt 依赖在顶层统一 `find_package`，组件内直接用 `Qt5::*` 目标。

## CI 流水线

推送到 `main` 或提 PR 时自动触发（[.github/workflows/ci.yml](.github/workflows/ci.yml)）：

| Job | 说明 | 是否阻塞 |
|---|---|---|
| **cppcheck** | 基于 `compile_commands.json` 的静态分析（warning/style/performance/portability），报告上传为 artifact | ✅ 阻塞 |
| **build** | Debug/Release 两种模式编译验证 | ✅ 阻塞 |
| **clang-format** | 代码风格检查（`.clang-format`） | ⚠️ 非阻塞（先观察） |

本地跑 cppcheck：
```bash
cmake -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
jq '[.[] | select((.file | contains("/build/")) | not)]' \
  build/compile_commands.json > build/cc_filtered.json
cppcheck --project=build/cc_filtered.json \
  --enable=warning,style,performance,portability \
  --suppress=missingIncludeSystem --suppress=unusedFunction \
  --suppressions-list=.cppcheck-suppressions \
  --inline-suppr --error-exitcode=1
```

> 过滤 `/build/` 条目是为跳过 autogen 生成的 mocs 文件（否则 cppcheck 加载报错）。
> 误报可在源码行内用 `// cppcheck-suppress id` 抑制（`--inline-suppr` 已开），
> 或在 [.cppcheck-suppressions](.cppcheck-suppressions) 中按 id/文件追加并注明原因。
