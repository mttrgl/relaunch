#!/bin/bash
set -e

cd "$(dirname "$0")"

BUILD_DIR="build"

case "${1:-}" in
    reset|--reset)
        echo "重置 CMake 缓存..."
        if [ -d "$BUILD_DIR" ]; then
            find "$BUILD_DIR" -mindepth 1 -maxdepth 1 -exec rm -rf {} +
            echo "完成。"
        else
            echo "$BUILD_DIR 目录不存在，无需清理。"
        fi
        exit 0 ;;
    clean|--clean)
        if [ -d "$BUILD_DIR" ]; then
            echo "彻底清理 $BUILD_DIR 目录..."
            rm -rf "$BUILD_DIR"
            echo "完成。"
        else
            echo "$BUILD_DIR 目录不存在，无需清理。"
        fi
        exit 0 ;;
    help|--help|-h)
        cat <<EOF
用法: $0 <release|debug|reset|clean|help>

  release     Release 构建（-O3 -DNDEBUG）
  debug       Debug 构建（-g -O0）
  reset       重置 CMake 缓存
  clean       彻底删除 build 目录

生成两个可执行文件:
  tcp_echo     TCP echo 服务器
  tcp_client   TCP echo 客户端
EOF
        exit 0 ;;
    release|rel)
        CMAKE_TYPE="Release" ;;
    debug|dbg)
        CMAKE_TYPE="Debug" ;;
    "")
        echo "错误: 必须指定 release 或 debug" >&2
        exit 1 ;;
    *)
        echo "未知参数: $1" >&2
        exit 1 ;;
esac

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

if [ -f CMakeCache.txt ]; then
    cached_type=$(grep '^CMAKE_BUILD_TYPE:' CMakeCache.txt 2>/dev/null | cut -d= -f2 || true)
    if [ "$cached_type" != "$CMAKE_TYPE" ]; then
        echo "切换构建类型: ${cached_type:-无} -> $CMAKE_TYPE，清理缓存..."
        find . -maxdepth 1 -not -name '.' -exec rm -rf {} +
    fi
fi

if [ ! -f CMakeCache.txt ]; then
    echo "Configure: $CMAKE_TYPE"
    cmake .. -DCMAKE_BUILD_TYPE="$CMAKE_TYPE" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
fi

echo "Build: $CMAKE_TYPE"
cmake --build . -j"$(nproc)"