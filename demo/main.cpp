//main.cpp

#include "sdk.h"
#include <iostream>

int main() {

    VideoSDK sdk(true); // debug ON

    sdk.setModelConfig("config_infer.txt");

    sdk.addSource("file:///home/nvidia/video1.mp4");
    sdk.addSource("file:///home/nvidia/video2.mp4");

    sdk.setCallback([](const std::vector<Detection>& detections) {

        std::cout << "[CALLBACK] detections: " << detections.size() << "\n";

        for (const auto& d : detections) {
            std::cout << "S:" << d.source_id
                      << " C:" << d.class_id
                      << " Conf:" << d.confidence
                      << " [" << d.x << "," << d.y
                      << "," << d.w << "," << d.h << "]\n";
        }
    });

    sdk.start();

    return 0;
}
