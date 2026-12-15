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
& "$Engine\Binaries\Win64\UnrealEditor-Cmd.exe" $Project -unattended -nop4 -nosound -NullRHI -nosplash -NoLiveCoding -ExecCmds="Automation RunTests LegacyCricket." -TestExit="Automation Test Queue Empty" "-ReportExportPath=$Report" -stdout
if ($LASTEXITCODE) { throw "Editor failed" }
$Results = Get-Content "$Report\index.json" -Raw | ConvertFrom-Json
$Results.tests | Select-Object fullTestPath,state
if ($Results.tests.Count -lt 23 -or ($Results.tests | Where-Object { $_.state -ne "Success" })) { throw "Incomplete or failed suite" }
git diff --check
git status --short
```

Inspect discovery and individual outcomes. A zero exit code alone is insufficient. Report exact targets, errors, warnings, skipped tests, changed files and remaining limits. Distinguish proposals, interfaces, compiled code and tested behavior.

Read Docs/Mission002.md before changing scoring or AI. Route lineup-aware outcomes through FScorebook::Record. Keep the four Genesis tests and the scorebook suite. Autonomous100 regenerates Saved/Scorebook/Sample.md and Batch.csv. Compare the batch after model changes and document version changes. Check Config for automatic Unreal startup writes and preserve any pre-existing user edits.

Read Docs/Mission003.md before changing the ground. Preserve Content/Maps/L_CricketGround.umap. The creation script is for a missing level only. Keep cameras and controls independent of outcome generation. Inspect rendered frames after presentation changes. Headless tests cannot establish graphics quality or frame rate.

Read Docs/Mission004.md before changing physical play. Preserve L_FirstBall as an isolated physical lab. Never sample the statistical outcome provider for physical deliveries. Use centimetres, seconds, kilograms and radians in the solver. Advance only on fixed steps. Leave unsupported outcomes unscored and keep replay read-only. Inspect Saved/FirstBall/Batch.csv and compare results at 30, 60 and 144 Hz input intervals.

Read Docs/Mission005.md before changing live play. Preserve L_LiveBall and both earlier maps. Keep the fast provider out of FLiveBall. Verify physical continuity, match the recorded identities and publish through Commit once at dead ball. Stop and label unsupported events. Check Saved/LiveBall/Batch.csv and the unattended 100-match regression. Treat captures as local evidence. Benchmark independently of frame export.

Read Docs/Mission006.md before changing full matches. Preserve L_FullMatch, the original fixture version and the archived Mission 005 inputs. Keep random draws explicitly sequenced. Use the October 2026 fixture code for new physical games. Reconcile the 11 historical simulation failures, all 100 physical seeds and the statistical suite. Include every failed seed. Record reference data origin and licence, and keep reference data out of player decisions. Preserve captured evidence before regenerating it. Keep skeletal animation downstream of movement and ball adjudication.

Read Docs/Mission007.md and Docs/HumanAssets.md before changing athletes. Preserve L_HumanPlayer and the four previous maps. Keep the default L_FullMatch path available. Use the shared skeleton and confirm imported orientation, gear pivots, LODs and file rights. Run LegacyCricket.Human. before the full suite. Use unique -HumanRun tags for capture and timing runs. Preserve the baseline exports in Saved/Human/Baseline before regenerating test results. Compare the seed 1 rendered ledger and inspect close-up, side-on and field footage. Report sampling and alignment errors separately from match results.
