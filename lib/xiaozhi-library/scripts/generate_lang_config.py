#!/usr/bin/env python3
"""
为 Arduino Xiaozhi 库生成语言配置头文件
替代原始的 gen_lang.py (原始版本使用 IDF EMBED_FILES 链接器符号)
Arduino 版本使用 PROGMEM C 数组

Usage:
    python generate_lang_config.py --language zh-CN --output src/assets/lang_config.h
"""

import argparse
import json
import os
import sys


HEADER_TEMPLATE = """// Auto-generated language config for Arduino Xiaozhi Library
// Language: {lang_code} with en-US fallback
#pragma once

#include <string_view>
#include "sound_data.h"

#ifndef {lang_code_for_font}
    #define {lang_code_for_font}  // 默认语言
#endif

namespace Lang {{
    // 语言元数据
    constexpr const char* CODE = "{lang_code}";

    // 字符串资源 (en-US as fallback for missing keys)
    namespace Strings {{
{strings}
    }}

    // 音效资源 (使用 PROGMEM 数组，通过 sound_data.h)
    namespace Sounds {{
{sounds}
    }}
}}
"""


def load_language_file(filepath):
    """加载语言 JSON 文件"""
    try:
        with open(filepath, 'r', encoding='utf-8') as f:
            return json.load(f)
    except (json.JSONDecodeError, FileNotFoundError) as e:
        print(f"Warning: Failed to load {filepath}: {e}")
        return {'strings': {}}


def sanitize_sound_name(filename):
    """将文件名转换为有效的 C 标识符"""
    name = os.path.splitext(filename)[0]
    name = name.replace('-', '_').replace('.', '_').replace(' ', '_')
    return f"OGG_{name.upper()}"


def main():
    parser = argparse.ArgumentParser(description='Generate Arduino lang_config.h')
    parser.add_argument('--language', default='zh-CN', help='Language code')
    parser.add_argument('--assets-dir', default=None, help='Assets directory path')
    parser.add_argument('--output', required=True, help='Output header file path')
    args = parser.parse_args()

    # 确定资源目录
    if args.assets_dir:
        assets_dir = args.assets_dir
    else:
        script_dir = os.path.dirname(os.path.abspath(__file__))
        assets_dir = os.path.join(script_dir, '..', 'src', 'assets')

    lang_dir = os.path.join(assets_dir, 'locales', args.language)
    en_us_dir = os.path.join(assets_dir, 'locales', 'en-US')
    common_dir = os.path.join(assets_dir, 'common')

    # 加载语言文件
    lang_data = load_language_file(os.path.join(lang_dir, 'language.json'))
    base_data = load_language_file(os.path.join(en_us_dir, 'language.json'))

    # 合并字符串 (当前语言优先，en-US 作为后备)
    merged_strings = {}
    merged_strings.update(base_data.get('strings', {}))
    merged_strings.update(lang_data.get('strings', {}))

    # 生成字符串常量
    string_lines = []
    for key in sorted(merged_strings.keys()):
        value = merged_strings[key]
        # 转义特殊字符
        escaped = value.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n')
        string_lines.append(f'        constexpr const char* {key} = "{escaped}";')

    # 收集音频文件
    sounds = set()
    # 语言特定音频
    if os.path.exists(lang_dir):
        for f in os.listdir(lang_dir):
            if f.endswith('.ogg'):
                sounds.add(f)
    # en-US 后备
    if os.path.exists(en_us_dir):
        for f in os.listdir(en_us_dir):
            if f.endswith('.ogg'):
                sounds.add(f)
    # 通用音频
    if os.path.exists(common_dir):
        for f in os.listdir(common_dir):
            if f.endswith('.ogg'):
                sounds.add(f)

    # 生成音效引用 (使用 SoundData 命名空间)
    sound_lines = []
    for filename in sorted(sounds):
        var_name = sanitize_sound_name(filename)
        sound_lines.append(f'        static const auto& {var_name} = SoundData::{var_name};')

    # 语言代码转换为宏名
    lang_code_for_font = args.language.lower().replace('-', '_')

    # 生成头文件
    header = HEADER_TEMPLATE.format(
        lang_code=args.language,
        lang_code_for_font=lang_code_for_font,
        strings='\n'.join(string_lines),
        sounds='\n'.join(sound_lines),
    )

    os.makedirs(os.path.dirname(args.output), exist_ok=True)
    with open(args.output, 'w', encoding='utf-8') as f:
        f.write(header)

    print(f"Generated: {args.output}")
    print(f"  Strings: {len(string_lines)}")
    print(f"  Sounds: {len(sound_lines)}")


if __name__ == '__main__':
    main()
