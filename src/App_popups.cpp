#include "imgui.h"
#include <App.hpp>
#include <FileUtils.hpp>
#include <LicenseVersions.hpp>
#include <Licenses.h>
#include <cstring>
#include <iostream>
#include <string>

#include "CC03.cpp"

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

struct Credit {
  const char *subject = nullptr;
  const char *authors = nullptr;
  const char *use_case = "";
  const char *license_name = nullptr;
  const unsigned char *license = nullptr;
};

Credit credits_licenses[] = {
    {.subject = crashcatch_version_string,
     .authors = "Keith Pottratz",
     .use_case = "krótki raport w przypadku niespodziewanego zakończenia "
                 "działania aplikacji",
     .license_name = "MIT",
     .license = crashcatch_dir_data},

    {.subject = imgui_version_string,
     .authors = "Omar Ocornut",
     .use_case = "interfejs użytkownika (okienka) w całej aplikacji",
     .license_name = "MIT",
     .license = imgui_dir_data},

    {.subject = iconfontcppheaders_version_string,
     .authors = "Juliette Foucaut, Doug Binks",
     .use_case = "pliki nagłówkowe C(++) zawierające stałe określające ikonki "
                 "wykorzystane w programie",
     .license_name = "zlib",
     .license = IconsFontAwesome6_dir_data},

    {.subject = fontawesome_version_string,
     .authors = "Fonticons, Inc.",
     .use_case = "krój czcionki FontAwesome 6 Regular 400",
     .license_name = "SIL OFL",
     .license = FontAwesome_dir_data},

    {.subject = robotoregular_version_string,
     .authors = "Roboto Project",
     .use_case = "krój czcionki Roboto Regular",
     .license_name = "OFL",
     .license = Roboto_dir_data},

    {.subject = glfw3_version_string,
     .authors = "Marcus Geelnard, Camilla Löwy",
     .use_case = "biblioteka do tworzenia i zarządzania oknami aplikacji",
     .license_name = "zlib",
     .license = glfw3_dir_data},

    {
        .subject = glm_version_string,
        .authors = "G-Truc Creation",
        .use_case = "biblioteka do operacji matematycznych (typowych dla "
                    "aplikacji graficznych) w c++",
        .license_name = "Radosny królik (zmodyfikowana MIT) / MIT",
        .license = glm_dir_data,
    },

    {
        .subject = cpml_version_string,
        .authors = "Colby Klein",
        .use_case = "biblioteka do operacji matematycznych (typowych dla "
                    "aplikacji graficznych) w lua",
        .license_name = "MIT",
        .license = cpml_dir_data,
    },

    {.subject = lua_version_string,
     .authors = "R. Ierusalimschy, L. H. de Figueiredo, W. Celes",
     .use_case = "Interpreter użyty do skryptów",
     .license_name = "MIT",
     .license = lua_dir_data},

    {.subject = assimp_version_string,
     .authors = "assimp team",
     .use_case = "biblioteka do ładowania i zapisywania modeli 3D",
     .license_name = "3-klauzolowa BSD",
     .license = assimp_dir_data},

    {.subject = imguizmo_version_string,
     .authors = "Cedric Guillemet",
     .use_case = "Trójwymiarowy kursor do przemieszczania, obracania i "
                 "skalowania objektów",
     .license_name = "MIT",
     .license = imguizmo_dir_data},

    {.subject = yyjson_version_string,
     .authors = "Yaoyuan Guo",
     .use_case =
         "Parser i generator json (użyty do wczytywania i zapisywania sceny)",
     .license_name = "MIT",
     .license = yyjson_dir_data},

    {.subject = openxlsx_version_string,
     .authors = "Lars Uffmann",
     .use_case = "Czytnik plików xlsx (arkuszy excel)",
     .license_name = "3-klauzulowa BSD",
     .license = openxlsx_dir_data},

    {.subject = libzip_version_string,
     .authors = "Dieter Baron, Thomas Klausner",
     .use_case = "biblioteka do odczytu i zapisu archiwów zip",
     .license_name = "3-klauzulowa BSD",
     .license = libzip_dir_data},

    {.subject = fmt_version_string,
     .authors = "Victor Zverovich",
     .use_case = "szybszy formater ciągów znaków",
     .license_name = "MIT",
     .license = fmt_dir_data},

    {.subject = sqlite3_version_string,
     .authors = "Hwaci",
     .use_case = "baza danych (na chwilę obeną nie jest używana)",
     .license_name = "(brak - domena publiczna)",
     .license = src_dir_data},

    {.subject = zlib_version_string,
     .authors = "Jean-loup Gailly, Mark Adler",
     .use_case = "biblioteka, algorytm do (de)kompresji bezstratnej",
     .license_name = "zlib / libpng",
     .license = zlib_dir_data},

    {.subject = zstd_version_string,
     .authors = "Facebook",
     .use_case = "biblioteka, algorytm do (de)kompresji bezstratnej",
     .license_name = "3-klauzulowa BSD",
     .license = zstd_dir_data},

    {.subject = bzip2_version_string,
     .authors = "Julian R Seward",
     .use_case = "biblioteka, algorytm do (de)kompresji bezstratnej",
     .license_name = "zmodyfikowana 3-klauzulowa BSD",
     .license = bzip2_dir_data},

    {.subject = mimalloc_version_string,
     .authors = "Microsoft",
     .use_case = "szybszy alokator (w razie w)",
     .license_name = "MIT",
     .license = mimalloc_dir_data},

    {.subject = "elyvisions skyboxes",
     .authors = "elyvisions (Hugo Locurcio)",
     .use_case = "domyślne tło sceny\n"
                 "\n"
                 "link do materiału (wymagany): "
                 "https://opengameart.org/content/elyvisions-skyboxes\n"
                 "zastosowane modyfikacje (wymagane): utworzono osobny obraz "
                 "png zawierający 6 ścian kostki",
     .license_name = "Creative Commons 3",
     .license = CC03}};

