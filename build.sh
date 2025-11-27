#!/bin/bash

# 1D-WLS 去条纹算法构建和性能测试脚本
# 该脚本用于编译项目并进行时间性能测试

set -e  # 遇到错误立即退出

# 颜色输出函数
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

print_header() {
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE}  1D-WLS 去条纹算法构建和测试脚本${NC}"
    echo -e "${BLUE}========================================${NC}"
}

print_step() {
    echo -e "${GREEN}[步骤]${NC} $1"
}

print_info() {
    echo -e "${YELLOW}[信息]${NC} $1"
}

print_error() {
    echo -e "${RED}[错误]${NC} $1"
}

# 检查依赖
check_dependencies() {
    print_step "检查依赖..."

    # 检查CMake
    if ! command -v cmake &> /dev/null; then
        print_error "未找到CMake，请先安装CMake"
        exit 1
    fi
    CMAKE_VERSION=$(cmake --version | head -n1 | cut -d' ' -f3)
    print_info "CMake版本: $CMAKE_VERSION"

    # 检查C++编译器
    if command -v g++ &> /dev/null; then
        CXX_COMPILER="g++"
        CXX_VERSION=$(g++ --version | head -n1)
    elif command -v clang++ &> /dev/null; then
        CXX_COMPILER="clang++"
        CXX_VERSION=$(clang++ --version | head -n1)
    else
        print_error "未找到C++编译器(g++ 或 clang++)"
        exit 1
    fi
    print_info "C++编译器: $CXX_COMPILER"
    print_info "编译器版本: $CXX_VERSION"

    # 检查OpenCV
    if ! pkg-config --exists opencv4; then
        if ! pkg-config --exists opencv; then
            print_error "未找到OpenCV，请先安装OpenCV"
            exit 1
        else
            OPENCV_PKG="opencv"
        fi
    else
        OPENCV_PKG="opencv4"
    fi
    OPENCV_VERSION=$(pkg-config --modversion $OPENCV_PKG)
    print_info "OpenCV版本: $OPENCV_VERSION"
}

# 清理构建目录
clean_build() {
    print_step "清理之前的构建..."
    if [ -d "build" ]; then
        rm -rf build/
        print_info "已删除build目录"
    fi
}

# 创建构建目录并配置
configure_build() {
    print_step "配置构建项目..."

    # 创建构建目录
    mkdir -p build
    cd build

    # CMake配置选项
    CMAKE_OPTIONS=(
        -DCMAKE_BUILD_TYPE=Release
        -DCMAKE_CXX_FLAGS="-O3 -march=native -flto"
        -DCMAKE_EXE_LINKER_FLAGS="-flto"
    )

    print_info "CMake配置选项: ${CMAKE_OPTIONS[*]}"

    # 配置项目
    cmake .. "${CMAKE_OPTIONS[@]}"

    cd ..
    print_info "CMake配置完成"
}

# 编译项目
build_project() {
    print_step "编译项目..."

    cd build

    # 获取CPU核心数用于并行编译
    if command -v nproc &> /dev/null; then
        CPU_CORES=$(nproc)
    else
        CPU_CORES=2
    fi
    print_info "使用 $CPU_CORES 个CPU核心进行并行编译"

    # 记录编译开始时间
    BUILD_START_TIME=$(date +%s.%3N)

    # 编译
    make -j$CPU_CORES

    # 计算编译时间
    BUILD_END_TIME=$(date +%s.%3N)
    BUILD_TIME=$(echo "$BUILD_END_TIME - $BUILD_START_TIME" | bc)
    print_info "编译完成，耗时: ${BUILD_TIME}秒"

    cd ..
}

# 运行性能测试
run_performance_test() {
    print_step "运行性能测试..."

    local test_images=(
        "images/input_1.png"
        "images/input_2.png"
        "images/input_3.png"
    )

    echo ""
    print_info "使用专门的基准测试程序进行精确计时..."

    for image in "${test_images[@]}"; do
        if [ ! -f "$image" ]; then
            print_error "测试图像 $image 不存在，跳过"
            continue
        fi

        echo ""
        echo -e "${YELLOW}测试图像: $image${NC}"

        # 使用benchmark程序进行测试
        ./build/benchmark "$image" 20 40 60 1 3 5
    done

    echo ""
    print_info "性能测试完成"
}

# 显示使用说明
show_usage() {
    echo ""
    echo -e "${BLUE}使用方法:${NC}"
    echo "  $0                    # 完整构建和测试"
    echo "  $0 clean             # 只清理构建"
    echo "  $0 build             # 只构建项目"
    echo "  $0 test              # 只运行性能测试"
    echo "  $0 help              # 显示此帮助信息"
    echo ""
    echo -e "${BLUE}运行程序:${NC}"
    echo "  ./build/d1_wls_destriping [图像路径] [lambda] [迭代次数]"
    echo "  示例: ./build/d1_wls_destriping images/input_1.png 40.0 3"
}

# 主函数
main() {
    print_header

    case "${1:-all}" in
        "clean")
            clean_build
            print_info "清理完成"
            ;;
        "build")
            check_dependencies
            clean_build
            configure_build
            build_project
            print_info "构建完成"
            ;;
        "test")
            if [ ! -f "build/d1_wls_destriping" ]; then
                print_error "可执行文件不存在，请先运行 '$0 build'"
                exit 1
            fi
            run_performance_test
            ;;
        "help"|"-h"|"--help")
            show_usage
            ;;
        "all"|*)
            check_dependencies
            clean_build
            configure_build
            build_project
            run_performance_test
            print_info "所有任务完成"
            show_usage
            ;;
    esac
}

# 运行主函数
main "$@"
