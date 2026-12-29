#include "ObjectPool.hpp"
#include "Sheet.hpp"
#include "glm/ext/vector_float4.hpp"
#include <LuaBindings.hpp>
#include <Scene.hpp>
#include <cstring> // for memset bc cppussy cpp tries to destroy object that's not yet created (junk memory)
#include <iostream>

void ScriptClass::destroy() {
  if (tableidx != -1) {
    lua_rawgeti(L, LUA_REGISTRYINDEX, SCENE_SCRIPT_CLASSES_IDX);
    lua_pushnil(L);
    lua_rawseti(L, -2, tableidx + 1);
    scene->objPool.script_class_free_list.push_back(tableidx);
  }
}

ScriptClass::ScriptClass(const ScriptClass &other) {
  L = other.L;
  tableidx = other.tableidx;
  scene = other.scene;
  name = other.name;
  params = other.params;
}

ScriptClass &ScriptClass::operator=(const ScriptClass &other) {
  if (this != &other) {
    L = other.L;
    tableidx = other.tableidx;
    scene = other.scene;
    name = other.name;
    params = other.params;
  }
  return *this;
}

ScriptClass::ScriptClass(ScriptClass &&other) {
  L = other.L;
  tableidx = other.tableidx;
  name = std::move(other.name);
  params = std::move(other.params);
  other.L = nullptr;
  other.tableidx = -1;
  Scene *tmp = scene;
  scene = other.scene;
  other.scene = tmp;
}

ScriptClass &ScriptClass::operator=(ScriptClass &&other) {
  if (this != &other) {
    L = other.L;
    tableidx = other.tableidx;
    name = std::move(other.name);
    params = std::move(other.params);
    other.L = nullptr;
    other.tableidx = -1;
    Scene *tmp = scene;
    scene = other.scene;
    other.scene = tmp;
  }
  return *this;
}

