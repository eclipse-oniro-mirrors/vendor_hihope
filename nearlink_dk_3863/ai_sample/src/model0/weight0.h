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
#include "nnacl_c/common_func.h"
#include "nnacl_c/conv_parameter.h"
#include "nnacl_c/fp32/conv_common_fp32.h"
#include "nnacl_c/fp32/conv_winograd_fp32.h"
#include "nnacl_c/fp32/log_softmax_fp32.h"
#include "nnacl_c/fp32/matmul_fp32.h"
#include "nnacl_c/fp32/pooling_fp32.h"
#include "nnacl_c/fp32/softmax_fp32.h"
#include "nnacl_c/kernel/pooling.h"
#include "nnacl_c/op_base.h"
#include "wrapper/fp32/pooling_fp32_wrapper.h"
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
extern unsigned char *m0_buffer;
extern uint8_t *m0_weight;
extern int *m0_shape;
extern int *m0_offset;
enum STATUS {
    RET_OK = 0,
    RET_ERROR = 1,
};

extern int m0_thread_num;
extern const float m0_weight10[3840];
extern const float m0_weight11[20];
extern const float m0_weight12[17920];
extern const float m0_weight13[52];
extern float *m0_weight14;
extern float *m0_weight15;
extern const float m0_weight8[3072];
extern const float m0_weight9[12];
extern const float m0_weight6[100];
extern const float m0_weight7[2];
/// \brief Init model weight from buffer.

/// \param[in] weight_buffer The address of the weight binary file.
/// \param[in] weight_size The size of the weight file in bytes.
int Init0(void *weight_buffer, int weight_size);

