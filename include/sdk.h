//sdk.h

#pragma once

#include <string>
#include <vector>
#include <functional>
#include <gst/gst.h>

struct Detection {
    int class_id;
    float confidence;
    float x, y, w, h;
    int source_id;
};

using ResultCallback = std::function<void(const std::vector<Detection>&)>;

class VideoSDK {
public:
    VideoSDK(bool debug = false);
    ~VideoSDK();

    void setModelConfig(const std::string& configPath);
    void addSource(const std::string& uri);
    void setCallback(ResultCallback cb);

    void start();
    void stop();

private:
    GstElement* pipeline_ = nullptr;
    GstElement* streammux_ = nullptr;

    int sourceCount_ = 0;
    std::string configPath_;

    ResultCallback callback_;
    bool debug_;

    static GstPadProbeReturn probeCallback(
        GstPad* pad,
        GstPadProbeInfo* info,
        gpointer user_data
    );

    static gboolean busCallback(
        GstBus* bus,
        GstMessage* msg,
        gpointer data
    );
};