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
#include "src/tensor.h"
#include "src/context.h"
#include "c_api/model_c.h"
#include "src/model.h"
#include "src/model0/net0.h"
#include "src/allocator.h"
#include "src/model0/weight0.h"

OH_AI_Status OH_AI_ModelBuild0(OH_AI_ModelHandle model, const void *model_data,
                       size_t data_size, const OH_AI_ContextHandle model_context);
OH_AI_Status OH_AI_ModelResize0(OH_AI_ModelHandle model,
                       const OH_AI_TensorHandleArray inputs, OH_AI_ShapeInfo *shape_infos, size_t shape_info_num);
OH_AI_Status OH_AI_ModelPredict0(OH_AI_ModelHandle model, const OH_AI_TensorHandleArray inputs,
                         OH_AI_TensorHandleArray *output,
                         const OH_AI_KernelCallBack before,
                         const OH_AI_KernelCallBack after);
void Reset0();
void MSModelSetWorkspace0(OH_AI_ModelHandle model, void *workspace, size_t workspace_size);
size_t MSModelCalcWorkspaceSize0(OH_AI_ModelHandle model);
static MicroModel gModel0 = {.runtime_buffer = NULL,
                             .train_mode = false,
                             .inputs = {1, NULL},
                             .outputs = {1, NULL},
                             .build = OH_AI_ModelBuild0,
                             .resize = OH_AI_ModelResize0,
                             .predict = OH_AI_ModelPredict0,
                             .set_work_space = NULL,
                             .calc_work_space = NULL,
                             .free_resource = Reset0};
OH_AI_ModelHandle model0 = &gModel0;

void Reset0() {
  FreeResource0();
}
OH_AI_Status OH_AI_ModelCreate0(MicroModel *micro_model) {
  if (micro_model == NULL) {
    return OH_AI_STATUS_LITE_NULLPTR;
  }
void *runtime_buffer = GlobalMemory();
if (runtime_buffer == NULL) {
    return OH_AI_STATUS_LITE_NULLPTR;
  }
  micro_model->runtime_buffer = runtime_buffer;
  int ret = SetBuffer0(((MemBlock *)runtime_buffer)->addr);
  if (ret != OH_AI_STATUS_SUCCESS) {
    return OH_AI_STATUS_LITE_MEMORY_FAILED;
  }

  micro_model->train_mode = false;
  OH_AI_TensorHandleArray model_inputs;
  model_inputs.handle_num = 1;
  MicroTensor **input_tensors = malloc(1 * sizeof(MicroTensor *));
  model_inputs.handle_list = (OH_AI_TensorHandle *)(input_tensors);
  micro_model->inputs = model_inputs;
  input_tensors[0] = malloc(sizeof(MicroTensor));
  input_tensors[0]->type = OH_AI_DATATYPE_NUMBERTYPE_FLOAT32;
  input_tensors[0]->format = OH_AI_FORMAT_NHWC;
  input_tensors[0]->ndim = 4;
  input_tensors[0]->shape = malloc(4 * sizeof(int64_t));
  input_tensors[0]->shape[0]= 1;
  input_tensors[0]->shape[1]= 32;
  input_tensors[0]->shape[2]= 32;
  input_tensors[0]->shape[3]= 3;
  input_tensors[0]->name = "input";
  input_tensors[0]->data = NULL;
  input_tensors[0]->owned = false;
  OH_AI_TensorHandleArray model_outputs;
  model_outputs.handle_num = 1;
  MicroTensor **output_tensors = malloc(1 * sizeof(MicroTensor *));
  model_outputs.handle_list = (OH_AI_TensorHandle *)(output_tensors);
  micro_model->outputs = model_outputs;
  output_tensors[0] = malloc(sizeof(MicroTensor));
  output_tensors[0]->type = OH_AI_DATATYPE_NUMBERTYPE_FLOAT32;
  output_tensors[0]->format = OH_AI_FORMAT_NHWC;
  output_tensors[0]->ndim = 4;
  output_tensors[0]->shape = malloc(4 * sizeof(int64_t));
  output_tensors[0]->shape[0]= 1;
  output_tensors[0]->shape[1]= 1;
  output_tensors[0]->shape[2]= 1;
  output_tensors[0]->shape[3]= 2;
  output_tensors[0]->name = "output";
  output_tensors[0]->data = NULL;
  output_tensors[0]->owned = false;
  return OH_AI_STATUS_SUCCESS;
}

