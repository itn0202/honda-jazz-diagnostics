// src/main.cpp
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"
#include <SDL.h>
#include <filesystem>
#include <vector>
#include <string>
#include "i18n.hpp"
#include "obd_protocol.hpp"

static void loadFontWithCyrillic(ImGuiIO& io) {
    const char* candidates[] = {
        "assets/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/TTF/DejaVuSans.ttf"
    };
    for (const char* path : candidates) {
        if (std::filesystem::exists(path)) {
            io.Fonts->AddFontFromFileTTF(path, 17.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());
            return;
        }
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
        820, 560,
        SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
    );
    if (!window) return 1;

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    loadFontWithCyrillic(io);
    ImGui::StyleColorsDark();

    ImGui_ImplSDL2_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer2_Init(renderer);

    Lang lang = Lang::EN; // English priority
    char port_buf[128] = "/dev/rfcomm0";
    int baud_idx = 1; // 38400
    const int bauds[] = {9600, 38400, 115200};
    const char* baud_labels[] = {"9600", "38400", "115200"};
    bool demo_mode = true;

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

        // Poll OBD every 500ms while connected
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

        // Top Bar: Language & Status
        ImGui::Text("%s", T.language_label);
        ImGui::SameLine();
        if (ImGui::RadioButton("English", lang == Lang::EN)) lang = Lang::EN;
        ImGui::SameLine();
        if (ImGui::RadioButton("Български", lang == Lang::BG)) lang = Lang::BG;
        ImGui::SameLine(ImGui::GetWindowWidth() - 230);
        if (obd.isConnected()) {
            ImGui::TextColored(ImVec4(0.2f, 0.9f, 0.3f, 1.0f), "%s", T.status_connected);
        } else {
            ImGui::TextColored(ImVec4(0.95f, 0.35f, 0.35f, 1.0f), "%s", T.status_disconnected);
        }

        ImGui::Separator();

        if (ImGui::BeginTabBar("MainTabs")) {
            // TAB 1: Connection
            if (ImGui::BeginTabItem(T.tab_connect)) {
                ImGui::Spacing();
                ImGui::Checkbox(T.demo_mode, &demo_mode);
                ImGui::BeginDisabled(demo_mode);
                ImGui::InputText(T.port_label, port_buf, sizeof(port_buf));
                ImGui::Combo(T.baud_label, &baud_idx, baud_labels, 3);
                ImGui::EndDisabled();

                ImGui::Spacing();
                if (!obd.isConnected()) {
                    if (ImGui::Button(T.btn_connect, ImVec2(160, 36))) {
                        obd.connect(port_buf, bauds[baud_idx], demo_mode);
                    }
                } else {
                    if (ImGui::Button(T.btn_disconnect, ImVec2(160, 36))) {
                        obd.disconnect();
                    }
                }
                ImGui::Spacing();
                ImGui::TextWrapped("%s", T.protocol_hint);
                ImGui::EndTabItem();
            }

            // TAB 2: Live Data
            if (ImGui::BeginTabItem(T.tab_live)) {
                ImGui::TextWrapped("%s", T.live_note);
                ImGui::Separator();

                if (ImGui::BeginTable("LiveTable", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
                    ImGui::TableSetupColumn("Sensor", ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthFixed, 140.0f);
                    ImGui::TableSetupColumn("Info", ImGuiTableColumnFlags_WidthFixed, 55.0f);

                    for (size_t i = 0; i < sensors.size(); ++i) {
                        const auto& s = sensors[i];
                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);
                        ImGui::Text("%s", lang == Lang::BG ? s.name_bg : s.name_en);

                        ImGui::TableSetColumnIndex(1);
                        if (s.valid) {
                            ImGui::Text("%.1f %s", s.value, s.unit);
                        } else {
                            ImGui::TextDisabled("--");
                        }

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
                    if (ImGui::Button(T.close_btn, ImVec2(120, 0))) {
                        ImGui::CloseCurrentPopup();
                    }
                    ImGui::EndPopup();
                }

                ImGui::EndTabItem();
            }

            // TAB 3: DTCs
            if (ImGui::BeginTabItem(T.tab_dtc)) {
                if (ImGui::Button(T.btn_read_dtc, ImVec2(200, 32))) {
                    dtcs = obd.readDtc();
                }
                ImGui::SameLine();
                if (ImGui::Button(T.btn_clear_dtc, ImVec2(260, 32))) {
                    if (obd.clearDtc()) dtcs.clear();
                }
                ImGui::TextColored(ImVec4(1.0f, 0.75f, 0.2f, 1.0f), "%s", T.clear_warn);
                ImGui::Separator();

                if (dtcs.empty()) {
                    ImGui::Text("%s", T.no_dtc);
                } else {
                    for (const auto& d : dtcs) {
                        ImGui::TextColored(ImVec4(1.0f, 0.35f, 0.35f, 1.0f), "[%s]", d.code.c_str());
                        ImGui::SameLine();
                        ImGui::TextWrapped("%s", lang == Lang::BG ? d.meaning_bg.c_str() : d.meaning_en.c_str());
                    }
                }
                ImGui::EndTabItem();
            }

            // TAB 4: Systems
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