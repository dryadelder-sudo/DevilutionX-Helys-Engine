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
Run-CMake -S $sourceRoot -B (Join-Path $buildRoot 'engine') -G 'Visual Studio 17 2022' -A x64 "-DCMAKE_TOOLCHAIN_FILE=$toolchain" -DVCPKG_TARGET_TRIPLET=x64-windows-static -DBUILD_TESTING=ON -DDISABLE_ZERO_TIER=ON -DDISCORD_INTEGRATION=OFF -DDEVILUTIONX_STATIC_SDL2=ON -DDEVILUTIONX_STATIC_SDL_IMAGE=ON -DUSE_GETTEXT_FROM_VCPKG=OFF -DDISABLE_LTO=ON -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded "-DCMAKE_CXX_FLAGS=$cxxFlags" @graphicsOptions
$targets = @("first_person_math_test")
if ($RequireVulkan) { $targets += @("first_person_world_core_test","first_person_scene_test","first_person_world_probe_test") }
Run-CMake --build (Join-Path $buildRoot 'engine') --config Release --target @targets -j $Jobs
& (Join-Path $buildRoot 'engine/Release/first_person_math_test.exe')
if ($LASTEXITCODE -ne 0) { throw 'First-person math checks failed.' }
if ($RequireVulkan) {
    foreach ($contract in 'first_person_world_core_test','first_person_scene_test','first_person_world_probe_test') {
        & (Join-Path $buildRoot "engine/Release/$contract.exe")
        $exitCode = $LASTEXITCODE
        if ($exitCode -ne 0) { throw "$contract failed with native exit code $exitCode (0x$($exitCode.ToString('X8')))." }
        Write-Output "$contract passed."
    }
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
Write-Output "Ready: $packageRoot"
