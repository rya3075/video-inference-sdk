//sdk.cpp

#include "sdk.h"
#include <iostream>

#include "nvdsmeta.h"
#include "nvdsinfer.h"

VideoSDK::VideoSDK(bool debug)
    : debug_(debug)
{
    gst_init(nullptr, nullptr);
}

VideoSDK::~VideoSDK() {
    stop();
}

void VideoSDK::setModelConfig(const std::string& configPath) {
    configPath_ = configPath;
}

void VideoSDK::addSource(const std::string& uri) {

    if (!pipeline_) {
        pipeline_ = gst_pipeline_new("deepstream-pipeline");

        streammux_ = gst_element_factory_make("nvstreammux", "streammux");

        g_object_set(streammux_,
                     "batch-size", 1,
                     "width", 640,
                     "height", 640,
                     "batched-push-timeout", 40000,
                     NULL);

        gst_bin_add(GST_BIN(pipeline_), streammux_);

        if (debug_)
            std::cout << "[SDK] Pipeline + streammux created\n";
    }

    GstElement* srcBin = gst_element_factory_make("uridecodebin", NULL);
    g_object_set(srcBin, "uri", uri.c_str(), NULL);

    gst_bin_add(GST_BIN(pipeline_), srcBin);

    std::string padName = "sink_" + std::to_string(sourceCount_);
    GstPad* sinkPad = gst_element_get_request_pad(streammux_, padName.c_str());

    g_signal_connect(srcBin, "pad-added", G_CALLBACK(+[](
        GstElement*, GstPad* new_pad, gpointer data
    ) {
        GstPad* sinkPad = (GstPad*)data;
        gst_pad_link(new_pad, sinkPad);
    }), sinkPad);

    if (debug_)
        std::cout << "[SDK] Source added: " << uri
                  << " → sink_" << sourceCount_ << "\n";

    sourceCount_++;
}

void VideoSDK::start() {

    GstElement* pgie = gst_element_factory_make("nvinfer", "primary-infer");
    g_object_set(pgie, "config-file-path", configPath_.c_str(), NULL);

    GstElement* nvvidconv = gst_element_factory_make("nvvideoconvert", NULL);
    GstElement* sink = gst_element_factory_make("fakesink", NULL);

    gst_bin_add_many(GST_BIN(pipeline_), pgie, nvvidconv, sink, NULL);

    if (!gst_element_link_many(streammux_, pgie, nvvidconv, sink, NULL)) {
        std::cerr << "[SDK] Pipeline linking failed\n";
        return;
    }

    if (debug_)
        std::cout << "[SDK] Pipeline linked: streammux → nvinfer → convert → sink\n";

    GstPad* pad = gst_element_get_static_pad(pgie, "src");

    gst_pad_add_probe(
        pad,
        GST_PAD_PROBE_TYPE_BUFFER,
        probeCallback,
        this,
        NULL
    );

    gst_object_unref(pad);

    GstBus* bus = gst_pipeline_get_bus(GST_PIPELINE(pipeline_));
    gst_bus_add_watch(bus, busCallback, this);
    gst_object_unref(bus);

    gst_element_set_state(pipeline_, GST_STATE_PLAYING);

    if (debug_)
        std::cout << "[SDK] Pipeline started\n";

    GMainLoop* loop = g_main_loop_new(NULL, FALSE);
    g_main_loop_run(loop);
}

void VideoSDK::stop() {
    if (pipeline_) {
        gst_element_set_state(pipeline_, GST_STATE_NULL);
        gst_object_unref(pipeline_);
        pipeline_ = nullptr;

        if (debug_)
            std::cout << "[SDK] Pipeline stopped\n";
    }
}

gboolean VideoSDK::busCallback(
    GstBus*,
    GstMessage* msg,
    gpointer
) {
    if (GST_MESSAGE_TYPE(msg) == GST_MESSAGE_ERROR) {
        GError* err;
        gchar* dbg;

        gst_message_parse_error(msg, &err, &dbg);

        std::cerr << "[GStreamer ERROR] " << err->message << "\n";

        g_error_free(err);
        g_free(dbg);
    }

    return TRUE;
}

GstPadProbeReturn VideoSDK::probeCallback(
    GstPad*,
    GstPadProbeInfo* info,
    gpointer user_data
) {
    VideoSDK* sdk = static_cast<VideoSDK*>(user_data);

    GstBuffer* buf = (GstBuffer*)info->data;
    NvDsBatchMeta* meta = gst_buffer_get_nvds_batch_meta(buf);

    if (!meta) return GST_PAD_PROBE_OK;

    std::vector<Detection> results;

    for (NvDsMetaList* l_frame = meta->frame_meta_list;
         l_frame;
         l_frame = l_frame->next) {

        NvDsFrameMeta* frame = (NvDsFrameMeta*)l_frame->data;

        for (NvDsMetaList* l_obj = frame->obj_meta_list;
             l_obj;
             l_obj = l_obj->next) {

            NvDsObjectMeta* obj = (NvDsObjectMeta*)l_obj->data;

            Detection d;
            d.class_id = obj->class_id;
            d.confidence = obj->confidence;
            d.x = obj->rect_params.left;
            d.y = obj->rect_params.top;
            d.w = obj->rect_params.width;
            d.h = obj->rect_params.height;
            d.source_id = frame->source_id;

            results.push_back(d);
        }
    }

    if (sdk->callback_)
        sdk->callback_(results);

    return GST_PAD_PROBE_OK;
}