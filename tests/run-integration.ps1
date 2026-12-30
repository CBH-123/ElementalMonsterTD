# Reuse the production CMake/Ninja object files. No game entry point or player saves.
param([switch]$ReuseBuild)
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path (Split-Path $PSScriptRoot -Parent) 'build')
$prior = @($env:SDL_VIDEO_DRIVER,$env:SDL_AUDIO_DRIVER,$env:SDL_RENDER_DRIVER)
try {
    if (!$ReuseBuild) {
        & cmake --build . --parallel 6
        if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
    }
    $obj = 'CMakeFiles/TowerDefencer-Windows.dir'
    $lib = '_deps/SDL3-build/libSDL3.a'
    if (!(Test-Path $obj) -or !(Test-Path $lib)) { throw 'Use MinGW GCC and Ninja with bundled SDL3.' }
    $includes = @('src','src/app','src/core','src/entities','src/game','src/game/combat','src/game/rendering',
        'src/game/scene','src/game/state','src/game/ui','src/render','src/resources','src/shop','src/systems','src/world',
        'external/imgui','external/SDL-release-3.4.2/include','external/json-3.12.0/include') | ForEach-Object { "-I../$_" }
    $objects = Get-ChildItem $obj -Recurse -Filter '*.cpp.obj' |
        Where-Object { $_.Name -ne 'main.cpp.obj' } |
        ForEach-Object { (Resolve-Path -LiteralPath $_.FullName -Relative).Replace('\','/') }
    # Only this test translation unit needs access to Game state for fault injection.
    & g++ '-std=c++20' '-fno-access-control' @includes ../tests/IntegrationRegression.cpp @objects $lib `
        '-Wl,--wrap=SDL_RenderPresent' '-Wl,--wrap=SDL_UpdateTexture' -lgdiplus -lm -lkernel32 -luser32 -lgdi32 `
        -lwinmm -limm32 -lole32 -loleaut32 -lversion -luuid -ladvapi32 -lsetupapi -lshell32 -ldinput8 -o integration-check.exe
    if ($LASTEXITCODE -ne 0) { throw 'Link failed' }
    $env:SDL_VIDEO_DRIVER='dummy'
    $env:SDL_AUDIO_DRIVER='dummy'
    $env:SDL_RENDER_DRIVER='software'
    $failed = $false
    foreach ($arg in @('game','route')) {
        $proc = Start-Process -FilePath (Resolve-Path .\integration-check.exe).Path -ArgumentList $arg -PassThru -WindowStyle Hidden -RedirectStandardOutput "$arg.log" -RedirectStandardError "$arg.err"
        $timeout = if ($arg -eq 'route') { 3500 } else { 30000 }
        if (!$proc.WaitForExit($timeout)) { $proc.Kill(); throw "Timeout in $arg" }
        $proc.WaitForExit()
        Get-Content "$arg.log","$arg.err"
        if ($proc.ExitCode -ne 0) { $failed = $true }
    }
    if ($failed) { throw 'Integration checks failed' }
} finally {
    $env:SDL_VIDEO_DRIVER,$env:SDL_AUDIO_DRIVER,$env:SDL_RENDER_DRIVER = $prior
    Pop-Location
}
