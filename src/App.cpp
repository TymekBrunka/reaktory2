#include <App.hpp>
#include <FileUtils.hpp>
#include <Logging.hpp>
#include <Renderer.hpp>
#include <Translations.hpp>

#include <FontsAwesome/IconsFontAwesome6.h>
#include <FontsAwesome/RobotoRegular.h>
#include <cstdint>
#include <cstdlib>
#include <expected>
#include <filesystem>
#include <icon_img.h>
#include <images.h>
#include <images_bigger.h>
#include <imgui.h>
#include <iostream>
// #include <stdatomic.h>
#include "pfd/pfd.hpp"
#include <cstring>
#include <stdexcept>
#include <string>
#include <string_view>

#include <sqlite3.h>

#include "GLFW/glfw3.h"
#include "ImGuiConsoleLogger.cpp"
<<<<<<< HEAD
// #include "Sqlite3Logger.cpp"
#include "LogFileWriter.cpp"
=======
#include "Sqlite3Logger.cpp"
// #include "LogFileWriter.cpp"
>>>>>>> 613715df25b9c449b50f6dc72c88092a21d031db
#include "Scene.hpp"

#include <layout_ini.h>

#include "pfd/pfd.hpp"
#include "yyjson.h"
#include <zip.h>

// #include "App_gui.cpp"
// #include "App_popups.cpp"

static char name_buffer[200] = {0};
static std::string owned_string;
static std::string ini_filename;

// [app statup] -----
// //
bool App::translations_initialised = false;
bool App::logger_initialised = false;
LoggerData App::file_logger_data{};
Log::Logger App::logger{};

bool App::init_translations() {
  if (!translations_initialised) {
    if (!Log::LoadTranslation(&Log::messages[Log::LANG_EN],
                              "assets/translations/en_US.json"))
      return false;

    if (!Log::LoadTranslation(&Log::messages[Log::LANG_PL],
                              "assets/translations/pl_PL.json"))
      return false;
    translations_initialised = true;

    return true;
  }
  return true;
}

bool App::set_directory_globals() {
#ifdef _WIN32
  const char *home_dir = getenv("USERPROFILE");
#else
  const char *home_dir = getenv("HOME");
#endif

  if (!home_dir) {
    std::cerr << Log::messages[Log::LANG_PL][TL(MSG_APP_HOME_DIR_ERROR)]
              << "\n";
  }

  FileUtils::HOME_DIR = home_dir;
  FileUtils::APP_ROOT = FileUtils::HOME_DIR / ".reaktory";
  return true;
}

bool App::make_directories(const std::filesystem::path &path) {
  try {
    std::filesystem::create_directory(path);
    std::filesystem::create_directory(path / "scenes");
    std::filesystem::create_directory(path / "tmp");
    std::filesystem::create_directory(path / "logs");
  } catch (std::filesystem::filesystem_error &err) {
    std::string path = err.path1().string();
    std::cerr << LOG_FMT(Log::LANG_PL, TL(MSG_APP_ROOT_SUBDIR_CREATE_ERROR),
                         Log::, fmt::make_format_args(path), true)
              << "\n";
    return false;
  }
  return true;
}

void App::init_logger() {
  if (!logger_initialised) {
<<<<<<< HEAD
    Log::ConsoleLog_Callback.tag = Log::ACCEPT_ALL;
    Log::Callback LogFile_Callback{.tag = Log::ACCEPT_ALL,
                                   .data = &file_logger_data,
                                   .write = log_file_writer};
=======
    // Log::ConsoleLog_Callback.tag = Log::ACCEPT_ALL;
    // Log::Callback LogFile_Callback{.tag = Log::ACCEPT_ALL,
    //                                .data = &file_logger_data,
    //                                .write = log_file_writer};
>>>>>>> 613715df25b9c449b50f6dc72c88092a21d031db

    Log::Callback LogImGui_Callback{.tag = Log::ACCEPT_ALL & (~Log::VERBOSE),
                                    .data = &file_logger_data,
                                    .write = log_imgui_writer};

<<<<<<< HEAD
    // Log::Callback LogSqlite_Callback{.tag = Log::ACCEPT_ALL,
    //                                  .data = &file_logger_data,
    //                                  .write = log_db_writer};

    logger = Log::Logger{Log::LANG_PL, {LogImGui_Callback, LogFile_Callback}};
=======
    Log::Callback LogSqlite_Callback{.tag = Log::ACCEPT_ALL,
                                    .data = &file_logger_data,
                                    .write = log_db_writer};

    logger = Log::Logger{
        Log::LANG_PL,
        {LogImGui_Callback, LogSqlite_Callback}};
>>>>>>> 613715df25b9c449b50f6dc72c88092a21d031db
    Log::Logger::Global = &logger;
    logger_initialised = true;
  }
}
// \\
// [app statup] -----

ImVec4 App::adjustHSV(const ImVec4 &Color, const float HueShift,
                      const float SaturationScale, const float ValueShift) {
  ImVec4 ResultColor = Color;
  ImGui::ColorConvertRGBtoHSV(ResultColor.x, ResultColor.y, ResultColor.z,
                              ResultColor.x, ResultColor.y, ResultColor.z);

  ResultColor.x += HueShift;
  ResultColor.y *= SaturationScale;
  ResultColor.z += ValueShift;

  ImGui::ColorConvertHSVtoRGB(ResultColor.x, ResultColor.y, ResultColor.z,
                              ResultColor.x, ResultColor.y, ResultColor.z);
  return ResultColor;
}

