# Translation Engine Build

## Quick Reproduction (From Scratch)

1. **Init submodules** (CTranslate2 source + Hunspell dictionaries):
   ```powershell
   git submodule update --init --recursive external/CTranslate2
   git submodule update --init external/dictionaries
   ```
   CTranslate2 is pinned to a release tag (currently v4.8.1). The dictionaries submodule is copied into `x64\Release\dictionaries\` automatically via `dictionaries.targets`.
2. **Build CTranslate2** — automatic. The `ctranslate2.targets` file (imported by `yampt.core.vcxproj`) builds the CTranslate2 static lib on the first solution build, when `external/CTranslate2/build/Release/ctranslate2.lib` is missing. It resolves CMake automatically (the CMake bundled with Visual Studio, or `cmake` on PATH) and passes the required flags, including `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` for the old sub-project CMakeLists. Override the CMake executable with the MSBuild property `/p:CTranslate2CMake=path\to\cmake.exe` if needed. To build it manually anyway, invoke the target directly: `msbuild yampt.core\yampt.core.vcxproj /t:BuildCTranslate2 /p:Configuration=Release /p:Platform=x64` (see MSBuild discovery in `../architecture/project-structure.md`).
3. **vcpkg install** — just build the solution in VS, vcpkg manifest mode restores packages automatically using the default `x64-windows` triplet
4. **Download models**:
   ```powershell
   python -m pip install torch transformers ctranslate2 huggingface_hub sentencepiece
   python download_models.py
   ```
5. **Copy DLL** — automatic. Each executable project (`yampt.translator`, `yampt.cli`, `yampt.tests`) copies `ctranslate2.dll` into its output directory via a `CopyCTranslate2Dll` post-build target.
6. **Build solution** in VS (Release x64)
7. **Run** from repo root (so `models/` relative path works)

## VS 18 STL Bug (RESOLVED in v145)

VS 18 (Visual Studio 2026) v144 toolset had internal STL dispatch symbols that could not be resolved at link time:
- `__std_rotate`
- `__std_find_first_not_of_trivial_pos_1`

These were called by abseil (a sentencepiece dependency). This was fixed in the v145 toolset update. The custom triplet workaround is no longer needed.

## vcpkg Triplet

Uses the default `x64-windows` triplet. No custom triplet or overlay-triplets configuration required.

- vcpkg auto-links sentencepiece + abseil — no manual lib listing needed
- Do NOT add abseil libs manually. Do NOT add sentencepiece.lib manually. vcpkg handles it.
- Do NOT set RuntimeLibrary to MultiThreaded. Keep default (/MD).

## CTranslate2

- Git submodule at `external/CTranslate2` (upstream `OpenNMT/CTranslate2`), pinned to a release tag (currently v4.8.1). Init with `git submodule update --init --recursive external/CTranslate2`.
- Built separately via CMake (VS 18 2026 generator, Release, Ruy backend)
- Produces `ctranslate2.dll` + `ctranslate2.lib` at `external/CTranslate2/build/Release/`
- Must copy `ctranslate2.dll` to output dir (`x64/Debug/` or `x64/Release/`) for runtime
- Include paths: `$(SolutionDir)external\CTranslate2\include` and `$(CTranslate2BuildDir)` (default `external\CTranslate2\build`, see `Directory.Build.props`)
- Link: `ctranslate2.lib` with lib dir `$(CTranslate2BuildDir)\Release`

## Model Download

Prerequisites:
```powershell
python -m pip install torch transformers ctranslate2 huggingface_hub sentencepiece
```

Model repos:
- EN→DE: `Helsinki-NLP/opus-mt-en-de`
- EN→PL: `gsarti/opus-mt-tc-en-pl` (not Helsinki-NLP — `opus-mt-en-pl` doesn't exist as standalone)
- EN→FR: `Helsinki-NLP/opus-mt-en-fr`

Script `download_models.py` in repo root:
```python
import ctranslate2
import os
from huggingface_hub import hf_hub_download

models = [
    ("en-de", "Helsinki-NLP/opus-mt-en-de"),
    ("en-pl", "gsarti/opus-mt-tc-en-pl"),
    ("en-fr", "Helsinki-NLP/opus-mt-en-fr"),
]

for lang_pair, repo in models:
    base_dir = f"models/{lang_pair}"
    model_dir = f"{base_dir}/model"
    os.makedirs(base_dir, exist_ok=True)
    converter = ctranslate2.converters.TransformersConverter(repo)
    converter.convert(model_dir, quantization="int8", force=True)
    hf_hub_download(repo, "source.spm", local_dir=base_dir)
    hf_hub_download(repo, "target.spm", local_dir=base_dir)
```

Run: `python download_models.py`

Conversion notes:
- Do NOT use `OpusMTConverter` — it expects Marian format (`decoder.yml`), HuggingFace models use transformers format
- Do NOT use `--model_name` CLI flag — newer ctranslate2 changed to `--model_dir` and expects local path
- Use `TransformersConverter` Python API directly — it downloads + converts in one step

Expected structure:
```
models/
├── en-de/
│   ├── model/       (CTranslate2 model.bin + config)
│   ├── source.spm
│   └── target.spm
├── en-pl/
└── en-fr/
```

## Runtime

- `ctranslate2.dll` must be next to the exe
- `models/` directory must be relative to working directory (or exe location)
- If `translation_engine_t::load()` is not called or model is missing, dict_creator falls back to word-overlap heuristic (original behavior)

## What NOT to Do

- Do NOT mix `/MT` and `/MD` — causes RuntimeLibrary mismatch with vcpkg deps
- Do NOT add abseil .lib files manually to AdditionalDependencies
- Do NOT use `libcpmt.lib` as a workaround

## Fine-Tuning the NLLB Model (GPU)

Requires Python 3.12 (PyTorch CUDA builds don't support 3.14 yet) and an NVIDIA GPU.

### Setup (one-time)

```powershell
py install 3.12
py -3.12 -m pip install torch --index-url https://download.pytorch.org/whl/cu124
py -3.12 -m pip install transformers peft datasets sentencepiece accelerate ctranslate2
```

### Run fine-tuning

```powershell
cd C:\OMEN\Morrowind\yampt
py -3.12 scripts/translation-model/finetune_model.py
```

The script:
1. Reads EN→PL pairs from `data/finetune/*.json` (Windows-1250 encoded)
2. Trains a LoRA adapter on NLLB-600M (~10-15 min on RTX 4070)
3. Merges adapter into base model
4. Converts to CTranslate2 int8 → overwrites `models/nllb-600M/model/`
5. Cleans up temp files from `scripts/translation-model/finetune_tmp/`

After completion, restart yampt.translator to use the updated model.

### Notes
- Training data: all entries from base dicts where `old != new` and `len(old) >= 5`
- Intermediate files go to `scripts/translation-model/finetune_tmp/` (auto-cleaned)
- Re-run any time after accumulating more translations in base dicts
- The script auto-detects GPU; falls back to CPU if unavailable (hours instead of minutes)
