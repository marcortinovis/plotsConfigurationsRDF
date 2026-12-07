import argparse
import ast 
from pathlib import Path
import shutil
import sys



def read_tagger(config_path: Path) -> str:
    """Read the `tagger` variable from configuration.py without executing it."""
    tree = ast.parse(config_path.read_text(encoding="utf-8"), filename=str(config_path))

    value_node = None
    for node in tree.body:  # last top-level assignment wins, like in Python
        if isinstance(node, ast.Assign):
            if any(isinstance(t, ast.Name) and t.id == "tagger" for t in node.targets):
                value_node = node.value
        elif isinstance(node, ast.AnnAssign):
            if (
                isinstance(node.target, ast.Name)
                and node.target.id == "tagger"
                and node.value is not None
            ):
                value_node = node.value
 
    if value_node is None:
        raise ValueError(f"Variable 'tagger' not found in {config_path}")
 
    try:
        tagger = ast.literal_eval(value_node)
    except ValueError:
        raise ValueError(
            "'tagger' must be a plain string literal (e.g. tagger = \"my_name\")"
        )
 
    if not isinstance(tagger, str) or not tagger.strip():
        raise ValueError("'tagger' must be a non-empty string")
 
    tagger = tagger.strip()
    if tagger in {".", ".."} or "/" in tagger or "\\" in tagger:
        raise ValueError(f"'tagger' value {tagger!r} is not a valid directory name")
 
    return tagger




def main() -> int:
    parser = argparse.ArgumentParser( description="Copy top-level files into a folder named after 'tagger' in configuration.py")
    parser.add_argument("source", type=Path, help="Input directory containing configuration.py")
    parser.add_argument("--dest", type=Path, help="Where the tagger-named folder is created (default: source directory + configurations/)",)
    args = parser.parse_args()

    source = args.source.expanduser().resolve()
    if not source.is_dir():
        print(f"Error: {source} is not a directory", file=sys.stderr)
        return 1

    config_path = source / "configuration.py"
    if not config_path.is_file():
        print(f"Error: configuration.py not found in {source}", file=sys.stderr)
        return 1

    if args.dest is None:
        args.dest = source / "configurations"

    try:
        tagger = read_tagger(config_path)
    except (ValueError, SyntaxError) as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 1

    # Only files directly inside `source`; subdirectories are ignored.
    files = [p for p in source.iterdir() if p.is_file()]

    dest = args.dest.expanduser().resolve() / tagger
    dest.mkdir(parents=True, exist_ok=True)

    for f in files:
        shutil.copy2(f, dest / f.name)  # copy2 preserves timestamps/metadata
        print(f"Copied {f.name}")

    print(f"\n{len(files)} file(s) copied to {dest}")
    return 0
 
 
if __name__ == "__main__":
    sys.exit(main())