void App::adjustAccent(const float hs, const float ss, const float vs) {
  ImVec4 *colors = ImGui::GetStyle().Colors;
  colors[ImGuiCol_FrameBg] = adjustHSV(colors[ImGuiCol_FrameBg], hs, ss, vs);
  colors[ImGuiCol_FrameBgHovered] =
      adjustHSV(colors[ImGuiCol_FrameBgHovered], hs, ss, vs);
  colors[ImGuiCol_FrameBgActive] =
      adjustHSV(colors[ImGuiCol_FrameBgActive], hs, ss, vs);
  // colors[ImGuiCol_TitleBg] = adjustHSV(colors[ImGuiCol_TitleBg], hs, ss, vs);
  colors[ImGuiCol_TitleBgActive] =
      adjustHSV(colors[ImGuiCol_TitleBgActive], hs, ss, vs);
  colors[ImGuiCol_TitleBgCollapsed] =
      adjustHSV(colors[ImGuiCol_TitleBgCollapsed], hs, ss, vs);
  colors[ImGuiCol_MenuBarBg] =
      adjustHSV(colors[ImGuiCol_MenuBarBg], hs, ss, vs);
  colors[ImGuiCol_ScrollbarBg] =
      adjustHSV(colors[ImGuiCol_ScrollbarBg], hs, ss, vs);
  colors[ImGuiCol_ScrollbarGrab] =
      adjustHSV(colors[ImGuiCol_ScrollbarGrab], hs, ss, vs);
  colors[ImGuiCol_ScrollbarGrabHovered] =
      adjustHSV(colors[ImGuiCol_ScrollbarGrabHovered], hs, ss, vs);
  colors[ImGuiCol_ScrollbarGrabActive] =
      adjustHSV(colors[ImGuiCol_ScrollbarGrabActive], hs, ss, vs);
  colors[ImGuiCol_CheckMark] =
      adjustHSV(colors[ImGuiCol_CheckMark], hs, ss, vs);
  colors[ImGuiCol_SliderGrab] =
      adjustHSV(colors[ImGuiCol_SliderGrab], hs, ss, vs);
  colors[ImGuiCol_SliderGrabActive] =
      adjustHSV(colors[ImGuiCol_SliderGrabActive], hs, ss, vs);
  colors[ImGuiCol_Button] = adjustHSV(colors[ImGuiCol_Button], hs, ss, vs);
  colors[ImGuiCol_ButtonHovered] =
      adjustHSV(colors[ImGuiCol_ButtonHovered], hs, ss, vs);
  colors[ImGuiCol_ButtonActive] =
      adjustHSV(colors[ImGuiCol_ButtonActive], hs, ss, vs);
  colors[ImGuiCol_Header] = adjustHSV(colors[ImGuiCol_Header], hs, ss, vs);
  colors[ImGuiCol_HeaderHovered] =
      adjustHSV(colors[ImGuiCol_HeaderHovered], hs, ss, vs);
  colors[ImGuiCol_HeaderActive] =
      adjustHSV(colors[ImGuiCol_HeaderActive], hs, ss, vs);
  colors[ImGuiCol_Separator] =
      adjustHSV(colors[ImGuiCol_Separator], hs, ss, vs);
  colors[ImGuiCol_SeparatorHovered] =
      adjustHSV(colors[ImGuiCol_SeparatorHovered], hs, ss, vs);
  colors[ImGuiCol_SeparatorActive] =
      adjustHSV(colors[ImGuiCol_SeparatorActive], hs, ss, vs);
  colors[ImGuiCol_ResizeGrip] =
      adjustHSV(colors[ImGuiCol_ResizeGrip], hs, ss, vs);
  colors[ImGuiCol_ResizeGripHovered] =
      adjustHSV(colors[ImGuiCol_ResizeGripHovered], hs, ss, vs);
  colors[ImGuiCol_ResizeGripActive] =
      adjustHSV(colors[ImGuiCol_ResizeGripActive], hs, ss, vs);
  // colors[ImGuiCol_InputTextCursor] =
  // adjustHSV(colors[ImGuiCol_InputTextCursor], hs, ss, vs);
  colors[ImGuiCol_TabHovered] =
      adjustHSV(colors[ImGuiCol_TabHovered], hs, ss, vs);
  colors[ImGuiCol_Tab] = adjustHSV(colors[ImGuiCol_Tab], hs, ss, vs);
  colors[ImGuiCol_TabSelected] =
      adjustHSV(colors[ImGuiCol_TabSelected], hs, ss, vs);
  colors[ImGuiCol_TabSelectedOverline] =
      adjustHSV(colors[ImGuiCol_TabSelectedOverline], hs, ss, vs);
  colors[ImGuiCol_TabDimmed] =
      adjustHSV(colors[ImGuiCol_TabDimmed], hs, ss, vs);
  colors[ImGuiCol_TabDimmedSelected] =
      adjustHSV(colors[ImGuiCol_TabDimmedSelected], hs, ss, vs);
  colors[ImGuiCol_TabDimmedSelectedOverline] =
      adjustHSV(colors[ImGuiCol_TabDimmedSelectedOverline], hs, ss, vs);
  colors[ImGuiCol_DockingPreview] =
      adjustHSV(colors[ImGuiCol_DockingPreview], hs, ss, vs);
  colors[ImGuiCol_DockingEmptyBg] =
      adjustHSV(colors[ImGuiCol_DockingEmptyBg], hs, ss, vs);
  // colors[ImGuiCol_PlotLines] = adjustHSV(colors[ImGuiCol_PlotLines], hs, ss,
  // vs); colors[ImGuiCol_PlotLinesHovered] =
  // adjustHSV(colors[ImGuiCol_PlotLinesHovered], hs, ss, vs);
  // colors[ImGuiCol_PlotHistogram] = adjustHSV(colors[ImGuiCol_PlotHistogram],
  // hs, ss, vs); colors[ImGuiCol_PlotHistogramHovered] =
  // adjustHSV(colors[ImGuiCol_PlotHistogramHovered], hs, ss, vs);
  colors[ImGuiCol_TableHeaderBg] =
      adjustHSV(colors[ImGuiCol_TableHeaderBg], hs, ss, vs);
  colors[ImGuiCol_TableBorderStrong] =
      adjustHSV(colors[ImGuiCol_TableBorderStrong], hs, ss, vs);
  colors[ImGuiCol_TableBorderLight] =
      adjustHSV(colors[ImGuiCol_TableBorderLight], hs, ss, vs);
  colors[ImGuiCol_TableRowBg] =
      adjustHSV(colors[ImGuiCol_TableRowBg], hs, ss, vs);
  colors[ImGuiCol_TableRowBgAlt] =
      adjustHSV(colors[ImGuiCol_TableRowBgAlt], hs, ss, vs);
  // colors[ImGuiCol_TextLink] = adjustHSV(colors[ImGuiCol_TextLink], hs, ss,
  // vs);
  colors[ImGuiCol_TextSelectedBg] =
      adjustHSV(colors[ImGuiCol_TextSelectedBg], hs, ss, vs);
  // colors[ImGuiCol_TreeLines] = adjustHSV(colors[ImGuiCol_TreeLines], hs, ss,
  // vs);
  colors[ImGuiCol_DragDropTarget] =
      adjustHSV(colors[ImGuiCol_DragDropTarget], hs, ss, vs);
  colors[ImGuiCol_DragDropTargetBg] =
      adjustHSV(colors[ImGuiCol_DragDropTargetBg], hs, ss, vs);
  colors[ImGuiCol_UnsavedMarker] =
      adjustHSV(colors[ImGuiCol_UnsavedMarker], hs, ss, vs);
  colors[ImGuiCol_NavCursor] =
      adjustHSV(colors[ImGuiCol_NavCursor], hs, ss, vs);
  colors[ImGuiCol_NavWindowingHighlight] =
      adjustHSV(colors[ImGuiCol_NavWindowingHighlight], hs, ss, vs);
  colors[ImGuiCol_NavWindowingDimBg] =
      adjustHSV(colors[ImGuiCol_NavWindowingDimBg], hs, ss, vs);
  // colors[ImGuiCol_ModalWindowDimBg] =
  // adjustHSV(colors[ImGuiCol_ModalWindowDimBg], hs, ss, vs);
};

