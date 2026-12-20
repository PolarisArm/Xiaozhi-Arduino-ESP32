#!/usr/bin/env python3
"""
Generate the language config header for the Arduino Xiaozhi library
Replaces the original gen_lang.py (which used IDF EMBED_FILES linker symbols)
The Arduino version uses PROGMEM C arrays

Usage:
    python generate_lang_config.py --language en-US --output src/assets/lang_config.h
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
    #define {lang_code_for_font}  // default language
#endif

namespace Lang {{
    // Language metadata
    constexpr const char* CODE = "{lang_code}";

    // String resources (en-US as fallback for missing keys)
    namespace Strings {{
{strings}
    }}

    // Sound resources (PROGMEM arrays from sound_data.h)
    namespace Sounds {{
{sounds}
    }}
}}
"""


def load_language_file(filepath):
    """Load a language JSON file"""
    try:
        with open(filepath, 'r', encoding='utf-8') as f:
            return json.load(f)
    except (json.JSONDecodeError, FileNotFoundError) as e:
        print(f"Warning: Failed to load {filepath}: {e}")
        return {'strings': {}}


def sanitize_sound_name(filename):
    """Turn a file name into a valid C identifier"""
    name = os.path.splitext(filename)[0]
    name = name.replace('-', '_').replace('.', '_').replace(' ', '_')
    return f"OGG_{name.upper()}"


def main():
    parser = argparse.ArgumentParser(description='Generate Arduino lang_config.h')
    parser.add_argument('--language', default='en-US', help='Language code')
    parser.add_argument('--assets-dir', default=None, help='Assets directory path')
    parser.add_argument('--output', required=True, help='Output header file path')
    args = parser.parse_args()

    # Find the assets directory
    if args.assets_dir:
        assets_dir = args.assets_dir
    else:
        script_dir = os.path.dirname(os.path.abspath(__file__))
        assets_dir = os.path.join(script_dir, '..', 'src', 'assets')

    lang_dir = os.path.join(assets_dir, 'locales', args.language)
    en_us_dir = os.path.join(assets_dir, 'locales', 'en-US')
    common_dir = os.path.join(assets_dir, 'common')

    # Load the language files
    lang_data = load_language_file(os.path.join(lang_dir, 'language.json'))
    base_data = load_language_file(os.path.join(en_us_dir, 'language.json'))

    # Merge the strings (the chosen language wins, en-US is the fallback)
    merged_strings = {}
    merged_strings.update(base_data.get('strings', {}))
    merged_strings.update(lang_data.get('strings', {}))

    # Write the string constants
    string_lines = []
    for key in sorted(merged_strings.keys()):
        value = merged_strings[key]
        # Escape special characters
        escaped = value.replace('\\', '\\\\').replace('"', '\\"').replace('\n', '\\n')
        string_lines.append(f'        constexpr const char* {key} = "{escaped}";')

    # Collect the sound files
    sounds = set()
    # Language-specific sounds
    if os.path.exists(lang_dir):
        for f in os.listdir(lang_dir):
            if f.endswith('.ogg'):
                sounds.add(f)
    # en-US fallback
    if os.path.exists(en_us_dir):
        for f in os.listdir(en_us_dir):
            if f.endswith('.ogg'):
                sounds.add(f)
    # Common sounds
    if os.path.exists(common_dir):
        for f in os.listdir(common_dir):
            if f.endswith('.ogg'):
                sounds.add(f)

    # Write the sound references (SoundData namespace)
    sound_lines = []
    for filename in sorted(sounds):
        var_name = sanitize_sound_name(filename)
        sound_lines.append(f'        static const auto& {var_name} = SoundData::{var_name};')

    # Language code to macro name
    lang_code_for_font = args.language.lower().replace('-', '_')

    # Write the header file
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
