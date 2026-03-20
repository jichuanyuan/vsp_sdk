#!/usr/bin/env python3
# -*- coding: utf-8 -*-

"""
Generate a new Snore model package based on an existing source version directory.

This script will:
- Copy ALL contents from model_input (e.g. ../nnsnore/v1.0.0) to target directory model_output/<model_name>/<version>
- Generate Kconfig, nnsnore_version.name, Makefile in the version directory using embedded templates
- Ensure top-level nnsnore_model.name and nnsnore_model.list exist under model_output/<model_name>

Usage:
  python3 gen_snore_package.py --config "./snore_config.json"

Config file (JSON) example:
{
  "model_name": "general_snore_new",
  "version": "v1.0.0",
  "model_input": "./nnsnore/v1.0.0",
  "model_output": "./",
  "kconfig": {
    "NNSNORE_MODEL_FEATURES_DIM_PER_FRAME": 40,
    "NNSNORE_MODEL_INPUT_STRIDE_LENGTH": 1,
    "NNSNORE_MODEL_INPUT_WIN_LENGTH": 7,
    "NNSNORE_MODEL_OUTPUT_LENGTH": 1,
    "NNSNORE_THRESHOLD": 500
  }
}

Notes:
- The script uses embedded templates (no external dependency) and fills defaults from kconfig.
- Symbol naming follows: VPA_SED_NNSNORE_MODEL_{MODEL_NAME_UPPER}_{VERSION_WITH_DOTS_AS_UNDERSCORES}_{YYYYMMDD}
"""

import argparse
import datetime as _dt
import json
import re
import shutil
from pathlib import Path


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


def parse_constant_return_value_from_c(file_path: Path, func_name: str):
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


def compute_snore_snpu_buffer_size(model_input: Path) -> int:
    c_path = model_input / "olab_nnsnore.c"
    if not c_path.exists():
        raise FileNotFoundError(f"{c_path} not found")
    for name in ("OlabNNSnoreGetModelOutDim", "OlabNNGetModelOutDim"):
        out_dim = parse_constant_return_value_from_c(c_path, name)
        if out_dim is not None:
            return int(out_dim) * 2
    raise RuntimeError("Could not parse *GetModelOutDim() from olab_nnsnore.c")


def normalize_version_for_symbol(version: str) -> str:
    # "v1.0.0" -> "V1_0_0"
    out = version.upper()
    out = out.replace(".", "_")
    return out


def today_compact() -> str:
    return f"{_dt.date.today():%Y%m%d}"


# Embedded templates copied/adapted from existing general_snore v1.0.0
TEMPLATE_KCONFIG = """menu "Model Param Setting:"
    depends on VPA_SED_NNSNORE_MODEL_GENERAL_SNORE_V1_0_0_20250730

    config HIFI4_NNLIB_V2
        default y

    # Byte sizeof out
    config NNSNORE_SNPU_BUFFER_SIZE
        default 72
        # default 12240

    # Frames
    config NNSNORE_MODEL_FEATURES_DIM_PER_FRAME
        default 40

    config NNSNORE_MODEL_INPUT_STRIDE_LENGTH
        default 1

    config NNSNORE_MODEL_INPUT_WIN_LENGTH
        default 7

    config NNSNORE_MODEL_OUTPUT_LENGTH
        default 1

    config NNSNORE_THRESHOLD
        int "NNSnore Threshold"
        default 500
endmenu
"""


TEMPLATE_MAKEFILE = """ifeq ($(CONFIG_VPA_SED_NNSNORE_MODEL_GENERAL_SNORE_V1_0_0_20250730), y)

NNSNORE_MODEL_DIR_PRE  = vpa/olab_sed/src/vui/nnsnore/nnsnore_model/general_snore/v1.0.0

INCLUDE_DIR    += $(NNSNORE_MODEL_DIR_PRE)/
INCLUDE_DIR    += $(NNSNORE_MODEL_DIR_PRE)/../
nnsnore_model_objs    += $(NNSNORE_MODEL_DIR_PRE)/olab_nnsnore.o
nnsnore_model_objs    += $(NNSNORE_MODEL_DIR_PRE)/olab_nnsnore_base.o
endif
"""


