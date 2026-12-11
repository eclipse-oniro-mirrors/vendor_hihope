# nearlink_dk_3863 ai_sample

Hi3863（WS63）eye 模型 AT 自测样例。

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

## 测试

```text
AT+AISAMPLE
AT+AISAMPLE?
```

期望 5/5 PASS，case00 `last=206e98f6,3f800000`。