OH_AI_Status OH_AI_ModelBuild0(OH_AI_ModelHandle model, const void *model_data, size_t data_size,
                      const OH_AI_ContextHandle model_context) {
  if (model == NULL || model_context == NULL) {
    return OH_AI_STATUS_LITE_PARAM_INVALID;
  }
  if (model_data == NULL && data_size != 0) {
    return OH_AI_STATUS_LITE_PARAM_INVALID;
  }
  if (data_size != 0) {
    return OH_AI_STATUS_LITE_INPUT_PARAM_INVALID;
  }
  MicroModel *micro_model = (MicroModel *)model;
  int ret = OH_AI_ModelCreate0(micro_model);
  if (ret != OH_AI_STATUS_SUCCESS) {
    return ret;
  }
  ret = Init0(NULL, 0);
  return ret;
}
OH_AI_Status OH_AI_ModelResize0(OH_AI_ModelHandle model, const OH_AI_TensorHandleArray inputs, OH_AI_ShapeInfo *shape_infos, size_t shape_info_num) {
  if (model == NULL) {
    return OH_AI_STATUS_LITE_PARAM_INVALID;
  }
  return OH_AI_STATUS_LITE_NOT_SUPPORT;
}
int CopyOutputsData0(OH_AI_TensorHandleArray *outputs_ori, int *cur_out_types, bool *type_changed) {
  if (outputs_ori == NULL || cur_out_types == NULL || type_changed == NULL) {
    return OH_AI_STATUS_LITE_NULLPTR;
  }
  unsigned char *buffer[1] = {m0_buffer + 8, };
  for (int i = 0; i < 1; i++) {
    MicroTensor *micro_tensor = (MicroTensor *)outputs_ori->handle_list[i];
    int expect_type = micro_tensor->type;
    int cur_type = cur_out_types[i];
    if (expect_type == cur_type) {
      micro_tensor->data = buffer[i];
      micro_tensor->owned = false;
      continue;
    }
#ifdef ENABLE_FP16
    int type_trans_mode = TypeTransMode_MAX;
    if (expect_type == OH_AI_DATATYPE_NUMBERTYPE_FLOAT16 && cur_type == OH_AI_DATATYPE_NUMBERTYPE_FLOAT32) {
      type_trans_mode = TypeTransMode_FP32_TO_FP16;
    } else if (expect_type == OH_AI_DATATYPE_NUMBERTYPE_FLOAT32 && cur_type == OH_AI_DATATYPE_NUMBERTYPE_FLOAT16) {
      type_trans_mode = TypeTransMode_FP16_TO_FP32;
    }
    if (type_trans_mode == TypeTransMode_UNSUPPORT) {
      return OH_AI_STATUS_LITE_NOT_SUPPORT;
    }
    int shape_size = micro_tensor->ndim;
    int num = 1;
    for (int i = 0; i < shape_size; ++i) {
      num *= micro_tensor->shape[i];
    }
    void *out_data = OH_AI_TensorGetMutableData(micro_tensor);
    if (type_trans_mode == TypeTransMode_FP32_TO_FP16) {
      Fp32CastToFp16((float *)(buffer[i]), (float16_t *)out_data, num);
      type_changed[i] = true;
    } else if (type_trans_mode == TypeTransMode_FP16_TO_FP32) {
      Fp16CastToFp32((float16_t *)(buffer[i]), (float *)out_data, num);
      type_changed[i] = true;
    }
#endif
  }
  return OH_AI_STATUS_SUCCESS;
}

OH_AI_Status OH_AI_ModelPredict0(OH_AI_ModelHandle model, const OH_AI_TensorHandleArray inputs, OH_AI_TensorHandleArray *outputs,
                         const OH_AI_KernelCallBack before, const OH_AI_KernelCallBack after) {

  MicroModel *micro_model = (MicroModel *)model;
  if (micro_model == NULL) {
    return OH_AI_STATUS_LITE_NULLPTR;
  }
  if (outputs == NULL) {
    return OH_AI_STATUS_LITE_NULLPTR;
  }
  if (micro_model->runtime_buffer == NULL) {
    return OH_AI_STATUS_LITE_MEMORY_FAILED;
  }
  if (inputs.handle_num != 1) {
    return OH_AI_STATUS_LITE_PARAM_INVALID;
  }
  if (outputs->handle_num != 1) {
    return OH_AI_STATUS_LITE_PARAM_INVALID;
  }
  const void *inputs_data_array[1];
  int expect_types[1] = {43, };
  bool type_changed[1] = {false, };
  for (int i = 0; i < 1; i++) {
    inputs_data_array[i] = TransformInput((MicroTensor *)inputs.handle_list[i], expect_types[i], &type_changed[i]);
  }
  SetInputs0(inputs_data_array, 1);
  Execute0(micro_model->train_mode);

  for (int i = 0; i < 1; i++) {
    if (type_changed[i]) {
      free((void *)inputs_data_array[i]);
    }
  }

  int cur_out_types[1] = {43, };
  bool out_type_changed[1] = {false, };
  OH_AI_Status ret = CopyOutputsData0(outputs, cur_out_types, out_type_changed);
  return ret;
}
