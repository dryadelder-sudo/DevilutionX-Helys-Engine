# DevX - Helys Engine 0.1 (Build #1)

This repository publishes source modifications, not a signed APK.
The public overlay includes the attributed CC BY-NC 4.0 clay geometry catalog,
but no proprietary game data or private signing keys.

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

The public application ID is `org.helys.engine`, versionName is `0.1`,
and versionCode is `1`. Production builds use the permanent release certificate
in [signing/DevX-Helys-Engine-public-signing-cert.pem](signing/DevX-Helys-Engine-public-signing-cert.pem).
Subsequent public releases must retain the application ID and signing identity
and increment versionCode. The first public installation is separate from
private preview installations. Local Gradle builds use a debug key unless
separately signed; they cannot update a production-signed installation.

## Local tests

From the prepared engine directory, compile the portable contract tests with
a C++17 compiler (assertions enabled):

```sh
for t in first_person_world_core_test first_person_scene_test first_person_world_probe_test; do
  c++ -std=c++17 -O2 -ISource "test/$t.cpp" -o "/tmp/$t" && "/tmp/$t" || exit 1
done
```

The supplied ARC1 catalog is installed by prepare.py at
`android-project/app/src/main/static-assets/architecture/local-models.arc` and
packaged through the Android static-assets source set. It contains 13 meshes
and 30,300 triangles; the accompanying attribution and license must remain.
SHA-256: `21a4867cf0da10ef3963475f2a750883287f98d19b4941e099d2f73826fcc8e6`.
Fallback geometry remains available when no valid catalog is supplied.

Before binary redistribution, collect and verify notices and matching source,
including static LGPL library relink materials. See REDISTRIBUTION.md in the prepared tree.

## Build status

Build #1 (0.1) has passed Android ARM64 compilation and signed-package checks.
The exact built source is pinned at [`build-1`](../../tree/build-1), commit
`7443054e826a749215983b3ccfc94641b211d40a`.
On-device validation is pending; a public binary is not yet published.
