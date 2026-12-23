#pragma once

#include "types.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "block_transfer_replies.h"

struct ReferenceCountedFile;

class AnimationFile : public ReferenceCountedFile {
public:
    AnimationFile(u32 a);
    ~AnimationFile();
};

// ModelFile: file object whose located data is passed to the model resource setup.
class ModelFile : public ReferenceCountedFile {
public:
    ModelFile(u32 a);
    ~ModelFile();
};
