#include "FileUtils.hpp"
#include "Renderer.hpp"
#include "Translations.hpp"
#include "assimp/anim.h"
#include "assimp/material.h"
#include "assimp/mesh.h"
#include "assimp/types.h"
#include "glm/ext/vector_float4.hpp"
#include "glm/gtc/type_ptr.hpp"
#include <AssimpGLMHelpers.hpp>
#include <Logging.hpp>
#include <Model.hpp>
#include <cstring>
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <vector>

#include <assimp/IOStream.hpp>
#include <assimp/IOSystem.hpp>
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/io.hpp>

#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
namespace Renderer {

class AssimpVFSstream : public Assimp::IOStream {
  friend class AssimpVFS;
  AssimpVFSstream() = default;
  std::unique_ptr<FileUtils::FsStream> file;

public:
  ~AssimpVFSstream() override {};
  size_t Read(void *pvBuffer, size_t pSize, size_t pCount) override {
    return file->Read(pvBuffer, pSize * pCount);
  }
  size_t Write(const void *pvBuffer, size_t pSize, size_t pCount) override {
    return file->Write(pvBuffer, pSize * pCount);
  }
  aiReturn Seek(size_t pOffset, aiOrigin pOrigin) override {
    return file->Seek(pOffset, pOrigin == aiOrigin_END)
               ? aiReturn::aiReturn_SUCCESS
               : aiReturn::aiReturn_FAILURE;
  }
  size_t Tell() const override { return file->Tell(); }
  size_t FileSize() const override { return file->FileSize(); }
  void Flush() override {}
};

class AssimpVFS : public Assimp::IOSystem {
public:
  static constexpr std::string dummy_string{};
  FileUtils::Fs *fs;
  //
  // AssimpREALFS() { fs = std::make_unique<FileUtils::RealFs>(); }
  //
  AssimpVFS(FileUtils::Fs *fs_) : fs(fs_) {};
  AssimpVFS() {};
  ~AssimpVFS() override {};

  bool Exists(const char *pFile) const override {
    return fs->FileExists(pFile);
  }

  char getOsSeparator() const override { return fs->Separator(); }

  Assimp::IOStream *Open(const char *pFile, const char *pMode) override {
    FileUtils::FsStream *fss = fs->Open(pFile, pMode);
    if (!fss)
      return nullptr;
    AssimpVFSstream *stream = new AssimpVFSstream{};
    stream->file.reset(fss);
    return stream;
  }

  void Close(Assimp::IOStream *pFile) override {
    fs->Close(((AssimpVFSstream *)pFile)->file.get());
    ((AssimpVFSstream *)pFile)->file.release();
    delete pFile;
  }

  bool ComparePaths(const char *one, const char *second) const override {
    return !strcmp(one, second);
  }

