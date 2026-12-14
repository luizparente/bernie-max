# update.ps1 - Updates Bernie Max and the Rescue of Santa Claus to the latest version (Windows).
#
#   irm https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/update/update.ps1 | iex
#
# (or, from a saved copy:  powershell -ExecutionPolicy Bypass -File update.ps1 [-Path C:\somewhere\bernie-max.exe])
#
# All it does:
#   1. removes the current program (.\bernie-max.exe), KEEPING your saved progress and settings (.bernie-max.json);
#   2. installs the latest version of the game: it runs install.ps1 from the same repository and branch, which builds the
#      one .exe in a temporary folder and deletes everything else.
#
# The old program is only set aside, not deleted, until the new one is built: if anything goes wrong (no network, a build
# error, Ctrl-C) it is put back and nothing is lost. With no game in the folder this is simply an install.
#
# Settings, all optional (environment variables, the same as install.ps1's):
#   BERNIE_MAX_OUT   the .exe to replace and where the new one goes (default .\bernie-max.exe; -Path does the same)
#   BERNIE_MAX_REPO  the GitHub repository to build   (default luizparente/bernie-max)
#   BERNIE_MAX_REF   the branch or tag to build       (default master)
#   BERNIE_MAX_SRC   a folder with the source to build instead of downloading it

param([string]$Path = '')

$ErrorActionPreference = 'Stop'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$Repo = if ($env:BERNIE_MAX_REPO) { $env:BERNIE_MAX_REPO } else { 'luizparente/bernie-max' }
$Ref = if ($env:BERNIE_MAX_REF) { $env:BERNIE_MAX_REF } else { 'master' }
$SrcOverride = $env:BERNIE_MAX_SRC
$ExeName = 'bernie-max.exe'
$SaveName = '.bernie-max.json'
if (-not $Path) { $Path = if ($env:BERNIE_MAX_OUT) { $env:BERNIE_MAX_OUT } else { Join-Path (Get-Location).Path $ExeName } }
if (Test-Path -LiteralPath $Path -PathType Container) { $Path = Join-Path $Path $ExeName }

function Say($text) { Write-Host $text }

# The latest install.ps1, as text: it is run as a script block, as `irm | iex` runs it, so no execution policy gets in the way.
# Fetched before anything is touched: an update that cannot even start must not remove the game.
function Get-Installer {
    if ($SrcOverride) {
        $file = Join-Path $SrcOverride 'scripts\install\install.ps1'
        if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Bernie Max: no scripts\install\install.ps1 in $SrcOverride" }
        return [IO.File]::ReadAllText($file)
    }
    $url = "https://raw.githubusercontent.com/$Repo/$Ref/scripts/install/install.ps1"
    try { $text = (Invoke-WebRequest -UseBasicParsing -Uri $url).Content } catch { throw "Bernie Max: could not download $url ($($_.Exception.Message))" }
    if ($text -is [byte[]]) { $text = [Text.Encoding]::UTF8.GetString($text) }
    if (-not $text -or $text -notmatch 'Bernie Max') { throw "Bernie Max: what was downloaded from $url is not the installer" }
    return $text
}

$installer = Get-Installer
$dir = Split-Path -Parent $Path
$save = Join-Path $dir $SaveName
$aside = $null
$finished = $false
$oldOut = $env:BERNIE_MAX_OUT

try {
    # Only a file called bernie-max.exe is ever removed, and the save beside it is never touched.
    if ((Split-Path -Leaf $Path) -eq $ExeName -and (Test-Path -LiteralPath $Path -PathType Leaf)) {
        $aside = Join-Path ([IO.Path]::GetTempPath()) ("bernie-max-update-" + [Guid]::NewGuid().ToString('N') + '.exe')
        Move-Item -LiteralPath $Path -Destination $aside -Force
        Say "Removed the current program ($Path)"
    } else {
        Say "No $ExeName found at $Path`: installing it"
    }
    if (Test-Path -LiteralPath $save -PathType Leaf) { Say "Keeping your saved progress and settings ($save)" }

    $env:BERNIE_MAX_OUT = $Path
    & ([scriptblock]::Create($installer))
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { throw 'Bernie Max: the installer did not leave the new program' }
    $finished = $true
    Say "Updated: $Path"
} finally {
    $env:BERNIE_MAX_OUT = $oldOut
    if ($aside -and (Test-Path -LiteralPath $aside -PathType Leaf)) {
        if (-not $finished) {
            Move-Item -LiteralPath $aside -Destination $Path -Force
            Write-Host "Your previous version is back in place: $Path"
        } else {
            Remove-Item -LiteralPath $aside -Force
        }
    }
}
