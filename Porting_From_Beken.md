# Beken UI 移植说明

## 目录
将导出的 UI 放到 `components/ui/`：

```text
components/ui/
├── CMakeLists.txt
├── ui.c
├── include/
└── beken_generated/
```

## CMake
`components/ui/CMakeLists.txt` 直接复用导出目录里的 `beken_generated.cmake`：

```cmake
include(${CMAKE_CURRENT_LIST_DIR}/beken_generated/beken_generated.cmake)

idf_component_register(
    SRCS "ui.c" ${BEKEN_GENERATOR_SOURCES}
    INCLUDE_DIRS "include" ${BEKEN_GENERATOR_INCLUDE_DIRS}
    REQUIRES lvgl
)
```

`main/CMakeLists.txt` 中给 `main` 增加 `ui` 依赖即可。

## 代码接入
在业务代码中包含：

```c
#include "beken_ui.h"
```

在 LVGL 和显示初始化完成后调用：

```c
beken_ui_init();
```

## 结果
本项目已验证移植成功，`idf.py build` 可通过。