  bool PushDirectory(const std::string &path) override { return false; }
  const std::string &CurrentDirectory() const override { return dummy_string; }
  size_t StackSize() const override { return 0; }
  bool PopDirectory() override { return false; }
  bool CreateDirectory(const std::string &path) override { return false; }
  bool ChangeDirectory(const std::string &path) override { return false; }
  bool DeleteFile(const std::string &file) override { return false; }
};

#define MAX_BONES 100

unsigned int Model::defaultProgram = -1;

Mesh::~Mesh() {
  if (ctx)
    delete[] ctx;
  if (VAO)
    glDeleteVertexArrays(1, &VAO);
  if (VBO)
    glDeleteBuffers(1, &VBO);
  if (EBO)
    glDeleteBuffers(1, &EBO);
}

Mesh::Mesh(Mesh &&other) {
  ctx = other.ctx;
  VAO = other.VAO;
  VBO = other.VBO;
  EBO = other.EBO;
  name = std::move(other.name);
  numIndices = other.numIndices;
  ctx = other.ctx;
  other.VAO = 0;
  other.VBO = 0;
  other.EBO = 0;
  other.ctx = nullptr;
}

Mesh &Mesh::operator=(Mesh &&other) {
  if (this != &other) {
    ctx = other.ctx;
    VAO = other.VAO;
    VBO = other.VBO;
    EBO = other.EBO;
    ctx = other.ctx;
    name = std::move(other.name);
    numIndices = other.numIndices;
    other.VAO = 0;
    other.VBO = 0;
    other.EBO = 0;
    other.ctx = nullptr;
  }
  return *this;
}

AnimationBoneChannel::AnimationBoneChannel(AnimationBoneChannel &&other) {
  Positions = std::move(other.Positions);
  Rotations = std::move(other.Rotations);
  Scales = std::move(other.Scales);
  localTransform = other.localTransform;
  name = std::move(other.name);
}

AnimationBoneChannel &
AnimationBoneChannel::operator=(AnimationBoneChannel &&other) {
  if (this != &other) {
    Positions = std::move(other.Positions);
    Rotations = std::move(other.Rotations);
    Scales = std::move(other.Scales);
    localTransform = other.localTransform;
    name = std::move(other.name);
  }
  return *this;
}

Model::~Model() {
  if (texture_data)
    delete texture_data;
}

Model::Model(Model &&other) {
  initialised = other.initialised;
  animationTime = other.animationTime;
  boneCounter = other.boneCounter;
  texture_data = other.texture_data;
  current_animation = nullptr;
  other.current_animation = nullptr;
  other.texture_data = nullptr;
  nodes = std::move(other.nodes);
  meshes = std::move(other.meshes);
  animations = std::move(other.animations);
  boneInfoMap = std::move(other.boneInfoMap);
  finalMatrices = std::move(other.finalMatrices);
  materials = std::move(other.materials);

  transform = other.transform;
  other.transform = glm::mat4(1.0f);
  bounding_box = other.bounding_box;
  other.bounding_box = BoundingBox{glm::vec3(0.0f), glm::vec3(0.0f)};

  other.initialised = false;
  other.animationTime = 0;
  other.boneCounter = 0;
}

Model &Model::operator=(Model &&other) {
  if (this != &other) {
    initialised = other.initialised;
    animationTime = other.animationTime;
    boneCounter = other.boneCounter;
    texture_data = other.texture_data;
    current_animation = nullptr;
    other.current_animation = nullptr;
    other.texture_data = nullptr;
    nodes = std::move(other.nodes);
    meshes = std::move(other.meshes);
    animations = std::move(other.animations);
    boneInfoMap = std::move(other.boneInfoMap);
    finalMatrices = std::move(other.finalMatrices);
    materials = std::move(other.materials);

    transform = other.transform;
    other.transform = glm::mat4(1.0f);
    bounding_box = other.bounding_box;
    other.bounding_box = BoundingBox{glm::vec3(0.0f), glm::vec3(0.0f)};

    other.initialised = false;
    other.animationTime = 0;
    other.boneCounter = 0;
  }
  return *this;
}

void Mesh::init() {
  if (VAO || VBO || EBO)
    return;

  glGenVertexArrays(1, &VAO);
  glGenBuffers(1, &VBO);
  glGenBuffers(1, &EBO);

  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);

  glBufferData(GL_ARRAY_BUFFER, ctx->vertices.size() * sizeof(meshVertex),
               &ctx->vertices[0], GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               ctx->indices.size() * sizeof(unsigned int), &ctx->indices[0],
               GL_STATIC_DRAW);

