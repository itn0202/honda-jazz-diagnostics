#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"
#include <SDL.h>
#include <cstring>
#include <vector>
#include <string>
#include "i18n.hpp"
#include "obd_protocol.hpp"

static void loadFontWithCyrillic(ImGuiIO& io, float font_size) {
    const char* candidates[] = {
        "DejaVuSans.ttf",
        "assets/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf"
    };
    for (const char* path : candidates) {
        size_t sz = 0;
        void* sdl_data = SDL_LoadFile(path, &sz);
        if (sdl_data && sz > 0) {
            void* imgui_data = IM_ALLOC(sz);
            std::memcpy(imgui_data, sdl_data, sz);
            SDL_free(sdl_data);
            io.Fonts->AddFontFromMemoryTTF(imgui_data, static_cast<int>(sz), font_size, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            return;
        }
        if (sdl_data) SDL_free(sdl_data);
    }
    io.Fonts->AddFontDefault();
}

int main(int, char**) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Honda Jazz L13A6 Diagnostics",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        840, 580,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
    );
    if (!window) return 1;

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();

#ifdef __ANDROID__
    ImGui::GetStyle().ScaleAllSizes(2.2f);
    float font_size = 34.0f;
    char port_buf[128] = "OBD";
#else
    float font_size = 18.0f;
    char port_buf[128] = "/dev/rfcomm0";
#endif
    loadFontWithCyrillic(io, font_size);

    ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer2_Init(renderer);

    Lang lang = Lang::EN;
    int baud_idx = 1; // 38400
    const int bauds[] = {9600, 38400, 115200};
    const char* baud_labels[] = {"9600", "38400", "115200"};
    bool dtc_checked = false;

    ObdClient obd;
    auto sensors = ObdClient::createDefaultSensors();
    std::vector<DtcCode> dtcs;
    std::string active_help_title;
    std::string active_help_body;
    Uint32 last_poll = 0;

    bool running = true;
    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT) running = false;
        }

        Uint32 now = SDL_GetTicks();
        if (obd.isConnected() && now - last_poll > 500) {
            obd.pollLiveSensors(sensors);
            last_poll = now;
        }

        ImGui_ImplSDLRenderer2_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        const TextPack& T = getText(lang);
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin(T.app_title, nullptr,
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove);

        ImGui::Text("%s", T.language_label);
        ImGui::SameLine();
        if (ImGui::RadioButton("English", lang == Lang::EN)) lang = Lang::EN;
        ImGui::SameLine();
        if (ImGui::RadioButton("Български", lang == Lang::BG)) lang = Lang::BG;

        if (obd.isConnected()) {
            ImGui::TextColored(ImVec4(0.2f, 0.9f, 0.3f, 1.0f), "%s", T.status_connected);
        } else {
            ImGui::TextColored(ImVec4(0.95f, 0.35f, 0.35f, 1.0f), "%s", T.status_disconnected);
        }

        ImGui::Separator();

        if (ImGui::BeginTabBar("MainTabs")) {
            if (ImGui::BeginTabItem(T.tab_connect)) {
                ImGui::Spacing();
                ImGui::InputText(T.port_label, port_buf, sizeof(port_buf));
                ImGui::Combo(T.baud_label, &baud_idx, baud_labels, 3);

                ImGui::Spacing();
                if (!obd.isConnected()) {
                    if (ImGui::Button(T.btn_connect)) {
                        dtcs.clear();
                        dtc_checked = false;
                        for (auto& s : sensors) s.valid = false;
                        obd.connect(port_buf, bauds[baud_idx], lang);
                    }
                } else {
                    if (ImGui::Button(T.btn_disconnect)) {
                        obd.disconnect();
                        dtcs.clear();
                        dtc_checked = false;
                        for (auto& s : sensors) s.valid = false;
                    }
                }

                if (!obd.isConnected() && !obd.lastError().empty()) {
                    ImGui::Spacing();
                    ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "%s", obd.lastError().c_str());
                }

                ImGui::Spacing();
                ImGui::TextWrapped("%s", T.protocol_hint);
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem(T.tab_live)) {
                if (!obd.isConnected()) {
                    ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.2f, 1.0f), "%s", T.not_connected_msg);
                } else {
                    ImGui::TextWrapped("%s", T.live_note);
                }
                ImGui::Separator();

                if (ImGui::BeginTable("LiveTable", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
                    ImGui::TableSetupColumn("Sensor", ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthFixed, font_size * 7.5f);
                    ImGui::TableSetupColumn("Info", ImGuiTableColumnFlags_WidthFixed, font_size * 2.8f);

                    for (size_t i = 0; i < sensors.size(); ++i) {
                        const auto& s = sensors[i];
                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);
                        ImGui::TextWrapped("%s", lang == Lang::BG ? s.name_bg : s.name_en);

                        ImGui::TableSetColumnIndex(1);
                        if (obd.isConnected() && s.valid) ImGui::Text("%.1f %s", s.value, s.unit);
                        else ImGui::TextDisabled("--");

                        ImGui::TableSetColumnIndex(2);
                        ImGui::PushID(static_cast<int>(i));
                        if (ImGui::SmallButton(T.help_btn)) {
                            active_help_title = (lang == Lang::BG) ? s.name_bg : s.name_en;
                            active_help_body = (lang == Lang::BG) ? s.desc_bg : s.desc_en;
                            ImGui::OpenPopup(T.help_popup_title);
                        }
                        ImGui::PopID();
                    }
                    ImGui::EndTable();
                }

                if (ImGui::BeginPopupModal(T.help_popup_title, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
                    ImGui::TextColored(ImVec4(0.4f, 0.8f, 1.0f, 1.0f), "%s", active_help_title.c_str());
                    ImGui::Separator();
                    ImGui::TextWrapped("%s", active_help_body.c_str());
                    ImGui::Spacing();
                    if (ImGui::Button(T.close_btn)) ImGui::CloseCurrentPopup();
                    ImGui::EndPopup();
                }

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem(T.tab_dtc)) {
                if (!obd.isConnected()) {
                    ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.3f, 1.0f), "%s", T.not_connected_msg);
                    ImGui::Spacing();
                }

                ImGui::BeginDisabled(!obd.isConnected());
                if (ImGui::Button(T.btn_read_dtc)) {
                    dtcs = obd.readDtc();
                    dtc_checked = true;
                }
                ImGui::Spacing();
                if (ImGui::Button(T.btn_clear_dtc)) {
                    if (obd.clearDtc()) dtcs.clear();
                }
                ImGui::EndDisabled();

                ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.2f, 1.0f), "%s", T.clear_warn);
                ImGui::Separator();

                if (obd.isConnected() && dtc_checked) {
                    if (dtcs.empty()) {
                        ImGui::TextWrapped("%s", T.no_dtc);
                    } else {
                        for (const auto& d : dtcs) {
                            ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "[%s]", d.code.c_str());
                            ImGui::SameLine();
                            ImGui::TextWrapped("%s", lang == Lang::BG ? d.meaning_bg.c_str() : d.meaning_en.c_str());
                        }
                    }
                }
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem(T.tab_systems)) {
                ImGui::TextWrapped("%s", T.systems_info);
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        ImGui::End();

        ImGui::Render();
        SDL_SetRenderDrawColor(renderer, 20, 22, 26, 255);
        SDL_RenderClear(renderer);
        ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData());
        SDL_RenderPresent(renderer);
    }

    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
