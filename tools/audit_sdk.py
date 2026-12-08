#!/usr/bin/env python3
"""Audit the offline SDK without importing or executing its tools."""
import argparse
import ast
import hashlib
import json
from pathlib import Path
import sys
import tokenize

GROUPS = {"current_pipeline", "authoring", "historical", "review_or_reproduction", "test"}


def audit(root, manifest):
    paths = {p.name: p for p in root.glob("*.py") if p.is_file()}
    if manifest.get("schema") != 1 or set(paths) != set(manifest["tools"]):
        raise ValueError("SDK manifest differs from actual Python files")
    if set(manifest["tools"].values()) - GROUPS:
        raise ValueError("unknown SDK category")
    local = {p.stem for p in paths.values()}
    report = []
    external = set()
    for name, path in sorted(paths.items()):
        raw = path.read_bytes()
        with tokenize.open(path) as f:
            source = f.read()
        module = ast.parse(source, filename=name)
        compile(module, name, "exec")
        imports = set()
        for node in ast.walk(module):
            if isinstance(node, ast.Import):
                imports.update(n.name.split(".")[0] for n in node.names)
            elif isinstance(node, ast.ImportFrom) and node.level == 0 and node.module:
                imports.add(node.module.split(".")[0])
        third_party = imports - sys.stdlib_module_names - local - {"__future__"}
        external.update(third_party)
        report.append({"name": name, "group": manifest["tools"][name],
                       "sha256": hashlib.sha256(raw).hexdigest(),
                       "local_imports": sorted(imports & local),
                       "external_imports": sorted(third_party)})
    unknown = external - set(manifest["external_imports"])
    if unknown:
        raise ValueError("undeclared imports: " + ", ".join(sorted(unknown)))
    return {"status": "syntax_and_inventory_passed", "python": sys.version.split()[0],
            "count": len(report), "external_imports": sorted(external), "files": report,
            "note": "Static syntax/import inventory only; not proof of functional or security correctness."}


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--report", type=Path)
    args = p.parse_args()
    root = Path(__file__).resolve().parent
    manifest = json.loads((root/"sdk-manifest.json").read_text(encoding="utf-8"))
    result = audit(root, manifest)
    if args.report:
        with args.report.open("x", encoding="utf-8") as f:
            json.dump(result, f, indent=2)
    print("SDK_AUDIT_OK", result["count"], "Python tools")


if __name__ == "__main__":
    main()
