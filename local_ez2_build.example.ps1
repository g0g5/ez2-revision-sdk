<#
.SYNOPSIS
Build the four mod DLLs and BSPPack. Deploy BSPPack only with -EngineDirectory.
.EXAMPLE
./local_ez2_build.ps1
Build Publish without PDBs and deploy to the default Steam mod.
.EXAMPLE
./local_ez2_build.ps1 -Configuration Debug -GameDirectory 'D:/Bake/ez2_revision' -EngineDirectory 'D:/Bake/EntropyZero2'
Build Debug and deploy to the specified mod and engine.
#>

#requires -Version 7.0
[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release', 'Publish')]
    [string] $Configuration = 'Publish',

    [ValidateNotNullOrEmpty()]
    [string] $GameDirectory = 'C:/Program Files (x86)/Steam/steamapps/sourcemods/ez2_revision',

    [ValidateNotNullOrEmpty()]
    [string] $EngineDirectory
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$gameRoot = (Resolve-Path -LiteralPath $GameDirectory).ProviderPath
if (-not (Test-Path -LiteralPath (Join-Path $gameRoot 'gameinfo.txt') -PathType Leaf)) {
    throw "No gameinfo.txt in mod directory '$gameRoot'."
}

$dllNames = 'client.dll', 'server.dll', 'game_shader_dx9.dll', 'discord-rpc.dll'
$sourceBin = Join-Path $PSScriptRoot 'sp/game/mod_ez2/bin'
$destinationBin = Join-Path $gameRoot 'bin'
$packSource = Join-Path $PSScriptRoot 'sp/game/bin/bsppack.dll'
$buildScript = Join-Path $PSScriptRoot 'build.ps1'
$buildDirectory = Join-Path $PSScriptRoot 'build'
[IO.Directory]::CreateDirectory($buildDirectory) | Out-Null

# All configurations share the mod and tool output directories.
$buildLock = [IO.File]::Open(
    (Join-Path $buildDirectory 'local_ez2_build.lock'),
    [IO.FileMode]::OpenOrCreate, [IO.FileAccess]::ReadWrite, [IO.FileShare]::None
)
try {
    & $buildScript -Game EZ2 -Configuration $Configuration -Group shaders `
        -Target client_ez2, server_ez2, game_shader_dx9_ez2, bsppack
    if ($LASTEXITCODE -ne 0) {
        throw "EZ2 build failed with exit code $LASTEXITCODE."
    }

    $sources = foreach ($name in $dllNames) { Join-Path $sourceBin $name }
    foreach ($source in $sources + $packSource) {
        if (-not (Test-Path -LiteralPath $source -PathType Leaf)) {
            throw "Build output missing: $source"
        }
    }

    [IO.Directory]::CreateDirectory($destinationBin) | Out-Null
    # Stage on the destination volume so each mod DLL replacement is a rename.
    $stage = Join-Path $destinationBin ('.local-ez2-' + [Guid]::NewGuid().ToString('N'))
    [IO.Directory]::CreateDirectory($stage) | Out-Null
    $published = [Collections.Generic.List[object]]::new()
    $keepStage = $false
    $activePath = $destinationBin

    try {
        $files = foreach ($name in $dllNames) {
            $destination = Join-Path $destinationBin $name
            $activePath = $destination
            $incoming = Join-Path $stage $name
            $backup = Join-Path $stage ($name + '.previous')
            $hadOriginal = [IO.File]::Exists($destination)

            [IO.File]::Copy((Join-Path $sourceBin $name), $incoming)
            if ($hadOriginal) {
                [IO.File]::Copy($destination, $backup)
            }

            [pscustomobject]@{
                Destination = $destination
                Incoming = $incoming
                Backup = $backup
                HadOriginal = $hadOriginal
            }
        }

        foreach ($file in $files) {
            $activePath = $file.Destination
            [IO.File]::Move($file.Incoming, $file.Destination, $file.HadOriginal)
            $published.Add($file)
        }

        if ($EngineDirectory) {
            # Deploy last so an engine failure also rolls back the mod DLLs.
            $activePath = $EngineDirectory
            & (Join-Path $PSScriptRoot 'scripts/Deploy-BSPPack.ps1') -EngineDirectory $EngineDirectory
        }
    } catch {
        $publishError = $_
        $restoreErrors = [Collections.Generic.List[string]]::new()
        $published.Reverse()
        foreach ($file in $published) {
            try {
                if ($file.HadOriginal) {
                    [IO.File]::Move($file.Backup, $file.Destination, $true)
                } else {
                    [IO.File]::Delete($file.Destination)
                }
            } catch {
                $restoreErrors.Add($_.Exception.Message)
            }
        }

        if ($restoreErrors.Count) {
            $keepStage = $true
            throw "Deployment failed at '$activePath': $($publishError.Exception.Message) Restore failed: $($restoreErrors -join ' ') Backups: $stage"
        }
        throw "Deployment failed at '$activePath': $($publishError.Exception.Message)"
    } finally {
        if (-not $keepStage) {
            Get-ChildItem -LiteralPath $stage -File -Force | Remove-Item -Force
            [IO.Directory]::Delete($stage)
        }
    }

    Write-Host "Deployed $($dllNames -join ', ') to $destinationBin"
    if (-not $EngineDirectory) {
        Write-Host "Built $packSource (use -EngineDirectory to deploy it)"
    }
} finally {
    $buildLock.Dispose()
}
