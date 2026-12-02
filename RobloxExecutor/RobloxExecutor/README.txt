═══════════════════════════════════════════════════
 RobloxExecutor — Build Guide
═══════════════════════════════════════════════════

STEP 1 — Install Visual Studio 2022 Community (free)
  https://visualstudio.microsoft.com/vs/community/
  During install, check: "Desktop development with C++"

─────────────────────────────────────────────────
STEP 2 — Get ImGui (required by Payload)
  1. Go to: https://github.com/ocornut/imgui
  2. Click Code → Download ZIP
  3. From the ZIP, copy these files into deps\imgui\:
       imgui.h
       imgui.cpp
       imgui_draw.cpp
       imgui_tables.cpp
       imgui_widgets.cpp
       imgui_internal.h
       imconfig.h
       imstb_rectpack.h
       imstb_textedit.h
       imstb_truetype.h
  4. From the ZIP folder "backends\", copy into deps\imgui\backends\:
       imgui_impl_dx11.h
       imgui_impl_dx11.cpp
       imgui_impl_win32.h
       imgui_impl_win32.cpp

─────────────────────────────────────────────────
STEP 3 — Get MinHook (required by Payload)
  1. Go to: https://github.com/TsudaKageyu/minhook
  2. Click Code → Download ZIP
  3. Copy include\MinHook.h  →  deps\minhook\include\MinHook.h
  4. Build MinHook in x64 Release, copy MinHook.x64.lib
         →  deps\minhook\lib\MinHook.x64.lib
     (Or download prebuilt from the Releases page)

─────────────────────────────────────────────────
STEP 4 — Allow PowerShell scripts (one-time)
  Open PowerShell as Admin and run:
    Set-ExecutionPolicy -Scope CurrentUser RemoteSigned

─────────────────────────────────────────────────
STEP 5 — Build

  Open RobloxExecutor.sln in Visual Studio 2022.

  Build order (important):
    1. Right-click "Payload"         → Build
    2. Right-click "RobloxExecutor"  → Build

  Or use Build → Batch Build → check both → Build.

  Output: output\RobloxExecutor.exe  (self-contained)

─────────────────────────────────────────────────
STEP 6 — Fill offsets before running

  Open Payload\luau_bypass.hpp
  Fill in the five constexpr values:
    kRLuaState, kLuaLLoadBuffer, kLuaPCall,
    kLuaGetField, kLuaSetTop

  How to find them: see README_OFFSETS.txt

─────────────────────────────────────────────────
STEP 7 — Use

  Run output\RobloxExecutor.exe
  Click "Inject (wait for Roblox)" before launching Roblox,
    OR click "Attach Now" if Roblox is already running.
  Press INSERT in-game to toggle the script editor.

═══════════════════════════════════════════════════
 Folder layout after setup
═══════════════════════════════════════════════════

RobloxExecutor\
├── RobloxExecutor.sln
├── resource.h
├── resources.rc
├── Launcher\
│   ├── RobloxExecutor.vcxproj
│   ├── main.cpp
│   ├── window.hpp / .cpp
│   ├── injector.hpp
│   └── embed.hpp
├── Payload\
│   ├── Payload.vcxproj
│   ├── dllmain.cpp
│   ├── executor.hpp / .cpp
│   ├── luau_bypass.hpp / .cpp   ← fill offsets here
│   └── scheduler.hpp / .cpp
├── UI\
│   ├── ui.hpp / ui.cpp
├── deps\
│   ├── imgui\          ← paste ImGui files here
│   │   └── backends\
│   └── minhook\
│       ├── include\
│       └── lib\
├── cmake\
│   └── EmbedDll.ps1
└── output\             ← RobloxExecutor.exe lands here
