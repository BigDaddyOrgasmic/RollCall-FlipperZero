#!/usr/bin/env python3
"""Fail when a target SDK stops exporting what RollCall needs.

Run against each SDK home's api_symbols.csv before trusting a build for that
firmware. Exit 0 when every symbol is exported, 1 otherwise.
"""

import sys
from pathlib import Path

NEEDED = [
    "subghz_protocol_registry",
    "subghz_environment_set_protocol_registry",
    "subghz_environment_load_keystore",
    "subghz_environment_set_nice_flor_s_rainbow_table_file_name",
    "subghz_environment_set_came_atomo_rainbow_table_file_name",
    "subghz_environment_set_alutech_at_4n_rainbow_table_file_name",
    "subghz_protocol_decoder_base_get_string",
    "subghz_protocol_decoder_base_get_hash_data",
]


def main(paths):
    bad = 0
    for arg in paths:
        csv = Path(arg) / "current/sdk_headers/f7_sdk/targets/f7/api_symbols.csv"
        text = csv.read_text()
        missing = [name for name in NEEDED if f",+,{name}," not in text]
        version = text.splitlines()[1].split(",")[2]
        if missing:
            bad = 1
            print(f"FAIL api {version} {arg}")
            for name in missing:
                print(f"  missing {name}")
        else:
            print(f"PASS api {version} {arg}")
    return bad


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