def render_kconfig(template_text: str, symbol: str, kcfg: dict) -> str:
    out = re.sub(
        r"(^\s*depends\s+on\s+)VPA_SED_NNSNORE_MODEL_[A-Z0-9_]+\s*$",
        rf"\1{symbol}",
        template_text,
        flags=re.MULTILINE,
    )

    def replace_default(name: str, value: int) -> None:
        nonlocal out
        pattern = rf"(config\s+{re.escape(name)}[\s\S]*?\n\s*default\s+)\d+"
        out = re.sub(pattern, rf"\g<1>{int(value)}", out, flags=re.MULTILINE)

    replace_default("NNSNORE_SNPU_BUFFER_SIZE", kcfg["NNSNORE_SNPU_BUFFER_SIZE"])  # Byte
    replace_default("NNSNORE_MODEL_FEATURES_DIM_PER_FRAME", kcfg["NNSNORE_MODEL_FEATURES_DIM_PER_FRAME"])  # dims
    replace_default("NNSNORE_MODEL_INPUT_STRIDE_LENGTH", kcfg["NNSNORE_MODEL_INPUT_STRIDE_LENGTH"])  # frames
    replace_default("NNSNORE_MODEL_INPUT_WIN_LENGTH", kcfg["NNSNORE_MODEL_INPUT_WIN_LENGTH"])  # frames
    replace_default("NNSNORE_MODEL_OUTPUT_LENGTH", kcfg["NNSNORE_MODEL_OUTPUT_LENGTH"])  # out length
    replace_default("NNSNORE_THRESHOLD", kcfg["NNSNORE_THRESHOLD"])  # threshold

    return out


def render_version_name(symbol: str) -> str:
    return (
        f"config {symbol}\n"
        f"    bool \"{symbol}\"\n"
    )


def render_makefile(template_text: str, symbol: str, model_name: str, version: str) -> str:
    out = re.sub(
        r"CONFIG_VPA_SED_NNSNORE_MODEL_[A-Z0-9_]+",
        f"CONFIG_{symbol}",
        template_text,
        flags=re.MULTILINE,
    )
    # Keep internal build path pattern aligned to output dir name only (model_name/version)
    out = re.sub(
        r"(^\s*NNSNORE_MODEL_DIR_PRE\s*=\s*).*$",
        rf"\1vpa/olab_sed/src/vui/nnsnore/nnsnore_model/{model_name}/{version}",
        out,
        flags=re.MULTILINE,
    )
    return out


def render_top_name(model_name: str) -> str:
    return (
        f"config VPA_SED_NNSNORE_MODEL_{model_name.upper()}\n"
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
        f"    depends on VPA_SED_NNSNORE_MODEL_{model_name.upper()}\n\n"
        f"    source \"dsp/vpa/olab_sed/src/vui/nnsnore/nnsnore_model/{model_name}/*/nnsnore_version.name\"\n"
        "endchoice\n\n"
        f"source \"dsp/vpa/olab_sed/src/vui/nnsnore/nnsnore_model/{model_name}/*/Kconfig\"\n"
    )


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate a new Snore model package")
    parser.add_argument("--config", required=True, help="Path to JSON config for Snore model")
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
    symbol = f"VPA_SED_NNSNORE_MODEL_{model_name.upper()}_{version_norm}_{date_compact}"

    # Target directories
    top_root = model_output / model_name
    target_dir = top_root / version

    # 1) Copy entire model_input into target_dir
    copy_tree(model_input, target_dir)

    # 2) Render templates and write files (overwrite within version dir)
    # Auto-compute NNSNORE_SNPU_BUFFER_SIZE if not provided
    if "NNSNORE_SNPU_BUFFER_SIZE" not in kcfg:
        try:
            kcfg["NNSNORE_SNPU_BUFFER_SIZE"] = compute_snore_snpu_buffer_size(model_input)
        except Exception as e:
            raise SystemExit(f"Failed to compute NNSNORE_SNPU_BUFFER_SIZE automatically: {e}")

    kconfig_out = render_kconfig(TEMPLATE_KCONFIG, symbol, kcfg)
    version_name_out = render_version_name(symbol)
    makefile_out = render_makefile(TEMPLATE_MAKEFILE, symbol, model_name, version)

    write_text(target_dir / "Kconfig", kconfig_out)
    write_text(target_dir / "nnsnore_version.name", version_name_out)
    write_text(target_dir / "Makefile", makefile_out)

    # 3) Ensure top-level files exist (do not overwrite if present)
    top_name = top_root / "nnsnore_model.name"
    top_list = top_root / "nnsnore_model.list"

    if not top_name.exists():
        write_text(top_name, render_top_name(model_name))
    if not top_list.exists():
        write_text(top_list, render_top_list(model_name, symbol))

    print("Successfully generated Snore model package:", target_dir)
    print("Symbol:", symbol)


if __name__ == "__main__":
    main()


