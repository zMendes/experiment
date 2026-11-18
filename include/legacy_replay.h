#pragma once
#include "replay_io.h"

namespace replay {
// Legacy CSV -> renderer states. Uses saved outputs, never reruns the predictor.
// Texture phase and target visibility were not logged and are labelled assumptions.
struct LegacyGeometry {
    int width=1920, height=1080, textureWidth=1600, textureHeight=1400;
    int medium=2, low=4;
    double screenWidthMM=487.0, distanceMM=600.0;
    size_t textureCount=1, textureOffset=0;
    bool hideTarget=false;
};
inline std::vector<Row> legacyStates(const std::vector<Row>& source, const LegacyGeometry& g) {
    if (source.empty()) throw std::runtime_error("Empty legacy frame log");
    if (g.width<=0 || g.height<=0 || g.textureWidth<=0 || g.textureHeight<=0 ||
        g.textureCount==0 || g.screenWidthMM<=0 || g.distanceMM<=0 || g.medium<=0 || g.low<=0)
        throw std::runtime_error("Invalid legacy replay geometry");
    const int cw=std::min(g.width,g.textureWidth), ch=std::min(g.height,g.textureHeight);
    auto px=[&](double deg) {return g.distanceMM*std::tan(deg*std::acos(-1.0)/180.0)/(g.screenWidthMM/g.width);};
    auto norm=[&](double deg,int extent) {return px(deg)/extent+0.5;};
    std::vector<Row> states;
    std::map<std::string,int> clipCounts;
    std::string previousTrial,previousPhase;
    bool wasActive=false;
    double previousTime=-1;
    for (size_t i=0;i<source.size();++i) {
        const auto& s=source[i];
        const double t=get(s,"timestamp");
        if (t<=previousTime) throw std::runtime_error("Legacy timestamps must strictly increase");
        previousTime=t;
        const auto phase=s.at("phase"), trial=s.at("trial");
        if (phase!="Fixed" && phase!="Not Foveated" && phase!="FoveaFlex" &&
            phase!="Start" && phase!="Response" && phase!="Pause")
            throw std::runtime_error("Unsupported legacy phase: " + phase);
        const bool isActive=active(s);
        if (isActive && (!wasActive || trial!=previousTrial || phase!=previousPhase)) ++clipCounts[trial];
        double radius=0;
        if (phase=="FoveaFlex") {
            if (!s.count("current_radius")) throw std::runtime_error("Adaptive replay requires current_radius in the existing log");
            radius=get(s,"current_radius");
        } else if (phase=="Fixed") radius=get(s,s.count("current_radius")?"current_radius":"radius");
        if (radius<0) throw std::runtime_error("Negative logged radius");
        Row r{{"schema_version","2"},{"phase",phase},{"trial",trial},
              {"reconstruction_kind","legacy_logged_states_with_visual_assumptions"},
              {"timestamp_kind","legacy_pre_render"},
              {"texture_timing","assumed_offset_and_current_directory_order"},
              {"target_appearance",g.hideTarget?"omitted":"visible_cross_no_blink_no_arrow"},
              {"saccade_type",s.at("saccade_type")},
              {"mode",s.count("mode")?s.at("mode"):"STATIC"},
              {"configured_radius_dva",s.at("radius")}};
        auto add=[&](const char* key,double value) {r[key]=number(value);};
        add("frame_id",i+1); add("source_log_row",i); add("clip",isActive?clipCounts[trial]:0);
        add("update_time",t); add("render_done_time",t); add("swap_return_time",t);
        add("width",g.width); add("height",g.height); add("content_width",cw); add("content_height",ch);
        add("quality_medium",g.medium); add("quality_low",g.low);
        // Include inactive logged rows: the original application advanced textures there too.
        add("texture_index",((i%g.textureCount)+(g.textureOffset%g.textureCount))%g.textureCount);
        add("crop_min_x",(g.textureWidth-cw)/(2.0*g.textureWidth));
        add("crop_max_x",1-(g.textureWidth-cw)/(2.0*g.textureWidth));
        add("crop_min_y",(g.textureHeight-ch)/(2.0*g.textureHeight));
        add("crop_max_y",1-(g.textureHeight-ch)/(2.0*g.textureHeight));
        add("render_gaze_x",norm(get(s,"predicted_x"),g.width));
        add("render_gaze_y",norm(get(s,"predicted_y"),g.height));
        add("radius_x",px(radius)/g.width); add("radius_y",px(radius)/g.height);
        add("logged_radius_dva",radius);
        add("target_x",px(get(s,"target_x"))+g.width/2.0);
        add("target_y",px(get(s,"target_y"))+g.height/2.0);
        add("next_target_x",0); add("next_target_y",0); add("has_next_target",0); add("show_arrow",0);
        add("target_visible",isActive && !g.hideTarget); add("show_shading",0);
        add("raw_gaze_x",norm(get(s,"raw_gaze_x"),g.width));
        add("raw_gaze_y",norm(get(s,"raw_gaze_y"),g.height));
        add("pf_gaze_x",norm(get(s,"pf_gaze_x"),g.width));
        add("pf_gaze_y",norm(get(s,"pf_gaze_y"),g.height));
        // The frame CSV did not preserve the consumed sample's acquisition time.
        // Python evaluation aligns the independently saved raw_gaze.csv instead.
        add("gaze_sample_time",-1); add("gaze_sample_sequence",0);
        states.push_back(std::move(r));
        wasActive=isActive; previousTrial=trial; previousPhase=phase;
    }
    if (active(states.back())) throw std::runtime_error("Last stimulus frame has no following end timestamp");
    validate(states);
    return states;
}
} // namespace replay
