/**
 * @file d1_wls_destriping.cpp
 * @brief 1D-WLS 去条纹算法实现
 */

#include "d1_wls_destriping.h"
#include <algorithm>
#include <numeric>

// 主去条纹函数
cv::Mat D1WLSDestriping::destripe(const cv::Mat& input, double lambda, int iter) {
    // 将图像归一化到[0, 1]范围
    double initialFactor;
    cv::minMaxLoc(input, nullptr, &initialFactor);
    
    cv::Mat L;
    input.convertTo(L, CV_64F);
    L = L / initialFactor;
    
    int hei = L.rows;
    int wid = L.cols;
    cv::Mat u = L.clone();
    
    // 迭代处理
    for (int t = 0; t < iter; t++) {
        // 计算边缘指示器
        cv::Mat Dire;
        double miu;
        edgeIndicator(u, 0.3, Dire, miu);
        
        // 计算噪声标准差
        double sigma_n = getSigma(u);
        
        // 对每一行进行水平平滑
        cv::Mat w = cv::Mat::ones(1, wid, CV_64F);
        for (int k = 0; k < hei; k++) {
            cv::Mat row = u.row(k).clone();
            cv::Mat smoothed = fGHS(row, w, lambda, 2 * sigma_n);
            smoothed.copyTo(u.row(k));
        }
        
        // 加权局部线性滤波
        u = weightedLocalLinearFilter(u, L, Dire, hei / 6, 0.01);
    }
    
    // 输出结果
    cv::Mat OUT = u * initialFactor;
    return OUT;
}

// 线性投影函数，用于可视化
cv::Mat D1WLSDestriping::linearProjection(const cv::Mat& input) {
    cv::Mat im;
    input.convertTo(im, CV_64F);
    
    // 计算上下界（2%和98%分位数）
    std::vector<double> pixels;
    for (int i = 0; i < im.rows; i++) {
        for (int j = 0; j < im.cols; j++) {
            pixels.push_back(im.at<double>(i, j));
        }
    }
    std::sort(pixels.begin(), pixels.end());
    
    double down_bound = pixels[static_cast<int>(pixels.size() * 0.02)];
    double up_bound = pixels[static_cast<int>(pixels.size() * 0.98)];
    
    // 裁剪并归一化
    cv::Mat result = im.clone();
    for (int i = 0; i < result.rows; i++) {
        for (int j = 0; j < result.cols; j++) {
            double& val = result.at<double>(i, j);
            if (val <= down_bound) val = down_bound;
            if (val >= up_bound) val = up_bound;
        }
    }
    
    double minVal, maxVal;
    cv::minMaxLoc(result, &minVal, &maxVal);
    result = (result - minVal) / (maxVal - minVal) * 255.0;
    
    cv::Mat output;
    result.convertTo(output, CV_8U);
    return output;
}

// 水平边缘保持平滑
cv::Mat D1WLSDestriping::fGHS(const cv::Mat& g, const cv::Mat& w, double lambda, double sigma_n) {
    int wid = g.cols;
    
    // 计算差分
    std::vector<double> gVec(wid), wVec(wid);
    for (int i = 0; i < wid; i++) {
        gVec[i] = g.at<double>(0, i);
        wVec[i] = w.at<double>(0, i);
    }
    
    // 计算权重
    std::vector<double> dg(wid - 1);
    for (int i = 0; i < wid - 1; i++) {
        double diff = gVec[i + 1] - gVec[i];
        dg[i] = std::exp(-diff * diff / (sigma_n * sigma_n));
    }
    
    // 构建三对角矩阵系数
    std::vector<double> a(wid), b(wid), c(wid), f(wid);
    
    for (int i = 0; i < wid; i++) {
        double left = (i > 0) ? dg[i - 1] : 0.0;
        double right = (i < wid - 1) ? dg[i] : 0.0;
        
        a[i] = -lambda * left;
        c[i] = -lambda * right;
        b[i] = wVec[i] + lambda * (left + right);
        f[i] = wVec[i] * gVec[i];
    }
    
    // 求解三对角系统
    std::vector<double> u = linearInverseOperator(a, b, c, f);
    
    // 转换回Mat
    cv::Mat result(1, wid, CV_64F);
    for (int i = 0; i < wid; i++) {
        result.at<double>(0, i) = u[i];
    }
    return result;
}

// 三对角矩阵求解器（Thomas算法）
std::vector<double> D1WLSDestriping::linearInverseOperator(std::vector<double>& a, 
                                                            std::vector<double>& b, 
                                                            std::vector<double>& c, 
                                                            std::vector<double>& f) {
    int n = a.size();
    std::vector<double> u(n);
    
    // 前向消元
    for (int k = 0; k < n; k++) {
        if (k == 0) {
            c[k] = c[k] / b[k];
            f[k] = f[k] / b[k];
        } else {
            double denom = b[k] - c[k - 1] * a[k];
            c[k] = c[k] / denom;
            f[k] = (f[k] - f[k - 1] * a[k]) / denom;
        }
    }
    
    // 回代
    for (int k = n - 1; k >= 0; k--) {
        if (k == n - 1) {
            u[k] = f[k];
        } else {
            u[k] = f[k] - c[k] * u[k + 1];
        }
    }
    
    return u;
}

