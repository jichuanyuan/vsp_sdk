#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
Generate a new VAD model package based on an existing source version directory.

This script will:
- Copy ALL contents from model_input (e.g. ../nnvad/v2.0.2) to target directory model_output/<model_name>/<version>
- Generate Kconfig, nnvad_version.name, Makefile in the version directory using embedded templates
- Ensure top-level nnvad_model.name and nnvad_model.list exist under model_output/<model_name>

Usage:
  python3 gen_vad_package.py --config "./vad_config.json"

Config file (JSON) example:
{
  "model_name": "general_vad",
  "version": "v2.0.2",
  "model_input": "./nnvad/v2.0.2",
  "model_output": "./",
  "kconfig": {
    "NNVAD_MODEL_FEATURES_DIM_PER_FRAME": 40,
    "NNVAD_MODEL_INPUT_STRIDE_LENGTH": 1,
    "NNVAD_MODEL_INPUT_WIN_LENGTH": 7,
    "NNVAD_MODEL_OUTPUT_LENGTH": 1,
    "NNVAD_THRESHOLD": 500
  }
}

Notes:
- The script uses embedded templates (no external dependency) and fills defaults from kconfig.
- Symbol naming follows: VPA_SED_NNVAD_MODEL_{MODEL_NAME_UPPER}_{VERSION_WITH_DOTS_AS_UNDERSCORES}_{YYYYMMDD}
"""

import argparse
import datetime as _dt
import json
import re
import shutil
from pathlib import Path
from typing import Optional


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
    Parse a simple C function that returns a constant integer expression.
    """
    text = file_path.read_text(encoding="utf-8", errors="ignore")
    import re as _re
    m = _re.search(rf"{func_name}[^\)]*\)\s*\{{([\s\S]*?)\}}", text)
    if not m:
        return None
    body = m.group(1)
    m2 = _re.search(r"return\s+([^;]+);", body)
    if not m2:
        return None
    expr = m2.group(1).strip()
    if not _re.fullmatch(r"[\d\s\+\-\*\/\(\)]+", expr):
        return None
    try:
        expr_py = expr.replace("/", "//")
        value = eval(expr_py, {"__builtins__": {}}, {})
        return int(value)
    except Exception:
        return None


def compute_vad_snpu_buffer_size(model_input: Path) -> int:
    c_path = model_input / "olab_nnvad.c"
    if not c_path.exists():
        raise FileNotFoundError(f"{c_path} not found")
    for name in ("OlabNNVADGetModelOutDim", "OlabNNGetModelOutDim"):
        out_dim = parse_constant_return_value_from_c(c_path, name)
        if out_dim is not None:
            return int(out_dim) * 2  # sizeof(short) = 2 bytes
    raise RuntimeError("Could not parse *GetModelOutDim() from olab_nnvad.c")


def normalize_version_for_symbol(version: str) -> str:
    # "v2.0.2" -> "V2_0_2"
    out = version.upper()
    out = out.replace(".", "_")
    return out


def today_compact() -> str:
    return f"{_dt.date.today():%Y%m%d}"


# Embedded templates copied/adapted from existing general_vad v2.0.2
TEMPLATE_KCONFIG = """menu "Model Param Setting:"
    depends on VPA_SED_NNVAD_MODEL_GENERAL_VAD_V2_0_2_20250805

    config HIFI4_NNLIB_V2
        default y

    # Byte sizeof out
    config NNVAD_SNPU_BUFFER_SIZE
        default 72
        # default 12240

    # Frames
    config NNVAD_MODEL_FEATURES_DIM_PER_FRAME
        default 40

    config NNVAD_MODEL_INPUT_STRIDE_LENGTH
        default 1

    config NNVAD_MODEL_INPUT_WIN_LENGTH
        default 7

    config NNVAD_MODEL_OUTPUT_LENGTH
        default 1

    config NNVAD_THRESHOLD
        int "NNVAD Threshold"
        default 500
endmenu
"""


TEMPLATE_MAKEFILE = """ifeq ($(CONFIG_VPA_SED_NNVAD_MODEL_GENERAL_VAD_V2_0_2_20250805), y)

NNVAD_MODEL_DIR_PRE  = vpa/olab_sed/src/vui/nnvad/nnvad_model/general_vad/v2.0.2

INCLUDE_DIR    += $(NNVAD_MODEL_DIR_PRE)/
INCLUDE_DIR    += $(NNVAD_MODEL_DIR_PRE)/../
nnvad_model_objs    += $(NNVAD_MODEL_DIR_PRE)/olab_nnvad.o
nnvad_model_objs    += $(NNVAD_MODEL_DIR_PRE)/olab_nnvad_base.o
endif
"""


