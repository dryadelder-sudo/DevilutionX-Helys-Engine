param(
    [Parameter(Mandatory=$true)][string]$VcpkgPath,
    [switch]$RequireVulkan,
    [ValidateRange(1,16)][int]$Jobs = 2
)
$ErrorActionPreference = 'Stop'
$sourceRoot = $PSScriptRoot
$buildRoot = Join-Path $sourceRoot 'build'
$toolchain = Join-Path $VcpkgPath 'scripts/buildsystems/vcpkg.cmake'
if (!(Test-Path -LiteralPath $toolchain)) { throw 'VcpkgPath must point to a bootstrapped vcpkg checkout.' }
function Run-CMake { & cmake @args; if ($LASTEXITCODE -ne 0) { throw "CMake failed with exit code $LASTEXITCODE" } }
$graphicsOptions = @()
$cxxFlags = '/MP2'
if ($RequireVulkan) {
    $graphicsOptions += @("-DFP_REQUIRE_VULKAN=ON", "-DDEVILUTIONX_DISABLE_EXCEPTIONS=OFF")
    # Vulkan error handling throws and catches C++ exceptions; retain unwind semantics.
    $cxxFlags += ' /EHsc'
}
Run-CMake -S $sourceRoot -B (Join-Path $buildRoot 'engine') -G 'Visual Studio 17 2022' -A x64 "-DCMAKE_TOOLCHAIN_FILE=$toolchain" -DVCPKG_TARGET_TRIPLET=x64-windows-static -DBUILD_TESTING=ON -DBUILD_ASSETS_MPQ=OFF -DDISABLE_ZERO_TIER=ON -DDISCORD_INTEGRATION=OFF -DDEVILUTIONX_STATIC_SDL2=ON -DDEVILUTIONX_STATIC_SDL_IMAGE=ON -DUSE_GETTEXT_FROM_VCPKG=OFF -DDISABLE_LTO=ON -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded "-DCMAKE_CXX_FLAGS=$cxxFlags" @graphicsOptions
$targets = @("first_person_math_test")
if ($RequireVulkan) { $targets += @("first_person_world_core_test","first_person_scene_test","first_person_world_probe_test","first_person_movement_policy_test","first_person_kayo_mesh_test","first_person_kayo_real_pack_test") }
Run-CMake --build (Join-Path $buildRoot 'engine') --config Release --target @targets -j $Jobs
& (Join-Path $buildRoot 'engine/Release/first_person_math_test.exe')
if ($LASTEXITCODE -ne 0) { throw 'First-person math checks failed.' }
if ($RequireVulkan) {
    Push-Location $sourceRoot
    try {
    foreach ($contract in 'first_person_world_core_test','first_person_scene_test','first_person_world_probe_test','first_person_movement_policy_test','first_person_kayo_mesh_test','first_person_kayo_real_pack_test') {
        & (Join-Path $buildRoot "engine/Release/$contract.exe")
        $exitCode = $LASTEXITCODE
        if ($exitCode -ne 0) { throw "$contract failed with native exit code $exitCode (0x$($exitCode.ToString('X8')))." }
        Write-Output "$contract passed."
    }
    } finally { Pop-Location }
}
# Catch portable contract/header failures before the expensive full engine build.
Run-CMake --build (Join-Path $buildRoot 'engine') --config Release --target devilutionx -j $Jobs
Run-CMake -S (Join-Path $sourceRoot 'tools/windows-launcher') -B (Join-Path $buildRoot 'launcher') -G 'Visual Studio 17 2022' -A x64
Run-CMake --build (Join-Path $buildRoot 'launcher') --config Release
$packageRoot = Join-Path $buildRoot 'Diablo First Person'
New-Item -ItemType Directory -Path $packageRoot -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $buildRoot 'engine/Release/devilutionx.exe') -Destination $packageRoot -Force
Copy-Item -LiteralPath (Join-Path $buildRoot 'launcher/Release/PlayDiabloFirstPerson.exe') -Destination $packageRoot -Force
Copy-Item -LiteralPath (Join-Path $buildRoot 'engine/assets') -Destination $packageRoot -Recurse -Force
Copy-Item -LiteralPath (Join-Path $sourceRoot 'FIRST_PERSON.md'),(Join-Path $sourceRoot 'LICENSE.md') -Destination $packageRoot -Force
if (Test-Path -LiteralPath (Join-Path $sourceRoot 'THIRD-PARTY-NOTICES')) {
    Copy-Item -LiteralPath (Join-Path $sourceRoot 'THIRD-PARTY-NOTICES') -Destination $packageRoot -Recurse -Force
}
Copy-Item -LiteralPath (Join-Path $sourceRoot 'MODIFICATION-NOTICE.txt') -Destination $packageRoot -Force
$noticeDir = Join-Path $packageRoot 'LICENSE'
New-Item -ItemType Directory -Path $noticeDir -Force | Out-Null
Copy-Item -LiteralPath (Join-Path $sourceRoot 'Packaging/resources/LICENSE.HELYS-NOTICE.txt') -Destination $noticeDir -Force
if (Test-Path -LiteralPath (Join-Path $sourceRoot 'HELYS-NOTICES')) {
    Copy-Item -LiteralPath (Join-Path $sourceRoot 'HELYS-NOTICES') -Destination $packageRoot -Recurse -Force
}
if ($RequireVulkan) {
    foreach ($asset in 'houses.bin','housemesh.bin','landmarks.bin','dungeonkit.bin','dungeontex.bin','hellsky.bin') {
        $path = Join-Path $packageRoot "assets/kayo/$asset"
        if (!(Test-Path -LiteralPath $path) -or (Get-Item -LiteralPath $path).Length -eq 0) { throw "Missing Kayo pack: $asset" }
        $sourceHash = (Get-FileHash (Join-Path $sourceRoot "assets/kayo/$asset") -Algorithm SHA256).Hash
        if ((Get-FileHash -LiteralPath $path -Algorithm SHA256).Hash -ne $sourceHash) { throw "Corrupt Kayo pack: $asset" }
    }
}
Write-Output "Ready: $packageRoot"
