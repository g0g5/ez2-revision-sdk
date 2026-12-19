<#
.SYNOPSIS
Install the published BSPPack in an EZ2 engine or restore its original DLL.
.EXAMPLE
./scripts/Deploy-BSPPack.ps1 -EngineDirectory 'D:/Bake/EntropyZero2'
.EXAMPLE
./scripts/Deploy-BSPPack.ps1 -EngineDirectory 'D:/Bake/EntropyZero2' -Restore
#>

#requires -Version 7.0
[CmdletBinding()]
param(
    [Parameter(Mandatory)]
    [ValidateNotNullOrEmpty()]
    [string] $EngineDirectory,

    [switch] $Restore
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$engine = (Resolve-Path -LiteralPath $EngineDirectory).ProviderPath
$exe = Join-Path $engine 'hl2.exe'
$dll = Join-Path $engine 'bin/bsppack.dll'
$backup = "$dll.original"
if (-not [IO.File]::Exists($exe) -or -not [IO.File]::Exists((Join-Path $engine 'entropyzero2/gameinfo.txt'))) {
    throw "Expected an EZ2 engine directory containing hl2.exe and entropyzero2/gameinfo.txt: '$engine'."
}
if (Get-Process -Name hl2 -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $exe }) {
    throw "Close '$exe' before changing BSPPack."
}

function Assert-BSPPack([string] $Path) {
    if (-not [IO.File]::Exists($Path)) {
        throw "BSPPack file not found: '$Path'."
    }
    $image = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($Path))
    if (-not $image.Contains('IBSPPACK003')) {
        throw "Missing EZ2 BSPPack interface IBSPPACK003 in '$Path'."
    }
}

# Serialize standalone installs, combined deployments and restores for this engine.
$lock = [IO.FileStream]::new("$dll.lock", [IO.FileMode]::CreateNew, [IO.FileAccess]::Write,
    [IO.FileShare]::None, 4096, [IO.FileOptions]::DeleteOnClose)
try {
    if ($Restore) {
        Assert-BSPPack $backup
        [IO.File]::Move($backup, $dll, $true)
        Write-Host "Restored $dll"
        return
    }

    $source = Join-Path (Split-Path -Parent $PSScriptRoot) 'sp/game/bin/bsppack.dll'
    $stage = "$dll.$([Guid]::NewGuid().ToString('N')).tmp"
    try {
        # Stage both copies beside the target. A failed copy cannot leave a
        # partial backup or truncate the DLL in use.
        [IO.File]::Copy($source, $stage)
        Assert-BSPPack $stage
        if (-not [IO.File]::Exists($backup)) {
            [IO.File]::Copy($dll, "$stage.original")
            Assert-BSPPack "$stage.original"
            [IO.File]::Move("$stage.original", $backup)
        } else {
            Assert-BSPPack $backup
        }
        [IO.File]::Move($stage, $dll, $true)
    } finally {
        [IO.File]::Delete($stage)
        [IO.File]::Delete("$stage.original")
    }
    Write-Host "Deployed $dll; original: $backup"
} finally {
    $lock.Dispose()
}