void App::draw_popup() {
  static Credit *current_license = nullptr;
  static char name_buffer[200] = {0};
  static std::string owned_string;
  bool has_license_popup_been_added_this_frame = false;

  if (current_modal && current_modal != previous_modal)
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

      const float width = 600;
      if ((ImGui::IsKeyPressed(ImGuiKey_Escape) ||
           ImGui::Button("x", ImVec2(width, 20))) &&
          !current_license) {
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
          ImGui::TableSetupColumn("Autorstwo");
          ImGui::TableSetupColumn("Licencja");
          ImGui::TableHeadersRow();
          for (int i = 0; i < sizeof(credits_licenses) / sizeof(Credit); i++) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            if (ImGui::Selectable(credits_licenses[i].subject, false,
                                  ImGuiSelectableFlags_SpanAllColumns)) {
              current_license = &credits_licenses[i];
              ImGui::OpenPopup("##license_details");
            }

            if (current_license && !has_license_popup_been_added_this_frame) {
              if (ImGui::BeginPopupModal("##license_details", 0,
                                         ImGuiWindowFlags_NoTitleBar |
                                             ImGuiWindowFlags_AlwaysAutoResize |
                                             ImGuiWindowFlags_NoResize)) {
                has_license_popup_been_added_this_frame = true;
                if (ImGui::IsKeyPressed(ImGuiKey_Escape) ||
                    ImGui::Button("x")) {
                  current_license = nullptr;
                  ImGui::CloseCurrentPopup();
                  ImGui::EndPopup();
                } else {

                  ImGui::Dummy(ImVec2(width, 0));
                  ImGui::TextUnformatted("Zasób: ");
                  ImGui::SameLine();
                  ImGui::TextUnformatted(current_license->subject);

                  ImGui::TextUnformatted("Autorstwo: ");
                  ImGui::SameLine();
                  ImGui::TextUnformatted(current_license->authors);

                  ImGui::Text("%s", "Opis: ");
                  ImGui::SameLine();
                  ImGui::TextUnformatted(current_license->use_case);

                  ImGui::TextUnformatted("Nazwa licencji: ");
                  ImGui::SameLine();
                  ImGui::TextUnformatted(current_license->license_name);

                  ImGui::Dummy(ImVec2(400, 0));
                  ImGui::SeparatorText(" Licencja ");
                  ImGui::TextWrapped("%s",
                                     (const char *)current_license->license);

                  ImGui::EndPopup();
                }
              } else {
                current_license = nullptr;
              }
            }

            ImGui::TableNextColumn();
            ImGui::TextWrapped("%s", credits_licenses[i].authors);
            ImGui::TableNextColumn();
            ImGui::TextWrapped("%s", credits_licenses[i].license_name);
          }
          ImGui::EndTable();
        }
      }
      ImGui::EndChild();

      ImGui::EndPopup();
    }
  } while (0);
}
