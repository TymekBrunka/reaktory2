#include "imgui.h"
#include <App.hpp>
#include <FileUtils.hpp>
#include <string>

static bool CenteredButton(const char *label) {
  ImGui::SetCursorPosX(
      (ImGui::GetWindowSize().x - ImGui::CalcTextSize(label).x) / 2);
  return ImGui::Button(label);
}

static ImVec2 CharSize(10, 16);
void App::draw_text_font(const char *text) {
  while (*(text++) != '\0') {
    ImGui::Image(
        (ImTextureRef)Scene::m_text_texture, CharSize,
        ImVec2((*text % 16) * 0.0625, (*text / 16) * 0.0625),
        ImVec2(((*text % 16) + 1) * 0.0625, ((*text / 16) + 1) * 0.0625));
  }
};

void App::draw_popup() {
  static char name_buffer[200] = {0};
  static std::string owned_string;

  if (current_modal)
    ImGui::OpenPopup(current_modal);

  ImVec2 center = ImGui::GetMainViewport()->GetCenter();
  ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
  do {
    if (ImGui::BeginPopupModal("Nowa scena", NULL,
                               ImGuiWindowFlags_AlwaysAutoResize)) {

      if (ImGui::IsKeyPressed(ImGuiKey_Escape) || ImGui::Button("x")) {
        memset(name_buffer, 0, 200);
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        current_modal = nullptr;
        break;
      }

      ImGui::InputText("Nazwa sceny", name_buffer, 200);

      if (ImGui::IsKeyPressed(ImGuiKey_Enter)) {
        std::filesystem::path path =
            FileUtils::APP_ROOT / "scenes" / std::string(name_buffer);

        if (!add_scene(name_buffer)) {
          ImGui::EndPopup();
          break;
        }
        memset(name_buffer, 0, 200);
        ImGui::CloseCurrentPopup();
        current_modal = nullptr;
      }
      ImGui::EndPopup();
    }

    if (ImGui::BeginPopupModal("Wybór sceny", NULL,
                               ImGuiWindowFlags_AlwaysAutoResize)) {

      if (ImGui::IsKeyPressed(ImGuiKey_Escape) || ImGui::Button("x")) {
        owned_string = std::string();
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        current_modal = nullptr;
        break;
      }

      if (ImGui::BeginCombo("Scena", owned_string.c_str())) {
        static ImGuiTextFilter filter;
        if (ImGui::IsWindowAppearing()) {
          ImGui::SetKeyboardFocusHere();
          filter.Clear();
        }

        filter.Draw("Wybierz scenę");

        for (const auto &ent : std::filesystem::directory_iterator(
                 FileUtils::APP_ROOT / "scenes")) {
          if (std::filesystem::is_directory(ent.path())) {
            std::u8string path_str_ = ent.path().u8string();
            std::string path_str =
                std::string(path_str_.begin(), path_str_.end());
            if (filter.PassFilter(path_str.c_str())) {
              if (ImGui::Selectable(path_str.c_str(), false)) {
                owned_string = path_str;
              }
            }
          }
        }
        ImGui::EndCombo();
      }

      if (ImGui::Button("Otwórz")) {
        if (!(std::filesystem::exists(
                  std::u8string(owned_string.begin(), owned_string.end())) &&
              std::filesystem::is_directory(
                  std::u8string(owned_string.begin(), owned_string.end())))) {
          ImGui::EndPopup();
          break;
        }

        if (!open_scene(owned_string.substr(
                (FileUtils::APP_ROOT / "scenes").string().size() + 1))) {
          ImGui::EndPopup();
          break;
        }
        owned_string = std::string();
        ImGui::CloseCurrentPopup();
        current_modal = nullptr;
      }

      ImGui::EndPopup();
    }

    if (ImGui::BeginPopupModal("O programie", NULL,
                               ImGuiWindowFlags_AlwaysAutoResize)) {

      if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
        owned_string = std::string();
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        current_modal = nullptr;
        break;
      }

      const float width = 400;
      ImGui::SetCursorPos(ImVec2((width - 100) / 2, 60));
      ImGui::Image((ImTextureRef)icon_tex, ImVec2(100, 100));
      draw_text_font("hej");

      ImGui::SetCursorPos(ImVec2(8, 30));
      if (ImGui::Button("x", ImVec2(width, 20))) {
        owned_string = std::string();
        ImGui::CloseCurrentPopup();
        current_modal = nullptr;
      }

      ImGui::EndPopup();
    }
  } while (0);
}
