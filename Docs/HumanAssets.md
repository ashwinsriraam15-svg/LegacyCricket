# Human player asset inventory

- MakeHuman Team, [base.obj](https://github.com/makehumancommunity/makehuman/blob/master/makehuman/data/3dobjs/base.obj), [CC0 1.0](https://github.com/makehumancommunity/makehuman/blob/master/LICENSE.md). May modify, use commercially and redistribute. Use only mesh data for the clothed fictional characters. No MakeHuman application code. Cache the input under Saved/Human.
- Legacy Cricket original procedural rig, kit, hair, materials and animation code created for this project. Use in the game and project tools. No third-party footage, likeness, team logo or animation data.

## Rebuild

Input SHA-256 8E761E6624B8F54536409135D1636DA63B32486A90D4897F84E121D144F6FB4C. The September 2020 CC0 header identifies Data Collection AB, Joel Palmius and Jonas Hauquier. Only the head region of the body group is retained. No likeness or license for a real player is implied.

Tools/Athlete.py in Blender 5.3 background mode reads Saved/Human/base.obj, builds the clothed models in centimetres and writes Field, Bat and Keeper Blender sources plus SK_*.fbx to the same ignored folder. The saved Unreal assets are sufficient for playback. Use Tools/ImportAthlete.py with the Unreal Python commandlet, PythonScriptPlugin and EditorScriptingUtilities enabled and Interchange.FeatureFlags.Import.FBX=False for the legacy FBX factory. AllowCommandletRendering is needed for first creation of M_Kit. The script skips existing meshes, generates a shared skeleton from the first import and requests one reduced LOD. Preserve user edits and stage replacement assets separately. Tools/CreateHuman.py creates a missing level only.

## Reference to motion workflow

1. Record rights owner, consent, permitted transformations, game distribution, source and expiry before importing any footage. Keep private video and raw tracks outside Git.
2. Calibrate frame rate, lens, pitch axes and scale. Track joints, bat, ball and ground landmarks from multiple angles where available. Mark occlusions and confidence. Avoid guessing hidden frames as measured data.
3. Clean curves and contacts in Blender. Fit neutral proportions, shoulder rotation, foot locks, wrists and grip. Check against held-out angles. Export an action with named landing, release, contact and recovery markers.
4. Map source chains onto a target rig with IK Rig and a retarget pose. Inspect reach, mirror conventions and planted feet. Blend by action family and player profile. Add hand and foot constraints after retargeting.
5. Resample against recorded simulation timestamps. Quantify endpoint and timing errors, inspect side and close views, and run unchanged ledger comparisons. A measured change to delivery mechanics needs a separate versioned simulation proposal and validation.
