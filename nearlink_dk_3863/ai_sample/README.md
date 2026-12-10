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
  [AI-SAMPLE] state=PASS pass=5 fail=0 last_us=... detail=last=206e98f6,3f800000

AT+AISAMPLE?
  -> +AISAMPLE: state=PASS pass=5 fail=0 last_us=... detail=last=206e98f6,3f800000
```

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

`ai_sample` 是 `static_library`，本身不会自动进固件。这里通过产品级 `product` 聚合库接入，**不改 SDK 公共 `COMPONENT_LIST` / `config.py`**。

```text
vendor/hihope/nearlink_dk_3863/wraps/BUILD.gn
  static_library("product") {
    complete_static_lib = true
    deps = [ "../ai_sample:ai_sample" ]
  }

vendor/hihope/nearlink_dk_3863/config_patch.py
  target["ws63-liteos-app"]["ram_component"] += ["product"]

vendor/hihope/nearlink_dk_3863/config.json
  product_nearlink_dk_3863 component features:
    enable_product_config_patch=true

vendor/hihope/nearlink_dk_3863/BUILD.gn
  group("nearlink_dk_3863") deps:
    wraps:product
    :copy_config_to_sdk
```

链接链路：

```text
libai_sample.a
  -> libproduct.a（complete_static_lib 把 ai_sample 的 .o 收进来）
  -> hm_build.sh 自动拷到 interim_binary/ws63/libs/ohos/ws63-liteos-app/libproduct.a
  -> config_patch.py 把 product 加进 ws63-liteos-app 的 ram_component
  -> ohos.cmake 的 COMPONENT_LIST 本来就有 product，WHOLE_LINK
  -> libproduct.a 里的 SYS_RUN(AiSampleEntry) 生效，AT 注册
```

实测：

- 产品构建 PASS：`ws63-liteos-app_all.fwpkg` 1,671,468 B；
- 固件字符串包含 `AISAMPLE` / `register AT+AISAMPLE`；
- 板端 `AT+AISAMPLE` 5/5 PASS，重复 10/10 PASS。

所以：

- **不需要 `applications_sample_wifi_iot` 仓**，之前的 app PR
  [applications_sample_wifi_iot#312](https://gitcode.com/openharmony/applications_sample_wifi_iot/merge_requests/312) 已关闭。
- **不需要手动打 SDK patch**；`SDK_WIRING.patch` 已删除。
- `product` 本来就在 `COMPONENT_LIST`，本方案只通过产品级 `config_patch.py` 把它加入本产品的 `ram_component`，不影响其它产品。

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
sha256 d5e5ff3f…
```

板端已执行：COM13 / CH340K，`AT+AISAMPLE` 5/5 PASS，重复 10/10 PASS，输出 `last=3037f25e,3f800000`；证据见 `logs/ai_sample_burn_product/` 与 board_results_inbox `/3863/20261210_ai_sample_eye_product_praypal/`。

OpenHarmony-6.1-LTS 复验：`ws63-liteos-app_all.fwpkg` 1,661,932 B，SHA256 `3960b74f…`；
`AT+AISAMPLE` 5/5 PASS，重复 10/10 PASS，`last_us` 52,465–53,065。

## 静态检查

- 生成码头文件统一为仓库 OAT 允许的 `Copyright (C) 2026 HiHope Open Source Organization .` + Apache-2.0。
- `eye_samples.c` 的 15370 个样本常量改为十进制 `u`，转换前后值列表 SHA256 一致，避免 WordsTool.66 的十六进制子串误报。
- 删除仅用于回查的 `samples/*.bin`；头文件补齐 4 空格缩进、参数换行、行尾空格和 `extern` 数组长度。

