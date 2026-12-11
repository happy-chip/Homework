
#include "include.hpp"

using namespace cv;
using namespace std;

int main()
{

    string input_path = "input/coins.png";
    Mat img = imread(input_path);
    if (img.empty())
    {
        cerr << "无法读取图片！检查路径" << endl;
        return -1;
    }

    Mat gray;
    cvtColor(img, gray, COLOR_BGR2GRAY);
    GaussianBlur(gray, gray, Size(13, 13), 0);

    vector<Vec3f> circles;
    HoughCircles(gray, circles, HOUGH_GRADIENT,
                 1.2,   // dp
                 45,    // minDist 两个圆心最小距离
                 100,   // param1 Canny高阈值
                 30,    // param2 累加阈值
                 20,    // minRadius
                 60);   // maxRadius

    Mat result = img.clone();
    int idx = 1;
    for (const Vec3f &c : circles)
    {
        Point center(cvRound(c[0]), cvRound(c[1]));
        int r = cvRound(c[2]);

        // 画外圈紫色、圆心绿色
        circle(result, center, r, Scalar(255, 0, 255), 3);
        circle(result, center, 3, Scalar(0, 255, 0), -1);

        // 裁剪硬币，防止越界
        Rect box(center.x - r, center.y - r, 2 * r, 2 * r);
        box &= Rect(0, 0, img.cols, img.rows);
        Mat crop = img(box);

        ostringstream oss;
        oss << "output/part1_coin_" << setw(2) << setfill('0') << idx << ".png";
        imwrite(oss.str(), crop);
        idx++;
    }

    imwrite("output/part1_result_hough.png", result);
    imshow("result",result);
    waitKey(0);
    destroyAllWindows();
    return 0;
}





    
