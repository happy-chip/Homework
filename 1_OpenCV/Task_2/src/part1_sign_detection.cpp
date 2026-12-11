#include"include.hpp"
using namespace cv;
using namespace std;

// 把 minAreaRect 的四个点排成 左上、右上、右下、左下
vector<Point2f> orderPoints(const vector<Point2f>& pts)
{
    vector<Point2f> v = pts;
    sort(v.begin(), v.end(), [](const Point2f& a, const Point2f& b){ return a.x + a.y < b.x + b.y; });
    Point2f tl = v[0], br = v[3];
    sort(v.begin(), v.end(), [](const Point2f& a, const Point2f& b){ return a.x - a.y < b.x - b.y; });
    Point2f bl = v[0], tr = v[3];
    return {tl, tr, br, bl};
}

// 颜色分割 -> 找最大轮廓 -> 最小外接矩形 -> 透视变换拉正
bool extractSign(const Mat& img, const Scalar& lo, const Scalar& hi,
                 Mat& rectified, vector<Point2f>& box, const string& tag)
{
    Mat hsv, binary;
    cvtColor(img, hsv, COLOR_BGR2HSV);
    inRange(hsv, lo, hi, binary);

    // 闭运算补文字镂空，开运算去噪点
    // 开运算核用 7x7（比闭运算大）：断开绿牌与旁边树林之间的细连接，避免框把树林一起包进去
    Mat kernel = getStructuringElement(MORPH_RECT, Size(5, 5));
    Mat openKernel = getStructuringElement(MORPH_RECT, Size(7, 7));
    morphologyEx(binary, binary, MORPH_CLOSE, kernel, Point(-1, -1), 2);
    morphologyEx(binary, binary, MORPH_OPEN, openKernel, Point(-1, -1), 1);

    // 取面积最大的连通域作为指示牌
    vector<vector<Point>> contours;
    findContours(binary, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE);
    double maxArea = 0;
    vector<Point> best;
    for (auto& c : contours)
    {
        double area = contourArea(c);
        if (area > maxArea) { maxArea = area; best = c; }
    }
    if (maxArea < 3000)
    {
        cerr << tag << " 未找到足够大的区域，最大面积=" << maxArea << endl;
        return false;
    }

    RotatedRect rect = minAreaRect(best);
    Point2f p[4];
    rect.points(p);
    box = orderPoints(vector<Point2f>(p, p + 4));

    double w = (norm(box[1] - box[0]) + norm(box[2] - box[3])) / 2.0;
    double h = (norm(box[3] - box[0]) + norm(box[2] - box[1])) / 2.0;
    if (w < h) // 保证是横向矩形
    {
        swap(box[0], box[1]); swap(box[2], box[3]); swap(w, h);
    }

    Point2f src[4] = {box[0], box[1], box[2], box[3]};
    Point2f dst[4] = {{0, 0}, {(float)w, 0}, {(float)w, (float)h}, {0, (float)h}};
    Mat M = getPerspectiveTransform(src, dst);
    warpPerspective(img, rectified, M, Size((int)w, (int)h));
    return true;
}

// 缩放到固定画布，仅用于拼对比图
Mat fitCanvas(const Mat& src, int W, int H)
{
    Mat out;
    double scale = min((double)W / src.cols, (double)H / src.rows);
    resize(src, out, Size(), scale, scale);
    Mat canvas(H, W, CV_8UC3, Scalar(245, 245, 245));
    out.copyTo(canvas(Rect((W - out.cols) / 2, (H - out.rows) / 2, out.cols, out.rows)));
    return canvas;
}

