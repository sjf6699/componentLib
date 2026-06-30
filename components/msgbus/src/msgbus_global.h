#ifndef MSGBUS_GLOBAL_H
#define MSGBUS_GLOBAL_H

#include <QtGlobal>

// 静态库默认导出符号为空；如需构建共享库，定义 MSGBUS_SHARED，
// 库内编译时再加 MSGBUS_BUILD_LIB，使符号为 Q_DECL_EXPORT。
#if defined(MSGBUS_SHARED)
#if defined(MSGBUS_BUILD_LIB)
#define MSGBUS_EXPORT Q_DECL_EXPORT
#else
#define MSGBUS_EXPORT Q_DECL_IMPORT
#endif
#else
#define MSGBUS_EXPORT
#endif

#endif // MSGBUS_GLOBAL_H
