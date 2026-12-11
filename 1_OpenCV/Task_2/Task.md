# Task_2

所有输入图像均放在 `images/` 文件夹下，蓝色、绿色指示牌分别保存到 `blue/`、`green/` 文件夹下，输出图像命名应标明内容。每一个子题目对应一个源文件与一个可执行文件。

## 一、蓝色与绿色指示牌提取

分别找出 `images/` 中 示牌和绿色3 张图片里的蓝色指指示牌，并将它们写入到 `blue/`、`green/` 两个文件夹中。

要求：
1. 用矩形框出指示牌。
2. 写入的指示牌需要尽量拉正。

运行结果如图：
![part1_result_example_1](part1_result_example_1.png)
![part1_result_example_2](part1_result_example_2.png)
![part1_result_example_3](part1_result_example_3.png)

## 建议目录结构

```bash
./
├── CMakeLists.txt
├── README.md
├── images/                         # 输入图像
│   ├── test1.png
│   ├── test2.png
│   └── test3.png
├── blue/                           # 蓝色指示牌输出
│   ├── part1_blue_1.png
│   ├── part1_blue_2.png
│   └── part1_blue_3.png
├── green/                          # 绿色指示牌输出
│   ├── part1_green_1.png
│   ├── part1_green_2.png
│   └── part1_green_3.png
├── include/
├── src/
│   └── part1_sign_detection.cpp
└── build/
    └── part1_sign_detection
```
过程：具体步骤
1. 转 HSV
把原图从 BGR 转成 HSV。颜色在 HSV 里更稳定，不容易受光照影响。
2. 颜色分割
用 inRange 按阈值分别提取蓝色和绿色，得到两张黑白掩膜：
蓝：H 95~135，S≥100，V≥60
绿：H 38~90，S≥190，V≥90
3. 形态学处理
闭运算（5×5，2 次）：把牌子上的文字镂空补上，让牌子变成完整一块
开运算（7×7，1 次）：去掉小噪点，并断开绿牌和旁边树林的细连接
4. 找最大连通域
findContours 找出所有色块，取面积最大的那个，就是指示牌。
5. 求外接矩形并拉正
minAreaRect 得到斜矩形的四个角点 → 排序成左上、右上、右下、左下 → 用 warpPerspective 把它映射成水平矩形。
6. 输出
原图上画框（红框蓝牌、绿框绿牌），拉正后的牌子分别存到 blue/、green/，再拼一张对照图便于检查。

收获：
熟悉交互式滑块的应用，进一步了解连通域，形态学处理相关知识。

问题：
1. 滑块找绿色牌的参数时不好找，由于后面的树和它连在一起，导致后面框起来的时候框太大了，最后让ai帮我解决，调整了一些参数。
2. 对基本流程不熟悉，知识理解不到位，比如形态学处理，连通域。
3. 显示出来的窗口大小不可调整，除非添加代码。