  // vertex positions
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(meshVertex),
                        (void *)0);
  // vertex normals
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(meshVertex),
                        (void *)offsetof(meshVertex, Normal));
  // vertex texture coords
  glEnableVertexAttribArray(2);
  glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(meshVertex),
                        (void *)offsetof(meshVertex, TexCoords));
  // ids
  glEnableVertexAttribArray(3);
  glVertexAttribIPointer(3, 4, GL_INT, sizeof(meshVertex),
                         (void *)(0 + offsetof(meshVertex, BoneIdxs)));

  glEnableVertexAttribArray(4);
  glVertexAttribIPointer(
      4, 4, GL_INT, sizeof(meshVertex),
      (void *)((4 * sizeof(int)) + offsetof(meshVertex, BoneIdxs)));

  // weights
  glEnableVertexAttribArray(5);
  glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(meshVertex),
                        (void *)(0 + offsetof(meshVertex, Weights)));

  glEnableVertexAttribArray(6);
  glVertexAttribPointer(
      6, 4, GL_FLOAT, GL_FALSE, sizeof(meshVertex),
      (void *)(4 * sizeof(float) + offsetof(meshVertex, Weights)));

  glBindVertexArray(0);

  numIndices = ctx->indices.size();
  delete ctx;
  ctx = nullptr;
}

void Mesh::Draw(const Material &material) {
  // if (material.diffuse1) {
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, material.diffuse1 != -1 ? material.diffuse1 : 0);
  // }

  unsigned int program = Model::defaultProgram;
  glUseProgram(program);
  glUniform1i(glGetUniformLocation(program, "diffuse1"), 0);
  glUniform1i(glGetUniformLocation(program, "diffuse1_idx"), material.diffuse1);
  glUniform4fv(glGetUniformLocation(program, "diffuse_color"), 1,
               glm::value_ptr(material.color_diffuse));

  glBindVertexArray(VAO);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glDrawElements(GL_TRIANGLES, numIndices, GL_UNSIGNED_INT, 0);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

  glBindVertexArray(0);
  glUseProgram(0);
  // glBindTexture(GL_TEXTURE_2D, 0);
}

void Model::Draw() {
  static char uniformNameBuffer[100];
  glUseProgram(defaultProgram);
  glUniformMatrix4fv(glGetUniformLocation(defaultProgram, "model"), 1, GL_FALSE,
                     glm::value_ptr(transform));

  const std::vector<glm::mat4> &transforms = GetFinalMatrices();
  for (int i = 0; i < transforms.size(); i++) {
    snprintf(uniformNameBuffer, 100, "finalBonesMatrices[%d]", i);
    glUniformMatrix4fv(glGetUniformLocation(defaultProgram, uniformNameBuffer),
                       1, GL_FALSE, glm::value_ptr(transforms[i]));
  }

  Material *mat = &materials[0];
  for (auto &mesh : meshes) {
    mesh.Draw(*mat);
    mat++;
  }
}

void Model::PrintNodeTree() const {
  std::cerr << "Model node tree:\n";
  PrintNodeTreeImpl(&nodes[0], 0);
};

void Model::PrintNodeTreeImpl(const modelNode *node, int depth) const {
  for (int i = 0; i < depth; i++)
    std::cerr << "  ";
  std::cerr << "(" << node->idx << ") " << node->name << "\n";
  for (int i = 0; i < node->childCount; i++) {
    PrintNodeTreeImpl(&nodes[node->childStartIdx + i], depth + 1);
  }
}

std::expected<Model, int> Model::LoadFromFile(const FileUtils::Fs &fs,
                                              const FileUtils::path &filepath,
                                              bool initialise) {
  Model model{};
  Assimp::Importer import;

  auto vfs = new AssimpVFS((FileUtils::Fs *)&fs);
  import.SetIOHandler(vfs);

  const aiScene *scene;
  try {
    scene = import.ReadFile(filepath.to_string(),
                            aiProcess_Triangulate | aiProcess_GenSmoothNormals);
  } catch (std::exception &err) {
    std::string what = err.what();
    Log::log(Log::ERROR | Log::SEV_MED, 0, "Assimp", TL(MSG_ASSIMP_ERROR),
             fmt::make_format_args(what));
    return std::unexpected(false);
  }

  if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE ||
      !scene->mRootNode) {
    const char *err = import.GetErrorString();
    Log::log(Log::ERROR | Log::SEV_MED, 0, "Assimp", TL(MSG_ASSIMP_ERROR),
             fmt::make_format_args(err));
    return std::unexpected(false);
  }

  if (!LoadModel(fs, filepath, scene, model, initialise)) {
    return std::unexpected(false);
  }

  // delete vfs; // this mf (assimp) deletes the thing internally so putting it
  //             // this would create double free
  return (model);
}