bool App::init() {
  if (!init_translations()) {
    std::cerr << "Nie udało się załadować tłumaczeń\n";
    return false;
  }

  if (!set_directory_globals())
    return false;

  if (!make_directories(FileUtils::APP_ROOT))
    return false;

  init_logger();

  if (sqlite3_step((sqlite3_stmt *)file_logger_data.sqlite3_preppared_statement)) {
    std::cerr << "sqlite3 error: "
              << sqlite3_errmsg((sqlite3 *)file_logger_data.sqlite3_conn)
              << "\n";
  }

  if (!Renderer::Render::Init())
    return false;

  if (!render.init("Reaktory", {1120, 630}))
    return false;

  ImGui::GetStyle().Colors[ImGuiCol_WindowBg] =
      ImVec4(0.06f, 0.07f, 0.08f, 0.94f);
  auto &style = ImGui::GetStyle();
  style.Colors[ImGuiCol_WindowBg] = ImColor(0xFF231D1B);
  style.Colors[ImGuiCol_Border] = ImColor(0xFF353636);
  style.Colors[ImGuiCol_BorderShadow] = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
  style.Colors[ImGuiCol_PopupBg] = ImColor(0xFF231D1B);
  // style.Colors[ImGuiCol_TitleBg] = ImColor(0xFF1B1615);
  style.Colors[ImGuiCol_TitleBg] = ImColor(0xFF3C2F2A);
  style.Colors[ImGuiCol_MenuBarBg] = ImColor(0xFF181310);
  style.Colors[ImGuiCol_TableHeaderBg] = ImColor(0x80110905);

  // adjustAccent(0.05, 0.95, 0.02);
  adjustAccent(0.39, 1.2, -0.2);
  // adjustAccent(0.72, 1, -0.2);

  ImFontConfig fontcfg;
  // fontcfg.PixelSnapH = true;
  // fontcfg.FontDataOwnedByAtlas = false;
  fontcfg.MergeMode = true;

  static const ImWchar icons_ranges[] = {ICON_MIN_FA, ICON_MAX_FA, 0};
  ImGuiIO &io = ImGui::GetIO();
  io.Fonts->AddFontFromMemoryCompressedTTF(
      RobotoRegular_compressed_data, RobotoRegular_compressed_size, 16.0f);
  io.Fonts->AddFontFromMemoryCompressedTTF(
      FA_compressed_data, FA_compressed_size, 16.0f, &fontcfg, icons_ranges);

  // std::u8string str = (FileUtils::APP_ROOT / "layout.ini").u8string();
  // ini_filename = std::string(str.begin(), str.end());
  ini_filename = (FileUtils::APP_ROOT / "layout.ini").string();
  ImGui::GetIO().IniFilename = ini_filename.c_str();

  auto err = FileUtils::WriteFileIfNotExists(FileUtils::APP_ROOT / "layout.ini",
                                             imgui_ini_data, imgui_ini_size);
  if (!err.has_value()) {
    Log::log(Log::ERROR | Log::SEV_MED, 0, "App",
             err.error() == -1 ? TL(MSG_GENERIC_OPEN_ERROR)
                               : TL(MSG_GENERIC_WRITE_ERROR),
             fmt::make_format_args(ini_filename));
  }

  if (!Scene::Init(render))
    return false;

  render.userdata = this;

  render.SetResizeCallback([](Renderer::Render &window, int width, int height) {
    App *app = (App *)window.userdata;
    app->draw_self();
  });

  render.SetKeyCallback([](Renderer::Render &window, int key, int scancode,
                           int action, int mods) {
    App *app = (App *)window.userdata;
    if (app->does_have_modal() || !app->is_scene_window_selected()) {
      app->input.front = false;
      app->input.back = false;
      app->input.left = false;
      app->input.right = false;
      app->input.up = false;
      app->input.down = false;
      app->set_movement_vec();
    } else if (app->is_scene_window_selected() &&
               (mods == GLFW_MOD_SHIFT || mods == 0)) {
      if (action == GLFW_PRESS && app->get_selected_scene()) {
        switch (key) {
        case GLFW_KEY_W:
          app->input.front = true;
          break;
        case GLFW_KEY_S:
          app->input.back = true;
          break;
        case GLFW_KEY_A:
          app->input.left = true;
          break;
        case GLFW_KEY_D:
          app->input.right = true;
          break;
        case GLFW_KEY_SPACE:
          app->input.up = true;
          break;
        case GLFW_KEY_LEFT_SHIFT:
          app->input.down = true;
          break;
        }
        app->set_movement_vec();
      } else if (action == GLFW_RELEASE && app->get_selected_scene()) {
        switch (key) {
        case GLFW_KEY_W:
          app->input.front = false;
          break;
        case GLFW_KEY_S:
          app->input.back = false;
          break;
        case GLFW_KEY_A:
          app->input.left = false;
          break;
        case GLFW_KEY_D:
          app->input.right = false;
          break;
        case GLFW_KEY_SPACE:
          app->input.up = false;
          break;
        case GLFW_KEY_LEFT_SHIFT:
          app->input.down = false;
        }
        app->set_movement_vec();
      }
    }
    if (action == GLFW_PRESS && app->get_selected_scene()) {
      if (key == GLFW_KEY_DELETE) {
        if (app->get_selected_scene()->selected_object !=
            app->get_selected_scene()
                ->prefabs[app->get_selected_scene()->current_prefab]
                .obj)
          if (app->get_selected_scene()->objPool.get(
                  app->get_selected_scene()->selected_object)) {
            app->get_selected_scene()->objPool.remove(
                app->get_selected_scene()->selected_object);
          }
      }

      if (mods == GLFW_MOD_CONTROL && key == GLFW_KEY_D) {
        objH so = app->get_selected_scene()->selected_object;
        auto &objPool = app->get_selected_scene()->objPool;
        if (so != objPool.rootH()) {
          objH clone = objPool.clone(so);
          objPool.get(objPool.get(so)->parent)->children.push_back(clone.idx);
          app->get_selected_scene()->selected_object = clone;
        }
      }

      if (mods == GLFW_MOD_CONTROL && key == GLFW_KEY_E) {
        auto e1 = app->export_scene();
      }

      if (mods == GLFW_MOD_ALT && key == GLFW_KEY_D) {
        app->add_model();
      }

      if (mods == GLFW_MOD_ALT && key == GLFW_KEY_F) {
        app->add_texture();
      }
    }

    if (action == GLFW_PRESS && mods == GLFW_MOD_CONTROL) {
      switch (key) {
      case GLFW_KEY_N:
        app->add_scene();
        break;
      case GLFW_KEY_O:
        app->open_scene();
        break;

      case GLFW_KEY_I: {
        auto e1 = app->import_scenes();
        break;
      }
      case GLFW_KEY_S:
        for (auto &[name, scene] : app->scenes)
          scene.save();
        break;
      }
    }
  });

  render.SetMouseButtonCallback([](Renderer::Render &window, int button,
                                   int action, int mods) {
    App *app = (App *)window.userdata;

    if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_RELEASE) {
      glfwSetInputMode(window.GetGLFWWindow(), GLFW_CURSOR, GLFW_CURSOR_NORMAL);
      app->mousebuttonR = false;
      return;
    }

    if (!app->is_scene_window_selected() || !app->get_selected_scene()) {
      app->mousebuttonL = false;
      app->mousebuttonR = false;
      return;
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
      app->mousebuttonL = true;

    else if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE)
      app->mousebuttonL = false;

    else if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS) {
      glfwSetInputMode(window.GetGLFWWindow(), GLFW_CURSOR,
                       GLFW_CURSOR_DISABLED);
      app->mousebuttonR = true;
    }
  });

  Renderer::Image icon{.width = icon_png_width,
                       .height = icon_png_height,
                       .channels = icon_png_channels,
                       .mipmap_levels = 0,
                       .pixels = (unsigned char *)icon_png_pixels};

  Renderer::Image icons_{.width = icons_png_width,
                         .height = icons_png_height,
                         .channels = icons_png_channels,
                         .mipmap_levels = 0,
                         .pixels = (unsigned char *)icons_png_pixels};

  Renderer::Image keybind_icons{.width = keybind_icons_png_width,
                                .height = keybind_icons_png_height,
                                .channels = keybind_icons_png_channels,
                                .mipmap_levels = 0,
                                .pixels =
                                    (unsigned char *)keybind_icons_png_pixels};

  new_scene_img =
      render.LoadImageFromMemory(scene_new_png_data, scene_new_png_size)
          .value();
  new_scene_tex = render.LoadTexture(new_scene_img).value();

  icon_tex = render.LoadTexture(icon).value();
  icons = render.LoadTexture(icons_, true).value();
  keybinds_tex = render.LoadTexture(keybind_icons, true).value();

  render.SetWindowIcon(icon);
  return true;
}

