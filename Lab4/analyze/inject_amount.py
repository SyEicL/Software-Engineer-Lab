"""Create three isolated, deliberately defective amount parser variants."""

import argparse
from pathlib import Path


MUTATIONS = {
    "M01": (
        "if (decimals == 1) fraction *= 10;",
        "if (decimals == decimals) fraction *= 10;",
    ),
    "M02": (
        "const Money result = whole * 100 + fraction;",
        "const Money result = whole * 100;",
    ),
    "M03": (
        "if (decimals == 1) fraction *= 10;",
        "if (decimals == 1); fraction *= 10;",
    ),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    source = args.source.read_text(encoding="utf-8")
    for case, (before, after) in MUTATIONS.items():
        if source.count(before) != 1:
            raise ValueError(f"{case}: expected one mutation location")
        variant = args.output / case / "amount.cc"
        variant.parent.mkdir(parents=True, exist_ok=True)
        variant.write_text(source.replace(before, after), encoding="utf-8")


if __name__ == "__main__":
    main()
