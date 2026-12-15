#include <App.hpp>

#include "FileUtils.hpp"
#include "Model.hpp"
#include "ObjectPool.hpp"
#include "Renderer.hpp"
#include "ResourceManager.hpp"
#include "Scene.hpp"
#include "Sheet.hpp"
#include "glm/ext/quaternion_common.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "imgui.h"
#include "pfd/pfd.hpp"
#include "stdlib.h"
#include <FontsAwesome/IconsFontAwesome6.h>
#include <cfloat>
#include <cstdio>
#include <filesystem>
#include <imgui_stdlib.h>
#include <iostream>

#include "Logging.hpp"

#include <ImGuizmo.h>
#include <string>
#include <type_traits>

extern ImGuizmo::OPERATION mCurrentGizmoOperation;
extern ImGuizmo::MODE mCurrentGizmoMode;

#define ICONS_MODULO 4
#define ICONS_IDX_HEIGHT 4

struct imrect2 {
  ImVec2 s;
  ImVec2 e;
};

static imrect2 icon_cords(int idx) {
  ImVec2 start =
      ImVec2((idx % ICONS_MODULO) * (1.0f / ICONS_MODULO),
             1.0f - ((idx / ICONS_MODULO) * (1.0f / ICONS_IDX_HEIGHT)));
  ImVec2 end =
      ImVec2(((idx % ICONS_MODULO) + 1) * (1.0f / ICONS_MODULO),
             1.0f - (((idx / ICONS_MODULO) + 1) * (1.0f / ICONS_IDX_HEIGHT)));
  imrect2 rect{start, end};
  return rect;
}

void App::AddIconToDrawlist(int idx, ImVec2 offset, Renderer::rTexture2D tex) {
  ImVec2 pos = ImGui::GetItemRectMin();
  ImDrawList *drawlist = ImGui::GetWindowDrawList();

  imrect2 ic = icon_cords(idx);
  drawlist->AddImage((ImTextureRef)(tex ? tex : icons),
                     ImVec2(pos.x + 1 + offset.x, pos.y + 1 + offset.y),
                     ImVec2(pos.x + 21 + offset.x, pos.y + 21 + offset.y), ic.s,
                     ic.e);
}

bool App::IconMenuItem(int idx, const char *label, Renderer::rTexture2D tex) {
  bool ret = ImGui::MenuItem(label);
  AddIconToDrawlist(idx, ImVec2(0, 0), tex);
  return ret;
}

static bool CenteredButton(const char *label) {
  ImGui::SetCursorPosX(
      (ImGui::GetWindowSize().x - ImGui::CalcTextSize(label).x) / 2);
  return ImGui::Button(label);
}

static void DragVec3(float width, const char *invisilabel, float *vec3) {
  ImGui::PushID(invisilabel);
  ImVec2 tmp = ImGui::GetCursorPos();
  ImGui::SetNextItemWidth(width / 3.0);
  ImGui::PushStyleColor(ImGuiCol_FrameBg, 0xff0000aa);
  ImGui::DragFloat("##drag_1", vec3,
                   Scene::use_snapping ? Scene::snapping[0] : 0.01, -FLT_MAX,
                   FLT_MAX, "x: %0.3f");
  ImGui::PopStyleColor(1);
  ImGui::SetCursorPos(ImVec2(tmp.x + (width / 3.0), tmp.y));

  tmp = ImGui::GetCursorPos();
  ImGui::SetNextItemWidth(width / 3.0);
  ImGui::PushStyleColor(ImGuiCol_FrameBg, 0xff00aa00);
  ImGui::DragFloat("##drag_2", vec3 + 1,
                   Scene::use_snapping ? Scene::snapping[0] : 0.01, -FLT_MAX,
                   FLT_MAX, "y: %0.3f");
  ImGui::PopStyleColor(1);
  ImGui::SetCursorPos(ImVec2(tmp.x + (width / 3.0), tmp.y));

  ImGui::SetNextItemWidth(width / 3.0);
  ImGui::SetCursorPos(ImVec2(tmp.x + (width / 3.0), tmp.y));
  ImGui::PushStyleColor(ImGuiCol_FrameBg, 0xffaa0000);
  ImGui::DragFloat("##drag_3", vec3 + 2,
                   Scene::use_snapping ? Scene::snapping[0] : 0.01, -FLT_MAX,
                   FLT_MAX, "z: %0.3f");
  ImGui::PopStyleColor(1);
  ImGui::PopID();
}

void InputAllignedText(const char *text, float height = 22) {
  int textw = ImGui::CalcTextSize(text).x;
  ImGui::Dummy(ImVec2(textw, height));
  ImVec2 pmin = ImGui::GetItemRectMin();
  ImGui::GetWindowDrawList()->AddText(
      ImVec2(pmin.x, pmin.y - 11 + (height / 2) + 2), ImColor(255, 255, 255),
      text);
}

void OpenCustomCombo(const char *name) { ImGui::OpenPopup(name); }

bool BeginCustomCombo(const char *label, ImVec2 *wpos, ImVec2 *wpos2) {
  *wpos = ImGui::GetItemRectMax();
  *wpos2 = ImGui::GetItemRectMin();
  return ImGui::BeginPopup(label, ImGuiWindowFlags_NoMove);
}

void EndCustomCombo(ImVec2 wpos, ImVec2 wpos2) {
  ImVec2 wsize = ImGui::GetWindowSize();
  ImVec2 final;
  if (wpos.x - wpos2.x < wsize.x)
    final = ImVec2(wpos.x - wsize.x, wpos.y);
  else
    final = ImVec2(wpos2.x, wpos.y);

  if (final.x < 0)
    final.x = wpos2.x;

  if (final.x < 0)
    final.x = 0;
  else if (final.x + wsize.x > ImGui::GetIO().DisplaySize.x)
    final.x = ImGui::GetIO().DisplaySize.x - wsize.x;

  if (final.y + wsize.y > ImGui::GetIO().DisplaySize.y)
    final.y = ImGui::GetIO().DisplaySize.y - wsize.y;

  ImGui::SetWindowPos(final);
  ImGui::EndPopup();
}

bool BeginCustomCombo2(ImVec2 *wpos, ImVec2 *wpos2, const char *label,
                       const char *icon, const char *preview, int idx = 1,
                       float width = -1) {

  ImDrawList *drawlist = ImGui::GetWindowDrawList();
  ImGui::PushID(idx);
  bool ret = ImGui::Button(
      "##skrypt",
      ImVec2(width == -1 ? ImGui::GetContentRegionAvail().x - 8 : width, 26));
  ImGui::PopID();
  ImVec2 bpos = ImGui::GetItemRectMin();
  ImVec2 bpos2 = ImGui::GetItemRectMax();
  // drawlist->AddRectFilled(bpos, ImVec2(bpos.x + 16, bpos2.y), 0xFF54371E);
  drawlist->AddRectFilled(bpos, ImVec2(bpos.x + 16, bpos2.y), 0xFF1E1754);
  drawlist->AddTriangleFilled(
      ImVec2(bpos.x + 4, bpos.y + 8), ImVec2(bpos.x + 12, bpos.y + 8),
      ImVec2(bpos.x + 8, bpos.y + 16), ImColor(255, 255, 255));

  // float textw = ImGui::CalcTextSize(text).x;
  drawlist->AddText(ImVec2(bpos.x + 20, bpos.y + 6), ImColor(255, 255, 255),
                    icon);

  drawlist->AddText(ImVec2(bpos.x + 40, bpos.y + 5), ImColor(255, 255, 255),
                    preview);

  if (ret)
    OpenCustomCombo(label);
  return BeginCustomCombo(label, wpos, wpos2);
}

bool BeginSection(int idx, bool *collapse, const char *label, ImU32 hdrColor,
                  ImU32 bgColor) {
  ImDrawList *drawlist = ImGui::GetWindowDrawList();

  int textw = ImGui::CalcTextSize(label).x;
  ImGui::PushID(idx);
  if (ImGui::Button("##właściwości_btn", ImVec2(22, 22)))
    *collapse = !*collapse;
  ImGui::PopID();
  ImVec2 pmin = ImGui::GetItemRectMin();

  drawlist->AddRectFilled(
      pmin, ImVec2(pmin.x + ImGui::GetContentRegionMax().x - 8, pmin.y + 22),
      hdrColor);

  if (*collapse)
    drawlist->AddTriangleFilled(
        ImVec2(pmin.x + 4, pmin.y + 4), ImVec2(pmin.x + 18, pmin.y + 11),
        ImVec2(pmin.x + 4, pmin.y + 18), ImColor(255, 255, 255));
  else
    drawlist->AddTriangleFilled(
        ImVec2(pmin.x + 4, pmin.y + 4), ImVec2(pmin.x + 18, pmin.y + 4),
        ImVec2(pmin.x + 11, pmin.y + 18), ImColor(255, 255, 255));

  drawlist->AddText(ImVec2(pmin.x + 30, pmin.y + 2), ImColor(255, 255, 255),
                    label);

  ImGui::PushStyleColor(ImGuiCol_ChildBg, bgColor);
  return !*collapse &&
         ImGui::BeginChild(idx, ImVec2(ImGui::GetContentRegionAvail().x, 0),
                           ImGuiChildFlags_AlwaysAutoResize |
                               ImGuiChildFlags_AutoResizeY);
}

