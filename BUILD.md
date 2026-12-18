# Build #1

This repository publishes source modifications, not a signed APK.
The public overlay has no bundled game data, model catalog or private signing keys.

## Prepare

1. Obtain the original Plops first-person 0.3.2 source archive from
   [the upstream project](https://forge.plops.io/t/diablo-first-person-devilutionx-mod-for-windows).
   The expected SHA-256 is
   `9cae7ba13a467371235a8d3563dd41db27cfc8f0c3424016dcddbc5c39d80857`.
2. Run `python3 prepare.py path/to/Diablo-First-Person-Source-0.3.2.zip engine`.
   The script checks the archive and applies the overlay to a fresh directory.
3. Install JDK 17, Android SDK 35, build tools 35.0.0, NDK 29.0.14206865,
   CMake 3.31.0, gettext and glslang tools. Set Android SDK environment variables.

## Local Android build

```sh
cd engine
bash android-project/gradlew -p android-project :app:assembleRelease
```

The public overlay uses a separate application ID and its own version code.
The default Gradle release configuration uses a local debug signing key for testing.
Use your own signing credentials for any separately authorized release.
The public source snapshot has not yet been compiled as an Android APK.

## Local tests

From the prepared engine directory, compile the portable contract tests with
a C++17 compiler (assertions enabled):

```sh
for t in first_person_world_core_test first_person_scene_test first_person_world_probe_test; do
  c++ -std=c++17 -O2 -ISource "test/$t.cpp" -o "/tmp/$t" && "/tmp/$t" || exit 1
done
```

An optional authorized ARC1 catalog may be placed at
`android-project/app/src/main/static-assets/architecture/local-models.arc`.
Without it the fallback geometry is available; authored catalog placement
requires supplied catalog models. No third-party catalog is distributed.

Before binary redistribution, collect and verify notices and matching source,
including static LGPL library relink materials. See REDISTRIBUTION.md in the prepared tree.