void App::shutdown() {
  free(new_scene_img.pixels);
  render.UnloadTexture(new_scene_tex);
  render.UnloadTexture(icon_tex);
  render.UnloadTexture(icons);
  render.UnloadTexture(keybinds_tex);

  render.cleanup();
  Renderer::Render::Cleanup();

<<<<<<< HEAD
  // sqlite3_finalize(
  //     (sqlite3_stmt *)file_logger_data.sqlite3_preppared_statement);
  // sqlite3_close((sqlite3 *)file_logger_data.sqlite3_conn);
=======
  sqlite3_finalize((sqlite3_stmt *)file_logger_data.sqlite3_preppared_statement);
  sqlite3_close((sqlite3 *)file_logger_data.sqlite3_conn);
>>>>>>> 613715df25b9c449b50f6dc72c88092a21d031db
}

void App::run() {
  render.makeContextCurrent();
  while (!render.WindowShouldClose()) {
    Renderer::Render::PullEvents();
    draw_self();
  }
}

void App::draw_self() {
  if (render.IsMinimised())
    return;
  render.BeginFrame();
  ImGui::DockSpaceOverViewport();
  // ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(),
  //                              ImGuiDockNodeFlags_PassthruCentralNode);

  draw_gui();
  draw_popup();
  render.EndFrame();
}