int main()
{
    // 实测调好的固定阈值（滑动条已在参数确定后移除）
    Scalar blueLo(95, 100, 60),  blueHi(135, 255, 255);
    // 绿牌 S 下限 190：树叶和牌子颜色接近，S=150 会把右上角树林连进来导致框过大，190 可彻底分开
    Scalar greenLo(38, 190, 90), greenHi(90, 255, 240);

    filesystem::create_directories("blue");
    filesystem::create_directories("green");

    for (int i = 1; i <= 3; i++)
    {
        string no = to_string(i);
        string path = "images/test" + no + ".png";
        Mat src = imread(path);
        if (src.empty())
        {
            cerr << "读取失败：" << path << endl;
            continue;
        }

        Mat framed = src.clone();
        Mat blue, green;
        vector<Point2f> blueBox, greenBox;
        bool okBlue  = extractSign(src, blueLo,  blueHi,  blue,  blueBox,  "test" + no + " 蓝牌");
        bool okGreen = extractSign(src, greenLo, greenHi, green, greenBox, "test" + no + " 绿牌");

        // 在原图上画矩形框（
        if (okBlue)
        {
            vector<Point> pts;
            for (auto& p : blueBox) pts.push_back(Point(cvRound(p.x), cvRound(p.y)));
            polylines(framed, vector<vector<Point>>{pts}, true, Scalar(0, 0, 255), 3);
            imwrite("blue/part1_blue_" + no + ".png", blue);
        }
        if (okGreen)
        {
            vector<Point> pts;
            for (auto& p : greenBox) pts.push_back(Point(cvRound(p.x), cvRound(p.y)));
            polylines(framed, vector<vector<Point>>{pts}, true, Scalar(0, 0, 255), 3);
            imwrite("green/part1_green_" + no + ".png", green);
        }
        Rect roi;
        if (okBlue)  for (auto& p : blueBox)  roi |= Rect(cvRound(p.x), cvRound(p.y), 1, 1);
        if (okGreen) for (auto& p : greenBox) roi |= Rect(cvRound(p.x), cvRound(p.y), 1, 1);
        Mat local = src.clone();
        if (roi.width > 0 && roi.height > 0)
        {
            roi.x = max(0, roi.x - 30);
            roi.y = max(0, roi.y - 70);   // 上方多留一点，露出黄色三角标
            roi.width  = min(src.cols - roi.x, roi.width + 60);
            roi.height = min(src.rows - roi.y, roi.height + 100);
            local = src(roi).clone();
        }

        // 把框点换算到局部图坐标系
        auto localPoints = [&](const vector<Point2f>& box) {
            vector<Point> pts;
            for (auto& p : box) pts.push_back(Point(cvRound(p.x) - roi.x, cvRound(p.y) - roi.y));
            return pts;
        };
        Mat resBlue = local.clone(), resGreen = local.clone();
        if (okBlue)  polylines(resBlue,  vector<vector<Point>>{localPoints(blueBox)},  true, Scalar(0, 0, 255), 2);
        if (okGreen) polylines(resGreen, vector<vector<Point>>{localPoints(greenBox)}, true, Scalar(0, 0, 255), 2);

        int W = 240, H = 200, titleH = 24;
        // 生成一格：顶部标题条 + 图像区（留边距，不压标题）
        auto makeCell = [&](const Mat& im, const string& title) {
            Mat header(titleH, W, CV_8UC3, Scalar(255, 255, 255));
            int base, tw = getTextSize(title, FONT_HERSHEY_SIMPLEX, 0.5, 1, &base).width;
            putText(header, title, Point((W - tw) / 2, 17), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(0, 0, 0), 1, LINE_AA);
            Mat imgArea = fitCanvas(im, W, H - titleH);
            Mat c;
            vconcat(header, imgArea, c);
            return c;
        };
        Mat blank = Mat::zeros(H - titleH, W, CV_8UC3) + Scalar(245, 245, 245);
        Mat cell[3][2];
        cell[0][0] = makeCell(local, "ORG");       cell[0][1] = makeCell(local, "ORG");
        cell[1][0] = makeCell(resBlue, "RESULT1"); cell[1][1] = makeCell(resGreen, "RESULT2");
        cell[2][0] = okBlue  ? makeCell(blue,  "INDICATOR1") : makeCell(blank, "INDICATOR1");
        cell[2][1] = okGreen ? makeCell(green, "INDICATOR2") : makeCell(blank, "INDICATOR2");

        Mat row1, row2, tmp, result;
        hconcat(cell[0][0], cell[1][0], tmp); hconcat(tmp, cell[2][0], row1);
        hconcat(cell[0][1], cell[1][1], tmp); hconcat(tmp, cell[2][1], row2);
        vconcat(row1, row2, result);
        imwrite("part1_result_" + no + ".png", result);

        cout << "test" << no << "：蓝牌=" << (okBlue ? "OK" : "失败")
             << " 绿牌=" << (okGreen ? "OK" : "失败") << endl;
    }
    return 0;
}