// 计算边缘指示器
void D1WLSDestriping::edgeIndicator(const cv::Mat& L, double xi, cv::Mat& Dire, double& m) {
    int r = 5;
    
    // 计算垂直方向的均值和方差
    cv::Mat Mean = verticalBoxfilter(L, r);
    cv::Mat L2 = L.mul(L);
    cv::Mat Mean2 = verticalBoxfilter(L2, r);
    cv::Mat Var = Mean2 - Mean.mul(Mean);
    
    // 计算平均方差
    m = cv::mean(Var)[0];
    
    // 计算边缘指示器
    Dire = cv::Mat(L.size(), CV_64F);
    for (int i = 0; i < L.rows; i++) {
        for (int j = 0; j < L.cols; j++) {
            Dire.at<double>(i, j) = std::exp(-Var.at<double>(i, j) / (xi * m)) + 1e-10;
        }
    }
}

// 加权局部线性滤波
cv::Mat D1WLSDestriping::weightedLocalLinearFilter(const cv::Mat& x, const cv::Mat& y, 
                                                    const cv::Mat& w, int r, double eps) {
    cv::Mat ww = verticalBoxfilter(w, r);
    cv::Mat wx = verticalBoxfilter(w.mul(x), r);
    wx = wx / ww;
    cv::Mat wy = verticalBoxfilter(w.mul(y), r);
    wy = wy / ww;
    cv::Mat xwy = verticalBoxfilter(w.mul(x).mul(y), r);
    xwy = xwy / ww;
    cv::Mat wxx = verticalBoxfilter(w.mul(x).mul(x), r);
    wxx = wxx / ww;
    
    cv::Mat a = (xwy - wx.mul(wy) + eps) / (wxx - wx.mul(wx) + eps);
    cv::Mat b = wy - wx.mul(a);
    
    cv::Mat mean_a = verticalBoxfilter(a, r);
    cv::Mat mean_b = verticalBoxfilter(b, r);
    
    cv::Mat u = (y - mean_b) / mean_a;
    return u;
}

// 垂直方向盒式滤波
cv::Mat D1WLSDestriping::verticalBoxfilter(const cv::Mat& I, int r) {
    int hei = I.rows;
    int wid = I.cols;
    
    // 计算归一化因子
    cv::Mat ones = cv::Mat::ones(hei, 1, CV_64F);
    cv::Mat Nv = D1boxfilter(ones, r);
    
    cv::Mat mI = cv::Mat::zeros(hei, wid, CV_64F);
    
    for (int k = 0; k < wid; k++) {
        cv::Mat col = I.col(k).clone();
        cv::Mat filtered = D1boxfilter(col, r);
        for (int i = 0; i < hei; i++) {
            mI.at<double>(i, k) = filtered.at<double>(i, 0) / Nv.at<double>(i, 0);
        }
    }
    
    return mI;
}

// 一维盒式滤波
cv::Mat D1WLSDestriping::D1boxfilter(const cv::Mat& I, int r) {
    int lth = I.rows;
    cv::Mat imDst = cv::Mat::zeros(lth, 1, CV_64F);
    
    // 计算累积和
    cv::Mat imCum = cv::Mat::zeros(lth, 1, CV_64F);
    imCum.at<double>(0, 0) = I.at<double>(0, 0);
    for (int i = 1; i < lth; i++) {
        imCum.at<double>(i, 0) = imCum.at<double>(i - 1, 0) + I.at<double>(i, 0);
    }
    
    // 前r+1个元素
    for (int i = 0; i <= r && i < lth; i++) {
        int idx = i + r;
        if (idx < lth) {
            imDst.at<double>(i, 0) = imCum.at<double>(idx, 0);
        } else {
            imDst.at<double>(i, 0) = imCum.at<double>(lth - 1, 0);
        }
    }
    
    // 中间元素
    for (int i = r + 1; i < lth - r; i++) {
        imDst.at<double>(i, 0) = imCum.at<double>(i + r, 0) - imCum.at<double>(i - r - 1, 0);
    }
    
    // 最后r个元素
    for (int i = std::max(r + 1, lth - r); i < lth; i++) {
        imDst.at<double>(i, 0) = imCum.at<double>(lth - 1, 0) - imCum.at<double>(i - r - 1, 0);
    }
    
    return imDst;
}

// 计算噪声标准差（MAD估计）
double D1WLSDestriping::getSigma(const cv::Mat& I) {
    std::vector<double> dx;
    
    for (int i = 0; i < I.rows; i++) {
        for (int j = 0; j < I.cols - 1; j++) {
            dx.push_back(I.at<double>(i, j + 1) - I.at<double>(i, j));
        }
    }
    
    // 计算中位数
    std::sort(dx.begin(), dx.end());
    double median_dx = dx[dx.size() / 2];
    
    // 计算MAD
    std::vector<double> abs_diff;
    for (double val : dx) {
        abs_diff.push_back(std::abs(val - median_dx));
    }
    std::sort(abs_diff.begin(), abs_diff.end());
    double mad = abs_diff[abs_diff.size() / 2];
    
    return 1.4826 * mad;
}

