#include"include.hpp"

using namespace cv;
using namespace std;

static string shapeNameOf(const vector<Point>& contour)
{
    vector<Point> poly;
    approxPolyDP(contour, poly, 0.02 * arcLength(contour, true), true);
    int edges = static_cast<int>(poly.size());

    if (edges == 3) return "Triangle";

    if (edges == 4) {
        Rect r = boundingRect(poly);
        double ratio = static_cast<double>(r.width) / max(1, r.height);
        return (ratio >= 0.95 && ratio <= 1.05) ? "Square" : "Rectangle";
    }

    if (edges == 5) return "Pentagon";
    if (edges == 6) return "Hexagon";
    return "Circle";         
}

int main()
{
    Mat image = imread("input/shapes.png");
    if (image.empty()) {
        cerr << "无法读取 input/shapes.png\n";
        return 1;
    }

    Mat gray, binary;
    cvtColor(image, gray, COLOR_BGR2GRAY);
    threshold(gray, binary, 250, 255, THRESH_BINARY_INV);

    //    找轮廓。深红大圆和右下角三角形在图中相连，直接找轮廓会把它们
    //    当成一个整体（三角形就没有标注了）。做法：先轻微腐蚀断开粘连，
    //    再膨胀回原尺寸、在原二值图里重新提取精确轮廓（面积不受影响）。
    Mat kernel = getStructuringElement(MORPH_ELLIPSE, Size(3, 3));
    Mat eroded;
    erode(binary, eroded, kernel, Point(-1, -1), 1);
    vector<vector<Point>> seeds;
    findContours(eroded, seeds, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);

    struct ShapeInfo {
        vector<Point> contour;
        Rect box;
        double area;
        string name;
    };

    vector<ShapeInfo> shapes;
    shapes.reserve(seeds.size());
    double largestArea = 0.0;

    for (const auto& seed : seeds) {
        if (contourArea(seed) < 50.0) continue;

        Mat mask = Mat::zeros(binary.size(), CV_8U);
        drawContours(mask, vector<vector<Point>>{ seed }, -1, Scalar(255), FILLED);
        dilate(mask, mask, kernel, Point(-1, -1), 1);   // 还原到原尺寸
        Mat region;
        bitwise_and(binary, mask, region);

        vector<vector<Point>> sub;
        findContours(region, sub, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
        vector<Point> best;
        double area = 0.0;
        for (const auto& s : sub) {
            double a = contourArea(s);
            if (a > area) { area = a; best = s; }
        }
        if (area < 50.0) continue;   // 忽略抗锯齿产生的极小噪点

        shapes.push_back({ best, boundingRect(best), area, shapeNameOf(best) });
        largestArea = max(largestArea, area);
    }

    // 3. 两个滑动条：面积下限 / 面积上限
    int maxLimit = max(1, static_cast<int>(ceil(largestArea)));
    int minValue = 0;
    int maxValue = maxLimit;

    const string win = "Part2 - Area Filter";
    namedWindow(win, WINDOW_NORMAL);              // 允许调整窗口大小
    createTrackbar("Min area", win, &minValue, maxLimit, nullptr);
    createTrackbar("Max area", win, &maxValue, maxLimit, nullptr);
    resizeWindow(win, 700, 520);                   // 调小窗口
    moveWindow(win, 20, 20);                       // 放到左上角

  

    Mat frame;

    while (true) {
        int lo = getTrackbarPos("Min area", win);
        int hi = getTrackbarPos("Max area", win);
        if (lo > hi) swap(lo, hi);

        frame = image.clone();
        int shown = 0;

        for (const auto& s : shapes) {
            if (s.area < lo || s.area > hi) continue;
            ++shown;

            // 画红色轮廓
            drawContours(frame, vector<vector<Point>>{ s.contour },
                         -1, Scalar(0, 0, 255), 2, LINE_AA);

            // 标注“形状: 面积”
            string label = s.name + ": " + to_string(static_cast<int>(s.area));
            Point org(s.box.x, max(15, s.box.y - 8));

            // 白色描边保证深色图形上也能看清
            putText(frame, label, org + Point(1, 1),
                    FONT_HERSHEY_SIMPLEX, 0.5, Scalar(255, 255, 255), 3, LINE_AA);
            putText(frame, label, org,
                    FONT_HERSHEY_SIMPLEX, 0.5, Scalar(0, 0, 255), 1, LINE_AA);
        }

        string info = "Range: " + to_string(lo) + " - " + to_string(hi) +
                      "   Count: " + to_string(shown) +
                      "   [q] save & exit";
        // 提示信息只画在显示用的副本上，不写进最终保存的结果图
        Mat display = frame.clone();
        putText(display, info, Point(10, 25),
                FONT_HERSHEY_SIMPLEX, 0.6, Scalar(0, 0, 255), 2, LINE_AA);

        imshow(win, display);

        int key = waitKey(30) & 0xFF;
        if (key == 'q' || key == 'Q' || key == 27) break;          // q / Esc 退出
        if (getWindowProperty(win, WND_PROP_VISIBLE) < 1) break;   // 点窗口 X 也能退出
    }

    imwrite("output/part2_contour_area.png", frame);
    destroyAllWindows();
    return 0;
}
