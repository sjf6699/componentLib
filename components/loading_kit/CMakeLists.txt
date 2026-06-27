# ---- LoadingKit 组件入口 ----
# 库源码
add_subdirectory(src)

# 示例 app（受顶层 COMP_BUILD_EXAMPLES 控制）
if(COMP_BUILD_EXAMPLES)
    add_subdirectory(example)
endif()
