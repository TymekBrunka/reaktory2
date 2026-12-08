#pragma once
#include <Logging.hpp>
#include <Renderer.hpp>
#include <Scene.hpp>
#include <chrono>
#include <filesystem>
#include <fstream>
// #define IMGUI_DEFINE_MATH_OPERATORS
// #include <ImNodeFlow.h>
#include <imgui.h>
// #include <stdatomic.h>

struct LogMessage {
  uint8_t tag;
  const char *context;
  std::string timestamp;
  std::string message;
};

struct LoggerData {
  std::chrono::year_month_day last_day;
  // std::string filepath;
  std::string filepath_en;
<<<<<<< HEAD
  std::ofstream file;
  std::ofstream file_en;
=======
  // std::ofstream file;
  // std::ofstream file_en;
>>>>>>> 613715df25b9c449b50f6dc72c88092a21d031db
  void *sqlite3_conn = nullptr;
  void *sqlite3_preppared_statement = nullptr;

  std::vector<LogMessage> logs;
};

class App {
private:
  static bool translations_initialised;
  static bool logger_initialised;
<<<<<<< HEAD
  static Log::write_fun log_file_writer;
  // static Log::write_fun log_db_writer;
=======
  // static Log::write_fun log_file_writer;
  static Log::write_fun log_db_writer;
>>>>>>> 613715df25b9c449b50f6dc72c88092a21d031db
  static Log::write_fun log_imgui_writer;

  static Log::Logger logger;
  static LoggerData file_logger_data;

public:
  bool mousebuttonL = false;
  bool mousebuttonR = false;

private:
  bool scene_window_selected = false;
  Renderer::rTexture2D icon_tex;
  Renderer::rTexture2D keybinds_tex;
  Renderer::rTexture2D new_scene_tex;
  Renderer::rTexture2D icons;
  Renderer::rect_size in_window_cursor_pos{0, 0};
  const char *current_modal = nullptr;

public:
  struct {
    bool front = false;
    bool back = false;
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
  } input;
  glm::vec3 movement_input{};

  inline void set_movement_vec() {
    movement_input = glm::vec3(input.front - input.back,
                               input.right - input.left, input.up - input.down);
  }

private:
  Renderer::Image new_scene_img;
  Renderer::Render render;

  struct string_hash {
    using is_transparent = void;
    [[nodiscard]] inline size_t operator()(const char *txt) const {
      return std::hash<std::string_view>{}(txt);
    }
    [[nodiscard]] inline size_t operator()(std::string_view txt) const {
      return std::hash<std::string_view>{}(txt);
    }
    [[nodiscard]] inline size_t operator()(const std::string &txt) const {
      return std::hash<std::string>{}(txt);
    }
  };

  const std::string *selected_scene_idx = nullptr;
  Scene *scene_to_be_selected = nullptr;
  Scene *selected_scene = nullptr;
  Scene *previously_selected_scene = nullptr;
  std::unordered_map<std::string, Scene, string_hash, std::equal_to<>> scenes;

  void draw_gui();
  void draw_popup();

  void add_element_items_gui();

public:
  App() = default;
  ~App() = default;
  App(const App &other) = delete;
  App &operator=(const App &other) = delete;
  App(App &&other) = delete;
  App &operator=(App &&other) = delete;

  static bool init_translations();
  static bool set_directory_globals();
  static bool make_directories(const std::filesystem::path &path);
  static void init_logger();

  inline bool is_scene_window_selected() const { return scene_window_selected; }

  inline bool does_have_modal() const { return current_modal; }

  inline Scene *get_selected_scene() const { return selected_scene; }

  bool IconMenuItem(int idx, const char *label, Renderer::rTexture2D tex = 0);
  void AddIconToDrawlist(int idx, ImVec2 offset = ImVec2(0, 0),
                         Renderer::rTexture2D tex = 0);

  ImVec4 adjustHSV(const ImVec4 &Color, const float HueShift,
                   const float SaturationScale, const float ValueShift);

  void adjustAccent(const float HueShift, const float SaturationScale,
                    const float ValueShift);

  bool init();
  void draw_self();
  void draw_object_tree(Object *node, int idx, bool is_descendant = false);
  void run();
  void shutdown();

  bool add_scene(const std::string &name = std::string());
  bool open_scene(const std::string &name = std::string());

  void add_model();
  void add_texture();

  std::expected<bool, int> export_scene();
  std::expected<bool, int> import_scenes();
};
