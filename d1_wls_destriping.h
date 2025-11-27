/**
 * @file d1_wls_destriping.h
 * @brief 1D-WLS 去条纹算法头文件
 * 
 * 基于加权最小二乘的红外图像条纹噪声去除算法
 */

#ifndef D1_WLS_DESTRIPING_H
#define D1_WLS_DESTRIPING_H

#include <opencv2/opencv.hpp>
#include <vector>
#include <cmath>

/**
 * @brief 1D-WLS 去条纹类
 */
class D1WLSDestriping {
public:
    /**
     * @brief 主要去条纹函数
     * @param input 输入图像 (CV_64F)
     * @param lambda 平滑参数，默认40
     * @param iter 迭代次数，默认3
     * @return 去条纹后的图像
     */
    static cv::Mat destripe(const cv::Mat& input, double lambda = 40.0, int iter = 3);

    /**
     * @brief 线性投影，用于显示（将图像映射到0-255）
     * @param input 输入图像
     * @return 8位图像
     */
    static cv::Mat linearProjection(const cv::Mat& input);

private:
    /**
     * @brief 水平边缘保持平滑
     */
    static cv::Mat fGHS(const cv::Mat& g, const cv::Mat& w, double lambda, double sigma_n);

    /**
     * @brief 三对角矩阵求解器（高斯消元法）
     */
    static std::vector<double> linearInverseOperator(std::vector<double>& a, 
                                                      std::vector<double>& b, 
                                                      std::vector<double>& c, 
                                                      std::vector<double>& f);

    /**
     * @brief 计算边缘指示器
     */
    static void edgeIndicator(const cv::Mat& L, double xi, cv::Mat& Dire, double& m);

    /**
     * @brief 加权局部线性滤波
     */
    static cv::Mat weightedLocalLinearFilter(const cv::Mat& x, const cv::Mat& y, 
                                              const cv::Mat& w, int r, double eps);

    /**
     * @brief 垂直方向盒式滤波
     */
    static cv::Mat verticalBoxfilter(const cv::Mat& I, int r);

    /**
     * @brief 一维盒式滤波
     */
    static cv::Mat D1boxfilter(const cv::Mat& I, int r);

    /**
     * @brief 计算噪声标准差估计
     */
    static double getSigma(const cv::Mat& I);
};

#endif // D1_WLS_DESTRIPING_H

