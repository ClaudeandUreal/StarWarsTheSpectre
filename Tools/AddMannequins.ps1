# Copies Epic's mannequin characters from the local engine installation into the project.
# They are optional: without them, characters are drawn as simple shapes. They are not in the repository because
# Epic's licence does not allow publishing engine content on its own. Close the editor before running this.

param([string]$EnginePath)

$ErrorActionPreference = 'Stop'
$project = Split-Path -Parent $PSScriptRoot

if (-not $EnginePath) {
    $version = (Get-Content (Join-Path $project 'StarWarsTheSpectre.uproject') -Raw | ConvertFrom-Json).EngineAssociation
    $registered = @(
        (Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\$version" -ErrorAction SilentlyContinue).InstalledDirectory
        (Get-ItemProperty 'HKCU:\Software\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue).$version
        "$env:USERPROFILE\Epic Games\UE_$version"
        "$env:ProgramFiles\Epic Games\UE_$version"
    )
    $EnginePath = $registered | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1
}
if (-not $EnginePath) { throw 'Unreal Engine was not found. Pass its folder with -EnginePath.' }

$source = Join-Path $EnginePath 'Templates\TemplateResources\High\Characters\Content\Mannequins'
if (-not (Test-Path $source)) { throw "The mannequins are not in this engine installation: $source" }

$target = Join-Path $project 'Content\Characters\Mannequins'
if (Test-Path $target) {
    Write-Host "Already there: $target"
    exit 0
}
New-Item -ItemType Directory -Force (Split-Path -Parent $target) | Out-Null
Copy-Item -Recurse $source $target
Write-Host "Copied the mannequins to $target"