class SceneLuaBindings {
public:
  static int scene_get_name(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Scene *, "Scene");
    LUAB_MCARGCHECK(0);
    lua_pushstring(L, (*ud)->name.c_str());
    return 1;
  }

  static int scene_tostring(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Scene *, "Scene");
    LUAB_MCARGCHECK(0);
    lua_pushfstring(L, "Scene {name = %s, objects = %d}", (*ud)->name.c_str(),
                    (*ud)->objPool.size());
    return 1;
  }

  static int add_script_class(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Scene *, "Scene");
    LUAB_MCARGCHECK(1);
    Scene *scene = *ud;
    int tableidx = -1;
    auto &freelist = scene->objPool.script_class_free_list;
    if (!freelist.empty()) {
      tableidx = freelist[freelist.size() - 1];
      freelist.erase(freelist.begin() + freelist.size() - 1);
    } else {
      tableidx = scene->objPool.script_classes.size();
    }

    if (lua_getfield(L, 2, "name") != LUA_TSTRING) {
      luaL_error(
          L,
          "bad 'name' field type in argument #1 to 'register_class' (string "
          "expected, got %s)",
          get_lua_typename(L, -1));
      return 0;
    }

    const char *name = lua_tostring(L, -1);

    ScriptClass sc{scene, L, tableidx, name};

    lua_remove(L, -1); // remove name copy from stack

    int ftype = lua_getfield(L, 2, "params");
    if (ftype != LUA_TNIL && ftype != LUA_TTABLE) {
      luaL_error(L,
                 "bad 'params' field type in argument #1 to 'register_class' "
                 "(table or nil"
                 " expected, got %s)",
                 get_lua_typename(L, -1));
      return 0;
    }

    if (ftype == LUA_TTABLE) {
      int len = lua_rawlen(L, -1);
      for (int i = 1; i <= len; i++) {
        lua_rawgeti(L, -1, i);
        lua_rawgeti(L, -1, 1);
        const char *param_name = lua_tostring(L, -1);
        if (!param_name) {
          luaL_error(
              L,
              "bad type of 1st element in one of elements in 'params' field in "
              "argument #1 to 'register_class' "
              "(string expected, got %s)",
              get_lua_typename(L, -1));
          return 0;
        }

        ScriptClass::Param param{.name = param_name};
        lua_remove(L, -1);

        lua_rawgeti(L, -1, 2);
        int isnum;
        int paramtypes = lua_tointegerx(L, -1, &isnum);
        if (!isnum) {
          luaL_error(
              L,
              "bad type of 2nd element in one of elements in 'params' field in "
              "argument #1 to 'register_class' "
              "(number has no integer representation)");
          return 0;
        }

        lua_remove(L, -1);
        param.types = paramtypes;
        lua_remove(L, -1);

        sc.params.push_back(param);
      }
    }

    ftype = lua_getfield(L, 2, "on_attach");
    if (ftype != LUA_TNIL && ftype != LUA_TFUNCTION) {
      luaL_error(
          L,
          "bad 'on_attach' field type in argument #1 to 'register_class' "
          "(function or nil"
          " expected, got %s)",
          get_lua_typename(L, -1));
      return 0;
    }
    lua_remove(L, -1); // remove name copy from stack

    ftype = lua_getfield(L, 2, "on_detach");
    if (ftype != LUA_TNIL && ftype != LUA_TFUNCTION) {
      luaL_error(
          L,
          "bad 'on_detach' field type in argument #1 to 'register_class' "
          "(function or nil"
          " expected, got %s)",
          get_lua_typename(L, -1));
      return 0;
    }
    lua_remove(L, -1); // remove name copy from stack

    ftype = lua_getfield(L, 2, "on_update");
    if (ftype != LUA_TNIL && ftype != LUA_TFUNCTION) {
      luaL_error(
          L,
          "bad 'on_update' field type in argument #1 to 'register_class' "
          "(function or nil"
          " expected, got %s)",
          get_lua_typename(L, -1));
      return 0;
    }
    lua_remove(L, -1); // remove name copy from stack

    ftype = lua_getfield(L, 2, "on_frame");
    if (ftype != LUA_TNIL && ftype != LUA_TFUNCTION) {
      luaL_error(L,
                 "bad 'on_frame' field type in argument #1 to 'register_class' "
                 "(function or nil"
                 " expected, got %s)",
                 get_lua_typename(L, -1));
      return 0;
    }
    lua_remove(L, -1); // remove name copy from stack

    // lua_getfield(L, 2, "on_start");
    // call_lua(L);

    lua_rawgeti(L, LUA_REGISTRYINDEX, SCENE_SCRIPT_CLASSES_IDX);
    lua_pushvalue(L, 2);
    lua_rawseti(L, -2, tableidx + 1);
    lua_remove(L, -1);

    scene->objPool.script_classes.push_back(std::move(sc));
    return 0;
  }

  static int objH_new(lua_State *L) {
    auto ud = LUAB_METHODCHECK(objH, "ObjectHandle");
    LUAB_MCARGCHECK(2);
    int isnum;
    auto gen = lua_tointegerx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number has no integer representation");
      return 0;
    }
    auto idx = lua_tointegerx(L, 3, &isnum);
    if (!isnum) {
      luaL_argerror(L, 3, "number has no integer representation");
      return 0;
    }
    objH *obj = (objH *)lua_newuserdata(L, sizeof(objH));
    *obj = objH{.gen = (uint8_t)gen, .idx = (int16_t)idx};
    luaL_getmetatable(L, "ObjectHandle");
    lua_setmetatable(L, -2);
    return 1;
  }

  static int objH_get_gen(lua_State *L) {
    auto ud = LUAB_METHODCHECK(objH, "ObjectHandle");
    LUAB_MCARGCHECK(0);
    lua_pushinteger(L, ud->gen);
    return 1;
  }

  static int objH_get_idx(lua_State *L) {
    auto ud = LUAB_METHODCHECK(objH, "ObjectHandle");
    LUAB_MCARGCHECK(0);
    lua_pushinteger(L, ud->idx);
    return 1;
  }

  static int objH_tostring(lua_State *L) {
    auto ud = LUAB_METHODCHECK(objH, "ObjectHandle");
    LUAB_MCARGCHECK(0);
    lua_pushfstring(L, "ObjectHandle {gen = %d, idx = %d}", (int)ud->gen,
                    (int)ud->idx);
    return 1;
  }

  static int pool_tostring(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Scene *, "ObjectPool");
    LUAB_MCARGCHECK(0);
    lua_pushfstring(L, "ObjectPool {size=%d, capacity=%d}",
                    (int)(*ud)->objPool.size(),
                    (int)(*ud)->objPool.real_size());
    return 1;
  }

  static int pool_nth_child_of(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Scene *, "ObjectPool");
    LUAB_MCARGCHECK(2);
    LUAB_ARGCHECK(2, Object *, obj, "ObjectRef");
    int isnum;
    auto childidx = lua_tointegerx(L, 3, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number has no integer representation");
      return 0;
    }
    if (childidx < 1 || childidx > (*obj)->children.size()) {
      luaL_argerror(L, 2, "table index out of range");
      return 0;
    }
    Object *child = (*ud)->objPool.getChildOf(*obj, (int16_t)childidx - 1);
    if (!child) {
      lua_pushnil(L);
      return 1;
    }
    Object **ret = (Object **)lua_newuserdata(L, sizeof(Object *));
    *ret = child;
    luaL_getmetatable(L, "ObjectRef");
    lua_setmetatable(L, -2);
    return 1;
  }

  static int pool_get(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Scene *, "ObjectPool");
    LUAB_MCARGCHECK(1);
    LUAB_ARGCHECK(2, objH, h, "ObjectHandle");
    // std::cerr << "obj handle is {" << h->gen << ", " << h->idx << "}\n";
    Object *obj = (*ud)->objPool.get(*h);
    if (!obj) {
      lua_pushnil(L);
      return 1;
    }
    Object **ret = (Object **)lua_newuserdata(L, sizeof(Object *));
    *ret = obj;
    luaL_getmetatable(L, "ObjectRef");
    lua_setmetatable(L, -2);
    return 1;
  }

  static int pool_get_root(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Scene *, "ObjectPool");
    LUAB_MCARGCHECK(0);
    objH *obj = (objH *)lua_newuserdata(L, sizeof(objH));
    *obj = (*ud)->objPool.rootH();
    luaL_getmetatable(L, "ObjectHandle");
    lua_setmetatable(L, -2);
    return 1;
  }

  static int pool_remove(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Scene *, "ObjectPool");
    LUAB_MCARGCHECK(1);
    LUAB_ARGCHECK(2, objH, obj, "ObjectHandle");
    (*ud)->objPool.remove(*obj);
    return 0;
  }

  static int obj_get_name(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Object *, "ObjectRef");
    LUAB_MCARGCHECK(0);
    lua_pushstring(L, (*ud)->name.c_str());
    return 1;
  }

  static int obj_set_name(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Object *, "ObjectRef");
    LUAB_MCARGCHECK(1);
    const char *name = lua_tostring(L, 2);
    if (!name) {
      luaL_argerror(L, 2, "string");
      return 0;
    }
    (*ud)->name = name;
    return 0;
  }

  static int obj_get_variant(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Object *, "ObjectRef");
    LUAB_MCARGCHECK(0);
    int variant = -1;
    if (std::get_if<oEmptySlot>(&(*ud)->variant)) {
      lua_pushnil(L);
      return 1;
    } else if (std::get_if<oNode>(&(*ud)->variant))
      variant = 0;
    else if (std::get_if<oModel>(&(*ud)->variant))
      variant = 1;
    else if (std::get_if<oDataPoint2>(&(*ud)->variant))
      variant = 2;
    else if (std::get_if<Text3D>(&(*ud)->variant))
      variant = 3;
    else if (std::get_if<oPrefab>(&(*ud)->variant))
      variant = 4;
    lua_pushnumber(L, variant);
    return 1;
  }

  static int obj_get_parent(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Object *, "ObjectRef");
    LUAB_MCARGCHECK(0);
    objH *obj = (objH *)lua_newuserdata(L, sizeof(objH));
    *obj = (*ud)->parent;
    luaL_getmetatable(L, "ObjectHandle");
    lua_setmetatable(L, -2);
    return 1;
  }

  static int obj_set_parent(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Object *, "ObjectRef");
    LUAB_MCARGCHECK(1);
    LUAB_ARGCHECK(2, objH, parent, "ObjectHandle");
    (*ud)->parent = *parent;
    return 1;
  }

  static int obj_get_numchildren(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Object *, "ObjectRef");
    LUAB_MCARGCHECK(0);
    lua_pushnumber(L, (*ud)->children.size());
    return 1;
  }

  static int obj_to_handle(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Object *, "ObjectRef");
    LUAB_MCARGCHECK(1);
    int isnum;
    auto idx = lua_tointegerx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number has no integer representation");
      return 0;
    }
    objH *obj = (objH *)lua_newuserdata(L, sizeof(objH));
    *obj = (*ud)->toHandle((int16_t)idx);
    luaL_getmetatable(L, "ObjectHandle");
    lua_setmetatable(L, -2);
    return 1;
  }

  static int obj_switch_variant(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Object *, "ObjectRef");
    LUAB_MCARGCHECK(1);
    int isnum;
    auto variant = lua_tointegerx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number has no integer representation");
      return 0;
    }
    switch (variant) {
    case 0:
      (*ud)->variant = oNode{};
      return 0;
    case 1:
      (*ud)->variant = oModel{};
      return 0;
    case 2:
      (*ud)->variant = oDataPoint2{};
      return 0;
    case 3:
      (*ud)->variant = Text3D{};
      return 0;
    case 4:
      (*ud)->variant = oPrefab{};
      return 0;
    default:
      luaL_error(L, "invalid object variant index %d", (int)variant);
      return 0;
    }
  }

  static int obj_try_get_model(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Object *, "ObjectRef");
    LUAB_MCARGCHECK(0);
    if (const oModel *omodel = std::get_if<oModel>(&(*ud)->variant)) {
      oModel **omodel_ = (oModel **)lua_newuserdata(L, sizeof(void *));
      *omodel_ = (oModel *)omodel;
      luaL_getmetatable(L, "oModelRef");
      lua_setmetatable(L, -2);
      return 1;
    } else {
      lua_pushnil(L);
      return 1;
    }
  }

  static int obj_get_self(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Object *, "ObjectRef");
    LUAB_MCARGCHECK(0);
    lua_rawgeti(L, LUA_REGISTRYINDEX, SCENE_DATA_IDX);
    lua_rawgeti(L, -1, (*ud)->ref_to_self + 1);
    return 1;
  }

  static int obj_set_self(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Object *, "ObjectRef");
    LUAB_MCARGCHECK(1);
    if ((*ud)->ref_to_self == -1) {
      lua_rawgeti(L, LUA_REGISTRYINDEX, SCENE_IN_REG_IDX);
      Scene *scene = (*(Scene **)lua_touserdata(L, -1));
      int tableidx = -1;
      auto &freelist = scene->objPool.script_data_freelist;
      if (!freelist.empty()) {
        tableidx = freelist[freelist.size() - 1];
        freelist.erase(freelist.begin() + freelist.size() - 1);
      } else {
        tableidx = freelist.size();
      }
      // std::cerr << "new obj at " << lua_rawlen(L, -1) + 1 << "\n";
    }
    lua_rawgeti(L, LUA_REGISTRYINDEX, SCENE_DATA_IDX);
    lua_pushvalue(L, 2);
    lua_rawseti(L, -2, (*ud)->ref_to_self + 1);
    return 0;
  }

  static int obj_get_nth_param(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Object *, "ObjectRef");
    LUAB_MCARGCHECK(1);
    int isnum;
    int idx = lua_tointegerx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number has no integer representation");
      return 0;
    }
    if (idx < 1 || idx > (*ud)->lua_params.size()) {
      luaL_argerror(L, 2, "table index out of range");
      return 0;
    }

    auto &param = (*ud)->lua_params[idx - 1];
    if (const Nil *value = (Nil *)std::get_if<Nil>(&param)) {
      lua_pushnumber(L, 0);
      lua_pushnil(L);

    } else if (const bool *value = (bool *)std::get_if<bool>(&param)) {
      lua_pushnumber(L, 1);
      lua_pushboolean(L, *value);

    } else if (const int *value = (int *)std::get_if<int>(&param)) {
      lua_pushnumber(L, 2);
      lua_pushnumber(L, *value);

    } else if (const float *value = (float *)std::get_if<float>(&param)) {
      lua_pushnumber(L, 4);
      lua_pushnumber(L, *value);

    } else if (const std::string *value =
                   (std::string *)std::get_if<std::string>(&param)) {
      lua_pushnumber(L, 8);
      lua_pushstring(L, value->c_str());

    } else if (const Material *value =
                   (Material *)std::get_if<Material>(&param)) {
      lua_pushnumber(L, 16);
      Material *material = (Material *)lua_newuserdata(L, sizeof(Material));
      memset((void *)material, 0, sizeof(Material));
      auto tmptr = new (material) Material{};
      *material = *value;
      luaL_getmetatable(L, "Material");
      lua_setmetatable(L, -2);

    } else if (const objH *value = (objH *)std::get_if<objH>(&param)) {
      lua_pushnumber(L, 32);
      objH *obj = (objH *)lua_newuserdata(L, sizeof(objH));
      *obj = *value;
      luaL_getmetatable(L, "ObjectHandle");
      lua_setmetatable(L, -2);

    } else if (const _ModelName *value =
                   (_ModelName *)std::get_if<_ModelName>(&param)) {
      lua_pushnumber(L, 64);
      lua_pushstring(L, value->model.c_str());

    } else if (const _HeaderName *value =
                   (_HeaderName *)std::get_if<_HeaderName>(&param)) {
      lua_pushnumber(L, 128);
      lua_pushstring(L, value->header.c_str());
    }
    return 2;
  }

  static int obj_set_nth_param(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Object *, "ObjectRef");
    LUAB_MCARGCHECK(3);
    int isnum;
    int idx = lua_tointegerx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number has no integer representation");
      return 0;
    }
    if (idx < 1 || idx > (*ud)->lua_params.size()) {
      luaL_argerror(L, 2, "table index out of range");
      return 0;
    }
    int type = lua_tointegerx(L, 3, &isnum);
    if (!isnum) {
      luaL_argerror(L, 3, "number has no integer representation");
      return 0;
    }

    switch (type) {
    case 0:
      if (!lua_isnil(L, 4)) {
        luaL_typeerror(L, 4, "nil");
        return 0;
      }
      (*ud)->lua_params[idx - 1] = Nil{};
      return 0;

    case 1:
      if (!lua_isboolean(L, 4)) {
        luaL_typeerror(L, 4, "boolean");
        return 0;
      }
      (*ud)->lua_params[idx - 1] = lua_toboolean(L, 4);
      return 0;

    case 2: {
      int num = lua_tointegerx(L, 4, &isnum);
      if (!isnum) {
        luaL_argerror(L, 4, "number has no integer representation");
        return 0;
      }
      (*ud)->lua_params[idx - 1] = (int)num;
      return 0;
    }

    case 4:
      if (!lua_isnumber(L, 4)) {
        luaL_typeerror(L, 4, "number");
        return 0;
      }
      (*ud)->lua_params[idx - 1] = (float)lua_tonumber(L, 4);
      return 0;

    case 8:
      if (const char *str = lua_tostring(L, 4)) {
        (*ud)->lua_params[idx - 1] = std::string(str);
        return 0;
      } else {
        luaL_typeerror(L, 4, "string");
        return 0;
      }

    case 16: {
      LUAB_ARGCHECK(4, Material, material, "Material");
      (*ud)->lua_params[idx - 1] = *material;
      return 0;
    }

    case 32: {
      LUAB_ARGCHECK(4, objH, obj, "ObjectHandle");
      (*ud)->lua_params[idx - 1] = *obj;
      return 0;
    }

    case 64:
      if (const char *str = lua_tostring(L, 4)) {
        (*ud)->lua_params[idx - 1] = _ModelName{.model = str};
        return 0;
      } else {
        luaL_typeerror(L, 4, "string");
        return 0;
      }

    default:
      luaL_argerror(L, 4, "invalid type index");
      return 0;
    }
  }

  static int obj_tostring(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Object *, "ObjectRef");
    LUAB_MCARGCHECK(0);
    const char *type = "[unknown]";
    if (std::get_if<oEmptySlot>(&(*ud)->variant))
      type = "[empty slot]";
    else if (std::get_if<oNode>(&(*ud)->variant))
      type = "[node]";
    else if (std::get_if<oModel>(&(*ud)->variant))
      type = "[model]";
    else if (std::get_if<oDataPoint2>(&(*ud)->variant))
      type = "[datapoint]";
    else if (std::get_if<Text3D>(&(*ud)->variant))
      type = "[text3D]";
    else if (std::get_if<oPrefab>(&(*ud)->variant))
      type = "[prefab]";
    lua_pushfstring(
        L,
        "ObjectRef {name = %s, variant = %s, parent = {gen = %d, idx = "
        "%d}, numChildren = %d}",
        (*ud)->name.empty() ? "" : (*ud)->name.c_str(), type,
        (int)(*ud)->parent.gen, (int)(*ud)->parent.idx, (*ud)->children.size());
    return 1;
  }

  static int omodel_get_model(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oModel *, "oModelRef");
    LUAB_MCARGCHECK(0);
    lua_pushstring(L, (*ud)->model.c_str());
    return 1;
  }

  static int omodel_set_model(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oModel *, "oModelRef");
    LUAB_MCARGCHECK(1);
    const char *name = lua_tostring(L, 2);
    if (!name) {
      luaL_argerror(L, 2, "string");
      return 0;
    }
    (*ud)->model = name;
    return 0;
  }

  static int omodel_get_animation_idx(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oModel *, "oModelRef");
    LUAB_MCARGCHECK(0);
    lua_pushnumber(L, (*ud)->animation_idx);
    return 1;
  }

  static int omodel_set_animation_idx(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oModel *, "oModelRef");
    LUAB_MCARGCHECK(1);
    int isnum;
    auto idx = lua_tointegerx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number has no integer representation");
      return 0;
    }
    (*ud)->animation_idx = (int)idx;
    return 0;
  }

  static int omodel_get_animation_time(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oModel *, "oModelRef");
    LUAB_MCARGCHECK(0);
    lua_pushnumber(L, (*ud)->animation_time);
    return 1;
  }

  static int omodel_set_animation_time(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oModel *, "oModelRef");
    LUAB_MCARGCHECK(1);
    int isnum;
    auto idx = lua_tonumberx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number");
      return 0;
    }
    (*ud)->animation_time = (float)idx;
    return 0;
  }

  static int omodel_get_animation_speed(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oModel *, "oModelRef");
    LUAB_MCARGCHECK(0);
    lua_pushnumber(L, (*ud)->animation_speed);
    return 1;
  }

  static int omodel_set_animation_speed(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oModel *, "oModelRef");
    LUAB_MCARGCHECK(1);
    int isnum;
    auto idx = lua_tonumberx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number");
      return 0;
    }
    (*ud)->animation_speed = (float)idx;
    return 0;
  }

  static int omodel_get_nummaterials(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oModel *, "oModelRef");
    LUAB_MCARGCHECK(0);
    lua_pushnumber(L, (*ud)->materials.size());
    return 1;
  }

  static int omodel_get_nth_material(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oModel *, "oModelRef");
    LUAB_MCARGCHECK(1);
    int isnum;
    auto idx = lua_tointegerx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number has no integer representation");
      return 0;
    }
    if (idx < 1 || idx > (*ud)->materials.size()) {
      luaL_argerror(L, 2, "table index out of range");
      return 0;
    }
    Material *material = (Material *)lua_newuserdata(L, sizeof(Material));
    auto tmptr = new (material) Material{};
    *material = (*ud)->materials[idx - 1];
    luaL_getmetatable(L, "Material");
    lua_setmetatable(L, -2);
    return 1;
  }

  static int omodel_set_nth_material(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oModel *, "oModelRef");
    LUAB_MCARGCHECK(2);
    int isnum;
    auto idx = lua_tointegerx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number has no integer representation");
      return 0;
    }
    if (idx < 1 || idx > (*ud)->materials.size()) {
      luaL_argerror(L, 2, "table index out of range");
      return 0;
    }
    LUAB_ARGCHECK(3, Material, material, "Material");
    (*ud)->materials[idx - 1] = std::move(*material);
    return 0;
  }

  static int omodel_tostring(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oModel *, "oModelRef");
    LUAB_MCARGCHECK(0);
    lua_pushfstring(
        L, "oModelRef {model = %s, numMaterials = %d, animationIdx = %d}",
        (*ud)->model.c_str(), (int)(*ud)->materials.size(),
        (*ud)->animation_idx);
    return 1;
  }

  static int material_get_color(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Material, "Material");
    LUAB_MCARGCHECK(0);
    glm::vec4 *vec = (glm::vec4 *)lua_newuserdata(L, sizeof(glm::vec4));
    *vec = ud->color_diffuse;
    luaL_getmetatable(L, "Vec4");
    lua_setmetatable(L, -2);
    return 1;
  }

  static int material_set_color(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Material, "Material");
    LUAB_MCARGCHECK(1);
    LUAB_ARGCHECK(2, glm::vec4, vec, "Vec4");
    ud->color_diffuse = *vec;
    return 0;
  }

  static int material_get_texture(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Material, "Material");
    LUAB_MCARGCHECK(0);
    lua_pushstring(L, ud->diffuse1.c_str());
    return 1;
  }

  static int material_set_texture(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Material, "Material");
    LUAB_MCARGCHECK(1);
    const char *name = lua_tostring(L, 2);
    if (!name) {
      luaL_argerror(L, 2, "string");
      return 0;
    }
    ud->diffuse1 = name;
    return 0;
  }

  static int material_tostring(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Material, "Material");
    LUAB_MCARGCHECK(0);
    lua_pushfstring(L, "Material {color = %d %d %d %d, diffuse = %s}",
                    (int)(ud->color_diffuse.x * 255),
                    (int)(ud->color_diffuse.y * 255),
                    (int)(ud->color_diffuse.z * 255),
                    (int)(ud->color_diffuse.w * 255), ud->diffuse1.c_str());
    return 1;
  }

  static int material_destructor(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Material, "Material");
    LUAB_MCARGCHECK(0);
    (*ud).~Material();
    return 0;
  }

  static int vec4_new(lua_State *L) {
    auto ud = LUAB_METHODCHECK(glm::vec4, "Vec4");
    LUAB_MCARGCHECK(4);
    int isnum;
    auto x = lua_tonumberx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number");
      return 0;
    }
    auto y = lua_tonumberx(L, 3, &isnum);
    if (!isnum) {
      luaL_argerror(L, 3, "number");
      return 0;
    }
    auto z = lua_tonumberx(L, 4, &isnum);
    if (!isnum) {
      luaL_argerror(L, 4, "number");
      return 0;
    }
    auto w = lua_tonumberx(L, 5, &isnum);
    if (!isnum) {
      luaL_argerror(L, 5, "number");
      return 0;
    }
    glm::vec4 *vec = (glm::vec4 *)lua_newuserdata(L, sizeof(glm::vec4));
    *vec = glm::vec4(x, y, z, w);
    luaL_getmetatable(L, "Vec4");
    lua_setmetatable(L, -2);
    return 1;
  }

  static int vec4_get_x(lua_State *L) {
    auto ud = LUAB_METHODCHECK(glm::vec4, "Vec4");
    LUAB_MCARGCHECK(0);
    lua_pushnumber(L, ud->x);
    return 1;
  }

  static int vec4_set_x(lua_State *L) {
    auto ud = LUAB_METHODCHECK(glm::vec4, "Vec4");
    LUAB_MCARGCHECK(1);
    int isnum;
    auto num = lua_tonumberx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number");
      return 0;
    }
    ud->x = num;
    return 0;
  }

  static int vec4_get_y(lua_State *L) {
    auto ud = LUAB_METHODCHECK(glm::vec4, "Vec4");
    LUAB_MCARGCHECK(0);
    lua_pushnumber(L, ud->y);
    return 1;
  }

  static int vec4_set_y(lua_State *L) {
    auto ud = LUAB_METHODCHECK(glm::vec4, "Vec4");
    LUAB_MCARGCHECK(1);
    int isnum;
    auto num = lua_tonumberx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number");
      return 0;
    }
    ud->y = num;
    return 0;
  }

  static int vec4_get_z(lua_State *L) {
    auto ud = LUAB_METHODCHECK(glm::vec4, "Vec4");
    LUAB_MCARGCHECK(0);
    lua_pushnumber(L, ud->z);
    return 1;
  }

  static int vec4_set_z(lua_State *L) {
    auto ud = LUAB_METHODCHECK(glm::vec4, "Vec4");
    LUAB_MCARGCHECK(1);
    int isnum;
    auto num = lua_tonumberx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number");
      return 0;
    }
    ud->z = num;
    return 0;
  }

  static int vec4_get_w(lua_State *L) {
    auto ud = LUAB_METHODCHECK(glm::vec4, "Vec4");
    LUAB_MCARGCHECK(0);
    lua_pushnumber(L, ud->w);
    return 1;
  }

  static int vec4_set_w(lua_State *L) {
    auto ud = LUAB_METHODCHECK(glm::vec4, "Vec4");
    LUAB_MCARGCHECK(1);
    int isnum;
    auto num = lua_tonumberx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number");
      return 0;
    }
    ud->w = num;
    return 0;
  }

  static int vec4_tostring(lua_State *L) {
    auto ud = LUAB_METHODCHECK(glm::vec4, "Vec4");
    LUAB_MCARGCHECK(0);
    lua_pushfstring(L, "Vec4 {%.2f, %.2f, %.2f, %.2f}", ud->x, ud->y, ud->z,
                    ud->w);
    return 1;
  }

  static int row_tostring(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Sampler *, "Row");
    LUAB_MCARGCHECK(0);
    lua_pushfstring(L, "Row {sheet = %s, width = %d}",
                    (*ud)->sheet_name.c_str(), (*ud)->width);
    return 1;
  }

  static int row_get_width(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Sampler *, "Row");
    LUAB_MCARGCHECK(0);
    lua_pushnumber(L, (*ud)->width);
    return 1;
  }

  static int row_get_sheet(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Sampler *, "Row");
    LUAB_MCARGCHECK(0);
    lua_pushstring(L, (*ud)->sheet_name.c_str());
    return 1;
  }

  static int row_get_nth_cell(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Sampler *, "Row");
    LUAB_MCARGCHECK(1);
    int isnum;
    auto idx = lua_tointegerx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number has no integer representation");
      return 0;
    }
    if (idx < 1 || idx > (*ud)->width) {
      luaL_argerror(L, 2, "table index out of range");
      return 0;
    }
    const CellValue *cv = (*ud)->ptr + idx - 1;
    if (const NullCell *value = std::get_if<NullCell>(cv)) {
      lua_pushnil(L);

    } else if (const ErrorCell *value = std::get_if<ErrorCell>(cv)) {
      lua_pushstring(L, value->msg.c_str());
      lua_pushboolean(L, 1);
      return 2;

    } else if (const std::string *value = std::get_if<std::string>(cv)) {
      lua_pushstring(L, value->c_str());

    } else if (const int64_t *value = std::get_if<int64_t>(cv)) {
      lua_pushnumber(L, *value);

    } else if (const double *value = std::get_if<double>(cv)) {
      lua_pushnumber(L, *value);

    } else if (const bool *value = std::get_if<bool>(cv)) {
      lua_pushboolean(L, *value);

    } else if (const tm *value = std::get_if<tm>(cv)) {
      lua_newtable(L);
      lua_pushnumber(L, value->tm_sec);
      lua_setfield(L, -2, "sec");
      lua_pushnumber(L, value->tm_min);
      lua_setfield(L, -2, "min");
      lua_pushnumber(L, value->tm_hour);
      lua_setfield(L, -2, "hour");
      lua_pushnumber(L, value->tm_yday + 1);
      lua_setfield(L, -2, "yday");
      lua_pushnumber(L, value->tm_wday + 1);
      lua_setfield(L, -2, "wday");
      lua_pushboolean(L, value->tm_isdst);
      lua_setfield(L, -2, "isdst");
      lua_pushnumber(L, value->tm_mday + 1);
      lua_setfield(L, -2, "day");
      lua_pushnumber(L, value->tm_mon + 1);
      lua_setfield(L, -2, "month");
      lua_pushnumber(L, value->tm_year + 1900);
      lua_setfield(L, -2, "year");
    }
    return 1;
  }

  static int text3d_tostring(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Text3D *, "Text3DRef");
    LUAB_MCARGCHECK(0);
    lua_pushfstring(L, "Text3DRef {text = \"%s\"}", (*ud)->string().c_str());
    return 1;
  }

  static int text3d_get_text(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Text3D *, "Text3DRef");
    LUAB_MCARGCHECK(0);
    lua_pushstring(L, (*ud)->string().c_str());
    return 1;
  }

  static int text3d_set_text(lua_State *L) {
    auto ud = LUAB_METHODCHECK(Text3D *, "Text3DRef");
    LUAB_MCARGCHECK(1);
    const char *text = lua_tostring(L, 2);
    if (!text) {
      luaL_argerror(L, 2, "string");
      return 0;
    }
    (*ud)->setText(text);
    return 1;
  }

  static int prefab_tostring(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oPrefab *, "oPrefabRef");
    LUAB_MCARGCHECK(0);
    lua_pushfstring(
        L, "oPrefabRef {idx = %d, root = ObjectHandle {gen = %d, idx = %d}}",
        (int)(*ud)->idx, (int)(*ud)->root.gen, (int)(*ud)->root.idx);
    return 1;
  }

  static int prefab_get_root(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oPrefab *, "oPrefabRef");
    LUAB_MCARGCHECK(0);
    objH *obj = (objH *)lua_newuserdata(L, sizeof(objH));
    *obj = objH{.gen = (*ud)->root.gen, .idx = (*ud)->root.idx};
    luaL_getmetatable(L, "ObjectHandle");
    lua_setmetatable(L, -2);
    return 1;
  }

  static int prefab_get_idx(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oPrefab *, "oPrefabRef");
    LUAB_MCARGCHECK(0);
    lua_pushnumber(L, (int)(*ud)->idx);
    return 1;
  }

  static int prefab_set_idx(lua_State *L) {
    auto ud = LUAB_METHODCHECK(oPrefab *, "oPrefabRef");
    int isnum;
    auto idx = lua_tointegerx(L, 2, &isnum);
    if (!isnum) {
      luaL_argerror(L, 2, "number has no integer representation");
      return 0;
    }
    lua_rawgeti(L, LUA_REGISTRYINDEX, SCENE_IN_REG_IDX);
    Scene *scene = (*(Scene **)lua_touserdata(L, -1));
    if (idx < 1 || idx > scene->prefabs.size()) {
      luaL_argerror(L, 2, "table index out of range");
      return 0;
    }
    if (!scene->objPool.get(scene->prefabs[idx - 1].obj)) {
      idx--;
      luaL_error(L, "prefab #%d doesnt point to existing object", idx);
      return 0;
    }
    (*ud)->idx = idx - 1;
    (*ud)->gen = 0;
    return 0;
  }
};

