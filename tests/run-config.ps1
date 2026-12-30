$ErrorActionPreference = 'Stop'
Push-Location (Split-Path $PSScriptRoot -Parent)
try {
    foreach ($file in @('src/world/Map.h','src/entities/MonsterTower.h','src/shop/ShopSkin.h','src/core/Config.cpp')) {
        if (!(Test-Path -LiteralPath $file)) { throw "Missing $file. Run this test from the integrated source tree." }
    }
    New-Item -ItemType Directory -Path build -Force | Out-Null
    $includes = @('src/core','src/entities','src/game','src/world','src/shop','external/SDL-release-3.4.2/include','external/json-3.12.0/include') | ForEach-Object { "-I$_" }
    & g++ '-std=c++20' @includes tests/ConfigRegression.cpp src/core/Config.cpp -o build/config-regression.exe
    if ($LASTEXITCODE -ne 0) { throw "Compilation failed" }
    & .\build\config-regression.exe
    if ($LASTEXITCODE -ne 0) { throw "Configuration regression failed" }
} finally {
    Pop-Location
}