// AAAAAA
// -----------------------------------------------------------------------------------------------------------

static void type_object_draw_recursive(Scene *selected_scene,
                                       ImGuiTextFilter &filter, objH *obj,
                                       Object *node, int idx);

static void type_object_draw(Scene *selected_scene, ImVec2 *wpos, ImVec2 *wpos2,
                             objH *obj) {
  Object *node = selected_scene->objPool.get(selected_scene->objPool.rootH());
  Object *node2 = selected_scene->objPool.get(*obj);

  if (BeginCustomCombo2(wpos, wpos2, "model##model", ICON_FA_DRAW_POLYGON,
                        node2 ? node2->name.c_str() : "(brak)")) {

    static ImGuiTextFilter filter;
    if (ImGui::IsWindowAppearing()) {
      ImGui::SetKeyboardFocusHere();
      filter.Clear();
    }
    filter.Draw("model##model");

    for (int16_t i = 0; i < node->children.size() && !node->collapsed; i++) {
      ImGui::PushID(i);
      type_object_draw_recursive(selected_scene, filter, obj,
                                 selected_scene->objPool.getChildOf(node, i),
                                 node->children[i]);
      ImGui::PopID();
    }

    EndCustomCombo(*wpos, *wpos2);
  }
}

static void type_object_draw_recursive(Scene *selected_scene,
                                       ImGuiTextFilter &filter, objH *obj,
                                       Object *node, int idx) {

  if (filter.PassFilter(node->name.c_str()) &&
      ImGui::Selectable(node->name.c_str(), node->toHandle(idx) == *obj)) {
    *obj = node->toHandle(idx);
    return;
  }

  ImGui::Indent(4);
  for (int16_t i = 0; i < node->children.size() && !node->collapsed; i++) {
    ImGui::PushID(i);
    type_object_draw_recursive(selected_scene, filter, obj,
                               selected_scene->objPool.getChildOf(node, i),
                               node->children[i]);
    ImGui::PopID();
  }
  ImGui::Unindent(4);
}

static void type_omodel_draw(Scene *selected_scene, ImVec2 *wpos, ImVec2 *wpos2,
                             oModel *omodel) {
  ImGui::SetCursorPosX(8);
  InputAllignedText("Model", 26);
  ImGui::SameLine();

  if (BeginCustomCombo2(wpos, wpos2, "model", ICON_FA_DRAW_POLYGON,
                        omodel->model.c_str())) {

    static ImGuiTextFilter filter;
    if (ImGui::IsWindowAppearing()) {
      ImGui::SetKeyboardFocusHere();
      filter.Clear();
    }
    filter.Draw("model");

    for (const auto &[name, model] : selected_scene->resMan.GetModelsMap()) {

      if (!filter.PassFilter(name.c_str()))
        continue;

      if (ImGui::Selectable(name.c_str(), omodel->model == name)) {
        omodel->model = name;
        omodel->animation_idx = -1;
        size_t old_size = omodel->materials.size();
        omodel->materials.resize(model.materials.size());
        for (int i = old_size; i < omodel->materials.size(); i++) {
          omodel->materials[i] = Material{};
        }
      }
    }
    EndCustomCombo(*wpos, *wpos2);
  }
}

static void type_material_draw(Scene *selected_scene, ImVec2 *wpos,
                               ImVec2 *wpos2, Material &material) {

  ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 15);
  ImGui::ColorEdit4("##kolor", &material.color_diffuse.x,
                    ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);
  ImGui::SameLine();

  if (BeginCustomCombo2(wpos, wpos2, "##obraz", ICON_FA_IMAGES,
                        material.diffuse1.c_str(), 1,
                        ImGui::GetContentRegionAvail().x - 64)) {
    static ImGuiTextFilter filter;
    if (ImGui::IsWindowAppearing()) {
      ImGui::SetKeyboardFocusHere();
      filter.Clear();
    }
    filter.Draw("obrazy");

    float w_width = ImGui::GetWindowSize().x;
    ImVec2 image_size = ImVec2(50, 50);
    float width_accumulator = image_size.x + 12;

    {
      if (ImGui::Button("(brak)", ImVec2(image_size.x + 6, image_size.y + 6))) {
        material.diffuse1 = "";
      }

      if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNone))
        ImGui::SetTooltip("(brak)");

      ImGui::SameLine();
    }

    for (const auto &[name, texture] :
         selected_scene->resMan.GetTexturesMap()) {

      if (!filter.PassFilter(name.c_str()))
        continue;

      if (ImGui::ImageButton(name.c_str(), (ImTextureRef)texture, image_size,
                             ImVec2(0, 1), ImVec2(1, 0))) {

        material.diffuse1 = name;
      }

      if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNone))
        ImGui::SetTooltip("%s", name.c_str());

      width_accumulator += image_size.x + 12;
      if (width_accumulator + image_size.x + 12 < w_width - 8)
        ImGui::SameLine();
      else
        width_accumulator = 0;
    }

    EndCustomCombo(*wpos, *wpos2);
  }
  ImGui::SameLine();
  ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 15);

  int diffuse1 = selected_scene->resMan.GetTexture(material.diffuse1);

  if (diffuse1 != -1) {
    ImGui::Image((ImTextureRef)diffuse1, ImVec2(50, 50), ImVec2(0, 1),
                 ImVec2(1, 0));
  } else {
    ImGui::Button("(brak)", ImVec2(50, 50));
  }
}

static void type_datapoint_draw(Scene *selected_scene, ImVec2 *wpos,
                                ImVec2 *wpos2, DPHeader &header,
                                bool update_text = false,
                                oDataPoint2 *odatapoint = nullptr) {

  if (BeginCustomCombo2(wpos, wpos2, "header", ICON_FA_HEADING,
                        header.header.c_str())) {

    if (ImGui::Selectable("(brak)", header.header_idx == -1)) {
      header.header = "";
      header.header_idx = -1;
      if (update_text)
        odatapoint->update_text(&selected_scene->sampler);
    }

    int j = 0;
    for (const auto &hdr : selected_scene->sampler.header_names) {
      if (ImGui::Selectable(hdr.c_str(), j == header.header_idx)) {
        header.header = hdr;
        header.header_idx = j;
        if (update_text)
          odatapoint->update_text(&selected_scene->sampler);
      }
      j++;
    }
    EndCustomCombo(*wpos, *wpos2);
  }
}