// Model Model::LoadFromMemory(const FileUtils::Fs &fs, const void *data, size_t
// length, bool initialise,
//                             const char *hint) {
//   Model model{};
//
//   Assimp::Importer import;
//   const aiScene *scene = import.ReadFileFromMemory(
//       data, length, aiProcess_Triangulate | aiProcess_FlipUVs, hint);
//
//   if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE ||
//       !scene->mRootNode) {
//     const char *err = import.GetErrorString();
//     Log::log(Log::ERROR | Log::SEV_MED, 0, "Assimp", TL(MSG_ASSIMP_ERROR),
//              fmt::make_format_args(err));
//     return {};
//   }
//
//   if (!LoadModel(fs, scene, model, initialise)) {
//     return {};
//   }
//
//   return model;
// }

bool Model::LoadModel(const FileUtils::Fs &fs, const FileUtils::path &path,
                      const void *scene_, Model &model, bool initialise) {
  auto scene = (aiScene *)scene_;

  // this would go to animation class but im only loading animations from
  // within
  // single model, so its best to save space per animation and save node
  // hiererchy here

  model.texture_data =
      new std::unordered_map<std::string, Model::img_with_id,
                             Model::string_hash, std::equal_to<>>{};
  model.nodes.push_back(modelNode{.idx = 0});
  model.processNode(fs, path, scene->mRootNode, scene, 0, initialise);

  std::cerr << "bone info map:\n";
  for (const auto &[name, boneinfo] : model.boneInfoMap) {
    std::cerr << "(" << boneinfo.idx << ") " << name << "\n";
  }

  model.PrintNodeTree();

  for (unsigned int i = 0; i < scene->mNumAnimations; i++) {
    model.loadAnimation(scene->mAnimations[i]);
  }

  // for (int i = 0; i < MAX_BONES; i++)
  //   model.finalMatrices[i] = glm::mat4(1.0f);

  for (auto &matrix : model.finalMatrices)
    matrix = glm::mat4(1.0f);

  if (initialise)
    model.init();

  return true;
}

void Model::init() {
  for (const auto &[path, data] : *texture_data) {
    std::cerr << "txt: " << path << "\n";
  }
  for (auto &mesh : meshes) {
    int diffuse1_id = -1;
    if (!mesh.ctx->material.diffuse1.empty()) {
      Model::img_with_id &img =
          (*texture_data->find(mesh.ctx->material.diffuse1)).second;

      if (img.id == -1) {
        auto res_img = Render::sLoadTexture(img.image);
        if (res_img.has_value()) {
          img.id = res_img.value();
          diffuse1_id = res_img.value();
        }
      }
    }
    materials.push_back(Material{
        .diffuse1 = diffuse1_id,
        .color_diffuse = mesh.ctx->material.color_diffuse,
    });
    std::cerr << "material: " << diffuse1_id << ", "
              << mesh.ctx->material.color_diffuse.x << "\n";
    mesh.init();
  }
  delete texture_data;
  texture_data = nullptr;
  initialised = true;
}

