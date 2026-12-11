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
#include "context.h"
#include <stdlib.h>
#include <string.h>

OH_AI_ContextHandle OH_AI_ContextCreate() {
  MicroContext *micro_context = (MicroContext *)malloc(sizeof(MicroContext));
  if (micro_context == NULL) {
    return NULL;
  }
  micro_context->enable_parallel_ = false;
  micro_context->thread_num_ = 1;
  micro_context->affinity_core_list_ = NULL;
  micro_context->core_num = 0;
  micro_context->affinity_mode = 0;
  return micro_context;
}

void OH_AI_ContextDestroy(OH_AI_ContextHandle *context) {
  if (context == NULL) {
    return;
  }
  MicroContext *micro_context = (MicroContext *)(*context);
  if (micro_context) {
    free(micro_context);
    micro_context = NULL;
  }
  *context = NULL;
}

void OH_AI_ContextSetThreadNum(OH_AI_ContextHandle context, int32_t thread_num) {
}

int32_t OH_AI_ContextGetThreadNum(const OH_AI_ContextHandle context) {
  return 1;
}

void OH_AI_ContextSetThreadAffinityMode(OH_AI_ContextHandle context, int mode) {
}

int OH_AI_ContextGetThreadAffinityMode(const OH_AI_ContextHandle context) {
  return 0;
}