void Scene::add_lua(lua_State *L) {
  lua_newtable(L);
  int scene_script_classes_idx =
      luaL_ref(L, LUA_REGISTRYINDEX); // not the global constexpr
  std::cerr << "scene script classes idx is " << scene_script_classes_idx
            << "\n";

  lua_newtable(L);
  int scene_data_idx =
      luaL_ref(L, LUA_REGISTRYINDEX); // not the global constexpr
  std::cerr << "scene data idx is " << scene_data_idx << "\n";

  Scene **scene_ud = (Scene **)lua_newuserdata(L, sizeof(void *));
  *scene_ud = this;
  int scene_in_reg_idx =
      luaL_ref(L, LUA_REGISTRYINDEX); // not the global constexpr
  std::cerr << "scene in registry idx is " << scene_in_reg_idx << "\n";

  {
    lua_newtable(L);
    const char *variant_enums[] = {/*"EMPTY",*/ "NODE",
                                   "MODEL",
                                   "DATAPOINT",
                                   "TEXT3D",
                                   "PREFAB",
                                   nullptr};
    int i = 0;
    for (const char **variant = variant_enums; *variant != nullptr; variant++) {
      lua_pushnumber(L, i);
      lua_setfield(L, -2, *variant);
      i++;
    }
    lua_setglobal(L, "ObjectVariants");
  }

  {
    lua_newtable(L);
    lua_pushnumber(L, 0);
    lua_setfield(L, -2, "NIL");
    const char *variant_enums[] = {"BOOL",   "INT",      "FLOAT",
                                   "STRING", "MATERIAL", "OBJH",
                                   "MODEL",  "HEADER",   nullptr};
    int i = 1;
    for (const char **variant = variant_enums; *variant != nullptr; variant++) {
      lua_pushnumber(L, i);
      lua_setfield(L, -2, *variant);
      i <<= 1;
    }

    lua_pushnumber(L, 0xffffffff);
    lua_setfield(L, -2, "ANY");
    lua_setglobal(L, "ParamTypes");
  }

  // scene
  {
    Scene **ud = (Scene **)lua_newuserdata(L, sizeof(void *));
    *ud = this;
    luaL_newmetatable(L, "Scene");
    lua_pushvalue(L, -1);           /* pushes the metatable */
    lua_setfield(L, -2, "__index"); /* metatable.__index = metatable */

    luaL_Reg funcs[] = {
        {"name", SceneLuaBindings::scene_get_name},
        {"register_class", SceneLuaBindings::add_script_class},
        {"__tostring", SceneLuaBindings::scene_tostring},
        {NULL, NULL},
    };
    luaL_setfuncs(L, funcs, 0);
    lua_setmetatable(L, -2); // 1st - udata, 2nd - (meta)table
  }

  lua_pushvalue(L, -1);
  lua_setglobal(L, "scene");
  lua_getmetatable(L, -1); // push scene's metadata for appending fields to

  // object handle
  {
    objH *ud = (objH *)lua_newuserdata(L, sizeof(objH));
    *ud = {};
    luaL_newmetatable(L, "ObjectHandle");
    lua_pushvalue(L, -1);           /* pushes the metatable */
    lua_setfield(L, -2, "__index"); /* metatable.__index = metatable */
    luaL_Reg funcs[] = {
        {"new", SceneLuaBindings::objH_new},
        {"gen", SceneLuaBindings::objH_get_gen},
        {"idx", SceneLuaBindings::objH_get_idx},
        {"__tostring", SceneLuaBindings::objH_tostring},
        {NULL, NULL},
    };
    luaL_setfuncs(L, funcs, 0);
    lua_setmetatable(L, -2); // 1st - udata, 2nd - (meta)table
    lua_setglobal(L, "objH");
  }

  // vec4
  {
    glm::vec4 *ud = (glm::vec4 *)lua_newuserdata(L, sizeof(glm::vec4));
    *ud = {};
    luaL_newmetatable(L, "Vec4");
    lua_pushvalue(L, -1);           /* pushes the metatable */
    lua_setfield(L, -2, "__index"); /* metatable.__index = metatable */
    luaL_Reg funcs[] = {
        {"new", SceneLuaBindings::vec4_new},
        {"x", SceneLuaBindings::vec4_get_x},
        {"setX", SceneLuaBindings::vec4_set_x},
        {"y", SceneLuaBindings::vec4_get_y},
        {"setY", SceneLuaBindings::vec4_set_y},
        {"z", SceneLuaBindings::vec4_get_z},
        {"setZ", SceneLuaBindings::vec4_set_z},
        {"w", SceneLuaBindings::vec4_get_w},
        {"setW", SceneLuaBindings::vec4_set_w},
        {"__tostring", SceneLuaBindings::vec4_tostring},
        {NULL, NULL},
    };
    luaL_setfuncs(L, funcs, 0);
    lua_setmetatable(L, -2); // 1st - udata, 2nd - (meta)table
    lua_setglobal(L, "Vec4");
  }

  // object reference
  {
    luaL_newmetatable(L, "ObjectRef");
    lua_pushvalue(L, -1);           /* pushes the metatable */
    lua_setfield(L, -2, "__index"); /* metatable.__index = metatable */
    luaL_Reg funcs[] = {
        {"name", SceneLuaBindings::obj_get_name},
        {"setName", SceneLuaBindings::obj_set_name},
        {"parent", SceneLuaBindings::obj_get_parent},
        {"setParent", SceneLuaBindings::obj_set_parent},
        {"toHandle", SceneLuaBindings::obj_to_handle},
        {"variant", SceneLuaBindings::obj_get_variant},
        {"model", SceneLuaBindings::obj_try_get_model},
        {"setVariant", SceneLuaBindings::obj_switch_variant},
        {"numChildren", SceneLuaBindings::obj_get_numchildren},
        {"self", SceneLuaBindings::obj_get_self},
        {"setSelf", SceneLuaBindings::obj_set_self},
        {"nthParam", SceneLuaBindings::obj_get_nth_param},
        {"__tostring", SceneLuaBindings::obj_tostring},
        {NULL, NULL},
    };
    luaL_setfuncs(L, funcs, 0);
    lua_remove(L, -1);
  }

  // oModel
  {
    luaL_newmetatable(L, "oModelRef");
    lua_pushvalue(L, -1);           /* pushes the metatable */
    lua_setfield(L, -2, "__index"); /* metatable.__index = metatable */
    luaL_Reg funcs[] = {
        {"model", SceneLuaBindings::omodel_get_model},
        {"numMaterials", SceneLuaBindings::omodel_get_nummaterials},
        {"nthMaterial", SceneLuaBindings::omodel_get_nth_material},
        {"setNthMaterial", SceneLuaBindings::omodel_set_nth_material},
        {"setModel", SceneLuaBindings::omodel_set_model},
        {"animationIdx", SceneLuaBindings::omodel_get_animation_idx},
        {"setAnimationIdx", SceneLuaBindings::omodel_set_animation_idx},
        {"animationTime", SceneLuaBindings::omodel_get_animation_time},
        {"setAnimationTime", SceneLuaBindings::omodel_set_animation_time},
        {"animationSpeed", SceneLuaBindings::omodel_get_animation_speed},
        {"setAnimationSpeed", SceneLuaBindings::omodel_set_animation_speed},
        {"__tostring", SceneLuaBindings::omodel_tostring},
        {NULL, NULL},
    };
    luaL_setfuncs(L, funcs, 0);
    lua_remove(L, -1);
  }

  // material
  {
    luaL_newmetatable(L, "Material");
    lua_pushvalue(L, -1);           /* pushes the metatable */
    lua_setfield(L, -2, "__index"); /* metatable.__index = metatable */
    luaL_Reg funcs[] = {
        {"color", SceneLuaBindings::material_get_color},
        {"setColor", SceneLuaBindings::material_set_color},
        {"texture", SceneLuaBindings::material_get_texture},
        {"setTexture", SceneLuaBindings::material_set_texture},
        {"__tostring", SceneLuaBindings::material_tostring},
        {"__gc", SceneLuaBindings::material_destructor},
        {NULL, NULL},
    };
    luaL_setfuncs(L, funcs, 0);
    lua_remove(L, -1);
  }

  // Text3D
  {
    luaL_newmetatable(L, "Text3DRef");
    lua_pushvalue(L, -1);           /* pushes the metatable */
    lua_setfield(L, -2, "__index"); /* metatable.__index = metatable */
    luaL_Reg funcs[] = {
        {"text", SceneLuaBindings::text3d_get_text},
        {"setText", SceneLuaBindings::text3d_set_text},
        {"__tostring", SceneLuaBindings::text3d_tostring},
        {NULL, NULL},
    };
    luaL_setfuncs(L, funcs, 0);
    lua_remove(L, -1);
  }

  // oPrefab
  {
    luaL_newmetatable(L, "oPrefabRef");
    lua_pushvalue(L, -1);           /* pushes the metatable */
    lua_setfield(L, -2, "__index"); /* metatable.__index = metatable */
    luaL_Reg funcs[] = {
        {"root", SceneLuaBindings::prefab_get_root},
        {"idx", SceneLuaBindings::prefab_get_idx},
        {"setIdx", SceneLuaBindings::prefab_set_idx},
        {"__tostring", SceneLuaBindings::prefab_tostring},
        {NULL, NULL},
    };
    luaL_setfuncs(L, funcs, 0);
    lua_remove(L, -1);
  }

  // object pool
  {
    Scene **ud = (Scene **)lua_newuserdata(L, sizeof(void *));
    *ud = this;
    luaL_newmetatable(L, "ObjectPool");
    lua_pushvalue(L, -1);           /* pushes the metatable */
    lua_setfield(L, -2, "__index"); /* metatable.__index = metatable */

    luaL_Reg funcs[] = {
        {"get", SceneLuaBindings::pool_get},
        {"nthChildOf", SceneLuaBindings::pool_nth_child_of},
        {"root", SceneLuaBindings::pool_get_root},
        // {"remove", SceneLuaBindings::pool_remove},
        {"__tostring", SceneLuaBindings::pool_tostring},
        {NULL, NULL},
    };
    luaL_setfuncs(L, funcs, 0);
    lua_setmetatable(L, -2); // 1st - udata, 2nd - (meta)table
    lua_setfield(L, -2, "pool");
  }

  // Table row
  {
    Sampler **ud = (Sampler **)lua_newuserdata(L, sizeof(void *));
    *ud = &sampler;
    luaL_newmetatable(L, "Row");
    lua_pushvalue(L, -1);           /* pushes the metatable */
    lua_setfield(L, -2, "__index"); /* metatable.__index = metatable */
    luaL_Reg funcs[] = {
        {"width", SceneLuaBindings::row_get_width},
        {"sheet", SceneLuaBindings::row_get_sheet},
        {"nthCell", SceneLuaBindings::row_get_nth_cell},
        {"__tostring", SceneLuaBindings::row_tostring},
        {NULL, NULL},
    };
    luaL_setfuncs(L, funcs, 0);
    lua_setmetatable(L, -2); // 1st - udata, 2nd - (meta)table
    lua_setfield(L, -2, "display_data");
  }

  // lua_remove(L, -1);
  // lua_remove(L, -1);

  // for (int i = 1; i < 7; i++)
  //   std::cerr << "lua type: " << (int)(lua_type(L, i) - LUA_TNIL) << "\n";
}
