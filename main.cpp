/**
 * @file main.cpp
 * @brief 1D-WLS 去条纹算法演示程序
 * 
 * 读取带有条纹噪声的红外图像并进行去噪处理
 */

#include <iostream>
#include <string>
#include <opencv2/opencv.hpp>
#include "d1_wls_destriping.h"

int main(int argc, char* argv[]) {
    std::cout << "\n  **********  D1-WLS Destriping Demo  **********\n" << std::endl;
    std::cout << "  该程序读取带有条纹噪声的红外图像" << std::endl;
    std::cout << "  使用水平和垂直方向的1D滤波器去除条纹噪声" << std::endl;
    std::cout << "  将显示去噪后的图像和提取的条纹噪声\n" << std::endl;

    // 解析命令行参数
    std::string inputPath;
    double lambda = 40.0;  // 默认平滑参数
    int iter = 3;          // 默认迭代次数

    if (argc > 1) {
        inputPath = argv[1];
    } else {
        inputPath = "images/input_2.png";  // 默认图像
    }

    if (argc > 2) {
        lambda = std::atof(argv[2]);
    }

    if (argc > 3) {
        iter = std::atoi(argv[3]);
    }

    std::cout << "参数设置:" << std::endl;
    std::cout << "  图像路径: " << inputPath << std::endl;
    std::cout << "  Lambda: " << lambda << std::endl;
    std::cout << "  迭代次数: " << iter << std::endl;

    // 读取图像
    cv::Mat im = cv::imread(inputPath, cv::IMREAD_UNCHANGED);
    if (im.empty()) {
        std::cerr << "错误: 无法读取图像 " << inputPath << std::endl;
        return -1;
    }

    std::cout << "正在读取图像: " << inputPath << std::endl;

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

    // 执行去条纹处理
    std::cout << "正在执行D1-WLS去条纹处理..." << std::endl;

    cv::Mat destriped = D1WLSDestriping::destripe(input, lambda, iter);

    // 计算条纹噪声
    cv::Mat stripe = input - destriped;

    // 显示结果
    cv::Mat originalDisplay = D1WLSDestriping::linearProjection(input);
    cv::Mat destripedDisplay = D1WLSDestriping::linearProjection(destriped);
    cv::Mat stripeDisplay = D1WLSDestriping::linearProjection(stripe);

    cv::imshow("原始带噪图像", originalDisplay);
    cv::imshow("去条纹后图像", destripedDisplay);
    cv::imshow("提取的条纹噪声", stripeDisplay);

    // 保存结果
    cv::imwrite("output_destriped.png", destripedDisplay);
    cv::imwrite("output_stripe.png", stripeDisplay);
    std::cout << "结果已保存: output_destriped.png, output_stripe.png" << std::endl;

    std::cout << "按任意键退出..." << std::endl;
    cv::waitKey(0);

    return 0;
}

