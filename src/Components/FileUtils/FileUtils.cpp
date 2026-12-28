#include <FileUtils.hpp>
#include <cstddef>
#include <fstream>
namespace FileUtils {

std::filesystem::path HOME_DIR = "";
std::filesystem::path APP_ROOT = "";
std::string DUMP_PATH = "";
std::string DUMP_OLD_PATH = "";

std::expected<ReadResult, int> ReadFilex(const std::filesystem::path &filepath,
                                         alloc_fun alloc, free_fun frre,
                                         void *allocator) {

  if (!std::filesystem::exists(filepath))
    return std::unexpected(-2);

  std::ifstream file(filepath, std::ios_base::in | std::ios_base::binary);
  if (!file.is_open())
    return std::unexpected(-1);

  file.seekg(0, std::ios_base::end);
  size_t fsize = file.tellg();
  file.seekg(0, std::ios_base::beg);

  char *outbuffer;
  if (alloc)
    outbuffer = alloc(allocator, fsize + 1);
  else
    outbuffer = new char[fsize];

  file.read(outbuffer, fsize);
  if (file.gcount() < fsize) {
    if (frre)
      frre(outbuffer, allocator, fsize);
    else
      delete[] outbuffer;
    file.close();
    return std::unexpected(1);
  }

  outbuffer[fsize] = '\0';
  file.close();
  return ReadResult{.data = outbuffer, .length = fsize};
}

std::expected<bool, int> WriteFile(const std::filesystem::path &filepath,
                                   const void *data, size_t size) {

  std::ofstream file(filepath, std::ios_base::out | std::ios_base::binary);
  if (!file.is_open())
    return std::unexpected(-1);

  try {
    file.write((const char *)data, size);
  } catch (std::exception &err) {
    file.close();
    return std::unexpected(1);
  }

  file.close();
  return true;
}

std::expected<bool, int>
WriteFileIfNotExists(const std::filesystem::path &filepath, const void *data,
                     size_t size) {

  std::ifstream file(filepath, std::ios_base::in | std::ios_base::binary);
  if (file.is_open()) {
    file.close();
    return true;
  }
  file.close();
  return WriteFile(filepath, data, size);
}

} // namespace FileUtils
