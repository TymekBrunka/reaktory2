#pragma once
#include <Model.hpp>
#include <Renderer.hpp>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>
#include <stdatomic.h>
#include <string>

#include <LuaBindings.hpp>
#include <ObjectPool.hpp>
#include <ResourceManager.hpp>
#include <Sheet.hpp>
#include <vector>

struct Sampler {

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

  std::vector<int> sampler2sheet;
  std::unordered_map<std::string, int, string_hash, std::equal_to<>> headers;
  std::vector<std::string> header_names;
  std::vector<CellValue> values;

  bool emit_update = false;
  int sheet_idx = -1;
  int width = 0;
  std::string sheet_name;
  SheetRow row;
  const CellValue *ptr = nullptr;
};

class Scene {
  friend class SceneLuaBindings;
  friend class ScriptClass;
  bool render_selection_bb = false;

public:
  static Renderer::rProgram text_program;
  static Renderer::rProgram m_text_texture;
  static Renderer::rProgram m_text_length;
  static Renderer::rProgram m_text_height;
  static Renderer::rProgram m_text_position;

  static bool use_local_coords;
  static bool use_snapping;
  static float snapping[3];

private:
  static Renderer::rProgram m_text_ID;
  static Renderer::rProgram m_text_view;
  static Renderer::rProgram m_text_projection;
  static Renderer::rProgram m_text_pixel_size;
  static Renderer::rProgram skybox_program;
  static Renderer::rFBO skybox_fbo;
  static Renderer::rEBO skybox_ebo;
  static Renderer::rVAO skybox_vao;
  static Renderer::rProgram selection_bb_program;
  static Renderer::rFBO selection_bb_fbo;
  static Renderer::rVAO selection_bb_vao;
  static Renderer::rProgram tri_program;
  static Renderer::rFBO tri_fbo;
  static Renderer::rVAO tri_vao;

  static Renderer::rProgram skinning_program;

  static Renderer::rLocation skybox_loc;
  static Renderer::rLocation skybox_view_loc;
  static Renderer::rLocation skybox_projection_loc;

  static Renderer::rLocation model_view_loc;
  static Renderer::rLocation model_projection_loc;
  static Renderer::rLocation model_ID_loc;
  static Renderer::rLocation model_model_loc;

  static Renderer::rLocation selection_bb_view_loc;
  static Renderer::rLocation selection_bb_projection_loc;
  static Renderer::rLocation selection_bb_model_loc;
  static Renderer::rLocation selection_bb_min_loc;
  static Renderer::rLocation selection_bb_max_loc;

  bool initialised = false;
  bool mousebuttonL = false;
  bool mousebuttonR = false;
  bool mousebuttonLclick = false;
  // atomic_bool is_busy = true;
  bool is_busy = true;
  int next_sheet_idx = 0;
  Renderer::rect_size size{640, 480};
  glm::vec2 last_mpos{0, 0};
  Renderer::rect_size mpos{0, 0};
  // std::string current_folder;
  Renderer::rTexture2D skybox_texture = 0;
  Renderer::rFBO framebuffer = 0;
  Renderer::rRBO renderbuffer = 0;

public:
  Renderer::rTexture2D screen_canvas = 0;
  Renderer::rTexture2D color_canvas = 0;
  objH selected_object = {.gen = 1, .idx = 0}; // scene node
  int current_prefab = 0;
  std::string selected_sheet;

private:
  glm::vec3 input{};
  // struct {
  //   Renderer::rUnifomIdx camera_idx;
  //   Renderer::rUnifomIdx mpos_idx;
  // } ubo_locs;
  struct {
    glm::vec2 orientation{};
    glm::vec3 position{};
    glm::vec3 velocity{};
    glm::vec3 acceleration{};
  } body;
  glm::mat4x4 projection{};
  glm::mat4x4 view{};
  std::string name;
  std::filesystem::path current_folder{};

  lua_State *L;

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

  std::unordered_map<std::string, Sheet, string_hash, std::equal_to<>> sheets;

  bool create_framebuffer();
  void resize_framebuffer(Renderer::rect_size size);

  void updateCamera();
  void updateCameraAndBody(float delta);

  static bool create_folder_structure(const std::u8string &name,
                                      const std::filesystem::path &path);

  void draw_models_recursive(int16_t idx, float delta,
                             glm::mat4 parentTransform, objH parentObj);

  void draw_onscreen_recursive(int16_t idx, float delta,
                               glm::mat4 parentTransform, objH parentObj);

  void add_lua(lua_State *L);

  void populate_save_object_pool_recursive(
      int16_t *counter, int16_t idx,
      std::unordered_map<int16_t, int16_t> *pool2json,
      std::vector<int16_t> *pool_array);

  void save_script_param(const LuaParam &param, int16_t idx,
                         yyjson_mut_doc *doc, yyjson_mut_val *params,
                         std::unordered_map<int16_t, int16_t> *pool2json,
                         std::vector<int16_t> *pool_array, int16_t *counter);

  bool load_script_params(void *obj_script_params_iter_, void *doc_,
                          std::vector<LuaParam> &params);

public:
  struct Prefab {
    uint32_t gen = 1;
    objH obj;
  };

  std::vector<Prefab> prefabs{
      {.obj = objH{.gen = 1, .idx = 0}}}; // + scene root
  ResourceManager resMan{};
  ObjectPool objPool{};

  Sampler sampler;

  Scene() = default;
  Scene(const std::string &name);
  Scene(const Scene &other) = delete;
  Scene &operator=(const Scene &other) = delete;
  // Scene(Scene &&other);
  // Scene &operator=(Scene &&other);
  ~Scene();

  inline bool is_initialised() const { return initialised; }
  static void Cleanup();

  inline const std::string &get_name() const { return name; }

  inline decltype(sheets) &get_sheets() { return sheets; }

  inline const std::filesystem::path &get_folder() const {
    return current_folder;
  }

  static bool Init(Renderer::Render &render);
  bool init(Renderer::Render &render);
  void cleanup();

  void render(Renderer::Render &render);

  // retuns whether it needs redraw
  bool resize(Renderer::rect_size size);

  inline void updateBodyMovement(const glm::vec3 &input_) { input = input_; }

  inline void updateMousePos(const Renderer::rect_size &pos) { mpos = pos; }

  inline void updateMouseButtonState(bool left, bool right) {
    mousebuttonLclick = left && !mousebuttonL;
    mousebuttonL = left;
    mousebuttonR = right;
  }

  void rename(const std::string &name);
  // void updateSkybox(Renderer::rCubeMap skybox);
  bool save();

  std::expected<bool, bool> load_sheet(const std::filesystem::path &path);

  bool load();
};
