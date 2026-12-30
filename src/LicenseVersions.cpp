#include <LicenseVersions.hpp>
#include <glad/gl.h>
#include <glm/detail/setup.hpp>
#include <lua.hpp>
#include <sqlite3.h>
#include <zlib.h>
#include <zstd.h>
#include <yyjson.h>

#include <GLFW/glfw3.h>
#include <imgui.h>

#define I_WISH_I_DIDNT_NEED_THIS(...) __VA_ARGS__
#define QWRAP(x) #x
#define Q(x) QWRAP(x)

const char *lua_version_string =
    "lua (" LUA_VERSION_MAJOR "." LUA_VERSION_MINOR "." LUA_VERSION_RELEASE ")";
const char *bzip2_version_string = "bzip2 (1.0.8)";
const char *zstd_version_string = "zstd (" Q(ZSTD_VERSION_MAJOR) "." Q(
    ZSTD_VERSION_MINOR) "." Q(ZSTD_VERSION_RELEASE) ")";
const char *zlib_version_string = "zlib (" ZLIB_VERSION ")";
const char *mimalloc_version_string = "mimalloc (3.5.0)";
const char *fmt_version_string = "fmt (12.2.1)";
const char *sqlite3_version_string = "sqlite (" SQLITE_VERSION ")";
const char *yyjson_version_string = "yyjson (" YYJSON_VERSION_STRING ")";
const char *glm_version_string = "glm (" Q(GLM_VERSION_MAJOR) "." Q(
    GLM_VERSION_MINOR) "." Q(GLM_VERSION_PATCH) ")";
const char *glfw3_version_string = "glfw (3.4.0)";
const char *glad_version_string = "glad (" GLAD_GENERATOR_VERSION ")";
const char *imgui_version_string = "dear imgui (" IMGUI_VERSION ")";
const char *imguizmo_version_string = "imguizmo (1.9)";
const char *assimp_version_string = "assimp (6.0.5)";
const char *libzip_version_string = "libzip (1.11.3)";
const char *openxlsx_version_string = "openxlsx (0.5.2)";
const char *cpml_version_string = "cpml (0.9.0)";
const char *fontawesome_version_string = "font awesome (6.x)";
const char *robotoregular_version_string = "roboto regular";
const char *crashcatch_version_string = "crashcatch (1.6.0)";
const char *iconfontcppheaders_version_string = "icon font cpp headers";
