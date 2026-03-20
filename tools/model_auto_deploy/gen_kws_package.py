#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
Generate a new KWS model package based on an existing source version directory.

This script will:
- Copy all source files from a model_input directory (e.g. ./v0.2.1) into a new target version directory (model_output/model_name/version)
- Generate Kconfig, kws_version.name, kws.list, Makefile in the version directory using embedded templates (no external dependency)
- Ensure top-level kws_version.list, kws.name exist in model_output/model_name（若不存在则创建）；kws_list.h 总是覆盖生成
- Fill specific Kconfig values from a config file；KWS_SNPU_BUFFER_SIZE 将自动计算

Usage:
  python3 gen_kws_package.py --config "./kws_config.json"

Config file (JSON) example:
{
  "model_name": "tuya_new",
  "version": "v0.2.1_new",
  "model_input": "./v0.2.1",
  "model_output": "./",
  "kconfig": {
    "KWS_MODEL_OUTPUT_LENGTH": 6,
    "KWS_MODEL_INPUT_WIN_LENGTH": 13,
    "KWS_MODEL_INPUT_STRIDE_LENGTH": 4,
    "KWS_MODEL_FEATURES_DIM_PER_FRAME": 40
  },
  "keywords": [
    { "name": "hey tuya", "threshold": 755, "value": 100 },
    { "name": "hey too yah", "threshold": 356, "value": 100 }
  ]
}

Notes:
- KWS_SNPU_BUFFER_SIZE = OlabNNGetModelOutDim() × sizeof(short)，脚本会从 model_input/olab_nn.c 自动解析该函数返回的常量表达式
- The generated symbol name (used in depends on / Makefile ifeq / kws_version.name) follows:
  VPA_KWS_{MODEL_NAME_UPPER}_{VERSION_WITH_DOTS_REPLACED_BY_DOT}_{DATE}
  where VERSION_WITH_DOTS_REPLACED_BY_DOT means '.' -> 'DOT' and preserved other characters uppercased (e.g. v0.2.1_new -> V0DOT2DOT1_NEW)
"""

import argparse
import datetime as _dt
import json
import re
import shutil
from pathlib import Path
from typing import Optional

# Embedded templates copied from 'tuya' v0.2.2 to avoid external file dependency
TEMPLATE_KCONFIG = """menu "Model Param Setting:"
    depends on VPA_KWS_TUYA_V0DOT2DOT1_2025_0520

    config NORMAL_CTC_SCORE
      default y

    config HIFI4_NNLIB_V2
      default y

    # Byte (KWS_SNPU_BUFFER_SIZE >= OlabNNGetModelOutDim()*sizeof(short))
    config KWS_SNPU_BUFFER_SIZE
        default 4384
        # default 6664

    # Frames
    config KWS_MODEL_FEATURES_DIM_PER_FRAME
        default 40

    config KWS_MODEL_INPUT_STRIDE_LENGTH
        default 4

    config KWS_MODEL_INPUT_WIN_LENGTH
        default 13

    config KWS_MODEL_OUTPUT_LENGTH
        default 6

    config KWS_MODEL_DECODER_STRIDE_LENGTH
        int "KWS Lantency (unit of Context)"
        default 1
        range 1 4

    config KWS_MODEL_DECODER_WIN_LENGTH
        int "KWS Model Decoder Window Length (unit of context)"
        default 40
endmenu
"""

TEMPLATE_KWS_LIST = """menu "Kws List Settings"
depends on VPA_KWS_TUYA_V0DOT2DOT1_2025_0520


endmenu
"""

TEMPLATE_MAKEFILE = """#
# Voice Signal Preprocess
# Copyright (C) 2001-2025 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: Makefile in dsp/vpa/olab_op/src/vui/kws/
#
#=================================================================================#

ifeq ($(CONFIG_VPA_KWS_TUYA_V0DOT2DOT1_2025_0520), y)

MODEL_DIR_PRE  = vpa/olab_op/src/vui/kws/models/tuya/v0.2.1

INCLUDE_DIR    += $(MODEL_DIR_PRE)/
INCLUDE_DIR    += $(MODEL_DIR_PRE)/../
models_objs    += $(MODEL_DIR_PRE)/olab_nn_base.o
models_objs    += $(MODEL_DIR_PRE)/olab_nn.o

