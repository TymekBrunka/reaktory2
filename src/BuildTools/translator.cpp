#include <sstream>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <yyjson.h>

char formated_string[1024] = {0};
char c_file_path[200] = {0};
char h_file_path[200] = {0};
char header_guard_text[200] = {0};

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

struct Lang {
  std::string ident;
  std::unordered_map<std::string, std::string, string_hash, std::equal_to<>>
      msgs;
};

std::unordered_set<std::string, string_hash, std::equal_to<>> keys;
std::vector<Lang> translations;

void get_file_name(const char *filepath, char *out, size_t out_buf_len) {
  size_t start = 0;
  size_t length = strlen(filepath);
  for (intptr_t i = length - 1; i >= 0; i--) {
    if (filepath[i] == '/'
#ifdef _WIN32
        || filepath[i] == '\\'
#endif
    ) {
      start = i + 1;
      break;
    }
  }

  // memcpy(out, &filepath[start], length - start);
  // out[length] = '\0';
  snprintf(out, out_buf_len, "%s", &filepath[start]);
}

void name2cident(char *name, char *out) {
  char *c = name;
  while (*c != '\0') {
    *out = *c;
    if ((*c < '0' || *c > '9') && (*c < 'a' || *c > 'z') &&
        (*c < 'A' || *c > 'Z'))
      *out = '_';
    c++;
    out++;
  }
}

int read_file(const char *filepath, char **blob, size_t *bytes_read) {
  FILE *input = fopen(filepath, "rb");

  if (!input) {
    fprintf(stderr, "translator: Couldnt open file %s to reading.\n", filepath);
    return 1;
  }

  if (fseek(input, 0, SEEK_END)) {
    fprintf(stderr, "translator: fseek failed on file %s\n", filepath);
    *bytes_read = 0;
    *blob = NULL;
    return 0;
  }
  *bytes_read = ftell(input);
  fseek(input, 0, SEEK_SET);

  *blob = (char *)calloc(1, *bytes_read + 1);
  fread(*blob, *bytes_read, 1, input);
  fclose(input);

  fprintf(stderr, "translator: %zu bytes read from %s\n", *bytes_read,
          filepath);
  return 0;
}

#define json_assert(x_)                                                        \
  if (!(x_)) {                                                                 \
    yyjson_doc_free(doc);                                                      \
    continue;                                                                  \
  }

int main(int argc, char **argv) {
  if (argc < 3) {
    fprintf(stderr, "translator: Not enough arguments\n");
    return 1;
  }

  snprintf(c_file_path, 200, "%s.cpp", argv[1]);
  FILE *cfile = fopen(c_file_path, "wb");
  snprintf(h_file_path, 200, "%s.h", argv[1]);
  FILE *hfile = fopen(h_file_path, "wb");

  if (!cfile) {
    fprintf(stderr, "translator: Cannot open file %s for writing\n",
            c_file_path);
    return 1;
  }

  if (!hfile) {
    fprintf(stderr, "translator: Cannot open file %s for writing\n",
            h_file_path);
    return 1;
  }

  get_file_name(h_file_path, formated_string, 1024);
  fprintf(cfile, "#include \"%s\"\n\n", formated_string);
  name2cident(formated_string, formated_string);
  fprintf(hfile,
          "#ifndef %s\n"
          "#define %s\n"
          "#include <string_view>\n\n",
          formated_string, formated_string);

  char *blob;
  size_t bytes_read;
  for (int i = 2; i < argc; i++) {
    if (read_file(argv[i], &blob, &bytes_read)) {
      fprintf(stderr, "translator: skipped file %s\n", argv[i]);
      continue;
    }

    get_file_name(argv[i], formated_string, 1024);
    name2cident(formated_string, formated_string);

    Lang lang{};
    lang.ident = formated_string;

    yyjson_read_err jsonerr;
    yyjson_doc *doc = yyjson_read_opts(blob, bytes_read,
                                       YYJSON_READ_ALLOW_COMMENTS |
                                           YYJSON_READ_ALLOW_TRAILING_COMMAS,
                                       NULL, &jsonerr);

    if (!doc) {
      fprintf(stderr,
              "\x1b[31mtranslator: json parser error: %s, code: %d, pos: %zu",
              jsonerr.msg, jsonerr.code, jsonerr.pos);
      continue;
    }

    yyjson_val *root_val = yyjson_doc_get_root(doc);
    json_assert(root_val != nullptr);
    json_assert(yyjson_is_obj(root_val));

    yyjson_val *key, *val;
    yyjson_obj_iter iter = yyjson_obj_iter_with(root_val);
    while ((key = yyjson_obj_iter_next(&iter))) {
      val = yyjson_obj_iter_get_val(key);
      json_assert(yyjson_is_arr(val));

      yyjson_val *el;
      yyjson_arr_iter iter = yyjson_arr_iter_with(val);
      std::stringstream ss;
      while ((el = yyjson_arr_iter_next(&iter))) {
        json_assert(yyjson_is_str(el));
        ss << yyjson_get_str(el) << "\\n";
      }
      std::string str_ = ss.str();
      str_.pop_back();
      str_.pop_back();
      
      ss.str("");
      ss.clear();

      keys.insert(yyjson_get_str(key));

      for (char c : str_) {
        if (c == '\"')
          ss << '\\';
        ss << c;
      }
      lang.msgs[yyjson_get_str(key)] = ss.str();
    }

    free(blob);
    translations.push_back(std::move(lang));
  }

  fprintf(hfile, "enum translation_keys {\n");
  for (const auto &key : keys) {
    fprintf(hfile, "  %s,\n", key.c_str());
  }
  fprintf(hfile, "};\n\n");

  for (const auto &l : translations) {
    fprintf(hfile, "extern const std::string_view *%s;\n", l.ident.c_str());
    fprintf(cfile, "const std::string_view %s_data[] = {\n", l.ident.c_str());
    for (const auto &key : keys) {
      auto it = l.msgs.find(key);
      if (it != l.msgs.end()) {
        fprintf(cfile, "  \"%s\",\n", it->second.c_str());
      } else {
        fprintf(cfile, "  \"\",\n");
      }
    }
    fprintf(cfile,
            "};\n"
            "const std::string_view *%s = %s_data;\n\n",
            l.ident.c_str(), l.ident.c_str());
  }

  fprintf(hfile, "#endif");
  fclose(hfile);
  fclose(cfile);

  fprintf(stderr,
          "translator: \x1b[32msuccesfully wrote files \x1b[34m%s\x1b[32m and "
          "\x1b[34m%s\x1b[0m\n",
          c_file_path, h_file_path);

  return 0;
}
