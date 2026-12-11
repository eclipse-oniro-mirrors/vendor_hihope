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
#include "src/model.h"
#include "c_api/model_c.h"
#include "include/model_handle.h"
#include "malloc.h"
#include "src/context.h"
#include "src/tensor.h"
#include "string.h"
#include "src/allocator.h"
size_t OH_AI_ModelCalcWorkspaceSize(OH_AI_ModelHandle model) {
  return 0;
}

void OH_AI_ModelSetWorkspace(OH_AI_ModelHandle model, void *workspace, size_t workspace_size) {}

OH_AI_ModelHandle OH_AI_ModelCreate() { return model0; }

OH_AI_Status OH_AI_ModelBuild(OH_AI_ModelHandle model, const void *model_data,
                      size_t data_size, OH_AI_ModelType model_type,
                      const OH_AI_ContextHandle model_context) {
  if (model_type != OH_AI_MODELTYPE_MINDIR) {
    return OH_AI_STATUS_LITE_NOT_SUPPORT;
  }
  if (model == NULL || model_context == NULL) {
    return OH_AI_STATUS_LITE_PARAM_INVALID;
  }

  MicroModel *micro_model = (MicroModel *)model;
  if (micro_model == NULL) {
    return OH_AI_STATUS_LITE_NULLPTR;
  }
  if (micro_model->build == NULL) {
    return OH_AI_STATUS_LITE_NULLPTR;
  }

  OH_AI_Status ret =
    micro_model->build(model, model_data, data_size, model_context);
  if (ret != OH_AI_STATUS_SUCCESS) {
    OH_AI_ModelDestroy(model);
  }
  return ret;
}

OH_AI_TensorHandleArray OH_AI_ModelGetInputs(const OH_AI_ModelHandle model) {
  MicroModel *micro_model = (MicroModel *)model;
  if (micro_model == NULL) {
    OH_AI_TensorHandleArray tmp = {0, NULL};
    return tmp;
  }
  return micro_model->inputs;
}

OH_AI_TensorHandleArray OH_AI_ModelGetOutputs(const OH_AI_ModelHandle model) {
  MicroModel *micro_model = (MicroModel *)model;
  if (micro_model == NULL) {
    OH_AI_TensorHandleArray tmp = {0, NULL};
    return tmp;
  }
  return micro_model->outputs;
}

OH_AI_TensorHandle OH_AI_ModelGetInputByTensorName(const OH_AI_ModelHandle model, const char *tensor_name) {
  MicroModel *micro_model = (MicroModel *)model;
  if (micro_model == NULL || micro_model->inputs.handle_list == NULL) {
    return NULL;
  }
  for (size_t i = 0; i < micro_model->inputs.handle_num; i++) {
    MicroTensor *micro_tensor = (MicroTensor *)micro_model->inputs.handle_list[i];
    if (micro_tensor == NULL) {
      return NULL;
    }
    if (strcmp(micro_tensor->name, tensor_name) == 0) {
      return micro_tensor;
    }
  }
  return NULL;
}

OH_AI_TensorHandle OH_AI_ModelGetOutputByTensorName(const OH_AI_ModelHandle model, const char *tensor_name) {
  MicroModel *micro_model = (MicroModel *)model;
  if (micro_model == NULL || micro_model->outputs.handle_list == NULL) {
    return NULL;
  }
  for (size_t i = 0; i < micro_model->outputs.handle_num; i++) {
    MicroTensor *micro_tensor = (MicroTensor *)micro_model->outputs.handle_list[i];
    if (micro_tensor == NULL) {
      return NULL;
    }
    if (strcmp(micro_tensor->name, tensor_name) == 0) {
      return micro_tensor;
    }
  }
  return NULL;
}

OH_AI_Status OH_AI_ModelResize(OH_AI_ModelHandle model, const OH_AI_TensorHandleArray inputs, OH_AI_ShapeInfo *shape_infos,
                       size_t shape_info_num) {
  MicroModel *micro_model = (MicroModel *)model;
  if (micro_model == NULL) {
    return OH_AI_STATUS_LITE_NULLPTR;
  }
  if (micro_model->resize == NULL) {
    return OH_AI_STATUS_LITE_NULLPTR;
  }
  return micro_model->resize(model, inputs, shape_infos, shape_info_num);
}


OH_AI_Status OH_AI_ModelPredict(OH_AI_ModelHandle model, const OH_AI_TensorHandleArray inputs, OH_AI_TensorHandleArray *outputs,
                        const OH_AI_KernelCallBack before, const OH_AI_KernelCallBack after) {
  MicroModel *micro_model = (MicroModel *)model;
  if (micro_model == NULL) {
    return OH_AI_STATUS_LITE_NULLPTR;
  }
  if (micro_model->predict == NULL) {
    return OH_AI_STATUS_LITE_NULLPTR;
  }
  return micro_model->predict(model, inputs, outputs, before, after);
}


void OH_AI_TensorHandleArrayDestroy(OH_AI_TensorHandleArray inputs) {
 if (inputs.handle_list == NULL) {
   return;
 }
 for (size_t i = 0; i < inputs.handle_num; i++) {
   MicroTensor *micro_tensor = inputs.handle_list[i];
   if (micro_tensor == NULL) {
     continue;
   }
   if (micro_tensor->data != NULL && micro_tensor->owned) {
     free(micro_tensor->data);
     micro_tensor->data = NULL;
     micro_tensor->owned = false;
   }
   if (micro_tensor->shape) {
     free(micro_tensor->shape);
     micro_tensor->shape = NULL;
   }
   free(micro_tensor);
   micro_tensor = NULL;
 }
 free(inputs.handle_list);
 inputs.handle_list = NULL;
}

void OH_AI_ModelDestroy(OH_AI_ModelHandle *model) {
  if (model == NULL || *model == NULL) {
    return;
  }
  if (*model) {
    MicroModel *micro_model = (MicroModel *)*model;
    if (micro_model->runtime_buffer) {
      micro_model->runtime_buffer = NULL;
    }
    OH_AI_TensorHandleArrayDestroy(micro_model->inputs);
    OH_AI_TensorHandleArrayDestroy(micro_model->outputs);
    micro_model->inputs.handle_list = NULL;
    micro_model->outputs.handle_list = NULL;
    micro_model->free_resource();
    DecRefCount();
  }
}