void Model::processNode(const FileUtils::Fs &fs, const FileUtils::path &path,
                        void *node_, const void *scene_, int nodeIdx,
                        bool initialise) {
  auto node = (aiNode *)node_;
  auto scene = (const aiScene *)scene_;

  modelNode &self = nodes[nodeIdx];
  self.childCount = node->mNumChildren;
  self.childStartIdx = (int)nodes.size();
  self.transformation =
      AssimpGLMHelpers::ConvertMatrixToGLMFormat(node->mTransformation);
  self.name = node->mName.data;
  std::cerr << "loading node named " << self.name << " that has "
            << self.childCount << " child nodes\n";

  int childStartIdx = self.childStartIdx; // make copy before it's too late
  // fill child node 'array' before recuring (so they stay next to each other)
  for (unsigned int i = 0; i < node->mNumChildren; i++) {
    nodes.push_back(modelNode{.idx = (int)nodes.size()});
  }

  // process all the node's meshes (if any)
  for (unsigned int i = 0; i < node->mNumMeshes; i++) {
    int mesh_idx = node->mMeshes[i];
    std::cerr << "load mesh id#" << mesh_idx << "\n";
    meshes.push_back(
        processMesh(fs, path, scene->mMeshes[mesh_idx], scene, initialise));
  }

  // process each of aiNode's children
  for (unsigned int i = 0; i < node->mNumChildren; i++) {
    processNode(fs, path, node->mChildren[i], scene, childStartIdx + i,
                initialise);
  }
}

Mesh Model::processMesh(const FileUtils::Fs &fs, const FileUtils::path &path,
                        void *mesh_, const void *scene_, bool initialise) {
  auto mesh = (aiMesh *)mesh_;
  auto scene = (const aiScene *)scene_;

  std::cerr << "loading mesh named " << mesh->mName.data << "\n";

  Mesh Mesh{};
  Mesh.name = mesh->mName.data;
  Mesh.ctx = new MeshLoaderTmpCtx{};

  if (mesh->mNumVertices > 0 && meshes.size() == 0) {
    glm::vec3 position = AssimpGLMHelpers::GetGLMVec(mesh->mVertices[0]);
    bounding_box.min = position;
    bounding_box.max = position;
  }

  std::cerr << "mesh consists of " << mesh->mNumVertices << " vertices\n";
  for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
    meshVertex vertex;
    vertex.Position = AssimpGLMHelpers::GetGLMVec(mesh->mVertices[i]);
    vertex.Normal = AssimpGLMHelpers::GetGLMVec(mesh->mNormals[i]);
    // i only support 1 texcoord per vertex
    if (mesh->mTextureCoords[0]) {
      glm::vec2 vec;
      vec.x = mesh->mTextureCoords[0][i].x;
      vec.y = mesh->mTextureCoords[0][i].y;
      vertex.TexCoords = vec;
    } else
      vertex.TexCoords = glm::vec2(0.0f, 0.0f);

    Mesh.ctx->vertices.push_back(vertex);

    // update bounding box
    bounding_box.min.x = bounding_box.min.x < vertex.Position.x
                             ? bounding_box.min.x
                             : vertex.Position.x;

    bounding_box.min.y = bounding_box.min.y < vertex.Position.y
                             ? bounding_box.min.y
                             : vertex.Position.y;

    bounding_box.min.z = bounding_box.min.z < vertex.Position.z
                             ? bounding_box.min.z
                             : vertex.Position.z;

    bounding_box.max.x = bounding_box.max.x > vertex.Position.x
                             ? bounding_box.max.x
                             : vertex.Position.x;

    bounding_box.max.y = bounding_box.max.y > vertex.Position.y
                             ? bounding_box.max.y
                             : vertex.Position.y;

    bounding_box.max.z = bounding_box.max.z > vertex.Position.z
                             ? bounding_box.max.z
                             : vertex.Position.z;
  }

  std::cerr << "mesh consists of ~" << mesh->mNumFaces * 3 << " indices\n";
  for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
    aiFace face = mesh->mFaces[i];
    for (unsigned int j = 0; j < face.mNumIndices; j++)
      Mesh.ctx->indices.push_back(face.mIndices[j]);
  }

  ExtractBoneWeightForVertices(Mesh.ctx->vertices, mesh_, scene_);

  if (mesh->mMaterialIndex >= 0) {
    std::cerr << "mesh has material with id#" << mesh->mMaterialIndex << "\n";

    aiMaterial *material = scene->mMaterials[mesh->mMaterialIndex];
    aiColor3D cold{};
    material->Get(AI_MATKEY_COLOR_DIFFUSE, cold);
    Mesh.ctx->material.color_diffuse = glm::vec4(cold.r, cold.g, cold.b, 1.0f);

    if (material->GetTextureCount(aiTextureType_DIFFUSE)) {
      aiString path_{};
      material->GetTexture(aiTextureType_DIFFUSE, 0, &path_);
      std::cerr << "the image path for texture is " << path_.data << "\n";

      if (texture_data->find(path_.data) == texture_data->end()) {
        std::expected<Renderer::Image, int> res_fs =
            Render::sLoadImage(fs, path.folder() / path_.data);

        if (!res_fs.has_value()) {
          std::string s_path = (path.folder() / path_.data).to_string();
          switch (res_fs.error()) {
          case -2:
            Log::log(Log::ERROR | Log::SEV_MED, 0, "Model loader",
                     TL(MSG_GENERIC_FILE_NOT_FOUND),
                     fmt::make_format_args(s_path));
            break;

          case -1:
            Log::log(Log::ERROR | Log::SEV_MED, 0, "Model loader",
                     TL(MSG_GENERIC_OPEN_ERROR), fmt::make_format_args(s_path));
            break;

          case 1:
            Log::log(Log::ERROR | Log::SEV_MED, 0, "Model loader",
                     TL(MSG_GENERIC_READ_ERROR), fmt::make_format_args(s_path));
            break;
          case 2:
            Log::log(Log::ERROR | Log::SEV_MED, 0, "Model loader",
                     TL(MSG_RENDER_LOAD_IMAGE_ERROR),
                     fmt::make_format_args(s_path));
            break;
          default:
            break;
          }
        } else {
          std::cerr << "Loaded required texture\n";
          (*texture_data)[path_.data] =
              Model::img_with_id{.image = res_fs.value()};
          Mesh.ctx->material.diffuse1 = path_.data;
        }
      } else {
        Mesh.ctx->material.diffuse1 = path_.data;
      }
    }
  }

  // if (initialise)
  //   Mesh.init();

  return Mesh;
}