void App::add_model() {
  std::vector<std::string> models_to_load =
      ipfd::open_file("Wybór modeli", "",
                      {"Plik modelu (obj/m3d/fbx)", "*.obj;*.m3d;*.fbx",
                       "Wszystkie pliki", "*"},
                      ipfd::opt::multiselect);

  for (const auto &model : models_to_load) {
    auto e1 = selected_scene->resMan.ImportModel(
        FileUtils::RealFs{std::filesystem::path{}},
        FileUtils::path(model).to_fs());
  }
}

void App::add_texture() {
  std::vector<std::string> textures_to_load =
      ipfd::open_file("Wybór obrazka", "",
                      {"Plik obrazka (png/jp(e)g/gif)",
                       "*.png;*.jpg;*.jpeg;*.gif", "Wszystkie pliki", "*"},
                      ipfd::opt::multiselect);

  for (const auto &texture : textures_to_load) {
    auto e1 = selected_scene->resMan.ImportTexture(
        FileUtils::RealFs{std::filesystem::path{}},
        FileUtils::path(texture).to_fs());
  }
}

bool App::add_scene(const std::string &name) {
  if (name.empty()) {
    current_modal = "Nowa scena";
    return true;
  }

  if (std::filesystem::exists(FileUtils::APP_ROOT / "scenes" / name)) {
    return false;
  }

  try {
    scenes.emplace(name, name);
    std::string cpy;
    if (selected_scene_idx)
      cpy = *selected_scene_idx;

    if (!scenes[name].init(render)) {
      std::cerr << "failed to init scene\n";
      return false;
    }

    if (selected_scene_idx) {
      auto iter = scenes.find(cpy);
      selected_scene_idx = &iter->first;
      selected_scene = &iter->second;
    }
  } catch (const std::exception &err) {
    std::cerr << "Error: " << err.what() << "\n";
    return false;
  }

  return true;
}

bool App::open_scene(const std::string &name) {
  if (name.empty()) {
    current_modal = "Wybór sceny";
    return true;
  }

  std::u8string name_ = std::u8string(name.begin(), name.end());
  std::cerr << (FileUtils::APP_ROOT / "scenes" / name_) << "\n";
  if (!std::filesystem::exists(FileUtils::APP_ROOT / "scenes" / name_)) {
    return false;
  }

  try {
    scenes.emplace(name, name);
    std::string cpy;
    if (selected_scene_idx)
      cpy = *selected_scene_idx;

    if (!scenes[name].init(render)) {
      std::cerr << "failed to init scene\n";
      return false;
    }

    if (selected_scene_idx) {
      auto iter = scenes.find(cpy);
      selected_scene_idx = &iter->first;
      selected_scene = &iter->second;
    }
  } catch (const std::exception &err) {
    std::cerr << "Error: " << err.what() << "\n";
    return false;
  }

  return true;
}