endif
"""

# Top-level files templates
def render_kws_name(model_name: str) -> str:
    symbol = f"VPA_KWS_{model_name.upper()}"
    return (
        "# Voice Signal Preprocess\n"
        "# Copyright (C) 2001-2025 NationalChip Co., Ltd\n"
        "# ALL RIGHTS RESERVED!\n"
        "#\n"
        "# Kconfig: One KeyWord Name For ../Kconfig\n"
        "#---------------------------------------------------------------------------------#\n\n"
        f"config {symbol}\n"
        f"    bool \"{model_name}[bunkws]\"\n\n"
        "#---------------------------------------------------------------------------------#\n"
    )

def render_kws_version_list(model_name: str, version_str: str, date_str: str) -> str:
    symbol_default = f"VPA_KWS_{model_name.upper()}_{normalize_version_for_symbol(version_str)}_{date_str}"
    return (
        "# Voice Signal Preprocess\n"
        "# Copyright (C) 2001-2025 NationalChip Co., Ltd\n"
        "# ALL RIGHTS RESERVED!\n"
        "#\n"
        "# Kconfig: One KeyWord Name For ../Kconfig\n"
        "#---------------------------------------------------------------------------------#\n\n"
        "choice\n"
        "    prompt \"Model select:\"\n"
        f"    default {symbol_default}\n"
        f"    depends on VPA_KWS_{model_name.upper()}\n\n"
        f"    source \"dsp/vpa/olab_op/src/vui/kws/models/{model_name.lower()}/*/kws_version.name\"\n"
        "endchoice\n\n"
    )

TEMPLATE_KWS_LIST_H = """/* Grus
* Copyright (C) 1991-2025 Nationalchip Co., Ltd
*
* kws_list.h: a Circular Queue using array
*
*/

#ifndef __KWS_LIST_H__
#define __KWS_LIST_H__

#include <vsp_param.h>


VSP_KWS_SOURCE g_kws_param_list[] = {
#ifdef CONFIG_KEYWORD_ENABLE_HEY_TUYA
    {"hey tuya", {1, 1, 1, 1, 1, 1, 1, 1}, 8, CONFIG_KEYWORD_HEY_TUYA_THRESHOLD, CONFIG_KEYWORD_HEY_TUYA_MODEL_IDX, CONFIG_KEYWORD_HEY_TUYA_VALUE, 1},
#endif

#ifdef CONFIG_KEYWORD_ENABLE_HEY_TOO_YAH
    {"hey too yah", {1, 1, 1, 1, 1, 1, 1, 1}, 8, CONFIG_KEYWORD_HEY_TOO_YAH_THRESHOLD, CONFIG_KEYWORD_HEY_TOO_YAH_MODEL_IDX, CONFIG_KEYWORD_HEY_TOO_YAH_VALUE, 1},
#endif

#ifdef CONFIG_KEYWORD_ENABLE_SMART_LIFE
    // {"smart life", {1, 1, 1, 1, 1, 1, 1, 1}, 8, CONFIG_KEYWORD_SMART_LIFE_THRESHOLD, CONFIG_KEYWORD_SMART_LIFE_MODEL_IDX, CONFIG_KEYWORD_SMART_LIFE_VALUE, 1},
#endif

#ifdef CONFIG_KEYWORD_ENABLE_NI_HAO_TU_YA
    {"你好涂鸦", {1, 1, 1, 1, 1, 1, 1, 1}, 8, CONFIG_KEYWORD_NI_HAO_TU_YA_THRESHOLD, CONFIG_KEYWORD_NI_HAO_TU_YA_MODEL_IDX, CONFIG_KEYWORD_NI_HAO_TU_YA_VALUE, 1},
#endif

#ifdef CONFIG_KEYWORD_ENABLE_NI_HAO_XIAO_ZHI
    {"你好小智", {1, 1, 1, 1, 1, 1, 1, 1}, 8, CONFIG_KEYWORD_NI_HAO_XIAO_ZHI_THRESHOLD, CONFIG_KEYWORD_NI_HAO_XIAO_ZHI_MODEL_IDX, CONFIG_KEYWORD_NI_HAO_XIAO_ZHI_VALUE, 1},
#endif

#ifdef CONFIG_KEYWORD_ENABLE_XIAO_ZHI_TONG_XUE
    {"小智同学", {1, 1, 1, 1, 1, 1, 1, 1}, 8, CONFIG_KEYWORD_XIAO_ZHI_TONG_XUE_THRESHOLD, CONFIG_KEYWORD_XIAO_ZHI_TONG_XUE_MODEL_IDX, CONFIG_KEYWORD_XIAO_ZHI_TONG_XUE_VALUE, 1},
#endif

#ifdef CONFIG_KEYWORD_ENABLE_XIAO_MEI_XIAO_MEI
    {"小美小美", {1, 1, 1, 1, 1, 1, 1, 1}, 8, CONFIG_KEYWORD_XIAO_MEI_XIAO_MEI_THRESHOLD, CONFIG_KEYWORD_XIAO_MEI_XIAO_MEI_MODEL_IDX, CONFIG_KEYWORD_XIAO_MEI_XIAO_MEI_VALUE, 1},
#endif

};