static void draw_params_ui(Scene *selected_scene, ImVec2 *wpos, ImVec2 *wpos2,
                           Object *node) {
  int i = 1;
  for (auto &param_ : node->lua_params) {

    const ScriptClass &sc =
        selected_scene->objPool.get_script_classes()[node->script_class_idx];

    ImGui::PushID(i);
    const ScriptClass::Param &scparam = sc.params[i - 1];
    LuaParam &param = *(LuaParam *)&param_;

    ImGui::SetCursorPosX(8);
    InputAllignedText(scparam.name.c_str(), 26);
    ImGui::SameLine();

    ImDrawList *drawlist = ImGui::GetWindowDrawList();
    ImVec2 cpos = ImGui::GetCursorPos();
    // bool ret = ImGui::Button(
    //     "##skrypt_", ImVec2(ImGui::GetContentRegionAvail().x - 8,
    //     26));
    bool ret = ImGui::Button("##skrypt_", ImVec2(16, 22));
    ImVec2 bpos = ImGui::GetItemRectMin();

    if (Nil *value = (Nil *)std::get_if<Nil>(&param)) {
      ImGui::SetCursorPos(ImVec2(cpos.x + 16, cpos.y));
      ret |= ImGui::Button("nil##nil",
                           ImVec2(ImGui::GetContentRegionAvail().x - 8, 22));

    } else if (bool *value = (bool *)std::get_if<bool>(&param)) {
      ImGui::SetCursorPos(ImVec2(cpos.x + 16, cpos.y));
      ImGui::Checkbox("##bool##bool", value);

    } else if (int *value = (int *)std::get_if<int>(&param)) {
      ImGui::SetCursorPos(ImVec2(cpos.x + 16, cpos.y));
      ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 8);
      ImGui::InputInt("##int##int", value);

    } else if (float *value = (float *)std::get_if<float>(&param)) {
      ImGui::SetCursorPos(ImVec2(cpos.x + 16, cpos.y));
      ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 8);
      ImGui::InputFloat("##float##float", value);

    } else if (std::string *value =
                   (std::string *)std::get_if<std::string>(&param)) {
      ImGui::SetCursorPos(ImVec2(cpos.x + 16, cpos.y));
      ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 8);
      ImGui::InputText("##string##string", value);

    } else if (Material *value = (Material *)std::get_if<Material>(&param)) {
      ImGui::SetCursorPos(ImVec2(cpos.x + 16, cpos.y));
      ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 8);
      type_material_draw(selected_scene, wpos, wpos2, *value);

    } else if (objH *value = (objH *)std::get_if<objH>(&param)) {
      ImGui::SetCursorPos(ImVec2(cpos.x + 16, cpos.y));
      ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 8);
      type_object_draw(selected_scene, wpos, wpos2, value);

    } else if (_ModelName *value =
                   (_ModelName *)std::get_if<_ModelName>(&param)) {
      ImGui::SetCursorPos(ImVec2(cpos.x + 16, cpos.y));
      ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 8);

      if (BeginCustomCombo2(wpos, wpos2, "model##model", ICON_FA_DRAW_POLYGON,
                            value->model.c_str())) {

        static ImGuiTextFilter filter;
        if (ImGui::IsWindowAppearing()) {
          ImGui::SetKeyboardFocusHere();
          filter.Clear();
        }
        filter.Draw("model##model");

        for (const auto &[name, model] :
             selected_scene->resMan.GetModelsMap()) {

          if (!filter.PassFilter(name.c_str()))
            continue;

          if (ImGui::Selectable(name.c_str(), value->model == name)) {
            value->model = name;
          }
        }
        EndCustomCombo(*wpos, *wpos2);
      }
    } else if (_HeaderName *value =
                   (_HeaderName *)std::get_if<_HeaderName>(&param)) {
      ImGui::SetCursorPos(ImVec2(cpos.x + 16, cpos.y));
      ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 8);
      static oDataPoint2 dp{.headers = {DPHeader{}}};
      int hdridx = dp.headers[0].header_idx;
      int sheetidx = dp.sheet_idx;
      type_datapoint_draw(selected_scene, wpos, wpos2, dp.headers[0], false,
                          &dp);
      if (dp.headers[0].header_idx != hdridx || dp.sheet_idx != sheetidx)
        value->header = dp.headers[0].header;
    }

    ImVec2 bpos2 = ImGui::GetItemRectMax();
    drawlist->AddRectFilled(bpos, ImVec2(bpos.x + 16, bpos2.y), 0xFF1E1754);
    drawlist->AddTriangleFilled(
        ImVec2(bpos.x + 4, bpos.y + 8), ImVec2(bpos.x + 12, bpos.y + 8),
        ImVec2(bpos.x + 8, bpos.y + 16), ImColor(255, 255, 255));

    if (ret)
      OpenCustomCombo("skrypt");

    if (BeginCustomCombo("skrypt", wpos, wpos2)) {
      if (1 & scparam.types) {
        if (ImGui::Selectable("wartość logiczna"))
          param = false;
      }
      if (2 & scparam.types) {
        if (ImGui::Selectable("liczba całkowita"))
          param = 0;
      }
      if (4 & scparam.types) {
        if (ImGui::Selectable("liczba rzeczywista"))
          param = 0.0f;
      }
      if (8 & scparam.types) {
        if (ImGui::Selectable("łańcuch znaku"))
          param = std::string();
      }
      if (16 & scparam.types) {
        if (ImGui::Selectable("materiał"))
          param = Material{};
      }
      if (32 & scparam.types) {
        if (ImGui::Selectable("objekt"))
          param = objH{};
      }
      if (64 & scparam.types) {
        if (ImGui::Selectable("model"))
          param = _ModelName{};
      }
      if (128 & scparam.types) {
        if (ImGui::Selectable("nagłówek"))
          param = _HeaderName{};
      }
      EndCustomCombo(*wpos, *wpos2);
    }

    ImGui::PopID();
    i++;
  }
}

// -------------------------------------------------------------------------------------------------------------------

void show_cell_value(const CellValue *cv) {
  if (const NullCell *value = std::get_if<NullCell>(cv)) {
    ImGui::TextUnformatted("");
  } else if (const ErrorCell *value = std::get_if<ErrorCell>(cv)) {
    ImGui::Text("Błąd: %s", value->msg.c_str());
  } else if (const std::string *value = std::get_if<std::string>(cv)) {
    ImGui::TextUnformatted(value->c_str());
  } else if (const int64_t *value = std::get_if<int64_t>(cv)) {
    ImGui::Text("%d", (int)*value);
  } else if (const double *value = std::get_if<double>(cv)) {
    ImGui::Text("%.2lf", *value);
  } else if (const bool *value = std::get_if<bool>(cv)) {
    ImGui::TextUnformatted(*value ? "Prawda" : "Fałsz");
  } else if (const tm *value = std::get_if<tm>(cv)) {
    static char dtbuf[50] = {0};
    if (value->tm_mday == 0)
      strftime(dtbuf, sizeof(dtbuf), "%H:%M:%S", value);
    else
      strftime(dtbuf, sizeof(dtbuf), "%Y-%m-%d %H:%M:%S", value);
    ImGui::SetCursorPosX(8);
    ImGui::TextUnformatted(dtbuf);
  }
}

void App::add_element_items_gui() {
  if (ImGui::Selectable(ICON_FA_FOLDER " węzeł", false)) {
    Object *node = selected_scene->objPool.get(
        selected_scene->objPool.add_node(selected_scene->selected_object));
    node->name = "węzeł";
  }
  if (ImGui::Selectable(ICON_FA_CHESS_ROOK " model", false)) {
    selected_scene->objPool.add_model_node(selected_scene->resMan,
                                           selected_scene->selected_object, "");
  }
  if (ImGui::Selectable(ICON_FA_LOCATION_DOT " widok danych", false)) {
    Object *node = selected_scene->objPool.get(selected_scene->objPool.add_node(
        selected_scene->selected_object, oDataPoint2{}));
    node->name = "widok danych";
  }

  if (ImGui::Selectable(ICON_FA_COMMENT_DOTS " napis w 3D", false)) {
    Object *node = selected_scene->objPool.get(selected_scene->objPool.add_node(
        selected_scene->selected_object, Text3D{}));
    node->name = "napis w 3D";
  }

  ImGui::SeparatorText("gotowce");

  for (int i = 1; i < selected_scene->prefabs.size(); i++) {
    const auto &prefab = selected_scene->prefabs[i];
    Object *obj = selected_scene->objPool.get(prefab.obj);
    if (!obj)
      continue;

    ImGui::PushID(i);
    if (ImGui::Selectable(obj->name.c_str())) {
      Object *node =
          selected_scene->objPool.get(selected_scene->objPool.add_node(
              selected_scene->selected_object,
              oPrefab{.idx = i,
                      .script_class_idx = obj->script_class_idx,
                      .prefab_params = obj->lua_params}));
      node->name = obj->name;
      node->call_update(&selected_scene->objPool);
    }
    ImGui::PopID();
  }
}

