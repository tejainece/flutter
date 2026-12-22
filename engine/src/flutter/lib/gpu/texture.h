// Copyright 2013 The Flutter Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef FLUTTER_LIB_GPU_TEXTURE_H_
#define FLUTTER_LIB_GPU_TEXTURE_H_

#include "flutter/lib/gpu/context.h"
#include "flutter/lib/gpu/export.h"
#include "flutter/lib/ui/dart_wrapper.h"
#include "impeller/core/formats.h"
#include "third_party/tonic/typed_data/dart_byte_data.h"

namespace flutter {
namespace gpu {

/// The texture of a picture that may not be drawn yet, such as one from
/// `Picture.toImageSync`.
///
/// The picture was posted to the raster thread before any work that uses it
/// could be, so it has been drawn by the time that work is replayed there.
/// Can be used and released on any thread.
class PendingTexture {
 public:
  virtual ~PendingTexture() = default;

  /// The texture, or null if the picture is not drawn yet or could not be.
  /// Once there, it lives as long as this does.
  virtual std::shared_ptr<impeller::Texture> GetTexture() const = 0;

  /// Wraps the picture as a new `ui.Image`.
  virtual Dart_Handle AsImage() const = 0;

  /// The bytes of GPU memory the texture takes, estimated until it exists.
  virtual size_t GetAllocationSize() const = 0;
};

class Texture : public RefCountedDartWrappable<Texture> {
  DEFINE_WRAPPERTYPEINFO();
  FML_FRIEND_MAKE_REF_COUNTED(Texture);

 public:
  explicit Texture(std::shared_ptr<impeller::Texture> texture);

  explicit Texture(std::shared_ptr<const PendingTexture> pending);

  ~Texture() override;

  /// The texture, or null while its picture is not drawn yet.
  std::shared_ptr<impeller::Texture> GetTexture();

  /// Set for as long as `GetTexture` has not returned a texture.
  const std::shared_ptr<const PendingTexture>& GetPending() const {
    return pending_;
  }

  bool Overwrite(Context& gpu_context,
                 const tonic::DartByteData& source_bytes,
                 uint32_t mip_level,
                 uint32_t slice);

  Dart_Handle AsImage() const;

  /// The bytes of GPU memory the texture holds, for the garbage collector.
  size_t GetAllocationSize() const;

  /// Lets go of the texture and of the Dart wrapper, if there still is one.
  /// Recordings and images that use the texture keep it alive.
  void Dispose();

 private:
  std::shared_ptr<impeller::Texture> texture_;
  std::shared_ptr<const PendingTexture> pending_;

  FML_DISALLOW_COPY_AND_ASSIGN(Texture);
};

}  // namespace gpu
}  // namespace flutter

//----------------------------------------------------------------------------
/// Exports
///

extern "C" {

FLUTTER_GPU_EXPORT
extern bool InternalFlutterGpu_Texture_Initialize(
    Dart_Handle wrapper,
    flutter::gpu::Context* gpu_context,
    int storage_mode,
    int format,
    int width,
    int height,
    int sample_count,
    int texture_type,
    bool enable_render_target_usage,
    bool enable_shader_read_usage,
    bool enable_shader_write_usage,
    int mip_level_count,
    int layer_count);

FLUTTER_GPU_EXPORT
extern bool InternalFlutterGpu_Texture_Overwrite(
    flutter::gpu::Texture* wrapper,
    flutter::gpu::Context* gpu_context,
    Dart_Handle source_byte_data,
    int mip_level,
    int slice);

FLUTTER_GPU_EXPORT
extern Dart_Handle InternalFlutterGpu_Texture_AsImage(
    flutter::gpu::Texture* wrapper);

FLUTTER_GPU_EXPORT
extern void InternalFlutterGpu_Texture_Dispose(flutter::gpu::Texture* wrapper);

// Returns the texture's pixel format, or -1 while its picture is not drawn yet.
FLUTTER_GPU_EXPORT
extern int InternalFlutterGpu_Texture_GetFormat(flutter::gpu::Texture* wrapper);

// Returns an Int32List describing the texture that backs the given ui.Image,
// or an empty list if the image is not backed by a Flutter GPU compatible
// texture. The format is -1 while the image is not drawn yet. See the Dart
// `Texture.fromImage` for the field layout.
FLUTTER_GPU_EXPORT
extern Dart_Handle InternalFlutterGpu_Texture_ImageTextureInfo(
    flutter::gpu::Context* gpu_context,
    Dart_Handle image_wrapper);

// Associates `wrapper` with the impeller texture that backs the given
// ui.Image, without copying. Returns false if the image is not backed by a
// Flutter GPU compatible texture.
FLUTTER_GPU_EXPORT
extern bool InternalFlutterGpu_Texture_InitializeFromImage(
    Dart_Handle wrapper,
    flutter::gpu::Context* gpu_context,
    Dart_Handle image_wrapper);

}  // extern "C"

#endif  // FLUTTER_LIB_GPU_TEXTURE_H_
