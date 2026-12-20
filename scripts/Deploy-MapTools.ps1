#requires -Version 7.0
<#
.SYNOPSIS
Select the published map compilers for EZ2 Revision in Hammer and Hammer++.
.EXAMPLE
./scripts/Deploy-MapTools.ps1 -EngineDirectory 'D:/Games/EntropyZero2'
.EXAMPLE
./scripts/Deploy-MapTools.ps1 -EngineDirectory 'D:/Games/EntropyZero2' -Restore
#>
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
$bin = Join-Path $engine 'bin'
$source = Join-Path (Split-Path -Parent $PSScriptRoot) 'sp/game/bin'
$configs = @(
    (Join-Path $bin 'GameConfig.txt')
    (Join-Path $bin 'hammerplusplus/hammerplusplus_gameconfig.txt')
)
$tools = @{ BSP = 'vbsp.exe'; Vis = 'vvis.exe'; Light = 'vrad.exe' }
$files = @($tools.Values) + @('vvis_dll.dll', 'vrad_dll.dll')

if (!(Test-Path -LiteralPath "$engine\hl2.exe" -PathType Leaf) -or
    !(Test-Path -LiteralPath "$engine\entropyzero2\gameinfo.txt" -PathType Leaf)) {
    throw "Expected an EZ2 engine directory: $engine"
}
if (Get-Process -Name hammer,hammerplusplus,revision_vbsp,revision_vvis,revision_vrad -ErrorAction SilentlyContinue) {
    throw 'Close Hammer, Hammer++ and the Revision compilers first.'
}

# Treat the generated KeyValues files as bytes. Only the six ASCII paths
# change; comments, line endings and local code page strings round-trip.
$encoding = [Text.Encoding]::GetEncoding(28591)
if ($bin -match '[^\x00-\x7f]') {
    throw 'Use an ASCII engine path for the Source tools.'
}
function Get-CompilerFields([string] $Text, [string] $Path) {
    $profiles = [regex]::Matches($Text, '(?im)^[ \t]*"EZ2 Revision"\s*\{[^{}]*?"Hammer"\s*\{(?<fields>[^{}]*)\}')
    if ($profiles.Count -ne 1) {
        throw "Expected one EZ2 Revision Hammer block in $Path"
    }
    $block = $profiles[0].Groups['fields']
    $fields = @{}
    foreach ($key in $tools.Keys) {
        $entries = [regex]::Matches($block.Value, '(?im)^[ \t]*"' + $key + '"[ \t]+"([^"\r\n]*)"')
        if ($entries.Count -ne 1) {
            throw "Expected one $key field for EZ2 Revision in $Path"
        }
        $value = $entries[0].Groups[1]
        $fields[$key] = @{ Offset = $block.Index + $value.Index; Value = $value.Value }
    }
    return $fields
}

function Set-CompilerPaths {
    $updates = @{}
    foreach ($config in $configs) {
        $text = $encoding.GetString([IO.File]::ReadAllBytes($config))
        $fields = Get-CompilerFields $text $config
        $backup = "$config.revision-original"
        if ($Restore) {
            $original = Get-CompilerFields ($encoding.GetString([IO.File]::ReadAllBytes($backup))) $backup
        } elseif (Test-Path -LiteralPath $backup) {
            throw "Run with -Restore before reinstalling. Backup exists: $backup"
        }
        foreach ($key in ($tools.Keys | Sort-Object { $fields[$_].Offset } -Descending)) {
            $field = $fields[$key]
            $path = Join-Path $bin "revision_$($tools[$key])"
            if ($Restore) {
                if ($field.Value -notin @($path, $original[$key].Value)) {
                    throw "$key was edited in $config. Reconcile with $backup before restoring."
                }
                $path = $original[$key].Value
            }
            $text = $text.Remove($field.Offset, $field.Value.Length).Insert($field.Offset, $path)
        }
        $updates[$config] = $text
    }

    $created = @()
    $changed = @()
    $suffix = ".$([Guid]::NewGuid().ToString('N')).tmp"
    try {
        foreach ($config in $configs) {
            [IO.File]::WriteAllText("$config$suffix", $updates[$config], $encoding)
        }
        if (!$Restore) {
            foreach ($name in $files) {
                $target = Join-Path $bin "revision_$name"
                [IO.File]::Copy((Join-Path $source $name), $target)
                $created += $target
            }
        }
        foreach ($config in $configs) {
            $previous = if ($Restore) { "$config$suffix.old" } else { "$config.revision-original" }
            [IO.File]::Replace("$config$suffix", $config, $previous)
            $changed += @{ Config = $config; Previous = $previous }
        }
    } catch {
        foreach ($item in $changed) {
            [IO.File]::Move($item.Previous, $item.Config, $true)
        }
        foreach ($path in $created) {
            [IO.File]::Delete($path)
        }
        throw
    } finally {
        foreach ($config in $configs) {
            [IO.File]::Delete("$config$suffix")
        }
    }

    if ($Restore) {
        foreach ($name in $files) {
            [IO.File]::Delete((Join-Path $bin "revision_$name"))
        }
        foreach ($config in $configs) {
            [IO.File]::Delete("$config$suffix.old")
            [IO.File]::Delete("$config.revision-original")
        }
    }
    Write-Host "Updated EZ2 Revision compiler paths in $($configs -join ' and ')"
}

$lock = [IO.FileStream]::new("$bin\revision_maptools.lock", [IO.FileMode]::CreateNew, [IO.FileAccess]::Write,
    [IO.FileShare]::None, 4096, [IO.FileOptions]::DeleteOnClose)
try {
    Set-CompilerPaths
} finally {
    $lock.Dispose()
}