void App::draw_object_tree(Object *node, int idx, bool is_descendant) {
  ImGui::PushID(idx);
  ImDrawList *drawlist = ImGui::GetWindowDrawList();
  static bool is_dragging = false;
  static objH object_to_drop = objH{.gen = 0, .idx = -1};

  ImVec2 winpos = ImGui::GetWindowPos();
  ImVec2 wsize = ImGui::GetWindowSize();
  ImVec2 mpos = ImGui::GetMousePos();
  // ImVec2 cpos = ImVec2(mpos.x - winpos.x + ImGui::GetScrollX(),
  //                      mpos.y - winpos.y + ImGui::GetScrollY());

  if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
    is_dragging = false;
  }

  if (node->children.size() == 0) {
    ImGui::Dummy(ImVec2(16 + 1, 18));
    ImVec2 bpos = ImGui::GetItemRectMin();

    // drawlist->AddCircleFilled(ImVec2(bpos.x + 8, bpos.y + 9), 4,
    //                           ImColor(100, 100, 100));
    drawlist->AddRectFilled(ImVec2(bpos.x + 7, bpos.y),
                            ImVec2(bpos.x + 9, bpos.y + 18),
                            ImColor(50, 50, 50));
    drawlist->AddRectFilled(ImVec2(bpos.x + 7, bpos.y + 8),
                            ImVec2(bpos.x + 15, bpos.y + 10),
                            ImColor(50, 50, 50));

  } else {
    if (ImGui::Button("##collapse_button", ImVec2(16 + 1, 18)))
      node->collapsed = !node->collapsed;
    ImVec2 bpos = ImGui::GetItemRectMin();
    ImVec2 bpos_max = ImGui::GetItemRectMax();
    drawlist->AddRectFilled(bpos, bpos_max,
                            ImGui::GetColorU32(ImGuiCol_WindowBg));
    if (node->collapsed)
      drawlist->AddTriangleFilled(
          ImVec2(bpos.x + 4, bpos.y + 5), ImVec2(bpos.x + 4, bpos.y + 13),
          ImVec2(bpos.x + 12, bpos.y + 9), ImColor(ImColor(100, 100, 100)));
    else
      drawlist->AddTriangleFilled(
          ImVec2(bpos.x + 4, bpos.y + 5), ImVec2(bpos.x + 8, bpos.y + 13),
          ImVec2(bpos.x + 12, bpos.y + 5), ImColor(ImColor(100, 100, 100)));
  }

  ImGui::SameLine();
  if (ImGui::Button("##baton", ImVec2(ImGui::GetContentRegionAvail().x, 18))) {
    selected_scene->selected_object = node->toHandle(idx);
  }

  if (ImGui::BeginPopupContextItem("node_ctx")) {
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 4));
    if (ImGui::Selectable(ICON_FA_TRASH_CAN " usuń")) {
      if (idx !=
          selected_scene->prefabs[selected_scene->current_prefab].obj.idx) {
        selected_scene->objPool.remove(node->toHandle(idx));
        ImGui::PopStyleVar(1);
        ImGui::EndPopup();
        ImGui::CloseCurrentPopup();
        ImGui::PopID();
        return;
      }
    }

    ImGui::SeparatorText("inne");
    if (ImGui::Selectable("wytnij jako gotowiec")) {
      selected_scene->prefabs.push_back(
          Scene::Prefab{.obj = node->toHandle(idx)});
      if (Object *parent = selected_scene->objPool.get(node->parent)) {
        int i = 0;
        for (int16_t child : parent->children) {
          if (child == node->toHandle(idx).idx) {
            parent->children.erase(parent->children.begin() + i);
            break;
          }
          i++;
        }
      }
    }
    ImGui::SeparatorText("dodaj");
    add_element_items_gui();
    ImGui::PopStyleVar(1);
    ImGui::EndPopup();
  }

  if (ImGui::IsItemActive()) {
    is_dragging = true;
    object_to_drop = node->toHandle(idx);
  }

  ImVec2 bpos2 = ImGui::GetItemRectMin();
  ImVec2 bpos2_max = ImGui::GetItemRectMax();

  if (node->toHandle(idx) != selected_scene->selected_object)
    drawlist->AddRectFilled(bpos2, bpos2_max,
                            ImGui::GetColorU32(ImGuiCol_WindowBg));

  if (mpos.x <= winpos.x + wsize.x && mpos.x >= winpos.x &&
      mpos.y <= winpos.y + wsize.y && mpos.y >= winpos.y)
    if (!is_descendant && node->toHandle(idx) != object_to_drop &&
        mpos.y < bpos2_max.y && mpos.y > bpos2.y)

      if (is_dragging)
        drawlist->AddRectFilled(ImVec2(bpos2.x, bpos2_max.y),
                                ImVec2(bpos2_max.x, bpos2_max.y - 2),
                                ImColor(0, 100, 200));

      else if (Object *obj = selected_scene->objPool.get(object_to_drop)) {

        if (Object *parent = selected_scene->objPool.get(obj->parent)) {
          for (int16_t i = 0; i < parent->children.size(); i++) {
            if (parent->children[i] == object_to_drop.idx) {
              parent->children.erase(parent->children.begin() + i);
              break;
            }
          }
        }

        obj->transform =
            glm::inverse(node->current_parent_transform * node->transform) *
            obj->current_parent_transform * obj->transform;
        node->children.push_back(object_to_drop.idx);
        obj->parent = node->toHandle(idx);
        object_to_drop.idx = -1;
        ImGui::PopID();
        return;
      }

  if (const oNode *onode = std::get_if<oNode>(&node->variant)) {
    float char_vis_width = ImGui::CalcTextSize(ICON_FA_FOLDER).x;
    drawlist->AddText(ImVec2(bpos2.x + 11 - (char_vis_width / 2), bpos2.y + 1),
                      ImColor(50, 100, 200), ICON_FA_FOLDER);
  } else if (const oModel *omodel = std::get_if<oModel>(&node->variant)) {
    float char_vis_width = ImGui::CalcTextSize(ICON_FA_CHESS_ROOK).x;
    drawlist->AddText(ImVec2(bpos2.x + 11 - (char_vis_width / 2), bpos2.y + 1),
                      ImColor(200, 50, 50), ICON_FA_CHESS_ROOK);
  } else if (const oDataPoint2 *odatapoint =
                 std::get_if<oDataPoint2>(&node->variant)) {
    float char_vis_width = ImGui::CalcTextSize(ICON_FA_LOCATION_DOT).x;
    drawlist->AddText(ImVec2(bpos2.x + 11 - (char_vis_width / 2), bpos2.y + 1),
                      ImColor(70, 190, 70), ICON_FA_LOCATION_DOT);

  } else if (const Text3D *text3d = std::get_if<Text3D>(&node->variant)) {
    float char_vis_width = ImGui::CalcTextSize(ICON_FA_COMMENT_DOTS).x;
    drawlist->AddText(ImVec2(bpos2.x + 11 - (char_vis_width / 2), bpos2.y + 1),
                      ImColor(70, 190, 70), ICON_FA_COMMENT_DOTS);
  } else if (const oPrefab *oprefab = std::get_if<oPrefab>(&node->variant)) {
    float char_vis_width = ImGui::CalcTextSize(ICON_FA_CUBE).x;
    drawlist->AddText(ImVec2(bpos2.x + 11 - (char_vis_width / 2), bpos2.y + 1),
                      ImColor(50, 100, 200), ICON_FA_CUBE);
  }
  drawlist->AddText(ImVec2(bpos2.x + 22 + 3, bpos2.y + 1),
                    ImColor(220, 220, 220), node->name.c_str());

  ImGui::Indent(8);
  for (int16_t i = 0; i < node->children.size() && !node->collapsed; i++)
    draw_object_tree(selected_scene->objPool.getChildOf(node, i),
                     node->children[i],
                     node->toHandle(idx) == object_to_drop || is_descendant);
  ImGui::Unindent(8);
  ImGui::PopID();

  object_to_drop.idx =
      idx == selected_scene->prefabs[selected_scene->current_prefab].obj.idx &&
              !is_dragging
          ? -1
          : object_to_drop.idx;
}

void App::draw_gui() {
  // static char model_name_buffer[200] = {0};
  // static char texture_name_buffer[200] = {0};
  // static std::string owned_string;

  if (ImGui::BeginMainMenuBar()) {

    if (ImGui::BeginMenu("Plik")) {
      ImGui::MenuItem(" " ICON_FA_FILE_ARROW_DOWN
                      "  (ctrl+S) Zapisz (wszystko)");
      if (IconMenuItem(0, "      (ctrl+O) Otwórz dostępną scenę"))
        open_scene();
      if (IconMenuItem(0, "      (ctrl+N) Utwórz nową scenę"))
        add_scene();
      if (IconMenuItem(9, "      (ctrl+I) Importuj sceny"))
        auto e1 = import_scenes();
      if (IconMenuItem(10, "      (ctrl+E) Eksportuj scenę"))
        auto e1 = export_scene();
      ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Edycja")) {
      IconMenuItem(5, "      (alt+D) Załaduj model");
      IconMenuItem(6, "      (alt+F) Załaduj teksturę");
      ImGui::Separator();

      if (selected_scene) {
        Scene::Prefab &current_prefab =
            selected_scene->prefabs[selected_scene->current_prefab];
        if (selected_scene->objPool.get(current_prefab.obj)) {
          ImGui::Button(ICON_FA_MOBILE_BUTTON " zaktualizuj gotowiec",
                        ImVec2(ImGui::GetContentRegionAvail().x, 22));
          current_prefab.gen++;
        }
      }

      ImGui::Checkbox("      Osi względne do objektu",
                      &Scene::use_local_coords);
      AddIconToDrawlist(2, ImVec2(24, 0));
      mCurrentGizmoMode =
          Scene::use_local_coords ? ImGuizmo::LOCAL : ImGuizmo::WORLD;
      ImGui::Checkbox("      Używaj kroku", &Scene::use_snapping);

      static float snapping = 0.1f;
      ImGui::InputFloat("rozmiar kroku", &snapping);
      Scene::snapping[0] = snapping;
      Scene::snapping[1] = snapping;
      Scene::snapping[2] = snapping;

      ImGui::EndMenu();
    }

    ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetColorU32(ImGuiCol_Header));
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetColorU32(ImGuiCol_WindowBg));
    ImGui::SameLine();
    if (ImGui::Button("     O programie", ImVec2(100, 21))) {
      ImGui::PopStyleColor(2);
      current_modal = "O programie";
    } else
      ImGui::PopStyleColor(2);

    ImVec2 bpos = ImGui::GetItemRectMin();
    ImGui::GetWindowDrawList()->AddImage((ImTextureRef)icon_tex,
                                         ImVec2(bpos.x + 2, bpos.y + 1),
                                         ImVec2(bpos.x + 19, bpos.y + 20));

    ImGui::EndMainMenuBar();
  }