std::expected<bool, int> App::export_scene() {
  if (!selected_scene)
    return false;

  std::string zip_to_save =
      ipfd::save_file("Eksportowanie sceny", "",
                      {"archiwum zip", "*.zip", "Wszystkie pliki", "*"});

  if (zip_to_save.empty())
    return false;

  if (FileUtils::FileExists(zip_to_save)) {
    auto e1 = FileUtils::WriteFile(zip_to_save, "", sizeof(""));
  }

  zip_error_t error;
  zip_error_init(&error);
  zip_source_t *z_src = zip_source_buffer_create("", 0, 0, &error);

  zip_t *z;
  z = zip_open_from_source(z_src, ZIP_CREATE, &error);
  if (!z) {
    std::cerr << "NOT OK: " << zip_error_strerror(&error) << "\n";
    zip_error_fini(&error);
    return std::unexpected(2);
  }

  // to keep data after zip_close
  zip_source_keep(z_src);

  std::vector<char *> data;
  size_t curfold_len = selected_scene->get_folder().u8string().size();
  for (auto &ent : std::filesystem::recursive_directory_iterator(
           selected_scene->get_folder())) {

    if (!std::filesystem::is_regular_file(ent))
      continue;

    auto res_fs = FileUtils::ReadFile(ent.path());
    if (!res_fs.has_value()) {
      std::string path = selected_scene->get_folder().string();
      switch (res_fs.error()) {
      case -2:
        Log::log(Log::ERROR | Log::SEV_MED, 0, "App",
                 TL(MSG_GENERIC_FILE_NOT_FOUND), fmt::make_format_args(path));
        break;

      case -1:
        Log::log(Log::ERROR | Log::SEV_MED, 0, "App",
                 TL(MSG_GENERIC_OPEN_ERROR), fmt::make_format_args(path));
        break;

      case 1:
        Log::log(Log::ERROR | Log::SEV_MED, 0, "App",
                 TL(MSG_GENERIC_READ_ERROR), fmt::make_format_args(path));
        break;

      default:
        break;
      }
      zip_error_fini(&error);
      zip_close(z);
      for (char *src : data)
        delete[] src;
      return std::unexpected(4);
    }

    std::u8string path = ent.path().u8string();
    path = path.substr(curfold_len + 1, path.size() - curfold_len);
#ifdef _WIN32
    for (auto &c : path) {
      if (*(char *)&c == '\\')
        *(char *)&c = '/';
    }
#endif
    std::cerr << "path is " << std::string(path.begin(), path.end()) << "\n";
    zip_source_t *source =
        zip_source_buffer(z, res_fs.value().data, res_fs.value().length, 0);
    data.push_back(res_fs.value().data);

    std::string path_ = std::string(path.begin(), path.end());
    if (zip_file_add(z, path_.c_str(), source, ZIP_FL_ENC_UTF_8) < 0) {
      zip_source_free(source);
      zip_error_fini(&error);
      zip_close(z);
      for (char *src : data)
        delete[] src;
      std::cerr << "zip_file_add(): " << zip_strerror(z) << "\n";
      return std::unexpected(5);
    }
  }
  // zip_source_t *source  = zip_source_buffer(z, "Cześć", sizeof("Cześć"), 0);
  // zip_file_add(z, "test.txt", source, ZIP_FL_ENC_UTF_8);

  if (zip_close(z) < 0) {
    std::cerr << "Can't close zip archive: " << zip_strerror(z) << "\n";
    zip_error_fini(&error);
    for (char *src : data)
      delete[] src;
    return std::unexpected(6);
  }

  zip_error_fini(&error);
  for (char *src : data)
    delete[] src;

  zip_stat_t stat;
  zip_stat_init(&stat);
  if (zip_source_stat(z_src, &stat) < 0) {
    std::cerr << "Can't stat source (zip archive): "
              << zip_error_strerror(zip_source_error(z_src)) << "\n";
    zip_source_free(z_src);
    return std::unexpected(7);
  }

  if (zip_source_open(z_src) < 0) {
    std::cerr << "Can't open source (zip archive): "
              << zip_error_strerror(zip_source_error(z_src)) << "\n";
    zip_source_free(z_src);
    return std::unexpected(8);
  }

  char *buffer = new char[stat.size];

  if ((zip_uint64_t)zip_source_read(z_src, buffer, stat.size) < stat.size) {
    std::cerr << "Can't read data from source (zip archive): "
              << zip_error_strerror(zip_source_error(z_src)) << "\n";
    zip_source_free(z_src);
    delete[] buffer;
    return std::unexpected(9);
  }
  zip_source_free(z_src);

  auto res_fs2 = FileUtils::WriteFile(zip_to_save, buffer, stat.size);
  delete[] buffer;

  if (!res_fs2.has_value()) {
    Log::log(Log::ERROR | Log::SEV_MED, 0, "Scene",
             res_fs2.error() == -1 ? TL(MSG_GENERIC_OPEN_ERROR)
                                   : TL(MSG_GENERIC_WRITE_ERROR),
             fmt::make_format_args(zip_to_save));
    return std::unexpected(10);
  }

  return true;
}

#define ZIPERR(x)                                                              \
  zip_close(z);                                                                \
  zip_error_fini(&error);                                                      \
  return std::unexpected(x);

