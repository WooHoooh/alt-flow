# Project Rules & MCP Guidelines

## Project Context & Targets
- **Framework:** Geometry Dash mod built with the Geode SDK (C++20 / Cocos2d-x).
- **Supported GD & Geode Versions:**
  - Geometry Dash **2.2081** (Geode v5.x)
  - Geometry Dash **2.2091** (Geode v6.x)
- **Target Platforms:**
  - Windows (`win`)
  - macOS (`mac` — Intel x64 & Apple Silicon ARM64)
  - Android 32-bit (`android32`) & Android 64-bit (`android64`)
  - iOS (`ios` — must remain compatible with both **JIT** and **JIT-less / static hooking** environments)
- **Workflow:** Mobile editing via GitHub; cross-platform builds run via GitHub Actions.

## MCP Tool Usage
1. **Context7:** Always check Geode SDK documentation (`geode-sdk/docs`) before writing `$modify` hooks, `WebRequest` calls, `geode::TextInput`, or Geode v6 APIs (`asp::fs`, reworked keybinds, z-order touch priority) to ensure exact syntax across v5 and v6.
2. **DeepWiki:** Query `geode-sdk/geode` or indexed open-source Geode mods to inspect cross-platform architecture, Cocos2d-x node setups, and iOS JIT-less compatibility patterns.
3. **Exa:** Search public GitHub repositories for real-world C++ Geode/Cocos2d-x code examples and `.github/workflows` matrix setups when DeepWiki lacks coverage.
4. **Perplexity:** Use only for recent Geometry Dash patch notes, platform-specific compiler error lookups, or community troubleshooting.
5. **GitHub:** Keep commits clean and verify `mod.json`, `CMakeLists.txt`, and GitHub Actions workflow files remain aligned across all target platforms before pushing.

## Cross-Platform & iOS JIT-less Coding Standards
- **iOS JIT-less Safety:** Avoid runtime dynamic code generation, raw memory patches (`BytePatch` / manual `mprotect` writes) without fallbacks, or hooks that fail under Geode iOS static patching; stick to standard Geode `$modify` virtual/member hooks wherever possible.
- **Version Compatibility (2.2081 vs. 2.2091):** Use `#if GEODE_COMP_GD_VERSION` or Geode SDK version macros whenever hooking functions or using APIs that changed between Geode v5 (2.2081) and Geode v6 (2.2091).
- **32-bit vs. 64-bit Portability:** Avoid assuming `long` or pointer sizes (`size_t` / `uintptr_t`) are 64-bit so `android32` compiles cleanly without narrowing errors.
- **Platform Guards:** Wrap platform-specific headers or APIs cleanly using `GEODE_IS_WINDOWS`, `GEODE_IS_MACOS`, `GEODE_IS_ANDROID`, `GEODE_IS_ANDROID32`, `GEODE_IS_ANDROID64`, and `GEODE_IS_IOS`.
- **Null Safety:** Always check pointers for `nullptr` when interacting with Cocos2d-x nodes or Geometry Dash layers (`PlayLayer`, `MenuLayer`, etc.).
- **No Guessing:** Never invent GD member offsets, struct layouts, or private Cocos2d-x methods without verifying them via Context7, DeepWiki, or Exa first.
