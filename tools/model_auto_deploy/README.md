# Model Auto Deploy

## 版本记录
| 版本号 | 更新日期 | 更新人 | 更新说明 |
| --- | --- | --- | --- |
| v1.0.0 | 2025-08-13 | jindg | 支持bunkws、vad、snore 模型部署|

## 概述

一组用于一键生成三类模型包的脚本，均内置模板、仅需提供配置文件：
- KWS 关键词唤醒：`gen_model_package.py`
- VAD 语音活动检测：`gen_vad_package.py`
- Snore 打鼾检测：`gen_snore_package.py`


### 运行环境
- Python 3（标准库，免安装第三方依赖）
- 建议在仓库根的 `tools/model_auto_deploy/` 目录执行命令，便于使用示例中的相对路径

---

## KWS：生成关键词唤醒模型包

脚本：`gen_kws_package.py`

1. 运行示例：
```bash
python3 gen_kws_package.py --config kws_config.example.json
```

2. 拷贝：
* 将脚本输出的模型包目录拷贝到dsp/vpa/下对应的models(dsp/vpa/olab_op/src/vui/kws/models)中去

3. 输出结构：
```
<model_output>/<model_name>/
  ├─ kws_list.h                 # 始终覆盖生成（可由 keywords 配置生成无宏版本）
  ├─ kws_version.list           # 若不存在则创建
  ├─ kws.name                   # 若不存在则创建
  └─ <version>/
       ├─ Kconfig               # 覆盖生成
       ├─ Makefile              # 覆盖生成
       ├─ kws_version.name      # 覆盖生成
       └─ ...                   # 从 model_input 全量复制的源与权重
```

配置文件字段（`kws_config.example.json`）：
- 必填
  - `model_name`: 模型名（目录名与符号前缀）
  - `version`: 版本目录名（例如 `v0.2.1_new`）
  - `model_input`: 旧版本源码目录（整个目录会被复制）
  - `model_output`: 输出根目录
  - `kconfig`: 对象，包含以下整型键（`KWS_SNPU_BUFFER_SIZE` 将自动计算，无需配置）
    - `KWS_MODEL_FEATURES_DIM_PER_FRAME`
    - `KWS_MODEL_INPUT_STRIDE_LENGTH`
    - `KWS_MODEL_INPUT_WIN_LENGTH`
    - `KWS_MODEL_OUTPUT_LENGTH`
- 可选
  - `keywords`: 列表 → 生成无宏版 `g_kws_param_list`
    - 注：`keywords` 的成员个数必须等于 `kconfig.KWS_MODEL_OUTPUT_LENGTH`
    - 每项：`{ "name": string, "threshold": int, "model_idx"?: int, "value"?: int }`
    - 未提供时使用内置默认 `kws_list.h` 模板

符号命名：`VPA_KWS_{MODEL_NAME_UPPER}_{VERSION(点→DOT)}_{YYYY_MMDD}`；`KWS_SNPU_BUFFER_SIZE = OlabNNGetModelOutDim() * sizeof(short)`，脚本从 `model_input/olab_nn.c` 自动解析。

---

## VAD：生成语音活动检测模型包

脚本：`gen_vad_package.py`

1. 运行示例：
```bash
python3 gen_vad_package.py --config vad_config.example.json
```
2. 拷贝：
* 将脚本输出的模型包目录拷贝到dsp/vpa/下对应的nnvad_model(olab_sed/src/vui/nnvad/nnvad_model)中去

3. 输出结构：
```
<model_output>/<model_name>/
  ├─ nnvad_model.name           # 若不存在则创建
  ├─ nnvad_model.list           # 若不存在则创建
  └─ <version>/
       ├─ Kconfig               # 覆盖生成
       ├─ Makefile              # 覆盖生成
       ├─ nnvad_version.name    # 覆盖生成
       └─ ...                   # 从 model_input 全量复制的源与权重

  # 无额外标记文件
```

配置文件字段（`vad_config.example.json`）：
- 必填
  - `model_name`
  - `version`
  - `model_input`: 如 `nnvad/v2.0.2`（目录整体复制）
  - `model_output`
  - `kconfig`：整型键（`NNVAD_SNPU_BUFFER_SIZE` 自动计算，无需配置）
    - `NNVAD_MODEL_FEATURES_DIM_PER_FRAME`
    - `NNVAD_MODEL_INPUT_STRIDE_LENGTH`
    - `NNVAD_MODEL_INPUT_WIN_LENGTH`
    - `NNVAD_MODEL_OUTPUT_LENGTH`
    - `NNVAD_THRESHOLD`

符号命名：`VPA_SED_NNVAD_MODEL_{MODEL_NAME_UPPER}_{VERSION(点→_)}_{YYYYMMDD}`

---

## Snore：生成打鼾检测模型包

脚本：`gen_snore_package.py`

1. 运行示例：
```bash
python3 gen_snore_package.py --config snore_config.example.json
```

2. 拷贝：
* 将脚本输出的模型包目录拷贝到dsp/vpa/下对应的nnsnore_model(olab_sed/src/vui/nnsnore/nnsnore_model)中去


3. 输出结构：
```
<model_output>/<model_name>/
  ├─ nnsnore_model.name         # 若不存在则创建
  ├─ nnsnore_model.list         # 若不存在则创建
  └─ <version>/
       ├─ Kconfig               # 覆盖生成
       ├─ Makefile              # 覆盖生成
       ├─ nnsnore_version.name  # 覆盖生成
       └─ ...                   # 从 model_input 全量复制的源与权重

  # 无额外标记文件
```

配置文件字段（`snore_config.example.json`）：
- 必填
  - `model_name`
  - `version`
  - `model_input`: 如 `nnsnore/v1.0.0`（目录整体复制）
  - `model_output`
  - `kconfig`：整型键（`NNSNORE_SNPU_BUFFER_SIZE` 自动计算，无需配置）
    - `NNSNORE_MODEL_FEATURES_DIM_PER_FRAME`
    - `NNSNORE_MODEL_INPUT_STRIDE_LENGTH`
    - `NNSNORE_MODEL_INPUT_WIN_LENGTH`
    - `NNSNORE_MODEL_OUTPUT_LENGTH`
    - `NNSNORE_THRESHOLD`

符号命名：`VPA_SED_NNSNORE_MODEL_{MODEL_NAME_UPPER}_{VERSION(点→_)}_{YYYYMMDD}`

---

## 覆盖策略与注意事项
- KWS：`kws_list.h` 始终覆盖生成；`kws_version.list`、`kws.name` 仅在缺失时创建
- VAD/Snore：版本目录内文件（Kconfig/Makefile/版本名）覆盖生成；顶层 `.name`/`.list` 缺失才创建
- 所有脚本的日期均自动生成（当天），无需在配置中提供
- `model_input` 会被整目录复制到 `<model_output>/<model_name>/<version>/` 下

