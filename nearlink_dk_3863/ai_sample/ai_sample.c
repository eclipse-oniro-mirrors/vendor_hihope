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
/*
 * ai_sample.c - Hi3863 eye model AT self-test.
 *
 * AT commands:
 *   AT+AISAMPLE    start the 5-case eye model test (async)
 *   AT+AISAMPLE?   read the last result
 *
 * The generated RISC-V eye model is in eye_model/. Test inputs are embedded in
 * eye_samples.c so the test does not depend on a filesystem.
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "c_api/context_c.h"
#include "c_api/model_c.h"
#include "c_api/tensor_c.h"
#include "c_api/types_c.h"
#include "eye_samples.h"
#include "los_task.h"
#include "middleware/utils/at.h"
#include "ohos_init.h"
#include "tcxo.h"

#define AI_STATE_IDLE 0
#define AI_STATE_RUNNING 1
#define AI_STATE_PASS 2
#define AI_STATE_FAIL 3

#define EYE_INPUT_BYTES (EYE_SAMPLE_FLOATS * sizeof(uint32_t))
#define EYE_OUTPUT_BYTES (EYE_EXPECTED_FLOATS * sizeof(uint32_t))
#define AI_SAMPLE_MAX_CASES 5
#define AI_SAMPLE_DUMP_MAX 20
#define AI_TASK_STACK 0x4000
#define AT_TASK_STACK 0x1000

#ifndef WS_SIZE
#define WS_SIZE 0
#endif

static const uint32_t *const g_eye_samples[AI_SAMPLE_MAX_CASES] = {
    g_eye_sample_0,
    g_eye_sample_1,
    g_eye_sample_2,
    g_eye_sample_3,
    g_eye_sample_4,
};

static volatile int g_state = AI_STATE_IDLE;
static volatile int g_busy = 0;
static volatile int g_pass = 0;
static volatile int g_fail = 0;
static volatile uint64_t g_last_us = 0;
static volatile uint64_t g_total_us = 0;
static volatile uint64_t g_avg_us = 0;
static volatile uint64_t g_min_us = 0;
static volatile uint64_t g_max_us = 0;
static char g_detail[160] = "idle";
static uint32_t g_case_out[AI_SAMPLE_MAX_CASES][AI_SAMPLE_DUMP_MAX];
static size_t g_case_out_total[AI_SAMPLE_MAX_CASES];
static size_t g_case_out_shown[AI_SAMPLE_MAX_CASES];
static float g_case_out_min[AI_SAMPLE_MAX_CASES];
static float g_case_out_max[AI_SAMPLE_MAX_CASES];
static uint64_t g_case_us[AI_SAMPLE_MAX_CASES];

#if WS_SIZE > 0
static uint8_t g_workspace[WS_SIZE] __attribute__((aligned(16)));
#endif

static void SetDetail(const char *text)
{
    if (text == NULL) {
        return;
    }
    (void)snprintf(g_detail, sizeof(g_detail), "%s", text);
}

static void SetDetailStatus(const char *stage, int status)
{
    (void)snprintf(g_detail, sizeof(g_detail), "%s=%d", stage, status);
}

static float BitsToFloat(uint32_t bits)
{
    union {
        uint32_t u;
        float f;
    } conv;
    conv.u = bits;
    return conv.f;
}

static void StoreCaseOutput(unsigned int index, const uint32_t *out, size_t total)
{
    if (index >= AI_SAMPLE_MAX_CASES || out == NULL) {
        return;
    }
    size_t shown = total;
    if (shown > AI_SAMPLE_DUMP_MAX) {
        shown = AI_SAMPLE_DUMP_MAX;
    }
    g_case_out_total[index] = total;
    g_case_out_shown[index] = shown;
    for (size_t i = 0; i < shown; ++i) {
        g_case_out[index][i] = out[i];
    }
    if (total == 0) {
        g_case_out_min[index] = 0.0f;
        g_case_out_max[index] = 0.0f;
        return;
    }
    g_case_out_min[index] = BitsToFloat(out[0]);
    g_case_out_max[index] = g_case_out_min[index];
    for (size_t i = 1; i < total; ++i) {
        const float value = BitsToFloat(out[i]);
        if (value < g_case_out_min[index]) {
            g_case_out_min[index] = value;
        }
        if (value > g_case_out_max[index]) {
            g_case_out_max[index] = value;
        }
    }
}

static void FormatCaseOutput(char *line, size_t len, unsigned int index, const char *prefix)
{
    if (line == NULL || len == 0 || index >= AI_SAMPLE_MAX_CASES || g_case_out_shown[index] == 0) {
        if (line != NULL && len > 0) {
            line[0] = '\0';
        }
        return;
    }
    int n = snprintf(line, len, "%scase=%u total=%u out=",
        prefix, index, (unsigned int)g_case_out_total[index]);
    if (n < 0 || (size_t)n >= len) {
        line[0] = '\0';
        return;
    }
    size_t pos = (size_t)n;
    for (size_t i = 0; i < g_case_out_shown[index]; ++i) {
        int m = snprintf(line + pos, len - pos, "%.9e%s",
            (double)BitsToFloat(g_case_out[index][i]), (i + 1 < g_case_out_shown[index]) ? "," : "");
        if (m < 0 || (size_t)m >= len - pos) {
            break;
        }
        pos += (size_t)m;
    }
    if (g_case_out_shown[index] < g_case_out_total[index] && pos + sizeof("...") <= len) {
        line[pos++] = '.';
        line[pos++] = '.';
        line[pos++] = '.';
    }
    int range = snprintf(line + pos, len - pos, " min=%.9e max=%.9e",
        (double)g_case_out_min[index], (double)g_case_out_max[index]);
    if (range > 0 && (size_t)range < len - pos) {
        pos += (size_t)range;
    }
    int time = snprintf(line + pos, len - pos, " us=%llu",
        (unsigned long long)g_case_us[index]);
    if (time > 0 && (size_t)time < len - pos) {
        pos += (size_t)time;
    }
    line[pos] = '\0';
}

static void PrintCaseOutput(unsigned int index)
{
    char line[512] = {0};
    FormatCaseOutput(line, sizeof(line), index, "+AISAMPLE: ");
    if (line[0] != '\0') {
        printf("%s\n", line);
    }
}

static void ReportCaseOutput(unsigned int index)
{
    char line[512] = {0};
    FormatCaseOutput(line, sizeof(line), index, "+AISAMPLE: ");
    if (line[0] == '\0') {
        return;
    }
    char out[540] = {0};
    (void)snprintf(out, sizeof(out), "%s\r\n", line);
    (void)uapi_at_report(out);
}

static int RunEyeCases(void)
{
    OH_AI_ContextHandle context = OH_AI_ContextCreate();
    if (context == NULL) {
        SetDetail("context=null");
        return -1;
    }

    OH_AI_ModelHandle model = OH_AI_ModelCreate();
    if (model == NULL) {
        OH_AI_ContextDestroy(&context);
        SetDetail("model=null");
        return -1;
    }

    size_t workspace = OH_AI_ModelCalcWorkspaceSize(model);
#if WS_SIZE > 0
    if (workspace > sizeof(g_workspace)) {
        OH_AI_ModelDestroy(&model);
        OH_AI_ContextDestroy(&context);
        SetDetail("workspace=too_large");
        return -1;
    }
    if (workspace > 0) {
        OH_AI_ModelSetWorkspace(model, g_workspace, workspace);
    }
#else
    if (workspace > 0) {
        OH_AI_ModelDestroy(&model);
        OH_AI_ContextDestroy(&context);
        SetDetail("workspace=required");
        return -1;
    }
#endif

    OH_AI_Status status = OH_AI_ModelBuild(model, NULL, 0, OH_AI_MODELTYPE_MINDIR, context);
    if (status != OH_AI_STATUS_SUCCESS) {
        OH_AI_ModelDestroy(&model);
        OH_AI_ContextDestroy(&context);
        SetDetailStatus("build", (int)status);
        return -1;
    }

    OH_AI_TensorHandleArray inputs = OH_AI_ModelGetInputs(model);
    OH_AI_TensorHandleArray outputs = OH_AI_ModelGetOutputs(model);
    if (inputs.handle_num != 1 || inputs.handle_list == NULL ||
        outputs.handle_num != 1 || outputs.handle_list == NULL) {
        OH_AI_ModelDestroy(&model);
        OH_AI_ContextDestroy(&context);
        SetDetail("tensor=count");
        return -1;
    }

    const size_t inputBytes = OH_AI_TensorGetDataSize(inputs.handle_list[0]);
    const size_t outputBytes = OH_AI_TensorGetDataSize(outputs.handle_list[0]);
    if (inputBytes < EYE_INPUT_BYTES || outputBytes < EYE_OUTPUT_BYTES) {
        OH_AI_ModelDestroy(&model);
        OH_AI_ContextDestroy(&context);
        SetDetail("tensor=size");
        return -1;
    }

    int pass = 0;
    int fail = 0;
    uint32_t last0 = 0;
    uint32_t last1 = 0;
    uint64_t lastUs = 0;
    uint64_t totalUs = 0;
    uint64_t minUs = 0;
    uint64_t maxUs = 0;
    unsigned int timed = 0;
    const unsigned int count = g_eye_sample_count;
    for (unsigned int i = 0; i < count; ++i) {
        if (i >= sizeof(g_eye_samples) / sizeof(g_eye_samples[0])) {
            break;
        }
        OH_AI_TensorSetData(inputs.handle_list[0], (void *)g_eye_samples[i]);
        const uint64_t begin = uapi_tcxo_get_us();
        status = OH_AI_ModelPredict(model, inputs, &outputs, NULL, NULL);
        const uint64_t end = uapi_tcxo_get_us();
        if (status != OH_AI_STATUS_SUCCESS) {
            ++fail;
            SetDetailStatus("predict", (int)status);
            continue;
        }
        const void *out = OH_AI_TensorGetData(outputs.handle_list[0]);
        if (out == NULL) {
            ++fail;
            SetDetail("output=null");
            continue;
        }
        last0 = ((const uint32_t *)out)[0];
        last1 = ((const uint32_t *)out)[1];
        lastUs = (end >= begin) ? (end - begin) : 0;
        g_case_us[i] = lastUs;
        totalUs += lastUs;
        if (timed == 0 || lastUs < minUs) {
            minUs = lastUs;
        }
        if (lastUs > maxUs) {
            maxUs = lastUs;
        }
        ++timed;
        StoreCaseOutput(i, (const uint32_t *)out, outputBytes / sizeof(uint32_t));
        PrintCaseOutput(i);
        if (last0 == g_eye_expected[i][0] && last1 == g_eye_expected[i][1]) {
            ++pass;
        } else {
            ++fail;
        }
    }

    OH_AI_ModelDestroy(&model);
    OH_AI_ContextDestroy(&context);

    g_pass = pass;
    g_fail = fail;
    g_last_us = lastUs;
    g_total_us = totalUs;
    g_avg_us = (timed > 0) ? (totalUs / timed) : 0;
    g_min_us = (timed > 0) ? minUs : 0;
    g_max_us = maxUs;
    (void)snprintf(g_detail, sizeof(g_detail), "last=%.9e,%.9e",
        (double)BitsToFloat(last0), (double)BitsToFloat(last1));
    return (pass == (int)count && fail == 0) ? 0 : -1;
}

static VOID *AiSampleTask(VOID *arg)
{
    (void)arg;
    g_state = AI_STATE_RUNNING;
    g_pass = 0;
    g_fail = 0;
    g_last_us = 0;
    g_total_us = 0;
    g_avg_us = 0;
    g_min_us = 0;
    g_max_us = 0;
    SetDetail("running");
    for (unsigned int i = 0; i < AI_SAMPLE_MAX_CASES; ++i) {
        g_case_out_total[i] = 0;
        g_case_out_shown[i] = 0;
        g_case_out_min[i] = 0.0f;
        g_case_out_max[i] = 0.0f;
        g_case_us[i] = 0;
    }

    const int rc = RunEyeCases();
    g_state = (rc == 0) ? AI_STATE_PASS : AI_STATE_FAIL;
    g_busy = 0;
    char summary[384] = {0};
    (void)snprintf(summary, sizeof(summary),
        "+AISAMPLE: state=%s pass=%d fail=%d last_us=%llu total_us=%llu avg_us=%llu "
        "min_us=%llu max_us=%llu detail=%s",
        (g_state == AI_STATE_PASS) ? "PASS" : "FAIL", g_pass, g_fail,
        (unsigned long long)g_last_us, (unsigned long long)g_total_us,
        (unsigned long long)g_avg_us, (unsigned long long)g_min_us,
        (unsigned long long)g_max_us, g_detail);
    printf("%s\n", summary);
    return NULL;
}

static int AiSampleStart(void)
{
    if (g_busy != 0) {
        return -1;
    }
    g_busy = 1;
    TSK_INIT_PARAM_S param = {0};
    UINT32 taskId = 0;
    param.pfnTaskEntry = (TSK_ENTRY_FUNC)AiSampleTask;
    param.usTaskPrio = 25;
    param.uwStackSize = AI_TASK_STACK;
    param.pcName = (CHAR *)"ai_sample";
    const errcode_t ret = LOS_TaskCreate(&taskId, &param);
    if (ret != LOS_OK) {
        g_busy = 0;
        SetDetailStatus("task", (int)ret);
        return -2;
    }
    return 0;
}

static void AiSampleStatus(char *buf, unsigned int len)
{
    const char *state = "IDLE";
    if (g_state == AI_STATE_RUNNING) {
        state = "RUNNING";
    } else if (g_state == AI_STATE_PASS) {
        state = "PASS";
    } else if (g_state == AI_STATE_FAIL) {
        state = "FAIL";
    }
    (void)snprintf(buf, len,
        "+AISAMPLE: state=%s pass=%d fail=%d last_us=%llu total_us=%llu avg_us=%llu "
        "min_us=%llu max_us=%llu detail=%s\r\n",
        state, g_pass, g_fail, (unsigned long long)g_last_us,
        (unsigned long long)g_total_us, (unsigned long long)g_avg_us,
        (unsigned long long)g_min_us, (unsigned long long)g_max_us, g_detail);
}

static at_ret_t AtAiSampleExec(void)
{
    const int rc = AiSampleStart();
    if (rc == 0) {
        (void)uapi_at_report("OK, ai sample started (AT+AISAMPLE? for result)\r\n");
    } else if (rc == -1) {
        (void)uapi_at_report("OK, ai sample busy\r\n");
    } else {
        (void)uapi_at_report("ERROR, ai sample task failed\r\n");
    }
    return AT_RET_OK;
}

static at_ret_t AtAiSampleRead(void)
{
    char buf[384] = {0};
    AiSampleStatus(buf, sizeof(buf));
    (void)uapi_at_report(buf);
    for (unsigned int i = 0; i < AI_SAMPLE_MAX_CASES; ++i) {
        ReportCaseOutput(i);
    }
    return AT_RET_OK;
}

static const at_cmd_entry_t g_at_ai_sample_table[] = {
    {
        "AISAMPLE",
        0x4149u,
        0,
        NULL,
        (at_cmd_func_t)AtAiSampleExec,
        NULL,
        (at_read_func_t)AtAiSampleRead,
        NULL,
    },
};

static VOID *AtRegisterTask(VOID *arg)
{
    (void)arg;
    LOS_TaskDelay(200); /* wait for the SDK AT framework */
    const errcode_t ret = uapi_at_cmd_table_register(g_at_ai_sample_table, 1, 0);
    if (ret == 0) {
        printf("[AI-SAMPLE] register AT+AISAMPLE: OK\n");
    } else {
        printf("[AI-SAMPLE] register AT+AISAMPLE: FAIL ret=%d\n", (int)ret);
    }
    return NULL;
}

static void AiSampleEntry(void)
{
    TSK_INIT_PARAM_S param = {0};
    UINT32 taskId = 0;
    param.pfnTaskEntry = (TSK_ENTRY_FUNC)AtRegisterTask;
    param.usTaskPrio = 26;
    param.uwStackSize = AT_TASK_STACK;
    param.pcName = (CHAR *)"ai_sample_at";
    (void)LOS_TaskCreate(&taskId, &param);
}

SYS_RUN(AiSampleEntry);
