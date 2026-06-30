# Translator

可复用的 Qt/C++ 多语言翻译组件。基于 CSV 的 key-value 译文表，继承 `QTranslator`，让 C++ `trans()` 与 QML `qsTr()` 走同一张表。蒸馏自 axi_editor 的 `ais::qtutils::AisTrans` 设计，补齐了全语言内存、热加载、线程安全、告警日志等。

## 组成

| 模块 | 文件 | 职责 |
|---|---|---|
| 翻译管理 | `src/trans.{h,cpp}` | 单例 `Tool::Trans`，继承 `QTranslator`；查表 / 切语言 / 热加载 / QML 集成 |
| CSV 解析 | `src/csvtranslationreader.{h,cpp}` | RFC4180 风格解析（引号 / 转义 / 缺列），独立可测 |
| umbrella | `src/translation_kit.h` | 业务侧 `#include "translation_kit.h"` 即可 |

## 功能特性

- **双查表路径**
  - C++：`trans("key")` —— 命中返回译文，未命中返回原文并告警
  - QML：`qsTr("key")` —— 经 `QTranslator::translate` 路由，未命中返回空串（Qt 自动 fallback 到 sourceText）
- **全语言内存 + 切语言零 IO**：启动时全量解析所有语言到 `m_rawMap`，`setCurrentLang` 仅投影当前列，不重读文件
- **语言用字符串代码持久化**：`setCurrentLangCode("zh_CN")`，加语言 / 调列序不破坏老配置（避免枚举序号错位）
- **目录扫描 + 手动追加**：`loadFromDir` 扫 `*.csv` 按名排序加载，`loadFile` 手动追加；多文件按加载顺序后覆盖前
- **运行时热加载**：`QFileSystemWatcher` 监听 + 200ms 去抖，CSV 改动后自动重载并刷新 QML
- **告警日志**：缺 key（每 key 去重）、重复 key、langCodes 不一致、加载失败
- **线程安全**：`QReadWriteLock`，`trans/translate` 读锁，切语言 / 热加载写锁
- **空译文 fallback**：key 存在但该语言译文为空 → 返回原文（不告警，因 key 存在）

## CSV 格式

```csv
V0.1 注释,中文简体,英文,日语
index,zh_CN,en-US,ja_JP
greeting,你好,Hello,こんにちは
"comma, field",含逗号,"has, comma",カンマ含む
item_count,项目数：%1,Item count: %1,アイテム数：%1
```

- 第 1 行：注释（跳过）
- 第 2 行：列名，首列固定 `index`，其余为语言代码
- 第 3 行起：数据，首列 key，其余各语言译文
- 字段含逗号 / 引号时用双引号包裹，内部引号用 `""` 转义
- UTF-8（无 BOM）；`%1`/`%2` 占位符由调用方 `.arg()` 填充

> 表头语言代码以 CSV 为准（动态解析）；`Tool::Language` 枚举仅作列索引便捷常量。

## 使用

### 1. 初始化（程序启动）

```cpp
#include "translation_kit.h"

auto *t = Tool::Trans::getInstance();
t->loadFromDir(appDir + "/../share/translation");   // 扫描目录
// 或:t->loadFile(path);                              // 手动追加
t->setCurrentLangCode("zh_CN");                      // 字符串代码持久化

QQmlApplicationEngine engine;
t->beforeUiReady(engine.rootContext());              // installTranslator + 注入 "trans" 属性
engine.load("qrc:/main.qml");
```

### 2. C++ 侧查表

```cpp
QString s = Tool::Trans::getInstance()->trans("greeting");
QString withArg = Tool::Trans::getInstance()->trans("item_count").arg(42);
```

### 3. QML 侧查表

```qml
// qsTr 经 translate() 路由;+ trans.transString 触发切语言刷新
Text { text: qsTr("greeting") + trans.transString }
```

### 4. 语言切换

```cpp
// C++:按索引或字符串代码
Tool::Trans::getInstance()->setCurrentLang(1);
Tool::Trans::getInstance()->setCurrentLangCode("en-US");
```

```qml
// QML:动态生成语言按钮
Repeater {
    model: trans.languages
    Rectangle {
        // ...
        MouseArea { onClicked: trans.setCurrentLang(index) }
    }
}
```

切换语言后，所有 `qsTr(xxx) + trans.transString` 绑定自动重算，C++ 后续 `trans()` 返回新语言译文。

## 构建

本组件是 ComponentLib 的一部分，由顶层 CMake 统一构建。

### 从仓库根目录
```bash
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt5.15.2/5.15.2/gcc_64 \
      -DCOMP_BUILD_TRANSLATOR=ON -DCOMP_BUILD_EXAMPLES=ON
cmake --build build -j$(nproc)
./build/components/translator/example/translator_demo   # 示例
```

### 单测
```bash
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt5.15.2/5.15.2/gcc_64 -DCOMP_BUILD_TESTS=ON
cmake --build build -j$(nproc)
ctest --test-dir build -R translator --output-on-failure
```

### Conan（从仓库根目录）
```bash
conan build . -pr:b default -s build_type=Debug
```

## 集成到宿主项目

1. 链接 `translator` 静态库，`#include "translation_kit.h"`。
2. 启动时 `loadFromDir` / `loadFile` 加载 CSV，`setCurrentLangCode` 设默认语言。
3. QML 引擎 load 之前调 `beforeUiReady(rootContext())`（installTranslator + 注入 `trans` 属性）。
4. C++ 用 `trans("key")`，QML 用 `qsTr("key") + trans.transString`。
5. 语言持久化：配置存字符串代码（如 `"zh_CN"`），启动时 `setCurrentLangCode()` 恢复。

## 规范

- **key 用稳定 ID**（如 `btn.ok`、`ResultStatus_0`），禁止用易变的源码字符串作 key。
- **持久化语言用字符串代码**，禁止存 `Language` 枚举序号（防加语言 / 调序错位）。
- QML 文案统一写 `qsTr("key") + trans.transString`，**不可漏写 `+ trans.transString`**，否则切语言不刷新。
- CSV 译文改动后无需重启（热加载自动生效）；正式发布前 review 控制台 `missing key` / `duplicate key` 告警。
- 跨文件 key 撞名按"后加载覆盖先加载"处理并告警，**勿依赖覆盖语义**，各文件 key 应正交。
