#include "imgui.h"
#include <App.hpp>
#include <FileUtils.hpp>
#include <cstring>
#include <string>

static bool CenteredButton(const char *label) {
  ImGui::SetCursorPosX(
      (ImGui::GetWindowSize().x - ImGui::CalcTextSize(label).x) / 2);
  return ImGui::Button(label);
}

static ImVec2 CharSize(10, 16);
void App::draw_text_font(float scale, ImU32 color, const char *text) {
  ImDrawList *drawlist = ImGui::GetWindowDrawList();
  ImGui::Dummy(ImVec2(CharSize.x * strlen(text) * scale, CharSize.y * scale));
  ImVec2 bpos = ImGui::GetItemRectMin();
  for (int i = 0; *text != '\0'; i++) {
    drawlist->AddImage(
        (ImTextureRef)Scene::m_text_texture,
        ImVec2(bpos.x + (i * CharSize.x * scale), bpos.y),
        ImVec2(bpos.x + ((i + 1) * CharSize.x * scale),
               bpos.y + (CharSize.y * scale)),
        ImVec2((*text % 16) * 0.0625, 1.0 - ((*text / 16) * 0.0625)),
        ImVec2(((*text % 16) + 1) * 0.0625,
               1.0 - (((*text / 16) + 1) * 0.0625)),
        color);
    text++;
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

      const float width = 400;
      if (ImGui::IsKeyPressed(ImGuiKey_Escape) ||
          ImGui::Button("x", ImVec2(width, 20))) {
        owned_string = std::string();
        ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        current_modal = nullptr;
        break;
      }

      // ImGui::SetCursorPos(ImVec2((width - 100) / 2, 60));
      ImGui::Image((ImTextureRef)icon_tex, ImVec2(64, 64));
      // ImGui::SetCursorPosX((width - 160) / 2);
      ImGui::SameLine();
      draw_text_font(2, ImColor(200, 100, 100), "REAKTORY");
      ImGui::SameLine();
      ImGui::SetCursorPos(ImVec2(width - 120, ImGui::GetCursorPos().y + 10));
      draw_text_font(1, ImColor(100, 100, 100), "wersja 0.0.0");
      ImGui::SetCursorPos(ImVec2(80, 90));
      draw_text_font(1.4, ImColor(75, 100, 200), "Autor: Tymoteusz Brunka");
      ImGui::SetCursorPos(ImVec2(8, 130));

      ImGui::SeparatorText(" Na temat programu ");

      ImGui::TextWrapped("%s", "Aplikacja do wizualizacji danych (z arkuszy "
                               "excel) w przestrzeni 3D za pomocą "
                               "scen.");
      ImGui::Dummy(ImVec2(0, 2));

      ImGui::TextWrapped(
          "%s", "Scena składa się z objektów odpowiedzialnych za "
                "przedstawienie (ale też nie ograniczone do) modelu reaktora.");
      ImGui::Dummy(ImVec2(0, 2));

      ImGui::TextWrapped(
          "%s",
          "Aplikacja pozwala też na wybranie tabeli (arkusz excel), a z niej "
          "wiersza, na którego podstawie ustawiane są przedstawiane wartości.");
      ImGui::Dummy(ImVec2(0, 2));
      ImGui::SeparatorText(" Podziękowania ");
      ImGui::Dummy(ImVec2(0, 2));

      ImGui::TextUnformatted(
          "Do stworzenia aplikacji zostały wykorzystane następujące zasoby:");

      if (ImGui::BeginChild("##about_program_child", ImVec2(width, 200))) {
        if (ImGui::BeginTable("##credits", 3, ImGuiTableFlags_Borders)) {
          ImGui::TableSetupColumn("Zasób");
          ImGui::TableSetupColumn("Autor");
          ImGui::TableSetupColumn("Licencja");
          ImGui::TableHeadersRow();
          ImGui::TableNextRow();
          ImGui::TableSetColumnIndex(0);
          ImGui::TextUnformatted("Dear Imgui (" IMGUI_VERSION ")");
          ImGui::TableNextColumn();
          ImGui::TextUnformatted("Omar Ocornut");
          ImGui::TableNextColumn();
          ImGui::TextUnformatted("MIT");
          ImGui::EndTable();
        }
      }
      ImGui::EndChild();

      ImGui::EndPopup();
    }
  } while (0);

  if (ImGui::BeginPopup("licence_mit")) {
    ImGui::EndPopup();
  }
}
