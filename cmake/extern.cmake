# extern.cmake
#
# 用于在未配置环境变量/Kit 的情况下，给 CMake 提供 Qt 安装前缀。
# 如果你把工程共享给他人，这里的路径需要按对方机器调整。

if (NOT CMAKE_PREFIX_PATH AND EXISTS "E:/c/Projram/Qt/6.11.0/mingw_64")
    set(CMAKE_PREFIX_PATH "E:/c/Projram/Qt/6.11.0/mingw_64" CACHE PATH "Qt install prefix")
endif()