#ifndef NDEBUG
  ImGui::ShowDemoWindow();

  if (ImGui::Begin("Debug")) {
    ImGui::Text("LMB: %1b", mousebuttonL);
    ImGui::Text("RMB: %1b", mousebuttonR);
    if (selected_scene_idx) {
      ImGui::Text("Selected scene %s\n  %p", selected_scene_idx->c_str(),
                  selected_scene);

      ImGui::TextUnformatted("objPool");
      Object *root =
          selected_scene->objPool.get(selected_scene->objPool.rootH());
      for (int16_t i = 0; i < selected_scene->objPool.real_size(); i++) {
        Object *obj = root + i;
        if (std::get_if<oEmptySlot>(&obj->variant))
          ImGui::Text("idx: %d (free slot)", i);
        else {
          ImGui::Text(
              "idx: %d, parent (i:g): %d:%d, script (i:np): %d:%d name: %s", i,
              obj->parent.idx, obj->parent.gen, obj->script_class_idx,
              obj->lua_params.size(), obj->name.c_str());
        }
      }
    } else
      ImGui::Text("Selected scene (none)\n  %p", selected_scene);
  }
  ImGui::End();
#endif

  if (ImGui::Begin(ICON_FA_NEWSPAPER " Logi")) {
    for (const auto &log : file_logger_data.logs) {
      if (log.tag & Log::ERROR)
        ImGui::TextColored(ImVec4(0.8, 0, 0, 1), "BŁĄD");
      else if (log.tag & Log::WARNING)
        ImGui::TextColored(ImVec4(1, 1, 0, 1), "UWAGA");
      else if (log.tag & Log::VERBOSE)
        ImGui::TextColored(ImVec4(0.2, 0.2, 0.2, 1), "SZCZEGÓŁ");
      else if (log.tag & Log::DEBUG)
        ImGui::TextColored(ImVec4(1, 0, 0.8, 1), "DEBUG");
      else
        ImGui::TextColored(ImVec4(0.2, 0.8, 0.2, 1), "INFO");

      ImGui::SameLine();
      ImGui::TextColored(ImVec4(0.2, 0.5, 1, 1), log.context);
      ImGui::SameLine();
      ImGui::TextColored(ImVec4(0.2, 0.2, 0.2, 1), log.timestamp.c_str());
      ImGui::SetCursorPosX(16);
      ImGui::TextWrapped("%s", log.message.c_str());
    }
    if (/*ScrollToBottom ||*/
        (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()))
      ImGui::SetScrollHereY(1.0f);
    // ScrollToBottom = false;
  }
  ImGui::End();

  if (ImGui::Begin("Scena")) {
    scene_window_selected = ImGui::IsWindowFocused();
    if (scenes.size() <= 0) {
      ImVec2 wsize = ImGui::GetWindowSize();
      float min_axis = wsize.x < wsize.y ? wsize.x : wsize.y;
      float img_size = min_axis > 400 ? 200 : min_axis - 200;

      ImGui::SetCursorPos(
          ImVec2((wsize.x - img_size) / 2, (wsize.y - img_size) / 2));

      ImGui::PushStyleColor(ImGuiCol_Button, ImGuiCol_WindowBg);
      if (ImGui::ImageButton("##Dodaj scenę", (ImTextureRef)new_scene_tex,
                             ImVec2(img_size, img_size), ImVec2(0, 1),
                             ImVec2(1, 0)))
        add_scene();
      if (CenteredButton("Brak otwartej sceny."))
        add_scene();
      if (CenteredButton("Stwórz scenę."))
        add_scene();
      if (CenteredButton("Otwórz scenę."))
        open_scene();
      ImGui::PopStyleColor(1);
    } else {
      scene_window_selected = ImGui::IsWindowFocused();
      ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));

      ImGui::SetCursorPos(ImVec2(0, 25));
      if (ImGui::BeginTabBar("scene_tab")) {
        previously_selected_scene = selected_scene;
        selected_scene_idx = nullptr;
        for (auto &[name, scene] : scenes) {
          if (ImGui::BeginTabItem(name.c_str(), NULL,
                                  &scene == scene_to_be_selected
                                      ? ImGuiTabItemFlags_SetSelected
                                      : ImGuiTabItemFlags_None)) {

            selected_scene_idx = &name;
            selected_scene = &scene;
            ImVec2 pos = ImGui::GetCursorScreenPos();
            ImVec2 sregion = ImGui::GetContentRegionMax();

            sregion = ImVec2(sregion.x + 8, sregion.y - 39);

            ImVec2 imTL = ImVec2(pos.x - 8, pos.y - 4);
            ImVec2 imBR = ImVec2(pos.x + sregion.x - 8, pos.y + sregion.y - 4);

            Renderer::rect_size sp = render.GetCursorPosition();
            in_window_cursor_pos = Renderer::rect_size{
                (int)(sp.width - imTL.x), (int)(-1 * (sp.height - imBR.y))};

            ImDrawList *drawlist = ImGui::GetWindowDrawList();

            ImGuizmo::SetDrawlist(drawlist);
            ImGuizmo::SetRect(imTL.x, imTL.y, imBR.x - imTL.x, imBR.y - imTL.y);

            if (previously_selected_scene != selected_scene) {
              std::string s = std::string("Reaktory - scena '") +
                              selected_scene->get_name() + "'";
              render.SetWindowTitle(s.c_str());
            }

            // moved this up bc otherwise the guizmo would be covered by scene
            // canvas
            drawlist->AddImage((ImTextureRef)scene.screen_canvas, imTL, imBR,
                               ImVec2(0, 1), ImVec2(1, 0));

            scene.updateMousePos(in_window_cursor_pos);
            scene.updateMouseButtonState(mousebuttonL, mousebuttonR);
            scene.updateBodyMovement(movement_input);
            scene.resize({(int)sregion.x, (int)sregion.y});
            // drawlist->AddImage((ImTextureRef)scene.screen_canvas, imTL,
            // imBR,
            //                    ImVec2(0, 1), ImVec2(1, 0));

            ImGui::EndTabItem();

            ImVec2 kbwnd_size(120, 160);
            ImVec2 posi = ImVec2(pos.x + sregion.x - kbwnd_size.x,
                                 pos.y + sregion.y - kbwnd_size.y);

            drawlist->AddRectFilled(
                posi, ImVec2(pos.x + sregion.x, pos.y + sregion.y),
                ImColor(0, 0, 0, 128));

            struct {
              int icon;
              const char *label;
            } keybinds_prev[] = {
                {0, "       zaznacz"},       {1, "       obrót kamerą"},
                {2, "       przód"},         {3, "       tył"},
                {4, "       lewo"},          {5, "       prawo"},
                {6, "       (spacja) góra"}, {7, "       (shift) dół"},
            };

            for (int i = 0;
                 i < sizeof(keybinds_prev) / sizeof(keybinds_prev[0]); i++) {
              ImVec2 offset = ImVec2(posi.x, posi.y + (18 * i));
              drawlist->AddText(offset, ImColor(255, 255, 255),
                                keybinds_prev[i].label);

              imrect2 ic = icon_cords(keybinds_prev[i].icon);
              drawlist->AddImage((ImTextureRef)keybinds_tex,
                                 ImVec2(1 + offset.x, 1 + offset.y),
                                 ImVec2(21 + offset.x, 21 + offset.y), ic.s,
                                 ic.e);
            }
          }
        }
        ImGui::EndTabBar();
      }

      ImGui::PopStyleVar();
    }
  }
  ImGui::End();
  if (selected_scene)
    selected_scene->render(render);

  scene_to_be_selected = nullptr;
  if (ImGui::Begin(ICON_FA_CUBES " Scena") && selected_scene) {
    ImGui::Text(ICON_FA_CUBES " Sceny (%d)", scenes.size());
    ImVec2 wsize = ImGui::GetWindowSize();
    if (ImGui::BeginChild("scena_child", ImVec2(wsize.x - 16, 70))) {
      for (auto &[name, scene] : scenes) {
        if (ImGui::Selectable(name.c_str(), &scene == selected_scene)) {
          selected_scene_idx = &name;
          selected_scene = &scene;
          scene_to_be_selected = &scene;
        }
      }
    }
    ImGui::EndChild();

    ImVec2 wpos;
    ImVec2 wpos2;

    InputAllignedText("zaznaczony 'gotowiec'");
    ImGui::SameLine();

    Object *prefab = selected_scene->objPool.get(
        selected_scene->prefabs[selected_scene->current_prefab].obj);
    if (BeginCustomCombo2(
            &wpos, &wpos2, "##objects##select_prefab_preview", ICON_FA_CUBE,
            prefab ? prefab->name.c_str() : "(nie zaznaczono żadnego)", 2)) {

      int i = 0;
      for (Scene::Prefab prefab : selected_scene->prefabs) {
        if (Object *prefab_obj = selected_scene->objPool.get(prefab.obj)) {
          ImGui::PushID(i + 1);
          if (ImGui::Selectable(prefab_obj->name.c_str(),
                                i == selected_scene->current_prefab)) {
            selected_scene->current_prefab = i;
            selected_scene->selected_object = objH{.gen = 0, .idx = -1};
          }
          ImGui::PopID();
        }
        i++;
      }
      EndCustomCombo(wpos, wpos2);
    }

    ImGui::Text(ICON_FA_CUBE " Objekty (%d)", selected_scene->objPool.size());
    ImGui::SameLine();

    if (BeginCustomCombo2(&wpos, &wpos2, "##objects##add_object", "",
                          "dodaj objekt", 1)) {
      add_element_items_gui();
      EndCustomCombo(wpos, wpos2);
    }

    // Object *root =
    // selected_scene->objPool.get(selected_scene->objPool.rootH());
    objH root = selected_scene->prefabs[selected_scene->current_prefab].obj;

    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
    if (selected_scene->objPool.get(root)) {
      if (ImGui::BeginChild(1)) {
        draw_object_tree(selected_scene->objPool.get(root), root.idx);
      }
      ImGui::EndChild();
    } else
      selected_scene->current_prefab = 0;
    ImGui::PopStyleVar(1);
  };
  ImGui::End();

  if (!selected_scene_idx)
    selected_scene = nullptr;

  if (ImGui::Begin(ICON_FA_WRENCH " Właściwości") && selected_scene) {
    Object *node = selected_scene->objPool.get(selected_scene->selected_object);

    if (node) {

      Scene::Prefab &current_prefab =
          selected_scene->prefabs[selected_scene->current_prefab];
      if (selected_scene->objPool.get(current_prefab.obj)) {
        if (ImGui::Button(ICON_FA_MOBILE_BUTTON " zaktualizuj gotowiec",
                          ImVec2(ImGui::GetContentRegionAvail().x, 22)))
          current_prefab.gen++;
      }

      static bool hideobjprop = false;

      if (BeginSection(1, &hideobjprop, ICON_FA_CUBE " objekt",
                       ImColor(50, 50, 50), ImColor(25, 25, 25))) {
        ImDrawList *drawlist = ImGui::GetWindowDrawList();
        ImGui::Dummy(ImVec2(2, 2));

        ImGui::SetCursorPosX(8);
        InputAllignedText("Nazwa");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 8);
        ImGui::InputText("##nazwa", &node->name);

        ImGui::SetCursorPosX(8);
        InputAllignedText("Skrypt", 26);
        ImGui::SameLine();

        ImVec2 wpos;
        ImVec2 wpos2;
        if (BeginCustomCombo2(
                &wpos, &wpos2, "skrypt", ICON_FA_MICROCHIP,
                node->script_class_idx == -1
                    ? "(brak)"
                    : selected_scene->objPool
                          .get_script_classes()[node->script_class_idx]
                          .name.c_str())) {
          ImDrawList *drawlist = ImGui::GetWindowDrawList();
          ImVec2 ra = ImGui::GetContentRegionAvail();

          static ImGuiTextFilter sc_filter;
          if (ImGui::IsWindowAppearing()) {
            ImGui::SetKeyboardFocusHere();
            sc_filter.Clear();
          }
          sc_filter.Draw("skrypt");
          ImGui::Dummy(ImVec2(0, 3));

          bool ret = ImGui::Selectable(
              "##sc_button", -1 == node->script_class_idx, 0, ImVec2(ra.x, 16));
          ImVec2 bpos = ImGui::GetItemRectMin();
          drawlist->AddText(ImVec2(bpos.x + 1, bpos.y + 2),
                            ImColor(255, 255, 255), "(brak)");
          if (ret)
            node->change_script_class(&selected_scene->objPool, -1);

          int sc_idx = 0;
          for (const auto &sc : selected_scene->objPool.get_script_classes()) {

            if (!sc_filter.PassFilter(sc.name.c_str()))
              continue;

            ImGui::PushID(sc_idx);
            ret = ImGui::Selectable("##sc_button",
                                    sc_idx == node->script_class_idx, 0,
                                    ImVec2(ra.x, 16));

            bpos = ImGui::GetItemRectMin();
            drawlist->AddText(ImVec2(bpos.x + 2, bpos.y + 3),
                              ImColor(255, 255, 255), ICON_FA_MICROCHIP);
            drawlist->AddText(ImVec2(bpos.x + 22, bpos.y + 2),
                              ImColor(255, 255, 255), sc.name.c_str());
            if (ret)
              node->change_script_class(&selected_scene->objPool, sc_idx);

            ImGui::PopID();
            sc_idx++;
          }
          EndCustomCombo(wpos, wpos2);
        }

        float translation[3] = {0};
        float rotation[3] = {0};
        float scale[3] = {0};

        glm::mat4 world2local =
            node->current_parent_transform * node->transform;

        if (selected_scene->selected_object !=
            selected_scene->objPool.rootH()) {
          ImGuizmo::DecomposeMatrixToComponents(glm::value_ptr(world2local),
                                                translation, rotation, scale);

          ImGui::Dummy(ImVec2(0, 0));

          ImGui::SetCursorPosX(8);
          InputAllignedText("pozycja");
          ImGui::SameLine();
          DragVec3(ImGui::GetContentRegionAvail().x - 8, "##drag_translation",
                   translation);

          ImGui::SetCursorPosX(8);
          InputAllignedText("obrót    ");
          ImGui::SameLine();
          DragVec3(ImGui::GetContentRegionAvail().x - 8, "##drag_rotation",
                   rotation);

          ImGui::SetCursorPosX(8);
          InputAllignedText("skala    ");
          ImGui::SameLine();
          DragVec3(ImGui::GetContentRegionAvail().x - 8, "##drag_scale", scale);

          ImGuizmo::RecomposeMatrixFromComponents(translation, rotation, scale,
                                                  glm::value_ptr(world2local));

          node->transform =
              glm::inverse(node->current_parent_transform) * world2local;
        }

        ImGui::Dummy(ImVec2(2, 2));
      }
      if (!hideobjprop)
        ImGui::EndChild();
      ImGui::PopStyleColor(1);

      static bool hidescriptprop = false;

      if (node->script_class_idx != -1 &&
          BeginSection(2, &hidescriptprop, ICON_FA_MICROCHIP " skrypt",
                       ImColor(25, 150, 25), ImColor(0, 75, 25))) {
        ImGui::Dummy(ImVec2(2, 2));
        ImVec2 wpos;
        ImVec2 wpos2;

        draw_params_ui(selected_scene, &wpos, &wpos2, node);

        ImGui::Dummy(ImVec2(2, 2));
      }
      if (node->script_class_idx != -1 && !hidescriptprop)
        ImGui::EndChild();
      if (node->script_class_idx != -1)
        ImGui::PopStyleColor(1);

      if (oModel *omodel = (oModel *)std::get_if<oModel>(&node->variant)) {
        static bool hidemodelprop = false;
        if (BeginSection(3, &hidemodelprop, ICON_FA_DRAW_POLYGON " model",
                         0xFF0054DB, 0xFF0C1F3D)) {

          ImGui::Dummy(ImVec2(2, 2));
          ImVec2 wpos;
          ImVec2 wpos2;

          type_omodel_draw(selected_scene, &wpos, &wpos2, omodel);

          int i = 0;
          ImGui::SetCursorPosX(8);
          for (auto &material : omodel->materials) {
            ImGui::PushID(i);

            ImGui::SetCursorPosX(8);
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 15);

            InputAllignedText("Kolor", 26);
            ImGui::SameLine();
            ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 15);

            type_material_draw(selected_scene, &wpos, &wpos2, material);
            ImGui::PopID();
            i++;
          }
          ImGui::Dummy(ImVec2(0, 10));

          ManagedModel *model = selected_scene->resMan.GetModel(omodel->model);

          if (model) {
            const char *animation_name = "(brak)";
            if (omodel->animation_idx >= 0 &&
                omodel->animation_idx < model->model.GetAnimations().size())
              animation_name =
                  model->model.GetAnimations()[omodel->animation_idx]
                      .GetName()
                      .c_str();

            ImGui::SetCursorPosX(8);
            InputAllignedText("animacja", 26);
            ImGui::SameLine();

            if (BeginCustomCombo2(&wpos, &wpos2, "animacja",
                                  ICON_FA_PERSON_WALKING, animation_name, 2)) {
              int i = 0;

              if (ImGui::Selectable("(brak)", -1 == omodel->animation_idx))
                omodel->animation_idx = -1;

              for (const auto &animation : model->model.GetAnimations()) {
                if (ImGui::Selectable(animation.GetName().c_str(),
                                      i == omodel->animation_idx))
                  omodel->animation_idx = i;
                i++;
              }
              EndCustomCombo(wpos, wpos2);
            }
          } else {
            ImGui::TextWrapped(
                "animacja: (objekt nie posiada prawidłowego modelu)");
          }

          ImGui::SetCursorPosX(8);
          InputAllignedText("prędkość animacji");
          ImGui::SameLine();
          ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 8);
          ImGui::DragFloat("##prędkość animacji", &omodel->animation_speed, 0.1,
                           -FLT_MAX, FLT_MAX);

          // ManagedModel *model =
          // selected_scene->resMan.GetModel(omodel->model);
          Renderer::Animation *animation =
              model ? model->model.GetCurrentAnimation() : nullptr;

          ImGui::SetCursorPosX(8);
          InputAllignedText("czas animacji");
          ImGui::SameLine();
          ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 8);
          ImGui::SliderFloat("##czas animacji", &omodel->animation_time, 0,
                             animation ? animation->GetDuration() : 100);

          ImGui::Dummy(ImVec2(2, 2));
        }
        if (!hidemodelprop)
          ImGui::EndChild();
        ImGui::PopStyleColor(1);
      } else if (oDataPoint2 *odatapoint =
                     (oDataPoint2 *)std::get_if<oDataPoint2>(&node->variant)) {

        static bool hidedatapointprop = false;
        if (BeginSection(3, &hidedatapointprop,
                         ICON_FA_DRAW_POLYGON " widok danych", 0xFF0054DB,
                         0xFF0C1F3D)) {

          ImGui::Dummy(ImVec2(2, 2));
          ImVec2 wpos;
          ImVec2 wpos2;

          ImGui::SetCursorPosX(8);
          InputAllignedText("Nagłówki");
          ImGui::SameLine();

          static char headers[50] = {0};
          snprintf(headers, sizeof(headers), "ilość: %d",
                   (int)odatapoint->headers.size());

          if (BeginCustomCombo2(&wpos, &wpos2, "headers", ICON_FA_HEADING,
                                headers)) {

            if (ImGui::Button("Dodaj nagłówek")) {
              odatapoint->headers.push_back(DPHeader{});
            }

            int i = 0;
            for (auto &header : odatapoint->headers) {
              ImGui::PushID(i + 1);
              ImGui::SetCursorPosX(8);
              if (ImGui::Button(ICON_FA_TRASH)) {
                odatapoint->headers.erase(odatapoint->headers.begin() + i);
                odatapoint->update_text(&selected_scene->sampler);
                ImGui::PopID();
                break;
              }
              ImGui::SameLine();

              ImVec2 wp;
              ImVec2 wp2;

              type_datapoint_draw(selected_scene, &wp, &wp2, header, true,
                                  odatapoint);

              ImGui::InputDouble("min", &header.min);
              ImGui::InputDouble("max", &header.max);

              ImGui::PopID();
              i++;
            }
            EndCustomCombo(wpos, wpos2);
          }

          ImGui::Dummy(ImVec2(2, 2));
        }
        if (!hidedatapointprop)
          ImGui::EndChild();
        ImGui::PopStyleColor(1);
      } else if (Text3D *otext3d =
                     (Text3D *)std::get_if<Text3D>(&node->variant)) {

        static bool hidetext3dprop = false;
        if (BeginSection(4, &hidetext3dprop, ICON_FA_DRAW_POLYGON " napis",
                         0xFF0054DB, 0xFF0C1F3D)) {

          ImGui::Dummy(ImVec2(2, 2));
          ImVec2 wpos;
          ImVec2 wpos2;

          ImGui::SetCursorPosX(8);
          InputAllignedText("Tekst");
          ImGui::SameLine();
          ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 8);

          bool ud_requires_update = false;
          ImGui::InputTextMultiline(
              "##text3d##field", (std::string *)&otext3d->string(),
              ImVec2(0, 0), ImGuiInputTextFlags_CallbackEdit,
              [](ImGuiInputTextCallbackData *data) {
                bool *requires_update = (bool *)data->UserData;
                *requires_update = true;
                return 0;
              },
              &ud_requires_update);

          if (ud_requires_update) {
            otext3d->setText(otext3d->string().c_str());
            ud_requires_update = false;
          }

          ImGui::Dummy(ImVec2(2, 2));
        }
        if (!hidetext3dprop)
          ImGui::EndChild();
        ImGui::PopStyleColor(1);
      } else if (oPrefab *oprefab =
                     (oPrefab *)std::get_if<oPrefab>(&node->variant)) {

        static bool hideprefabparamprop = false;
        Object *obj = selected_scene->objPool.get(oprefab->root);
        if (obj &&
            BeginSection(5, &hideprefabparamprop, ICON_FA_MICROCHIP " skrypt",
                         ImColor(50, 100, 200), ImColor(25, 50, 100))) {
          ImGui::Dummy(ImVec2(2, 2));
          ImVec2 wpos;
          ImVec2 wpos2;

          draw_params_ui(selected_scene, &wpos, &wpos2, obj);

          ImGui::Dummy(ImVec2(2, 2));
        }
        if (obj && !hideprefabparamprop)
          ImGui::EndChild();
        if (obj)
          ImGui::PopStyleColor(1);
      }
    }
  }

  ImGui::End();

  if (ImGui::Begin(ICON_FA_DRAW_POLYGON " Modele") && selected_scene) {

    ImGui::Text(ICON_FA_DRAW_POLYGON " Modele (%d)",
                selected_scene->resMan.GetModelsMap().size());
    ImGui::SameLine();

    if (ImGui::Button(" + ")) {
      add_model();
    }
    ImGui::SameLine();

    static ImGuiTextFilter filter;
    if (ImGui::IsWindowAppearing()) {
      ImGui::SetKeyboardFocusHere();
      filter.Clear();
    }

    ImGui::TextUnformatted(ICON_FA_MAGNIFYING_GLASS);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    filter.Draw("##Wybierz model");

    int i = 1;
    static const void *el = nullptr;
    if (ImGui::BeginChild("###modele_child")) {
      for (const auto &[name, model] : selected_scene->resMan.GetModelsMap()) {
        if (filter.PassFilter(name.c_str()))
          if (ImGui::Selectable(name.c_str(), false)) {
            selected_scene->objPool.add_model_node(
                selected_scene->resMan, selected_scene->selected_object, name);
          }

        if (el == &name || el == nullptr) {
          if (ImGui::BeginPopupContextItem("models_ctx")) {
            el = &name;
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 4));
            ImGui::PushID(i);
            if (ImGui::Selectable(ICON_FA_TRASH_CAN " usuń")) {
              auto &modmap = selected_scene->resMan.GetModelsMap();

              std::cerr << "deleting model " << name << "\n";

              try {
                std::filesystem::remove_all(selected_scene->get_folder() /
                                            "models" / name);
              } catch (std::filesystem::filesystem_error &err) {
                std::string path1 = err.path1().string();
                Log::log(Log::ERROR | Log::SEV_MED, 0, "App",
                         TL(MSG_GENERIC_DIR_DELETE_ERROR),
                         fmt::make_format_args(path1));
              }
              ((std::remove_const<std::remove_reference<
                    decltype(modmap)>::type>::type *)&modmap)
                  ->erase(modmap.find(name));
              el = nullptr;
              ImGui::CloseCurrentPopup();
              ImGui::PopID();
              ImGui::PopStyleVar(1);
              ImGui::EndPopup();
              // ImGui::EndChild();
              break;
            }
            ImGui::PopID();
            ImGui::PopStyleVar(1);
            ImGui::EndPopup();
          } else
            el = nullptr;
        }
        i++;
      }
    }
    ImGui::EndChild();
  }
  ImGui::End();

  if (ImGui::Begin(ICON_FA_IMAGES " Tekstury") && selected_scene) {

    ImGui::Text(ICON_FA_IMAGE " Tekstury (%d)",
                selected_scene->resMan.GetTexturesMap().size());
    ImGui::SameLine();

    if (ImGui::Button(" + ")) {
      add_texture();
    }
    ImGui::SameLine();

    static ImGuiTextFilter filter;
    if (ImGui::IsWindowAppearing()) {
      ImGui::SetKeyboardFocusHere();
      filter.Clear();
    }

    ImGui::TextUnformatted(ICON_FA_MAGNIFYING_GLASS);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
    filter.Draw("##Wybierz obraz");

    if (ImGui::BeginChild("###textury_child")) {
      int i = 1;
      static const void *el = nullptr;
      float w_width = ImGui::GetWindowSize().x;
      float width_accumulator = 0;
      ImVec2 image_size = ImVec2(50, 50);
      for (const auto &[name, texture] :
           selected_scene->resMan.GetTexturesMap()) {

        if (!filter.PassFilter(name.c_str()))
          continue;

        ImGui::ImageButton(name.c_str(), (ImTextureRef)texture, image_size,
                           ImVec2(0, 1), ImVec2(1, 0));

        if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNone))
          ImGui::SetTooltip("%s", name.c_str());

        if (el == &name || el == nullptr) {
          if (ImGui::BeginPopupContextItem("textures_ctx")) {
            el = &name;
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 4));
            ImGui::PushID(i);
            if (ImGui::Selectable(ICON_FA_TRASH_CAN " usuń")) {
              auto &texmap = selected_scene->resMan.GetTexturesMap();

              std::cerr << "deleting texture " << name << "\n";

              try {
                std::filesystem::remove_all(selected_scene->get_folder() /
                                            "textures" / name);
              } catch (std::filesystem::filesystem_error &err) {
                std::string path1 = err.path1().string();
                Log::log(Log::ERROR | Log::SEV_MED, 0, "App",
                         TL(MSG_GENERIC_DELETE_ERROR),
                         fmt::make_format_args(path1));
              }
              ((std::remove_const<std::remove_reference<
                    decltype(texmap)>::type>::type *)&texmap)
                  ->erase(texmap.find(name));
              el = nullptr;
              ImGui::CloseCurrentPopup();
              ImGui::PopID();
              ImGui::PopStyleVar(1);
              ImGui::EndPopup();
              // ImGui::EndChild();
              break;
            }
            ImGui::PopID();
            ImGui::PopStyleVar(1);
            ImGui::EndPopup();
          } else
            el = nullptr;
        }

        width_accumulator += image_size.x + 12;
        if (width_accumulator + image_size.x + 12 < w_width - 8)
          ImGui::SameLine();
        else
          width_accumulator = 0;
      }
    }
    ImGui::EndChild();
  }
  ImGui::End();

  if (ImGui::Begin(ICON_FA_TABLE " Tabele") && selected_scene) {
    ImGui::Text(ICON_FA_TABLE " Tabele (%d)",
                selected_scene->get_sheets().size());
    ImGui::SameLine();
    if (ImGui::Button(" + ")) {
      std::vector<std::string> sheets_to_load = ipfd::open_file(
          "Wybór arkuszy", "",
          {"Arkusz excel (.xlsx)", "*.xlsx", "Wszystkie pliki", "*"},
          ipfd::opt::multiselect);

      for (const auto &wbook : sheets_to_load) {
        std::filesystem::path path = std::u8string(wbook.begin(), wbook.end());
        auto e1 = selected_scene->load_sheet(path);

        try {
          std::filesystem::copy(path, selected_scene->get_folder() /
                                          "excel_sheets" / path.filename());
        } catch (std::filesystem::filesystem_error &err) {
          std::string path1 = err.path1().string();
          std::string path2 = err.path2().string();
          Log::log(Log::ERROR | Log::SEV_MED, 0, "App",
                   TL(MSG_GENERIC_COPY_ERROR),
                   fmt::make_format_args(path1, path2));
        }
      }
    }

    ImVec2 wsize = ImGui::GetWindowSize();
    if (ImGui::BeginChild("sheets_child_tabs", ImVec2(wsize.x - 16, 0),
                          ImGuiChildFlags_AutoResizeY)) {

      int i = 1;
      static const void *el = nullptr;
      for (const auto &[name, sheet] : selected_scene->get_sheets()) {
        if (ImGui::Selectable(name.c_str(),
                              name == selected_scene->selected_sheet)) {
          selected_scene->selected_sheet = name;
        }

        if (el == &name || el == nullptr) {
          if (ImGui::BeginPopupContextItem("table_ctx")) {
            el = &name;
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 4));
            ImGui::PushID(i);
            if (ImGui::Selectable(ICON_FA_TRASH_CAN " usuń")) {

              std::cerr << "deleting sheet " << name << "\n";

              try {
                std::filesystem::remove_all(
                    selected_scene->get_folder() / "excel_sheets" /
                    (std::u8string(name.begin(), name.end()) + u8".xlsx"));
              } catch (std::filesystem::filesystem_error &err) {
                std::string path1 = err.path1().string();
                Log::log(Log::ERROR | Log::SEV_MED, 0, "App",
                         TL(MSG_GENERIC_DELETE_ERROR),
                         fmt::make_format_args(path1));
              }
              if (name == selected_scene->selected_sheet)
                selected_scene->selected_sheet = "";
              selected_scene->get_sheets().erase(
                  selected_scene->get_sheets().find(name));
              el = nullptr;
              ImGui::CloseCurrentPopup();
              ImGui::PopID();
              ImGui::PopStyleVar(1);
              ImGui::EndPopup();
              // ImGui::EndChild();
              break;
            }
            ImGui::PopID();
            ImGui::PopStyleVar(1);
            ImGui::EndPopup();
          } else
            el = nullptr;
        }
      }
    }
    ImGui::EndChild();

    const auto sheet_ =
        selected_scene->get_sheets().find(selected_scene->selected_sheet);

    if (sheet_ != selected_scene->get_sheets().end() &&
        selected_scene->sampler.headers.size() > 0) {
      const auto &sheet = sheet_->second;
      ImGui::Text(ICON_FA_TABLE " dane");
      ImVec2 region = ImGui::GetContentRegionAvail();
      region.y -= 100;
      if (ImGui::BeginChild(2, region)) {
        if (ImGui::BeginTable(
                selected_scene->selected_sheet.c_str(), sheet.headers.size(),
                ImGuiTableFlags_Resizable | ImGuiTableFlags_Reorderable |
                    ImGuiTableFlags_Hideable | ImGuiTableFlags_Borders |
                    ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
                    ImGuiTableFlags_SizingFixedFit)) {

          for (const auto header : sheet.headers) {
            ImGui::TableSetupColumn(header.c_str());
          }
          ImGui::TableHeadersRow();
          const CellValue *cv = sheet.data.data();
          for (const auto &row : sheet.rows) {
            static char dtbuf[20] = {0};
            strftime(dtbuf, sizeof(dtbuf), "%Y-%m-%d %H:%M:%S", &row.time);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            if (ImGui::Selectable(dtbuf, false,
                                  ImGuiSelectableFlags_SpanAllColumns |
                                      ImGuiSelectableFlags_AllowOverlap)) {

              if (selected_scene->sampler.sheet_idx != sheet.idx) {
                selected_scene->sampler.sheet_idx = sheet.idx;
                int i = 0;
                for (auto &hdr : selected_scene->sampler.sampler2sheet)
                  hdr = -1;
                for (const auto &[sht, smp] : sheet.sheet2sampler) {
                  selected_scene->sampler.sampler2sheet[smp] = sht;
                }
              }

              int i = 0;
              for (auto &cell : selected_scene->sampler.values) {
                int idx = selected_scene->sampler.sampler2sheet[i];
                if (idx < 1) {
                  cell = NullCell{};
                } else {
                  cell = sheet.data[row.offset + idx - 1];
                }
                i++;
              }

              selected_scene->sampler.emit_update = true;
              selected_scene->sampler.width = sheet.width;
              selected_scene->sampler.sheet_name = sheet_->first;
              selected_scene->sampler.row = row;
              selected_scene->sampler.ptr = sheet.data.data() + row.offset;
            }
            // ImGui::TextUnformatted(dtbuf);
            for (int i = 0; i < sheet.width; i++) {
              ImGui::TableNextColumn();
              show_cell_value(cv);
              cv++;
            }
          }
          ImGui::EndTable();
        }
      }
      ImGui::EndChild();

      if (ImGui::BeginTable(
              "##sheets##table_headers",
              selected_scene->sampler.header_names.size(),
              ImGuiTableFlags_Resizable | ImGuiTableFlags_Reorderable |
                  ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollX |
                  ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit)) {

        for (const auto header : selected_scene->sampler.header_names) {
          ImGui::TableSetupColumn(header.c_str());
        }
        ImGui::TableHeadersRow();
        ImGui::TableNextRow();
        int j = 0;
        auto sssheet = selected_scene->get_sheets().find(
            selected_scene->sampler.sheet_name);
        bool sheet_found = sssheet != selected_scene->get_sheets().end();
        Sheet *ssheet = (Sheet *)&sssheet->second;

        for (int hdr : selected_scene->sampler.sampler2sheet) {
          ImGui::TableSetColumnIndex(j);
          ImGui::PushID(j + 1);
          ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
          if (ImGui::BeginCombo(
                  "##sheets##table_header_combo",
                  sheet_found
                      ? (hdr == -1 ? "(brak)" : ssheet->headers[hdr].c_str())
                      : "(brak)")) {

            if (ImGui::Selectable("(brak)", !sheet_found)) {
              if (hdr != -1)
                ssheet->sheet2sampler.erase(ssheet->sheet2sampler.find(hdr));
              selected_scene->sampler.sampler2sheet[j] = -1;
            }

            if (sheet_found) {
              int k = 0;
              for (const std::string &sheethdr : ssheet->headers) {
                if (ImGui::Selectable(sheethdr.c_str(), hdr == k)) {
                  ssheet->sheet2sampler[k] = j;
                  selected_scene->sampler.sampler2sheet[j] = k;
                }
                k++;
              }
            }
            ImGui::EndCombo();
          }
          ImGui::PopID();
          j++;
        }

        j = 0;
        ImGui::TableNextRow();
        for (const auto &cv : selected_scene->sampler.values) {
          ImGui::TableSetColumnIndex(j);
          show_cell_value(&cv);
          j++;
        }

        ImGui::EndTable();
      }
    }
  }
  ImGui::End();
}
