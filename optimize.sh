#!/bin/bash

# 1D-WLS 算法优化脚本
# 测试不同的编译优化选项和算法参数

set -e

# 颜色输出
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

print_header() {
    echo -e "${BLUE}=======================================${NC}"
    echo -e "${BLUE}  1D-WLS 算法优化测试脚本${NC}"
    echo -e "${BLUE}=======================================${NC}"
}

print_step() {
    echo -e "${GREEN}[优化]${NC} $1"
}

print_info() {
    echo -e "${YELLOW}[信息]${NC} $1"
}

# 测试不同的编译优化选项
test_compiler_optimizations() {
    print_step "测试编译器优化选项..."

    local optimizations=(
        "O0:-O0"
        "O1:-O1"
        "O2:-O2"
        "O3:-O3 -march=native"
        "Ofast:-Ofast -march=native"
        "LTO:-O3 -march=native -flto"
        "Native:-O3 -march=native -mtune=native"
    )

    echo ""
    echo -e "${BLUE}编译优化测试结果:${NC}"
    echo "优化级别, 编译时间(秒), 可执行文件大小(KB), 处理时间(秒)"
    echo "------------------------------------------------------"

    for opt in "${optimizations[@]}"; do
        local name=$(echo $opt | cut -d: -f1)
        local flags=$(echo $opt | cut -d: -f2)

        # 清理并重新配置
        rm -rf build_opt_$name
        mkdir -p build_opt_$name
        cd build_opt_$name

        # 编译计时开始
        local compile_start=$(date +%s.%3N)

        # 配置和编译
        cmake .. -DCMAKE_BUILD_TYPE=Release \
                -DCMAKE_CXX_FLAGS="$flags" \
                -DCMAKE_EXE_LINKER_FLAGS="$flags" > /dev/null 2>&1

        make -j$(nproc) > /dev/null 2>&1

        # 编译计时结束
        local compile_end=$(date +%s.%3N)
        local compile_time=$(echo "$compile_end - $compile_start" | bc)

        # 获取可执行文件大小
        local exe_size=$(stat -c%s d1_wls_destriping 2>/dev/null || echo "0")
        local exe_size_kb=$((exe_size / 1024))

        # 测试运行时间
        local test_start=$(date +%s.%3N)
        ./d1_wls_destriping ../images/input_1.png 40 3 > /dev/null 2>&1
        local test_end=$(date +%s.%3N)
        local test_time=$(echo "$test_end - $test_start" | bc)

        cd ..
        echo "$name, $compile_time, $exe_size_kb, $test_time"
    done

    # 清理
    rm -rf build_opt_*
}

# 测试算法参数优化
test_algorithm_parameters() {
    print_step "测试算法参数优化..."

    # 确保有优化的可执行文件
    if [ ! -f "build/d1_wls_destriping" ]; then
        print_info "重新编译优化版本..."
        ./build.sh build
    fi

    local test_image="images/input_1.png"

    echo ""
    echo -e "${BLUE}算法参数测试结果:${NC}"
    echo "Lambda, 迭代次数, 处理时间(秒), PSNR(dB)"
    echo "------------------------------------------"

    local lambda_values=(10 20 30 40 50 60)
    local iter_values=(1 2 3 4 5)

    for lambda in "${lambda_values[@]}"; do
        for iter in "${iter_values[@]}"; do
            # 运行算法
            local start_time=$(date +%s.%3N)
            ./build/d1_wls_destriping "$test_image" "$lambda" "$iter" > /dev/null 2>&1
            local end_time=$(date +%s.%3N)
            local process_time=$(echo "$end_time - $start_time" | bc)

            # 计算PSNR（简单估计）
            # 这里可以添加更精确的PSNR计算
            local psnr="N/A"

            echo "$lambda, $iter, $process_time, $psnr"
        done
    done
}

# 内存使用测试
test_memory_usage() {
    print_step "测试内存使用情况..."

    if ! command -v valgrind &> /dev/null; then
        print_info "未找到valgrind，跳过内存测试"
        return
    fi

    local test_image="images/input_1.png"

    echo ""
    echo -e "${BLUE}内存使用测试:${NC}"

    # 使用valgrind测试内存使用
    valgrind --tool=massif --massif-out-file=massif.out \
             --pages-as-heap=yes \
             ./build/d1_wls_destriping "$test_image" 40 3 > /dev/null 2>&1

    # 分析结果
    local peak_heap=$(grep "mem_heap_B=" massif.out | sed -e 's/mem_heap_B=\(.*\)/\1/' | sort -g | tail -n 1)
    local peak_heap_mb=$((peak_heap / 1024 / 1024))

    echo "峰值堆内存使用: ${peak_heap_mb} MB"

    # 清理
    rm -f massif.out
}

# 性能分析
performance_profiling() {
    print_step "性能分析..."

    if ! command -v perf &> /dev/null; then
        print_info "未找到perf工具，跳过性能分析"
        return
    fi

    local test_image="images/input_1.png"

    echo ""
    echo -e "${BLUE}性能分析结果:${NC}"

    # 使用perf进行性能分析
    perf stat -e cpu-clock,cycles,instructions,cache-misses \
              ./build/d1_wls_destriping "$test_image" 40 3 2>&1 | grep -E "(cpu-clock|cycles|instructions|cache-misses)"

    # 热点函数分析
    echo ""
    echo "热点函数分析:"
    perf record -F 99 -g -- ./build/d1_wls_destriping "$test_image" 40 3 > /dev/null 2>&1
    perf report --stdio | head -20
    rm -f perf.data
}

# 生成优化报告
generate_report() {
    print_step "生成优化报告..."

    local report_file="optimization_report_$(date +%Y%m%d_%H%M%S).txt"

    {
        echo "1D-WLS 算法优化报告"
        echo "生成时间: $(date)"
        echo "========================================"
        echo ""
        echo "系统信息:"
        uname -a
        echo "CPU: $(grep 'model name' /proc/cpuinfo | head -1 | cut -d: -f2 | sed 's/^[ \t]*//')"
        echo "内存: $(free -h | grep '^Mem:' | awk '{print $2}')"
        echo ""
        echo "编译器信息:"
        g++ --version | head -1
        echo ""
        echo "OpenCV版本:"
        pkg-config --modversion opencv4 2>/dev/null || pkg-config --modversion opencv
        echo ""
    } > "$report_file"

    print_info "优化报告已保存到: $report_file"
}

# 主函数
main() {
    print_header

    case "${1:-all}" in
        "compiler")
            test_compiler_optimizations
            ;;
        "algorithm")
            test_algorithm_parameters
            ;;
        "memory")
            test_memory_usage
            ;;
        "profile")
            performance_profiling
            ;;
        "report")
            generate_report
            ;;
        "all")
            test_compiler_optimizations
            test_algorithm_parameters
            test_memory_usage
            performance_profiling
            generate_report
            ;;
        *)
            echo "使用方法: $0 [compiler|algorithm|memory|profile|report|all]"
            ;;
    esac
}

main "$@"
