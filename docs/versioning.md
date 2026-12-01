# Versioning and releases

NOP-72 uses [Semantic Versioning](https://semver.org/) for public releases:
`MAJOR.MINOR.PATCH`. The first public version was **0.1.0**; the current
patch release is **0.1.1**.

## Sources of truth

A release updates all of these together:

| Where | Field |
|---|---|
| `app/build.gradle.kts` | `versionName` and `versionCode` |
| `CMakeLists.txt` | `project(NOP72 VERSION ...)` |
| `plugin/CMakeLists.txt` | `VERSION ...` for the VST3/standalone |
| Git | annotated tag `vX.Y.Z` |
| `playstore/listing/en-US/release-notes/` | release notes file |

`versionName` is the tag without the leading `v`. `versionCode` is a
monotonically increasing integer that must increase for every Play upload,
even when the version name does not change.

## Release sequence

```bash
# 1. Update the version fields and release notes.
# 2. Run the full test suite.
cmake --build build -j4 && ctest --test-dir build --output-on-failure
cmake --build build-asan -j4 && ctest --test-dir build-asan --output-on-failure
export JAVA_HOME=/home/tkleisas/Apps/android-studio/jbr
./gradlew :app:testDebugUnitTest :app:assembleDebug
cmake --build build-vst3 -j4 && ctest --test-dir build-vst3 --output-on-failure
PLUGINVAL=/path/to/pluginval ./tools/pluginval.sh

# 3. Commit, tag and push.
git add -A
git commit -m "release: 0.1.1"
git tag -a v0.1.1 -m "NOP-72 0.1.1"
git push origin master
git push origin v0.1.1

# 4. Build the signed upload bundle.
./gradlew :app:bundleRelease :app:assembleRelease
```

Create a GitHub release from the tag and attach the APK/AAB/checksums if
desired. The Play upload uses the signed AAB from `playstore/artifacts/`.

## Rules

- Never reuse or move a published tag. Add a new patch version instead.
- Never reuse a `versionCode` in Play Console.
- The upload keystore is secret and lives outside git; back it up.
- Store binaries are build artifacts, not source. Keep them out of git unless
  a release explicitly needs a public APK attachment.
