# Legacy Cricket engineering rules

Applies throughout this repository. Read Docs/GameDesign.md, Docs/Architecture.md and Docs/Roadmap.md before changing scope. Keep these instructions and the affected documents current.

## Protect the project

- Start with git status and inspect relevant diffs. Preserve existing work. Never reset, clean, overwrite user assets, edit installed engine files or change unrelated system settings.
- No spending, paid services or paid APIs. Ask before installing dependencies. Use existing UE 5.9, Visual Studio Community, Python or Blender where appropriate. Keep runtime play offline-capable.
- No automatic pushes. Keep credentials, private reference footage, generated builds, IDE caches and local test output out of version control. Record origin, licence and permitted uses before importing assets. Create original content.
- Keep work scoped. Prefer small reproducible tests over expensive rendering or unnecessary AI calls.

## Simulation integrity

- Keep CricketSimulation independent of rendering, frame time, input, animation, databases and dialogue. Apply resolved deliveries in order through FMatch. Add regression tests for every rule change, including rejected inputs and terminal states.
- Never set a desired winner, script a comeback or bias a result for entertainment. Version future rules, seeds, player snapshots and commands so outcomes can be replayed.
- Humans manage AI teams. Preserve spectator play, optional intervention and timeless cross-era squads without compulsory ageing.
- Never invent historical LPL records. Require traceable sources and explicit review. Keep unknowns unknown and simulated saves separate from verified history.
- Treat 1080p at 60 FPS as a measurement target. Report hardware and frame times before making performance claims.

## Verification on Windows

Use PowerShell from the repository root. Set $Engine to the installed Engine directory. Close the editor normally before rebuilding its DLLs. Prefer a normal incremental build. Capture the baseline before major changes.

```powershell
$Project = (Resolve-Path .\LegacyCricket.uproject).Path
& "$Engine\Build\BatchFiles\Build.bat" LegacyCricketEditor Win64 Development "-Project=$Project" -WaitMutex -NoHotReloadFromIDE
if ($LASTEXITCODE) { throw "Build failed" }
$Report = Join-Path $PWD ("Saved\Tests-" + [guid]::NewGuid())
& "$Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $Project -unattended -nop4 -nosound -NullRHI -nosplash -NoLiveCoding -ExecCmds="Automation RunTests LegacyCricket.Scoring" -TestExit="Automation Test Queue Empty" "-ReportExportPath=$Report" -stdout
if ($LASTEXITCODE) { throw "Editor failed" }
$Results = Get-Content "$Report\index.json" -Raw | ConvertFrom-Json
$Results.tests | Select-Object fullTestPath,state
if ($Results.tests.Count -lt 4 -or ($Results.tests | Where-Object { $_.state -ne "Success" })) { throw "Incomplete or failed suite" }
git diff --check
git status --short
```

Inspect discovery and individual outcomes. A zero exit code alone is insufficient. Report exact targets, errors, warnings, skipped tests, changed files and remaining limits. Distinguish proposals, interfaces, compiled code and tested behavior.
