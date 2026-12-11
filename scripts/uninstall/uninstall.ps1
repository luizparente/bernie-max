# uninstall.ps1 - Removes Bernie Max and the Rescue of Santa Claus (Windows).
#
#   irm https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/uninstall/uninstall.ps1 | iex
#
# (or, from a saved copy:  powershell -ExecutionPolicy Bypass -File uninstall.ps1 [-Path C:\somewhere\bernie-max.exe] [-Purge])
#
# install.ps1 leaves exactly one file, .\bernie-max.exe, in the folder it was run from (and, once you have played, your progress beside it:
# .bernie-max.json). This deletes that .exe. YOUR PROGRESS IS KEPT (stages cleared and money), so building the game again picks up where you left
# off; only -Purge deletes it (BERNIE_MAX_PURGE=1 does the same, for the one-liner). Nothing else was ever put on the machine.

param([string]$Path = '', [switch]$Purge)

$ErrorActionPreference = 'Stop'

$ExeName = 'bernie-max.exe'
$SaveName = '.bernie-max.json'
if (-not $Path) { $Path = if ($env:BERNIE_MAX_OUT) { $env:BERNIE_MAX_OUT } else { Join-Path (Get-Location).Path $ExeName } }
if (Test-Path -LiteralPath $Path -PathType Container) { $Path = Join-Path $Path $ExeName }
$DoPurge = $Purge.IsPresent -or ($env:BERNIE_MAX_PURGE -eq '1')     # only exactly 1: deleting progress is never a guess

function Say($text) { Write-Host $text }

$dir = Split-Path -Parent $Path
$save = Join-Path $dir $SaveName
$removed = $false

# Only a file called bernie-max.exe is ever deleted, and only that one (and, with -Purge, the save beside it).
if ((Split-Path -Leaf $Path) -eq $ExeName -and (Test-Path -LiteralPath $Path -PathType Leaf)) {
    Remove-Item -LiteralPath $Path -Force
    if (Test-Path -LiteralPath "$Path.new") { Remove-Item -LiteralPath "$Path.new" -Force }
    $removed = $true
    Say "Removed $Path"
} else {
    Say "No $ExeName found at $Path (nothing to remove; give its path with -Path to remove another)"
}

if (Test-Path -LiteralPath $save -PathType Leaf) {
    if ($DoPurge) {
        Remove-Item -LiteralPath $save -Force
        Say "Deleted your saved progress ($save)"
    } elseif ($removed) {
        Say "Kept your saved progress in $save (add -Purge to delete it)"
    }
}
