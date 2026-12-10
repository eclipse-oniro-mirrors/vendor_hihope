/**
 * Copyright (C) 2026 HiHope Open Source Organization .
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#ifndef MINDSPORE_LITE_MICRO_LIBRARY_SOURCE_MODEL_H_
#define MINDSPORE_LITE_MICRO_LIBRARY_SOURCE_MODEL_H_

#include "c_api/model_c.h"

typedef OH_AI_Status (*ModelBuild)(OH_AI_ModelHandle model, const void *model_data,
    size_t data_size, const OH_AI_ContextHandle model_context);

typedef OH_AI_Status (*ModelPredict)(OH_AI_ModelHandle model,
    const OH_AI_TensorHandleArray inputs, OH_AI_TensorHandleArray *outputs,
    const OH_AI_KernelCallBack before, const OH_AI_KernelCallBack after);

typedef void (*FreeResource)();

typedef void (*ModelSetWorkspace)(OH_AI_ModelHandle model, void *workspace, size_t workspace_size);

typedef size_t (*ModelCalcWorkspaceSize)(OH_AI_ModelHandle model);

typedef OH_AI_Status (*ModelResize)(OH_AI_ModelHandle model,
    const OH_AI_TensorHandleArray inputs, OH_AI_ShapeInfo *shape_infos,
    size_t shape_info_num);

typedef struct {
    void *runtime_buffer;
    bool train_mode;  // true: train mode, false: eval mode
    OH_AI_TensorHandleArray inputs;
    OH_AI_TensorHandleArray outputs;
    ModelBuild build;
    ModelResize resize;
    ModelSetWorkspace set_work_space;
    ModelCalcWorkspaceSize calc_work_space;
    FreeResource free_resource;
    ModelPredict predict;
} MicroModel;
void MSTensorHandleArrayDestroy(OH_AI_TensorHandleArray inputs);
#endif // MINDSPORE_LITE_MICRO_LIBRARY_SOURCE_MODEL_H_

