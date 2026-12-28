// SPDX-License-Identifier: GPL-3.0-only
#define ImTextureID ImU64
#include <imgui.h>
#include <reshade.hpp>
#include "settings.hpp"
#include "reticle.hpp"

extern "C" {
__declspec(dllexport) const char *NAME = "YST Community";
__declspec(dllexport) const char *DESCRIPTION = "Local image controls, reticle and frame rate.";
}

namespace {
using namespace community;
using reshade::api::effect_runtime;
constexpr char section[] = "YST Community";
constexpr char effect[] = "YSTCommunity.fx";
State state;
bool registered = false;
char share[128]{};
const char *notice = "";

void preferences(bool save)
{
    auto field = [save](const char *key, auto &value) {
        if (save) reshade::set_config_value(nullptr, section, key, value);
        else reshade::get_config_value(nullptr, section, key, value);
    };
    field("Enabled",state.enabled);
    field("Reticle",state.reticle);
    field("AimOnly",state.aim);
    field("FPS",state.fps);
    for (size_t i=0; i<state.values.size(); ++i) field(controls[i].key, state.values[i]);
    if (save) {
        auto code = encode_crosshair(state.cross);
        reshade::set_config_value(nullptr,section,"Style",code.c_str());
    } else {
        char buf[128]{};
        size_t n = sizeof(buf);
        if (reshade::get_config_value(nullptr,section,"Style",buf,&n)) {
            buf[sizeof(buf)-1] = 0;
            if (auto c = decode_crosshair(buf)) state.cross = *c;
        }
        state.normalize();
    }
}

void image_panel(effect_runtime *rt)
{
    if (!rt->find_technique(effect, "YSTCommunity").handle)
        ImGui::TextWrapped("Add YSTCommunity.fx to an effect search path and reload effects.");
    ImGui::Checkbox("Enable image controls", &state.enabled);
    ImGui::SameLine();
    ImGui::Checkbox("Compare original", &state.compare);
    if (ImGui::Button("Neutral")) state.values = neutral;
    ImGui::SameLine();
    if (ImGui::Button("Daylight")) { state.enabled=true; state.values=community::daylight; state.compare=false; }
    ImGui::SameLine();
    if (ImGui::Button("Dusk")) { state.enabled=true; state.values=dusk; state.compare=false; }
    for (size_t i=0; i<state.values.size(); ++i) {
        const auto &c = controls[i];
        ImGui::SliderInt(c.label, &state.values[i], c.low, c.high, "%d%%", ImGuiSliderFlags_AlwaysClamp);
    }
    if (!state.active()) ImGui::TextDisabled("Image processing is idle.");
}

void reticle_panel()
{
    auto &c = state.cross;
    ImGui::Checkbox("Show reticle", &state.reticle);
    ImGui::SameLine();
    ImGui::Checkbox("Right mouse only", &state.aim);
    static const auto presets = cross_presets();
    if (ImGui::BeginCombo("Presets", "Choose a style")) {
        for (const auto &p : presets) if (ImGui::Selectable(p.name)) c = p.c;
        ImGui::EndCombo();
    }
    ImGui::Combo("Shape", &c.style, "Cross\0T\0Circle\0Dot\0");
    float rgb[] = {((c.rgb>>16)&255)/255.f, ((c.rgb>>8)&255)/255.f, (c.rgb&255)/255.f};
    if (ImGui::ColorEdit3("Color",rgb,ImGuiColorEditFlags_NoInputs)) {
        c.rgb = 0;
        for (float v : rgb) c.rgb = (c.rgb<<8) | unsigned(std::lround(std::clamp(v,0.f,1.f)*255));
    }
    auto slider=[](const char *label,float &v,float lo,float hi) {
        ImGui::SliderFloat(label,&v,lo,hi,"%.2f",ImGuiSliderFlags_AlwaysClamp);
    };
    if (c.style != CS_DOT) {
        slider("Size",c.size,1,40);
        slider("Thickness",c.thick,.5f,10);
        if (c.style != CS_CIRCLE) slider("Gap",c.gap,0,30);
        ImGui::Checkbox("Center dot",&c.dot);
    }
    if (c.dot || c.style==CS_DOT) slider("Dot radius",c.dot_size,.5f,6);
    slider("Outline",c.outline,0,3);
    slider("Opacity",c.opacity,.1f,1);
    slider("Offset X",c.off_x,-100,100);
    slider("Offset Y",c.off_y,-100,100);
    c.clamp();
    if (ImGui::InputText("Style code",share,sizeof(share))) notice="";
    if (ImGui::Button("Copy style")) {
        std::snprintf(share,sizeof(share),"%s",encode_crosshair(c).c_str());
        ImGui::SetClipboardText(share);
        notice="Style copied.";
    }
    ImGui::SameLine();
    if (ImGui::Button("Apply code")) {
        if (auto parsed = decode_crosshair(share)) { c=*parsed; notice="Applied."; }
        else notice="Invalid style code.";
    }
    ImGui::TextUnformatted(notice);
}

void panel(effect_runtime *rt)
{
    if (ImGui::BeginTabBar("YSTCommunityTabs")) {
        if (ImGui::BeginTabItem("Image")) { image_panel(rt); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Reticle")) { reticle_panel(); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Display")) {
            ImGui::Checkbox("Show frame rate", &state.fps);
            if (ImGui::Button("Save screenshot")) rt->save_screenshot();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::Separator();
    if (ImGui::Button("Save settings")) { state.normalize(); preferences(true); }
    ImGui::SameLine();
    if (ImGui::Button("Reset all")) { state=State{}; share[0]=0; notice=""; }
}

void frame(effect_runtime *rt)
{
    auto tech = rt->find_technique(effect,"YSTCommunity");
    if (tech.handle) {
        bool active = state.active();
        if (active) for (size_t i=0; i<state.values.size(); ++i) {
            auto uniform = rt->find_uniform_variable(effect,controls[i].key);
            if (!uniform.handle) { active=false; break; }
            float v = state.values[i] / 100.f;
            rt->set_uniform_value_float(uniform,&v,1);
        }
        if (rt->get_technique_state(tech) != active) rt->set_technique_state(tech,active);
    }
    if (state.reticle && (!state.aim || rt->is_mouse_button_down(1))) {
        auto size=ImGui::GetIO().DisplaySize;
        draw_crosshair(ImGui::GetBackgroundDrawList(),
            ImVec2(std::floor(size.x*.5f)+state.cross.off_x,std::floor(size.y*.5f)+state.cross.off_y),
            state.cross,1.f);
    }
    if (state.fps) {
        char label[48];
        std::snprintf(label,sizeof(label),"%.0f FPS",ImGui::GetIO().Framerate);
        auto *list=ImGui::GetBackgroundDrawList();
        list->AddText(ImVec2(17,17),IM_COL32(0,0,0,255),label);
        list->AddText(ImVec2(16,16),IM_COL32(255,255,255,255),label);
    }
}
}

extern "C" __declspec(dllexport) bool AddonInit(HMODULE self, HMODULE host)
{
    if (registered) return true;
    if (!reshade::register_addon(self,host)) return false;
    preferences(false);
    reshade::register_overlay(section, panel);
    reshade::register_event<reshade::addon_event::reshade_overlay>(frame);
    registered = true;
    return true;
}
extern "C" __declspec(dllexport) void AddonUninit(HMODULE self, HMODULE host)
{
    if (!registered) return;
    reshade::unregister_event<reshade::addon_event::reshade_overlay>(frame);
    reshade::unregister_overlay(section,panel);
    reshade::unregister_addon(self,host);
    registered = false;
}
