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
#include "src/model0/weight0.h"
#include "src/model0/net0.h"

const unsigned char *m0_input0 = 0;
int SetInputs0(const void **inputs, int num) {
  if (inputs == NULL) {
    return RET_ERROR;
  }
  if (num !=1) {
    return RET_ERROR;
  }
	m0_input0 = (unsigned char *)inputs[0];
  return RET_OK;
}
int GetBufferSize0() {
  return 104584;
}
int SetBuffer0( void *buffer) {
  m0_buffer = (unsigned char *)buffer;
  return RET_OK;
}
void FreeResource0() {
  m0_buffer= NULL;
  m0_input0 = NULL;
  void **allocated[] = {
    (void**)&m0_weight14,
    (void**)&m0_weight15,

  };
  for (int i = 0; i < 2; ++i) {
    *(allocated[i]) = NULL;
  }
  if (m0_weight != NULL) {
    free(m0_weight);
    m0_weight = NULL;
  }
}
void Execute0(bool train_mode) {
  {
    memset((void *)(m0_buffer + 45000), 0, 9216);
    memset((void *)(m0_buffer + 54216), 0, 49152);
    memset((void *)(m0_buffer + 103368), 0, 1024);
    memset((void *)(m0_buffer + 104392), 0, 144);
    float *tmp_buffer_address_list[4] = {(float *)(m0_buffer + 45000), (float *)(m0_buffer + 54216), (float *)(m0_buffer + 103368), (float *)(m0_buffer + 104392)};
    int thread_num = MSMIN(m0_thread_num, 30);
    ConvParameter conv_parameter = {{ "", 35, m0_thread_num, 0}, {0}, 3, 3, 1, 1, 1, 1, 0, 0, 0, 0, 1, 0, 1, 32, 32, 3, 1, 30, 30, 10, thread_num, 8, 6, (PadType)(2), (ActType)(0), 0, 0, 0};
    const TransFuncList trans_func = {InputTransform8x8Unit, NULL, NULL, OutputTransform8x6Unit};
    ConvWinogardFp32((float *)(m0_input0), m0_weight8, m0_weight9, (float *)(m0_buffer + 0), tmp_buffer_address_list, 0, &conv_parameter, trans_func);
  }
  {
    PoolingParameter pooling_parameter = {{ "", 92, m0_thread_num, 0}, (PoolMode)(1), (RoundType)(2), (PadType)(2), (ActType)(1), 0, false, 2, 2, 2, 2, 0, 0, 0, 0};
    PoolingComputeParam pooling_args = {30, 30, 1, 10, 15, 15, 1, 10, 2, 2, 0, 3.40282e+38};
    MaxPooling((float *)(m0_buffer + 0), (float *)(m0_buffer + 36000), &pooling_parameter, &pooling_args, 0, 1);
  }
  {
    memset((void *)(m0_buffer + 45000), 0, 7680);
    memset((void *)(m0_buffer + 52680), 0, 18432);
    memset((void *)(m0_buffer + 71112), 0, 256);
    memset((void *)(m0_buffer + 71368), 0, 480);
    float *tmp_buffer_address_list[4] = {(float *)(m0_buffer + 45000), (float *)(m0_buffer + 52680), (float *)(m0_buffer + 71112), (float *)(m0_buffer + 71368)};
    int thread_num = MSMIN(m0_thread_num, 13);
    ConvParameter conv_parameter = {{ "", 35, m0_thread_num, 0}, {0}, 3, 3, 1, 1, 1, 1, 0, 0, 0, 0, 1, 0, 1, 15, 15, 10, 1, 13, 13, 20, thread_num, 4, 2, (PadType)(2), (ActType)(0), 0, 0, 0};
    const TransFuncList trans_func = {InputTransform4x4Unit, NULL, NULL, OutputTransform4x2Unit};
    ConvWinogardFp32((float *)(m0_buffer + 36000), m0_weight10, m0_weight11, (float *)(m0_buffer + 0), tmp_buffer_address_list, 0, &conv_parameter, trans_func);
  }
  {
    PoolingParameter pooling_parameter = {{ "", 92, m0_thread_num, 0}, (PoolMode)(1), (RoundType)(2), (PadType)(2), (ActType)(1), 0, false, 2, 2, 2, 2, 0, 0, 0, 0};
    PoolingComputeParam pooling_args = {13, 13, 1, 20, 6, 6, 1, 20, 2, 2, 0, 3.40282e+38};
    MaxPooling((float *)(m0_buffer + 0), (float *)(m0_buffer + 13520), &pooling_parameter, &pooling_args, 0, 1);
  }
  {
    memset((void *)(m0_buffer + 45000), 0, 15360);
    memset((void *)(m0_buffer + 60360), 0, 43008);
    memset((void *)(m0_buffer + 103368), 0, 256);
    memset((void *)(m0_buffer + 103624), 0, 960);
    float *tmp_buffer_address_list[4] = {(float *)(m0_buffer + 45000), (float *)(m0_buffer + 60360), (float *)(m0_buffer + 103368), (float *)(m0_buffer + 103624)};
    int thread_num = MSMIN(m0_thread_num, 4);
    ConvParameter conv_parameter = {{ "", 35, m0_thread_num, 0}, {0}, 3, 3, 1, 1, 1, 1, 0, 0, 0, 0, 1, 0, 1, 6, 6, 20, 1, 4, 4, 50, thread_num, 4, 2, (PadType)(2), (ActType)(0), 0, 0, 0};
    const TransFuncList trans_func = {InputTransform4x4Unit, NULL, NULL, OutputTransform4x2Unit};
    ConvWinogardFp32((float *)(m0_buffer + 13520), m0_weight12, m0_weight13, (float *)(m0_buffer + 0), tmp_buffer_address_list, 0, &conv_parameter, trans_func);
  }
  {
    memset((float *)(m0_buffer + 45000), 0, 2400);
    memset((float *)(m0_buffer + 47400), 0, 2400);
    int thread_num = MSMIN(m0_thread_num, 4);
    ConvParameter conv_parameter = {{ "", 35, m0_thread_num, 0}, {0}, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 0, 1, 4, 4, 50, 1, 4, 4, 2, thread_num, 0, 0, (PadType)(2), (ActType)(0), 0, 0, 0};
    ConvFp32((float *)(m0_buffer + 0), (float *)(m0_buffer + 45000), m0_weight14, m0_weight15, (float *)(m0_buffer + 47400), (float *)(m0_buffer + 3200), 0, &conv_parameter);
  }
  {
    PoolingParameter pooling_parameter = {{ "", 92, m0_thread_num, 0}, (PoolMode)(1), (RoundType)(2), (PadType)(2), (ActType)(0), 0, false, 4, 4, 4, 4, 0, 0, 0, 0};
    PoolingComputeParam pooling_args = {4, 4, 1, 2, 1, 1, 1, 2, 4, 4, -3.40282e+38, 3.40282e+38};
    MaxPooling((float *)(m0_buffer + 3200), (float *)(m0_buffer + 0), &pooling_parameter, &pooling_args, 0, 1);
  }
  {
    SoftmaxParameter softmax_parameter = {{ "", 138, m0_thread_num, 0}, 3};
int32_t input_shape[] = {1,1,1,2,0};
    memset((float *)(m0_buffer + 45000), 0, 4);
    Softmax((float *)(m0_buffer + 0), (float *)(m0_buffer + 8), (float *)(m0_buffer + 45000), softmax_parameter.axis_, 4, input_shape);
  }
}