#endif /* __KWS_LIST_H__ */
"""

def render_kws_list_h_from_keywords(keywords: list) -> str:
    header = (
        "/* Grus\n"
        "* Copyright (C) 1991-2025 Nationalchip Co., Ltd\n"
        "*\n"
        "* kws_list.h: a Circular Queue using array\n"
        "*\n"
        "*/\n\n"
        "#ifndef __KWS_LIST_H__\n"
        "#define __KWS_LIST_H__\n\n"
        "#include <vsp_param.h>\n\n\n"
        "VSP_KWS_SOURCE g_kws_param_list[] = {\n"
    )
    lines = []
    for idx, item in enumerate(keywords):
        name = str(item.get("name", "")).replace("\"", "\\\"")
        if not name:
            raise SystemExit("keywords item missing 'name'")
        try:
            threshold = int(item.get("threshold"))
        except Exception:
            raise SystemExit(f"invalid threshold for keyword '{name}'")
        model_idx = int(item.get("model_idx", 0))
        kw_value = int(item.get("value", 100 + idx))
        lines.append(
            f"    \"{name}\", {{1, 1, 1, 1, 1, 1, 1, 1}}, 8, {threshold}, {model_idx}, {kw_value}, 1"
        )
    body = ",\n".join(["{" + l + "}" for l in lines])
    footer = ("\n};\n\n#endif /* __KWS_LIST_H__ */\n")
    return header + body + footer


def read_text(path: Path) -> str:
    with path.open("r", encoding="utf-8") as f:
        return f.read()


def write_text(path: Path, content: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8") as f:
        f.write(content)


def copy_tree(src: Path, dst: Path) -> None:
    dst.mkdir(parents=True, exist_ok=True)
    for item in src.iterdir():
        dest = dst / item.name
        if item.is_dir():
            copy_tree(item, dest)
        else:
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(item, dest)


def parse_constant_return_value_from_c(file_path: Path, func_name: str) -> Optional[int]:
    """
    Try to parse a simple C function that returns a constant integer expression.
    This is a best-effort regex/text approach, not a full C parser.
    Example we target:
        unsigned int OlabNNGetModelOutDim(void)
        {
            return ((7 + 8 + 9 + 10) * 64 + 6 + 7) / 8 * 8;
        }
    """
    text = file_path.read_text(encoding="utf-8", errors="ignore")
    # Find function body
    import re as _re
    m = _re.search(rf"{func_name}\s*\([^\)]*\)\s*\{{([\s\S]*?)\}}", text)
    if not m:
        return None
    body = m.group(1)
    # Find return expression
    m2 = _re.search(r"return\s+([^;]+);", body)
    if not m2:
        return None
    expr = m2.group(1).strip()
    # Replace C integer division/multiplication/add with Python-safe eval
    # The expression should only contain digits, spaces, + - * / ( )
    if not _re.fullmatch(r"[\d\s\+\-\*\/\(\)]+", expr):
        return None
    try:
        # In C, / on integers truncates toward zero; Python 3 / is float, so use //
        expr_py = expr.replace("/", "//")
        value = eval(expr_py, {"__builtins__": {}}, {})
        return int(value)
    except Exception:
        return None


def compute_kws_snpu_buffer_size(model_input: Path) -> int:
    c_path = model_input / "olab_nn.c"
    if not c_path.exists():
        raise FileNotFoundError(f"{c_path} not found")
    out_dim = parse_constant_return_value_from_c(c_path, "OlabNNGetModelOutDim")
    if out_dim is None:
        raise RuntimeError("Could not parse OlabNNGetModelOutDim() return expression")
    sizeof_short = 2  # bytes
    return int(out_dim) * sizeof_short


def load_config(config_path: Path) -> dict:
    with config_path.open("r", encoding="utf-8") as f:
        return json.load(f)


def normalize_version_for_symbol(version: str) -> str:
    # Convert e.g. "v0.2.1_new" -> "V0DOT2DOT1_NEW"
    out = version.upper()
    out = out.replace(".", "DOT")
    return out


def compute_date_str(date_value: Optional[str]) -> str:
    if date_value:
        # Expecting formats like "2025_0520" or "2025-05-20"; normalize to YYYY_MMDD
        if re.match(r"^\d{4}_[01]\d[0-3]\d$", date_value):
            return date_value
        if re.match(r"^\d{4}-[01]\d-[0-3]\d$", date_value):
            import datetime as _dt2
            dt = _dt2.datetime.strptime(date_value, "%Y-%m-%d")
            return f"{dt:%Y_%m%d}"
    # default: today
    import datetime as _dt3
    today = _dt3.date.today()
    return f"{today:%Y_%m%d}"


def build_symbol(model_name: str, version: str, date_str: str) -> str:
    return f"VPA_KWS_{model_name.upper()}_{normalize_version_for_symbol(version)}_{date_str}"


def render_kconfig(template_text: str, symbol: str, kcfg: dict) -> str:
    # Replace depends on symbol line; assumes the line contains 'depends on VPA_KWS_TUYA_...'
    out = re.sub(
        r"(^\s*depends\s+on\s+)VPA_KWS_[A-Z0-9_]+\s*$",
        rf"\1{symbol}",
        template_text,
        flags=re.MULTILINE,
    )

    # Replace defaults for required fields
    def replace_default(name: str, value: int) -> None:
        nonlocal out
        # Match 'config NAME' block and its 'default XXX' line
        pattern = rf"(config\s+{re.escape(name)}[\s\S]*?\n\s*default\s+)\d+"
        out = re.sub(pattern, rf"\g<1>{int(value)}", out, flags=re.MULTILINE)

    replace_default("KWS_SNPU_BUFFER_SIZE", kcfg["KWS_SNPU_BUFFER_SIZE"])  # Byte
    replace_default("KWS_MODEL_OUTPUT_LENGTH", kcfg["KWS_MODEL_OUTPUT_LENGTH"])  # classes
    replace_default("KWS_MODEL_INPUT_WIN_LENGTH", kcfg["KWS_MODEL_INPUT_WIN_LENGTH"])  # frames
    replace_default("KWS_MODEL_INPUT_STRIDE_LENGTH", kcfg["KWS_MODEL_INPUT_STRIDE_LENGTH"])  # frames
    replace_default("KWS_MODEL_FEATURES_DIM_PER_FRAME", kcfg["KWS_MODEL_FEATURES_DIM_PER_FRAME"])  # dims

    return out


def render_kws_version_name(symbol: str) -> str:
    return (
        "# Voice Signal Preprocess\n"
        "# Copyright (C) 2001-2025 NationalChip Co., Ltd\n"
        "# ALL RIGHTS RESERVED!\n"
        "#\n"
        "# Kconfig: Model Name\n"
        "#---------------------------------------------------------------------------------#\n\n"
        f"config {symbol}\n"
        f"    bool \"{symbol}\"\n\n"
        "#---------------------------------------------------------------------------------#\n"
    )


def render_kws_list(template_text: str, symbol: str) -> str:
    # Update the depends on line to the new symbol
    return re.sub(
        r"(^\s*depends\s+on\s+)VPA_KWS_[A-Z0-9_]+\s*$",
        rf"\1{symbol}",
        template_text,
        flags=re.MULTILINE,
    )


def render_makefile(template_text: str, symbol: str, model_name: str, version_dir: str) -> str:
    # Replace CONFIG macro symbol inside ifeq line
    out = re.sub(
        r"CONFIG_VPA_KWS_[A-Z0-9_]+",
        f"CONFIG_{symbol}",
        template_text,
        flags=re.MULTILINE,
    )
    # Point MODEL_DIR_PRE to the new version dir (models/<model_name>/<version>)
    out = re.sub(
        r"(^\s*MODEL_DIR_PRE\s*=\s*).*$",
        rf"\1vpa/olab_op/src/vui/kws/models/{model_name}/{version_dir}",
        out,
        flags=re.MULTILINE,
    )
    return out


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate a new KWS model package")
    parser.add_argument("--config", required=True, help="Path to JSON config providing paths and Kconfig values")
    args = parser.parse_args()

    cfg = load_config(Path(args.config).resolve())

    # Required fields from config
    try:
        model_input = Path(cfg["model_input"]).resolve()
        model_output = Path(cfg["model_output"]).resolve()
        model_name = cfg["model_name"]
        version_str = cfg["version"]
    except KeyError as e:
        raise SystemExit(f"Missing required field in config: {e}")

    # Always use current date; ignore any 'date' field in config if present
    date_str = compute_date_str(None)
    kcfg = cfg.get("kconfig", {})

    required_keys = [
        # KWS_SNPU_BUFFER_SIZE will be auto-computed from olab_nn.c OlabNNGetModelOutDim() * sizeof(short)
        "KWS_MODEL_OUTPUT_LENGTH",
        "KWS_MODEL_INPUT_WIN_LENGTH",
        "KWS_MODEL_INPUT_STRIDE_LENGTH",
        "KWS_MODEL_FEATURES_DIM_PER_FRAME",
    ]
    missing = [k for k in required_keys if k not in kcfg]
    if missing:
        raise SystemExit(f"Missing Kconfig keys in config.kconfig: {missing}")

    # Auto-compute KWS_SNPU_BUFFER_SIZE from model_input/olab_nn.c → OlabNNGetModelOutDim() * sizeof(short)
    try:
        kws_snpu_buf = compute_kws_snpu_buffer_size(model_input)
        kcfg["KWS_SNPU_BUFFER_SIZE"] = kws_snpu_buf
    except Exception as e:
        # If user provided a value, keep it; otherwise fail with clear message
        if "KWS_SNPU_BUFFER_SIZE" in kcfg:
            pass
        else:
            raise SystemExit(f"Failed to compute KWS_SNPU_BUFFER_SIZE automatically: {e}")

    symbol = build_symbol(model_name, version_str, date_str)

    # `version` is used as directory name
    new_dir = model_output / model_name / version_str

    # 1) Copy all base files into new version dir
    if not model_input.exists() or not model_input.is_dir():
        raise SystemExit(f"model_input not found or not a directory: {model_input}")
    new_dir.mkdir(parents=True, exist_ok=True)
    copy_tree(model_input, new_dir)

    # 2) Load templates from embedded strings (no external dependency)
    kconfig_tpl = TEMPLATE_KCONFIG
    kws_list_tpl = TEMPLATE_KWS_LIST
    makefile_tpl = TEMPLATE_MAKEFILE

    # 3) Render files
    kconfig_out = render_kconfig(kconfig_tpl, symbol, kcfg)
    kws_version_name_out = render_kws_version_name(symbol)
    kws_list_out = render_kws_list(kws_list_tpl, symbol)
    makefile_out = render_makefile(makefile_tpl, symbol, model_name, version_str)

    # 4) Write files into the new version directory
    write_text(new_dir / "Kconfig", kconfig_out)
    write_text(new_dir / "kws_version.name", kws_version_name_out)
    write_text(new_dir / "kws.list", kws_list_out)
    write_text(new_dir / "Makefile", makefile_out)

    # 5) Ensure top-level files exist in model_output/model_name (do not overwrite if present)
    top_root = model_output / model_name
    # Build kws_list.h from config keywords if provided; else use default TEMPLATE_KWS_LIST_H
    kws_list_content = None
    keywords_cfg = cfg.get("keywords")
    if isinstance(keywords_cfg, list) and keywords_cfg:
        kws_list_content = render_kws_list_h_from_keywords(keywords_cfg)
    else:
        kws_list_content = TEMPLATE_KWS_LIST_H

    # Always overwrite kws_list.h with generated content
    write_text(top_root / "kws_list.h", kws_list_content)

    top_files = [
        (top_root / "kws_version.list", render_kws_version_list(model_name, version_str, compute_date_str(None))),
        (top_root / "kws.name", render_kws_name(model_name)),
    ]
    for path, default_content in top_files:
        if not path.exists():
            if default_content is None:
                # If template counterparts exist, reuse them; otherwise create minimal files
                template_candidate = top_root / path.name
                if template_candidate.exists():
                    shutil.copy2(template_candidate, path)
                else:
                    write_text(path, "")
            else:
                write_text(path, default_content)

    print("Successfully generated model package:", new_dir)
    print("Symbol:", symbol)


if __name__ == "__main__":
    main()