static void SetVertexBoneData(meshVertex &vertex, int boneIdx, float weight) {
  for (int i = 0; i < 8; i++) {
    if (vertex.BoneIdxs[i] < 0) {
      vertex.Weights[i] = weight;
      vertex.BoneIdxs[i] = boneIdx;
      break;
    }
  }
}

void Model::ExtractBoneWeightForVertices(std::vector<meshVertex> &vertices,
                                         void *mesh_, const void *scene_) {
  auto mesh = (aiMesh *)mesh_;
  auto scene = (const aiScene *)scene_;

  for (int i = 0; i < mesh->mNumBones; i++) {
    int boneIdx = -1;
    const char *boneName = mesh->mBones[i]->mName.data;

    if (boneInfoMap.find(boneName) == boneInfoMap.end()) {
      boneInfoMap[boneName] =
          BoneInfo{.idx = boneCounter,
                   .offset = AssimpGLMHelpers::ConvertMatrixToGLMFormat(
                       mesh->mBones[i]->mOffsetMatrix)};
      boneIdx = boneCounter++;
      finalMatrices.push_back(glm::mat4(1.0f));
      std::cerr << "Loaded mesh bone " << boneName << "\n";
    } else
      boneIdx = (*boneInfoMap.find(boneName)).second.idx;

    aiVertexWeight *weights = mesh->mBones[i]->mWeights;
    int numWeights = mesh->mBones[i]->mNumWeights;

    for (int w = 0; w < numWeights; w++) {
      int vertexId = weights[w].mVertexId;
      if (vertexId >= vertices.size())
        continue;

      SetVertexBoneData(vertices[vertexId], boneIdx, weights[w].mWeight);
    }
  }
}

