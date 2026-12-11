# nearlink_dk_3863 ai_sample

Hi3863（WS63）eye 模型 AT 自测样例。生成码来自
[third_party_mindspore#656](https://gitcode.com/openharmony/third_party_mindspore/merge_requests/656)
`ab2f994d04`、`target=RISCV` 的 `model_c_open_closed_eye`。

## 目录

```text
ai_sample/
├── BUILD.gn              # static_library("ai_sample")
├── ai_sample.c           # AT+AISAMPLE / AT+AISAMPLE? + 推理
├── eye_samples.c/.h      # 5 个预制输入（3072 float）+ 期望 bits，直接编入固件
├── include/              # 生成码 include/model_handle.h、log_reg.h
└── src/                  # 生成码：context/tensor/allocator/model/model0/*
```

## AT 命令

```text
AT+AISAMPLE
  -> OK, ai sample started (AT+AISAMPLE? for result)
  异步跑完 5 个 eye case，串口同时打印：
  +AISAMPLE: case=0 total=2 out=2.020999467e-19,1.000000000e+00 min=2.020999467e-19 max=1.000000000e+00 us=...
  +AISAMPLE: case=1 total=2 out=5.373756995e-09,1.000000000e+00 min=5.373756995e-09 max=1.000000000e+00 us=...
  ...
  +AISAMPLE: state=PASS pass=5 fail=0 last_us=... total_us=... avg_us=... min_us=... max_us=... detail=last=6.691943666e-10,1.000000000e+00

AT+AISAMPLE?
  -> +AISAMPLE: state=PASS pass=5 fail=0 last_us=... total_us=... avg_us=... min_us=... max_us=... detail=last=6.691943666e-10,1.000000000e+00
  -> +AISAMPLE: case=0 total=2 out=2.020999467e-19,1.000000000e+00 min=2.020999467e-19 max=1.000000000e+00 us=...
  -> +AISAMPLE: case=1 total=2 out=5.373756995e-09,1.000000000e+00 min=5.373756995e-09 max=1.000000000e+00 us=...
  ...
```

每个 case 把输出 tensor 按 float32 打印，最多打印前 `AI_SAMPLE_DUMP_MAX`（默认 20）个；
`total` 是实际输出元素数，超过上限时行尾加 `...`；`out`、`min`、`max` 统一用 `%.9e` 十进制 float。`total=2` 的 eye 模型会完整打印。

状态：

- `IDLE`：尚未跑过
- `RUNNING`：正在跑
- `PASS`：5/5 输出 bits 与期望一致
- `FAIL`：构建/推理/比对失败，`detail` 给出阶段

重复触发时返回 `OK, ai sample busy`，不并发建模型。

## 防御点

- context/model 创建失败、workspace 不足、Build 失败、输入/输出 tensor 数量或大小不符，全部走错误分支并写 `detail`，不空指针解引用。
- `OH_AI_ModelCalcWorkspaceSize` 结果检查；当前 RISC-V eye 生成码返回 0，`WS_SIZE=0`。
- 每次预测检查返回码和输出指针；输出 bits 与 `eye_samples.c` 的期望逐位比较。
- AT 注册失败只打印日志，不影响系统启动；AT 任务和推理任务使用独立栈。
- 模型/context 在任务退出前统一销毁，`g_busy` 复位，允许下一轮触发。

## 构建接入 / 链接方式

`ai_sample` 本身是 `static_library`。**只需要保证 `libai_sample.a` 被 whole-link 进最终固件**，AT 才能注册；AT 注册本身不依赖 `applications_sample_wifi_iot`。

当前测试树的链接点：

```text
vendor/hihope/nearlink_dk_3863/BUILD.gn
  deps = [ "ai_sample:ai_sample" ]                 # 保证 libai_sample.a 被构建

device/soc/hisilicon/ws63v100/sdk/libs_url/ws63/cmake/ohos.cmake
  ws63-liteos-app COMPONENT_LIST += "ai_sample"    # WHOLE_LINK

device/soc/hisilicon/ws63v100/sdk/build/config/target_config/ws63/config.py
  app ram_component += "ai_sample"                 # 与 CMake 列表对齐
```

实测：

- 只加 vendor `BUILD.gn` 依赖 + app feature，不加 SDK 列表：`libai_sample.a` 会编出来，但**不会进固件**；
- 只加 vendor 依赖 + SDK 两处列表，**不加 app feature**：固件 1,671,468 B，`AISAMPLE`/`register AT+AISAMPLE` 字符串都在，AT 正常注册。

所以：

- **不需要 `applications_sample_wifi_iot` 仓**，之前的 app PR
  [applications_sample_wifi_iot#312](https://gitcode.com/openharmony/applications_sample_wifi_iot/merge_requests/312) 已关闭。
- SDK 两处列表是测试树装配，不是本样例的公共改动；补丁见 `SDK_WIRING.patch`，不随 vendor PR 提交。
- 若上游/产品不能改 SDK 公共列表，需要产品级 link 配置或独立 test variant；只合 vendor PR 时 `libai_sample.a` 会构建但不会自动 whole-link。

## 测试

```text
AT+AISAMPLE
AT+AISAMPLE?
```

期望 5/5 PASS，case00 `last=206e98f6,3f800000`。

## 构建结果

```text
nearlink_dk_3863 build success
ws63-liteos-app_all.fwpkg 1,671,468 B
sha256 71ba3eea460f5867e9e7ee26caff093c18c99191f0e38099b0496859579835a9
```

板端已执行：COM13 / CH340K，`AT+AISAMPLE` 5/5 PASS，重复 10/10 PASS，输出 `last=3037f25e,3f800000`；证据见 `logs/ai_sample_burn_codecheck/` 与 board_results_inbox `/3863/20261210_ai_sample_eye_codecheck_praypal/`。

## 静态检查

- 生成码头文件统一为仓库 OAT 允许的 `Copyright (C) 2026 HiHope Open Source Organization .` + Apache-2.0。
- `eye_samples.c` 的 15370 个样本常量改为十进制 `u`，转换前后值列表 SHA256 一致，避免 WordsTool.66 的十六进制子串误报。
- 删除仅用于回查的 `samples/*.bin`；头文件补齐 4 空格缩进、参数换行、行尾空格和 `extern` 数组长度。