def render_kconfig(template_text: str, symbol: str, kcfg: dict) -> str:
    out = re.sub(
        r"(^\s*depends\s+on\s+)VPA_SED_NNVAD_MODEL_[A-Z0-9_]+\s*$",
        rf"\1{symbol}",
        template_text,
        flags=re.MULTILINE,
    )

    def replace_default(name: str, value: int) -> None:
        nonlocal out
        pattern = rf"(config\s+{re.escape(name)}[\s\S]*?\n\s*default\s+)\d+"
        out = re.sub(pattern, rf"\g<1>{int(value)}", out, flags=re.MULTILINE)

    replace_default("NNVAD_SNPU_BUFFER_SIZE", kcfg["NNVAD_SNPU_BUFFER_SIZE"])  # Byte
    replace_default("NNVAD_MODEL_FEATURES_DIM_PER_FRAME", kcfg["NNVAD_MODEL_FEATURES_DIM_PER_FRAME"])  # dims
    replace_default("NNVAD_MODEL_INPUT_STRIDE_LENGTH", kcfg["NNVAD_MODEL_INPUT_STRIDE_LENGTH"])  # frames
    replace_default("NNVAD_MODEL_INPUT_WIN_LENGTH", kcfg["NNVAD_MODEL_INPUT_WIN_LENGTH"])  # frames
    replace_default("NNVAD_MODEL_OUTPUT_LENGTH", kcfg["NNVAD_MODEL_OUTPUT_LENGTH"])  # out length
    replace_default("NNVAD_THRESHOLD", kcfg["NNVAD_THRESHOLD"])  # threshold

    return out


def render_nnvad_version_name(symbol: str) -> str:
    return (
        f"config {symbol}\n"
        f"    bool \"{symbol}\"\n"
    )


def render_makefile(template_text: str, symbol: str, model_name: str, version: str) -> str:
    out = re.sub(
        r"CONFIG_VPA_SED_NNVAD_MODEL_[A-Z0-9_]+",
        f"CONFIG_{symbol}",
        template_text,
        flags=re.MULTILINE,
    )
    # Keep internal build path pattern aligned to new output dir name only (model_name/version)
    out = re.sub(
        r"(^\s*NNVAD_MODEL_DIR_PRE\s*=\s*).*$",
        rf"\1vpa/olab_sed/src/vui/nnvad/nnvad_model/{model_name}/{version}",
        out,
        flags=re.MULTILINE,
    )
    return out


def render_top_name(model_name: str) -> str:
    return (
        f"config VPA_SED_NNVAD_MODEL_{model_name.upper()}\n"
        f"    bool \"{model_name}\"\n"
    )


def render_top_list(model_name: str, default_symbol: str) -> str:
    return (
        "# Voice Signal Preprocess\n"
        "# Copyright (C) 2001-2024 NationalChip Co., Ltd\n"
        "# ALL RIGHTS RESERVED!\n"
        "#\n"
        "#---------------------------------------------------------------------------------#\n"
        "choice\n"
        "    prompt \"Model select:\"\n"
        f"    default {default_symbol}\n"
        f"    depends on VPA_SED_NNVAD_MODEL_{model_name.upper()}\n\n"
        f"    source \"dsp/vpa/olab_sed/src/vui/nnvad/nnvad_model/{model_name}/*/nnvad_version.name\"\n"
        "endchoice\n\n"
        f"source \"dsp/vpa/olab_sed/src/vui/nnvad/nnvad_model/{model_name}/*/Kconfig\"\n"
    )


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate a new VAD model package")
    parser.add_argument("--config", required=True, help="Path to JSON config for VAD model")
    args = parser.parse_args()

    cfg = json.loads(Path(args.config).read_text(encoding="utf-8"))

    try:
        model_input = Path(cfg["model_input"]).resolve()
        model_output = Path(cfg["model_output"]).resolve()
        model_name = cfg["model_name"]
        version = cfg["version"]
        kcfg = cfg["kconfig"]
    except KeyError as e:
        raise SystemExit(f"Missing required field in config: {e}")

    if not model_input.exists() or not model_input.is_dir():
        raise SystemExit(f"model_input not found or not a directory: {model_input}")

    date_compact = today_compact()  # YYYYMMDD
    version_norm = normalize_version_for_symbol(version)
    symbol = f"VPA_SED_NNVAD_MODEL_{model_name.upper()}_{version_norm}_{date_compact}"

    # Target directories
    # Output package path: model_output/model_name/version
    top_root = model_output / model_name
    target_dir = top_root / version

    # 1) Copy entire model_input into target_dir
    copy_tree(model_input, target_dir)

    # 2) Render templates and write files (overwrite within version dir)
    # Auto-compute NNVAD_SNPU_BUFFER_SIZE if not provided
    if "NNVAD_SNPU_BUFFER_SIZE" not in kcfg:
        try:
            kcfg["NNVAD_SNPU_BUFFER_SIZE"] = compute_vad_snpu_buffer_size(model_input)
        except Exception as e:
            raise SystemExit(f"Failed to compute NNVAD_SNPU_BUFFER_SIZE automatically: {e}")

    kconfig_out = render_kconfig(TEMPLATE_KCONFIG, symbol, kcfg)
    nnvad_version_name_out = render_nnvad_version_name(symbol)
    makefile_out = render_makefile(TEMPLATE_MAKEFILE, symbol, model_name, version)

    write_text(target_dir / "Kconfig", kconfig_out)
    write_text(target_dir / "nnvad_version.name", nnvad_version_name_out)
    write_text(target_dir / "Makefile", makefile_out)

    # 3) Ensure top-level files exist (do not overwrite if present)
    top_name = top_root / "nnvad_model.name"
    top_list = top_root / "nnvad_model.list"

    if not top_name.exists():
        write_text(top_name, render_top_name(model_name))
    if not top_list.exists():
        write_text(top_list, render_top_list(model_name, symbol))

    print("Successfully generated VAD model package:", target_dir)
    print("Symbol:", symbol)


if __name__ == "__main__":
    main()