AnimationBoneChannel::AnimationBoneChannel(const std::string &name,
                                           void *channel_) {
  auto channel = (aiNodeAnim *)channel_;
  this->name = name;
  std::cerr << "loading animation channel named " << name << "\n";

  for (int i = 0; i < channel->mNumPositionKeys; ++i) {
    Positions.push_back(KeyPosition{
        .position =
            AssimpGLMHelpers::GetGLMVec(channel->mPositionKeys[i].mValue),
        .timeStamp = (float)channel->mPositionKeys[i].mTime,
    });
  }

  for (int i = 0; i < channel->mNumRotationKeys; ++i) {
    Rotations.push_back(KeyRotation{
        .orientation =
            AssimpGLMHelpers::GetGLMQuat(channel->mRotationKeys[i].mValue),
        .timeStamp = (float)channel->mRotationKeys[i].mTime,
    });
  }

  for (int i = 0; i < channel->mNumScalingKeys; ++i) {
    Scales.push_back(KeyScale{
        .scale = AssimpGLMHelpers::GetGLMVec(channel->mScalingKeys[i].mValue),
        .timeStamp = (float)channel->mScalingKeys[i].mTime,
    });
  }
}

int AnimationBoneChannel::GetPositionIndex(float animationTime) {
  for (int index = 0; index < Positions.size() - 1; ++index) {
    if (animationTime < Positions[index + 1].timeStamp)
      return index;
  }
  return Positions.size() - 1;
}

int AnimationBoneChannel::GetRotationIndex(float animationTime) {
  for (int index = 0; index < Rotations.size() - 1; ++index) {
    if (animationTime < Rotations[index + 1].timeStamp)
      return index;
  }
  return Rotations.size() - 1;
}

int AnimationBoneChannel::GetScaleIndex(float animationTime) {
  for (int index = 0; index < Scales.size() - 1; ++index) {
    if (animationTime < Scales[index + 1].timeStamp)
      return index;
  }
  return Scales.size() - 1;
}

float AnimationBoneChannel::GetScaleFactor(float lastTimeStamp,
                                           float nextTimeStamp,
                                           float animationTime) {
  float midWayLength = animationTime - lastTimeStamp;
  float framesDiff = nextTimeStamp - lastTimeStamp;
  float scaleFactor = midWayLength / framesDiff;
  return scaleFactor;
}

void AnimationBoneChannel::UpdateTo(float animationTime) {
  glm::mat4 translation{};
  if (1 == Positions.size())
    translation = glm::translate(glm::mat4(1.0f), Positions[0].position);
  else {
    int p0Index = GetPositionIndex(animationTime);
    if (p0Index == Positions.size() - 1) { // last keyframe
      translation = glm::translate(glm::mat4(1.0f),
                                   Positions[Positions.size() - 1].position);
    } else {
      int p1Index = p0Index + 1;
      float scaleFactor =
          GetScaleFactor(Positions[p0Index].timeStamp,
                         Positions[p1Index].timeStamp, animationTime);
      glm::vec3 finalPosition =
          glm::mix(Positions[p0Index].position, Positions[p1Index].position,
                   scaleFactor);
      translation = glm::translate(glm::mat4(1.0f), finalPosition);
    }
  }

  glm::mat4 rotation{};
  if (1 == Rotations.size()) {
    rotation = glm::mat4(glm::normalize(Rotations[0].orientation));
  } else {
    int p0Index = GetRotationIndex(animationTime);
    if (p0Index == Rotations.size() - 1) { // last keyframe
      rotation = glm::mat4(
          glm::normalize(Rotations[Rotations.size() - 1].orientation));
    } else {
      int p1Index = p0Index + 1;
      float scaleFactor =
          GetScaleFactor(Rotations[p0Index].timeStamp,
                         Rotations[p1Index].timeStamp, animationTime);
      glm::quat finalRotation =
          glm::slerp(Rotations[p0Index].orientation,
                     Rotations[p1Index].orientation, scaleFactor);
      finalRotation = glm::normalize(finalRotation);
      rotation = glm::mat4(finalRotation);
    }
  }

  glm::mat4 scale{};
  if (1 == Scales.size())
    scale = glm::scale(glm::mat4(1.0f), Scales[0].scale);
  else {
    int p0Index = GetScaleIndex(animationTime);
    if (p0Index == Scales.size() - 1) { // last keyframe
      scale = glm::scale(glm::mat4(1.0f), Scales[Scales.size() - 1].scale);
    } else {
      int p1Index = p0Index + 1;
      float scaleFactor = GetScaleFactor(
          Scales[p0Index].timeStamp, Scales[p1Index].timeStamp, animationTime);
      glm::vec3 finalScale =
          glm::mix(Scales[p0Index].scale, Scales[p1Index].scale, scaleFactor);
      scale = glm::scale(glm::mat4(1.0f), finalScale);
    }
  }

  localTransform = translation * rotation * scale;
}