#define json_assert(assert_)                                                   \
  if (!(assert_)) {                                                            \
    Log::log(Log::ERROR | Log::SEV_MED, 0, "App", TL(MSG_LOADING_JSON_ERROR),  \
             fmt::make_format_args(#assert_));                                 \
    yyjson_doc_free(doc);                                                      \
    delete[] scene_data;                                                       \
    zip_source_close(scene_src);                                               \
    ZIPERR(10);                                                                \
  }

#define RMSCENEDIR()                                                           \
  try {                                                                        \
    std::filesystem::remove_all(scene_folder);                                 \
  } catch (std::filesystem::filesystem_error & err) {                          \
    std::string path1 = err.path1().string();                                  \
    std::cerr << "Can't delete directory '" << path1 << "'\n";                 \
  }

std::expected<bool, int> App::import_scenes() {
  std::vector<std::string> zips_to_open =
      ipfd::open_file("Wybór archiwuw", "",
                      {"Archiwum zip (.zip)", "*.zip", "Wszystkie pliki", "*"},
                      ipfd::opt::multiselect);

  for (const auto &archive : zips_to_open) {
    std::cerr << "Importing archive " << archive << "\n";
    auto res_fs =
        FileUtils::ReadFile(std::u8string(archive.begin(), archive.end()));
    if (!res_fs.has_value()) {
      const std::string &path = archive;
      switch (res_fs.error()) {
      case -2:
        Log::log(Log::ERROR | Log::SEV_MED, 0, "App",
                 TL(MSG_GENERIC_FILE_NOT_FOUND), fmt::make_format_args(path));
        break;

      case -1:
        Log::log(Log::ERROR | Log::SEV_MED, 0, "App",
                 TL(MSG_GENERIC_OPEN_ERROR), fmt::make_format_args(path));
        break;

      case 1:
        Log::log(Log::ERROR | Log::SEV_MED, 0, "App",
                 TL(MSG_GENERIC_READ_ERROR), fmt::make_format_args(path));
        break;

      default:
        break;
      }
      return std::unexpected(res_fs.error());
    }

    zip_error_t error;
    zip_error_init(&error);
    zip_source_t *z_src = zip_source_buffer_create(
        res_fs.value().data, res_fs.value().length, 0, &error);

    zip_t *z;
    z = zip_open_from_source(z_src, ZIP_RDONLY, &error);
    if (!z) {
      std::cerr << "NOT OK: " << zip_error_strerror(&error) << "\n";
      zip_source_close(z_src);
      zip_error_fini(&error);
      return std::unexpected(2);
    }

    if (zip_source_is_deleted(z_src)) {
      std::cerr << "Archive '" << archive << "' is empty\n";
      zip_source_close(z_src);
      zip_error_fini(&error);
      return std::unexpected(3);
    }

    zip_int64_t scenejson_loc =
        zip_name_locate(z, "scene.json", ZIP_FL_ENC_UTF_8);
    if (scenejson_loc == -1) {
      std::cerr << "Can't find file 'scene.json' inside zip archive '"
                << archive << "': " << zip_error_strerror(&error) << "\n";
      ZIPERR(4);
    }

    std::filesystem::path scene_folder;
    // stat json file and check if it can be loaded
    {
      zip_stat_t jsonstat;
      zip_stat_init(&jsonstat);
      if (zip_stat_index(z, scenejson_loc, 0, &jsonstat) < 0) {
        std::cerr << "Can't stat scene.json inside zip archive '" << archive
                  << "': " << zip_error_strerror(&error) << "\n";
        ZIPERR(5);
      }

      zip_source_t *scene_src =
          zip_source_zip_file(z, z, scenejson_loc, 0, 0, -1, NULL);
      if (!scene_src) {
        std::cerr << "Can't create source of scene.json inside zip archive '"
                  << archive << "': " << zip_error_strerror(&error) << "\n";
        ZIPERR(6);
      }

      if (zip_source_open(scene_src) < 0) {
        std::cerr << "Can't open source of scene.json inside zip archive '"
                  << archive << "': " << zip_error_strerror(&error) << "\n";
        ZIPERR(7);
      }

      char *scene_data = new char[jsonstat.size + 1];
      scene_data[jsonstat.size] = '\0';
      if (zip_source_read(scene_src, scene_data, jsonstat.size) <
          jsonstat.size) {
        std::cerr
            << "Can't read entire source of scene.json inside zip archive '"
            << archive << "': " << zip_error_strerror(&error) << "\n";
        delete[] scene_data;
        ZIPERR(8);
      }

      yyjson_read_err jsonerr;
      yyjson_doc *doc = yyjson_read_opts(scene_data, jsonstat.size,
                                         YYJSON_READ_ALLOW_COMMENTS |
                                             YYJSON_READ_ALLOW_TRAILING_COMMAS,
                                         NULL, &jsonerr);

      if (!doc) {
        Log::log(Log::ERROR | Log::SEV_MED, 0, "Scene",
                 TL(MSG_PARSING_JSON_ERROR),
                 fmt::make_format_args(jsonerr.msg, jsonerr.code, jsonerr.pos));
        ZIPERR(9);
      }

      std::cerr << "scene.json contents:\n" << scene_data << "\n";

      yyjson_val *root = yyjson_doc_get_root(doc);
      json_assert(yyjson_is_obj(root));

      yyjson_val *format_version_json = yyjson_obj_get(root, "format-version");
      json_assert(format_version_json != NULL);
      json_assert(yyjson_is_num(format_version_json));
      int format_version = yyjson_get_int(format_version_json);

      yyjson_val *app_version_json = yyjson_obj_get(root, "app-version");
      json_assert(app_version_json != NULL);
      json_assert(yyjson_is_num(app_version_json));
      int app_version = yyjson_get_int(app_version_json);

      yyjson_val *selected_sheet_json = yyjson_obj_get(root, "selected-sheet");
      json_assert(selected_sheet_json != NULL);
      json_assert(yyjson_is_str(selected_sheet_json));
      std::string selected_sheet = yyjson_get_str(selected_sheet_json);

      if (yyjson_val *sheet2sampler = yyjson_obj_get(root, "sheet2sampler"))
        json_assert(yyjson_is_obj(sheet2sampler));

      yyjson_val *objects = yyjson_obj_get(root, "objects");
      json_assert(objects != NULL);
      json_assert(yyjson_is_arr(objects));

      if (yyjson_val *prefabs_json = yyjson_obj_get(root, "prefabs"))
        json_assert(yyjson_is_arr(prefabs_json));

      yyjson_val *scene_name_json = yyjson_obj_get(root, "name");
      json_assert(scene_name_json != NULL);
      json_assert(yyjson_is_str(scene_name_json));
      std::string scene_name = yyjson_get_str(scene_name_json);

      yyjson_doc_free(doc);
      delete[] scene_data;

      if (zip_source_close(scene_src) < 0) {
        std::cerr << "Can't close source of scene.json inside zip archive '"
                  << archive << "': " << zip_error_strerror(&error) << "\n";
        ZIPERR(10);
      }

      int k = 0;
      bool valid_name = true;
      if (scene_name.size() > 1 && scene_name[0] >= 'A' &&
          scene_name[0] <= 'Z' && scene_name[1] == ':')
        valid_name = false;

      if (valid_name)
        for (char c : scene_name) {
          if (c == '/' || c == '\\' || (c == '.' && k == 0) ||
              (c == '.' && k < scene_name.size() - 1 &&
               scene_name[k + 1] == '.')) {
            valid_name = false;
            break;
          }
          k++;
        }

      if (!valid_name) {
        std::cerr << "Scene name '" << scene_name << "' is not allowed\n";
        ZIPERR(11);
      }

      scene_folder = FileUtils::APP_ROOT / "scenes" /
                     std::u8string(scene_name.begin(), scene_name.end());

      if (std::filesystem::exists(scene_folder)) {
        std::cerr << "Scene '" << scene_name << "' already exists\n";
        ZIPERR(11);
      }

      try {
        if (!std::filesystem::create_directory(scene_folder))
          throw std::runtime_error("");
      } catch (std::filesystem::filesystem_error &err) {
        std::string path1 = err.path1().string();
        Log::log(Log::ERROR | Log::SEV_MED, 0, "App",
                 TL(MSG_SCENE_DIR_CREATE_ERROR), fmt::make_format_args(path1));
        ZIPERR(12);
      } catch (std::runtime_error &err) {
        Log::log(Log::ERROR | Log::SEV_MED, 0, "App", TL(MSG_SCENE_DIR_EXISTS),
                 fmt::make_format_args(scene_name));
        ZIPERR(12);
      }
    }

    zip_int16_t numfiles = zip_get_num_entries(z, 0);
    zip_stat_t stat;
    for (int64_t i = 0; i < numfiles; i++) {
      zip_stat_init(&stat);
      if (zip_stat_index(z, i, 0, &stat) < 0) {
        std::cerr << "Can't stat file #" << i << " inside zip archive '"
                  << archive << "': " << zip_error_strerror(&error) << "\n";
        RMSCENEDIR();
        ZIPERR(5);
      }

      std::cerr << "zip file path: " << stat.name << "\n";

      zip_source_t *zf_src = zip_source_zip_file(z, z, i, 0, 0, -1, NULL);
      if (!zf_src) {
        std::cerr << "Can't create source of file '" << stat.name
                  << "' inside zip archive '" << archive
                  << "': " << zip_error_strerror(&error) << "\n";
        RMSCENEDIR();
        ZIPERR(6);
      }

      if (zip_source_open(zf_src) < 0) {
        std::cerr << "Can't open source of file '" << stat.name
                  << "' inside zip archive '" << archive
                  << "': " << zip_error_strerror(&error) << "\n";
        RMSCENEDIR();
        ZIPERR(7);
      }

      char *file_data = new char[stat.size + 1];
      file_data[stat.size] = '\0';
      if (zip_source_read(zf_src, file_data, stat.size) < stat.size) {
        std::cerr << "Can't read entire source of '" << stat.name
                  << "' inside zip archive '" << archive
                  << "': " << zip_error_strerror(&error) << "\n";
        delete[] file_data;
        ZIPERR(8);
      }
      char *c;
      std::u8string_view path((char8_t *)stat.name, 0);
      for (c = (char *)stat.name; *c != '\0'; c++) {
        if (*c == '/') {
#ifdef _WIN32
          *c = '\\';
#endif
          path = std::u8string_view((char8_t *)stat.name, c - stat.name);

          try {
            std::filesystem::create_directory(scene_folder / path);
          } catch (std::filesystem::filesystem_error &err) {
            std::string path1 = err.path1().string();
            Log::log(Log::ERROR | Log::SEV_MED, 0, "App",
                     TL(MSG_SCENE_DIR_CREATE_ERROR),
                     fmt::make_format_args(path1));
            delete[] file_data;
            ZIPERR(12);
          }
        }
      }

      path = std::u8string_view((char8_t *)stat.name, c - stat.name);

      auto err = FileUtils::WriteFileIfNotExists(scene_folder / path, file_data,
                                                 stat.size);
      if (!err.has_value()) {
        std::string path = (scene_folder / path).string();
        Log::log(Log::ERROR | Log::SEV_MED, 0, "Scene",
                 err.error() == -1 ? TL(MSG_GENERIC_OPEN_ERROR)
                                   : TL(MSG_GENERIC_WRITE_ERROR),
                 fmt::make_format_args(path));
        delete[] file_data;
        ZIPERR(13);
      }

      delete[] file_data;
    }

    zip_close(z);
  }

  return true;
}
