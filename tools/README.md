# Offline tools

These host-side utilities prepare resources, inspect executable metadata, package the native engine and verify contracts. They do not run on the PSP.

| Tool | Purpose |
| --- | --- |
| [content_pipeline.py](content_pipeline.py) | Inventory and convert supported local inputs |
| [pack_assets.py](pack_assets.py) | Build an authored resource pack |
| [convert_xnb_texture.py](convert_xnb_texture.py) | Convert supported XNB textures |
| [pbp_info.py](pbp_info.py) | Inspect executable identity |
| [embed_xmb.py](embed_xmb.py) | Validate and embed supplied XMB presentation |
| [package_psp.py](package_psp.py) | Create an engine archive and checksum |
| [audit_sdk.py](audit_sdk.py) | Inspect Python source and tool inventory |

Use Python 3.11–3.12; image-specific tools may need Pillow. Read each command's help and use explicit input and output paths. Keep original commercial data outside Git. The [SDK manifest](sdk-manifest.json) documents tool categories and dependencies.

```sh
python3 tools/audit_sdk.py
python3 -m unittest discover -s tools -p 'test_*.py'
```

See [build](../docs/BUILD.md), [assets](../docs/ASSETS.md) and [formats](../docs/FORMATS.md).