void Model::loadAnimation(void *animation_) {
  auto animation = (aiAnimation *)animation_;
  std::cerr << "loading animation named " << animation->mName.data << "\n";

  Animation animaton;
  animaton.name = animation->mName.data;
  animaton.Duration = animation->mDuration;
  animaton.TicksPerSecond = animation->mTicksPerSecond;
  for (int i = 0; i < animation->mNumChannels; i++) {
    animaton.channels.push_back(std::move(AnimationBoneChannel(
        animation->mChannels[i]->mNodeName.data, animation->mChannels[i])));
  }

  animations.push_back(std::move(animaton));
}

void Model::SetAnimation(const Animation *animation) {
  current_animation = (Animation *)animation;

  if (animation) {
    for (auto &node : nodes) {
      int channel_idx = -1;
      BoneInfo *bone_binding = nullptr;
      int i = 0;
      for (const auto &channel : animation->channels) {
        if (channel.name == node.name) {
          channel_idx = i;
        }
        i++;
      }
      auto fnd = boneInfoMap.find(node.name);
      if (fnd != boneInfoMap.end())
        bone_binding = &(*fnd).second;

      node.channel_binding = channel_idx;
      node.bone_idx_binding = bone_binding;
    }
  } else {
    for (auto &node : nodes) {
      node.channel_binding = -1;
      node.bone_idx_binding = nullptr;
    }

    for (auto &matrix : finalMatrices)
      matrix = glm::mat4(1.0f);
  }

  animationTime = 0;
}

void Model::Advance(float delta) {
  if (current_animation) {
    animationTime += current_animation->TicksPerSecond * delta;
    animationTime = fmod(animationTime, current_animation->Duration);
    if (animationTime < 0)
      animationTime = current_animation->Duration - animationTime;
    calculateBoneTransform(&nodes[0], glm::mat4(1.0));
  }
}

void Model::calculateBoneTransform(modelNode *node, glm::mat4 parentTransform) {
  glm::mat4 nodeTransform = node->transformation;

  if (node->channel_binding != -1) {
    auto &channel = current_animation->channels[node->channel_binding];
    channel.UpdateTo(animationTime);
    nodeTransform = channel.localTransform;
  }

  glm::mat4 globalTransform = parentTransform * nodeTransform;

  if (node->bone_idx_binding) {
    finalMatrices[node->bone_idx_binding->idx] =
        globalTransform * node->bone_idx_binding->offset;
  }

  for (int i = 0; i < node->childCount; i++) {
    calculateBoneTransform(&nodes[node->childStartIdx + i], globalTransform);
  }
}

} // namespace Renderer
