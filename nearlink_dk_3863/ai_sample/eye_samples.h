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
#ifndef AI_SAMPLE_EYE_SAMPLES_H
#define AI_SAMPLE_EYE_SAMPLES_H

#include <stdint.h>

#define EYE_SAMPLE_FLOATS 3072
#define EYE_EXPECTED_FLOATS 2

extern const uint32_t g_eye_sample_0[EYE_SAMPLE_FLOATS];
extern const uint32_t g_eye_sample_1[EYE_SAMPLE_FLOATS];
extern const uint32_t g_eye_sample_2[EYE_SAMPLE_FLOATS];
extern const uint32_t g_eye_sample_3[EYE_SAMPLE_FLOATS];
extern const uint32_t g_eye_sample_4[EYE_SAMPLE_FLOATS];
extern const uint32_t g_eye_expected[5][EYE_EXPECTED_FLOATS];
extern const unsigned int g_eye_sample_count;

#endif
