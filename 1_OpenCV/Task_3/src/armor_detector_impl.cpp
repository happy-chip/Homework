#include <opencv2/opencv.hpp>
#include<vector>
#include<algorithm>
#include<cmath>

namespace{

    struct Light{
        cv::RotatedRect rect;
        cv::Point2f top;
        cv::Point2f bottom;
        cv::Point2f center;
        float length=0.0f;
        float width=0.0f;
        float tilt_angle=0.0f;
        int color=0;
    };

    struct Armor{
        Light left;
        Light right;
        std::vector<cv::Point2f>corners;
    };
//四角点计算
    void computeLightGeometry(Light& l){
        cv::Point2f pts[4];
        l.rect.points(pts);

        std::sort(pts,pts+4,[](const cv::Point2f& a,const cv::Point2f& b){
            return a.y<b.y;
        });

        l.top=(pts[0]+pts[1])*0.5f;
        l.bottom=(pts[2]+pts[3])*0.5f;
        l.center=l.rect.center;

        l.length=cv::norm(l.top-l.bottom);
        l.width=cv::norm(pts[0]-pts[1]);

        float dx=std::fabs(l.top.x-l.bottom.x);
        float dy=std::fabs(l.top.y-l.bottom.y);
        l.tilt_angle=std::atan2(dx,dy);
    }
//单灯条几何筛选
    bool IsLight(const Light& l){
        float ratio=l.width/l.length;

        if(l.length<8.0f)return false;
        if(l.width<1.5f)return false;
        if(l.rect.size.area()<100.0f)return false;
        if(ratio<0.03f||ratio>0.65f)return false;
        if(l.tilt_angle>CV_PI/3.0f)return false;

        return true;
    }
//颜色筛选，判断
int judgeColor(const cv::Mat& bgr,
               const std::vector<cv::Point>& contour,
               const cv::Rect& rect) {
    cv::Rect img_rect(0, 0, bgr.cols, bgr.rows);
    if ((rect & img_rect) != rect) return 0;

    long long sum_r = 0;
    long long sum_b = 0;
    int count = 0;

    for (int y = rect.y; y < rect.y + rect.height; ++y) {
        for (int x = rect.x; x < rect.x + rect.width; ++x) {
            if (cv::pointPolygonTest(contour,
                                     cv::Point2f(x + 0.5f, y + 0.5f),
                                     false) >= 0) {
                const cv::Vec3b& p = bgr.at<cv::Vec3b>(y, x);
                sum_b += p[0];
                sum_r += p[2];
                ++count;
            }
        }
    }

    if (count < 3) return 0;

    long long diff = sum_r - sum_b;
    if (diff > count * 50LL) return 1;
    if (diff < -count * 50LL) return 2;
    return 0;
}
//提取灯条
    std::vector<Light> FindLights(const cv::Mat& bgr,const cv::Mat& binary){
        std::vector<std::vector<cv::Point>>contours;
        cv::findContours(binary,contours,cv::RETR_EXTERNAL,cv::CHAIN_APPROX_SIMPLE);

        std::vector<Light>lights;

        for(const auto& c : contours){
            if(c.size()<4)continue;

            Light l;
            l.rect=cv::minAreaRect(c);
            computeLightGeometry(l);

            if(!IsLight(l))continue;
            l.color=judgeColor(bgr,c,l.rect.boundingRect());
            if(l.color==0)continue;
            lights.push_back(l);
        }
        return lights;
    }
//拦截中间灯条    
    bool ContainLight(const Light& a,
                        const Light& b,
                        const std::vector<Light>&lights)
        {std::vector<cv::Point2f>pts={a.top,a.bottom,b.top,b.bottom};
         cv::Rect2f box=cv::boundingRect(pts);
         
         for(const auto&l: lights){
            if(&l==&a||&l==&b)continue;
            if(box.contains(l.top)||
               box.contains(l.bottom)||
               box.contains(l.center)){
                return true;
               }
         }               
        return false;
    }
//几何约束配对
   bool IsArmorPair(const Light& a, const Light& b) {
    if (a.color != b.color) return false;

    // 灯条倾角差放宽到 60°
    float tilt_diff = std::fabs(a.tilt_angle - b.tilt_angle);
    if (tilt_diff > 60.0f * CV_PI / 180.0f) return false;

    // 长度相似度放宽到 0.25
    float len_ratio = std::min(a.length, b.length) /
                      std::max(a.length, b.length);
    if (len_ratio < 0.25f) return false;

    // 中心距比放宽
    float avg_len = (a.length + b.length) * 0.5f;
    float dist = cv::norm(a.center - b.center);
    float dist_ratio = dist / avg_len;
    if (dist_ratio < 0.2f || dist_ratio > 8.0f) return false;

    // 整体宽高比放宽
    float armor_w = std::fabs(a.center.x - b.center.x);
    float wh_ratio = armor_w / avg_len;
    if (wh_ratio < 0.1f || wh_ratio > 7.0f) return false;

    // 中心连线倾角放宽到 75°
    float dx = std::fabs(a.center.x - b.center.x);
    float dy = std::fabs(a.center.y - b.center.y);
    float line_angle = std::atan2(dy, dx);
    if (line_angle > 75.0f * CV_PI / 180.0f) return false;

    return true;
}
//构造四角点
    Armor makeArmor(Light a,Light b){
        if(a.center.x>b.center.x){
            std::swap(a,b);
        }

        Armor armor;
        armor.left=a;
        armor.right=b;
        armor.corners={a.top,a.bottom,b.bottom,b.top};
        return armor;
    }

}
//namespace
//对外唯一接口
std::vector<std::vector<cv::Point2i>>Detect(const cv::Mat& bgr){
    std::vector<std::vector<cv::Point2i>>result;
    if(bgr.empty())return result;

    cv::Mat gray,binary;
    cv::cvtColor(bgr,gray,cv::COLOR_BGR2GRAY);

    cv::Mat kernel=cv::getStructuringElement(cv::MORPH_CROSS,cv::Size(3,3));
   // cv::GaussianBlur(gray,gray,cv::Size(1,1),0);
    cv::inRange(gray,cv::Scalar(160),cv::Scalar(255),binary);
    cv::morphologyEx(binary,binary,cv::MORPH_OPEN,kernel);

    std::vector<Light> lights=FindLights(bgr,binary);
    if(lights.empty())return result;

    int n=static_cast<int>(lights.size());

    for(int i=0;i<n;++i){
        for(int j=i+1;j<n;++j){
            if(ContainLight(lights[i],lights[j],lights))continue;
            if(!IsArmorPair(lights[i],lights[j]))continue;

            Armor armor=makeArmor(lights[i],lights[j]);

            std::vector<cv::Point2i>corners(4);
            for(int k=0;k<4;++k){
                corners[k]=cv::Point2i(
                    cvRound(armor.corners[k].x),
                    cvRound(armor.corners[k].y)
                );
            }
            result.push_back(corners);
        }
    }
    return result;
}
