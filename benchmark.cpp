/**
 * @file benchmark.cpp
 * @brief 1D-WLS 算法性能基准测试程序
 *
 * 专门用于性能测试，不显示图像窗口
 */

#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <opencv2/opencv.hpp>
#include "d1_wls_destriping.h"

struct BenchmarkResult {
    std::string image_name;
    int width;
    int height;
    double lambda;
    int iterations;
    double processing_time; // 毫秒
    double psnr; // 如果有ground truth
};

class Benchmark {
public:
    static std::vector<BenchmarkResult> runBenchmark(const std::string& imagePath,
                                                    const std::vector<double>& lambdas,
                                                    const std::vector<int>& iterations) {
        std::vector<BenchmarkResult> results;

        // 读取和预处理图像
        cv::Mat im = cv::imread(imagePath, cv::IMREAD_UNCHANGED);
        if (im.empty()) {
            std::cerr << "错误: 无法读取图像 " << imagePath << std::endl;
            return results;
        }

        // 转换为灰度图
        cv::Mat gray;
        if (im.channels() == 3) {
            cv::cvtColor(im, gray, cv::COLOR_BGR2GRAY);
        } else {
            gray = im.clone();
        }

        // 转换为double类型
        cv::Mat input;
        gray.convertTo(input, CV_64F);

        std::cout << "开始基准测试..." << std::endl;
        std::cout << "图像: " << imagePath << " (" << input.cols << "x" << input.rows << ")" << std::endl;
        std::cout << "测试组合数: " << lambdas.size() * iterations.size() << std::endl;
        std::cout << std::endl;

        for (double lambda : lambdas) {
            for (int iter : iterations) {
                // 预热运行
                D1WLSDestriping::destripe(input, lambda, iter);

                // 正式计时
                auto start = std::chrono::high_resolution_clock::now();

                cv::Mat destriped = D1WLSDestriping::destripe(input, lambda, iter);

                auto end = std::chrono::high_resolution_clock::now();
                auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);

                // 计算PSNR（如果需要的话）
                double psnr = 0.0; // 这里可以添加PSNR计算

                BenchmarkResult result = {
                    imagePath,
                    input.cols,
                    input.rows,
                    lambda,
                    iter,
                    duration.count() / 1000.0, // 转换为毫秒
                    psnr
                };

                results.push_back(result);

                std::cout << "Lambda: " << lambda << ", 迭代: " << iter
                         << ", 时间: " << result.processing_time << " ms" << std::endl;
            }
        }

        return results;
    }

    static void printResults(const std::vector<BenchmarkResult>& results) {
        std::cout << std::endl;
        std::cout << "===============================================" << std::endl;
        std::cout << "                基准测试结果" << std::endl;
        std::cout << "===============================================" << std::endl;
        std::cout << "图像名称, 宽度, 高度, Lambda, 迭代次数, 处理时间(ms), FPS" << std::endl;
        std::cout << "---------------------------------------------------------------" << std::endl;

        for (const auto& result : results) {
            double fps = 1000.0 / result.processing_time;
            std::cout << result.image_name << ", "
                     << result.width << ", "
                     << result.height << ", "
                     << result.lambda << ", "
                     << result.iterations << ", "
                     << result.processing_time << ", "
                     << fps << std::endl;
        }

        // 计算统计信息
        if (!results.empty()) {
            double total_time = 0.0;
            double min_time = results[0].processing_time;
            double max_time = results[0].processing_time;

            for (const auto& result : results) {
                total_time += result.processing_time;
                min_time = std::min(min_time, result.processing_time);
                max_time = std::max(max_time, result.processing_time);
            }

            double avg_time = total_time / results.size();

            std::cout << std::endl;
            std::cout << "统计信息:" << std::endl;
            std::cout << "平均处理时间: " << avg_time << " ms" << std::endl;
            std::cout << "最快处理时间: " << min_time << " ms" << std::endl;
            std::cout << "最慢处理时间: " << max_time << " ms" << std::endl;
            std::cout << "平均FPS: " << 1000.0 / avg_time << std::endl;
        }
    }
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "用法: " << argv[0] << " <图像路径> [lambda1 lambda2 ...] [iter1 iter2 ...]" << std::endl;
        std::cout << "示例: " << argv[0] << " images/input_1.png 20 40 60 1 3 5" << std::endl;
        return 1;
    }

    std::string imagePath = argv[1];

    // 默认参数
    std::vector<double> lambdas = {20.0, 40.0, 60.0};
    std::vector<int> iterations = {1, 3, 5};

    // 解析lambda参数
    if (argc > 2) {
        lambdas.clear();
        int i = 2;
        while (i < argc && std::string(argv[i]).find_first_not_of("0123456789.") == std::string::npos) {
            lambdas.push_back(std::atof(argv[i]));
            i++;
        }

        // 解析迭代次数参数
        if (i < argc) {
            iterations.clear();
            while (i < argc) {
                iterations.push_back(std::atoi(argv[i]));
                i++;
            }
        }
    }

    // 运行基准测试
    auto results = Benchmark::runBenchmark(imagePath, lambdas, iterations);

    // 打印结果
    Benchmark::printResults(results);

    return 0;
}
