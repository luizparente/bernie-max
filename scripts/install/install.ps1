# install.ps1 - One-click builder for Bernie Max and the Rescue of Santa Claus (Windows 10/11, 64-bit).
#
#   irm https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/install/install.ps1 | iex
#
# (or, from a saved copy:  powershell -ExecutionPolicy Bypass -File install.ps1)
#
# The goal is ONE executable and nothing else: bernie-max.exe, in the folder you run this from. It has Bernie as its icon, it needs no DLL, and the
# game has no asset files (every sprite and sound is made by the code when it starts). No installer, no Start Menu entry, no registry, no PATH edit,
# no administrator rights. Move or delete the .exe whenever you like; your progress is saved beside it (.bernie-max.json).
#
# What it does, with a progress bar:
#   1. downloads a PRIVATE copy of MSYS2 (the compiler, make and SDL2 come from it) into a temporary folder. It never touches an MSYS2 you may have;
#   2. downloads the game's source from GitHub into the same temporary folder and builds it there, linking everything in statically;
#   3. copies the .exe here, then DELETES the temporary folder: the compiler, SDL2, the downloaded source, the build and the logs.
#
# Settings, all optional (environment variables):
#   BERNIE_MAX_OUT   where to put the .exe           (default .\bernie-max.exe; a folder works too)
#   BERNIE_MAX_REPO  the GitHub repository to build  (default luizparente/bernie-max)
#   BERNIE_MAX_REF   the branch or tag to build      (default master)
#   BERNIE_MAX_SRC   a folder with the source to build instead of downloading it
#
# To remove the game: scripts\uninstall\uninstall.ps1.

$ErrorActionPreference = 'Stop'
$ProgressPreference = 'Continue'
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$Repo = if ($env:BERNIE_MAX_REPO) { $env:BERNIE_MAX_REPO } else { 'luizparente/bernie-max' }
$Ref = if ($env:BERNIE_MAX_REF) { $env:BERNIE_MAX_REF } else { 'master' }
$SrcOverride = $env:BERNIE_MAX_SRC
$ExeName = 'bernie-max.exe'
$Target = if ($env:BERNIE_MAX_OUT) { $env:BERNIE_MAX_OUT } else { Join-Path (Get-Location).Path $ExeName }
if (Test-Path -LiteralPath $Target -PathType Container) { $Target = Join-Path $Target $ExeName }
$Packages = 'mingw-w64-ucrt-x86_64-gcc make mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-pkgconf'

function Set-Progress([int]$Percent, [string]$Message) {
    if ($Percent -gt 100) { $Percent = 100 }
    Write-Progress -Activity 'Bernie Max' -Status "$Percent%  $Message" -PercentComplete $Percent
}
function Say($text) { Write-Host "==> $text" -ForegroundColor Cyan }
function Fail($text) { throw "Bernie Max: $text" }

function Remove-Tree([string]$Path) {
    if (Test-Path -LiteralPath $Path) { cmd.exe /c "rd /s /q `"$Path`"" | Out-Null }
}

# Downloads a file, moving the bar from $From to $To as the bytes arrive (when the server says how many there will be).
function Get-File([string]$Url, [string]$Path, [int]$From, [int]$To, [string]$Label) {
    Set-Progress $From $Label
    $request = [Net.HttpWebRequest]::Create($Url)
    $request.UserAgent = 'bernie-max-builder'
    $response = $request.GetResponse()
    try {
        $total = $response.ContentLength
        $source = $response.GetResponseStream()
        $sink = [IO.File]::Create($Path)
        try {
            $buffer = New-Object byte[] 262144
            $done = 0L
            $tick = 0
            while (($n = $source.Read($buffer, 0, $buffer.Length)) -gt 0) {
                $sink.Write($buffer, 0, $n)
                $done += $n
                if (([Environment]::TickCount - $tick) -gt 150) {
                    $tick = [Environment]::TickCount
                    if ($total -gt 0) {
                        $mb = [int]($done / 1MB)
                        Set-Progress ([int]($From + ($To - $From) * $done / $total)) "$Label ($mb of $([int]($total / 1MB)) MB)"
                    }
                }
            }
        } finally { $sink.Dispose(); $source.Dispose() }
    } finally { $response.Dispose() }
    Set-Progress $To $Label
}

# Runs shell commands in MSYS2's UCRT64 environment (through a script file with LF line ends: Windows PowerShell mangles double quotes in the
# arguments it passes to programs). Every output line goes to the log and to $OnLine (which moves the bar). Returns the exit code.
function Invoke-Msys([string]$Bash, [string]$Commands, [scriptblock]$OnLine = $null) {
    $file = Join-Path $Work ('step-' + [Guid]::NewGuid().ToString('N').Substring(0, 8) + '.sh')
    [IO.File]::WriteAllText($file, $Commands.Replace("`r`n", "`n") + "`n")
    $env:MSYSTEM = 'UCRT64'
    $env:CHERE_INVOKING = '1'
    $previous = $ErrorActionPreference
    $ErrorActionPreference = 'Continue'          # a program's stderr lines must not stop the script
    try {
        & $Bash -l ($file.Replace('\', '/')) 2>&1 | ForEach-Object {
            $line = "$_"
            Add-Content -LiteralPath $Log -Value $line
            if ($OnLine) { & $OnLine $line }
        } | Out-Null
        $code = $LASTEXITCODE
    } finally { $ErrorActionPreference = $previous }
    return $code
}

if (-not [Environment]::Is64BitOperatingSystem) { Fail 'this needs 64-bit Windows' }
$TargetDir = Split-Path -Parent $Target
if (-not (Test-Path -LiteralPath $TargetDir -PathType Container)) { Fail "the folder $TargetDir does not exist (choose another place with BERNIE_MAX_OUT)" }

# The working folder has no spaces in its path (MSYS2 does not like them), so it is not under the user's profile name.
$WorkBase = if ($env:PUBLIC) { $env:PUBLIC } else { $env:SystemDrive + '\' }
$Work = Join-Path $WorkBase ('bernie-max-' + [Guid]::NewGuid().ToString('N').Substring(0, 8))
New-Item -ItemType Directory -Path $Work | Out-Null
$Log = Join-Path $Work 'install.log'
Say 'Bernie Max builder (Windows)'
try {
    # ---- 1. A private MSYS2, and in it the compiler, make, pkg-config and SDL2 (a few minutes the first time).
    $Installer = Join-Path $Work 'msys2-installer.exe'
    Get-File 'https://github.com/msys2/msys2-installer/releases/latest/download/msys2-x86_64-latest.exe' $Installer 1 8 'Downloading the build tools'
    $MsysRoot = Join-Path $Work 'msys64'
    Set-Progress 8 'Unpacking the build tools'
    $setup = Start-Process -FilePath $Installer -ArgumentList "in --confirm-command --accept-messages --root `"$($MsysRoot.Replace('\', '/'))`"" -Wait -PassThru
    if ($setup.ExitCode -ne 0) { Fail "the MSYS2 setup failed (exit code $($setup.ExitCode))" }
    Remove-Item -LiteralPath $Installer -Force
    $Bash = Join-Path $MsysRoot 'usr\bin\bash.exe'
    if (-not (Test-Path -LiteralPath $Bash)) { Fail "MSYS2 is not where expected: $Bash" }

    # pacman prints "(12/45) installing name": that is the bar's clock.
    $pacmanBar = {
        param($line)
        if ($line -match '\(\s*(\d+)/(\d+)\)\s+(installing|upgrading)\s+(\S+)') {
            $at = [int]$Matches[1]
            $of = [int]$Matches[2]
            Set-Progress ($script:BarFrom + [int](($script:BarTo - $script:BarFrom) * $at / $of)) "Installing the compiler and SDL2: $($Matches[4]) ($at of $of)"
        }
    }
    $script:BarFrom = 12; $script:BarTo = 18
    Set-Progress 12 'Updating the build tools'
    # The first update may end the shell after updating the core: that is normal, so it is run twice.
    [void](Invoke-Msys $Bash 'pacman --noconfirm -Syu' $pacmanBar)
    $script:BarFrom = 18; $script:BarTo = 22
    [void](Invoke-Msys $Bash 'pacman --noconfirm -Syu' $pacmanBar)
    $script:BarFrom = 22; $script:BarTo = 45
    Set-Progress 22 'Installing the compiler and SDL2'
    if ((Invoke-Msys $Bash "pacman --noconfirm --needed -S $Packages" $pacmanBar) -ne 0) {
        Get-Content -LiteralPath $Log -Tail 30 | Write-Host
        Fail 'the build tools could not be installed (the end of the log is above)'
    }

    # ---- 2. The source.
    $SrcRoot = Join-Path $Work 'src'
    if ($SrcOverride) {
        if (-not (Test-Path -LiteralPath (Join-Path $SrcOverride 'Makefile'))) { Fail "BERNIE_MAX_SRC=$SrcOverride has no Makefile" }
        Set-Progress 46 'Copying the source'
        New-Item -ItemType Directory -Path $SrcRoot | Out-Null
        Get-ChildItem -Force $SrcOverride | Where-Object { $_.Name -notlike 'build*' -and $_.Name -ne '.git' } |
            Copy-Item -Destination $SrcRoot -Recurse -Force
    } else {
        $Zip = Join-Path $Work 'source.zip'
        Get-File "https://github.com/$Repo/archive/$Ref.zip" $Zip 45 48 "Downloading the source from github.com/$Repo"
        Set-Progress 48 'Unpacking the source'
        Expand-Archive -Path $Zip -DestinationPath (Join-Path $Work 'unzipped') -Force
        $Top = Get-ChildItem (Join-Path $Work 'unzipped') -Directory | Select-Object -First 1
        if ($null -eq $Top) { Fail 'the downloaded source is empty' }
        Move-Item -LiteralPath $Top.FullName -Destination $SrcRoot
        Remove-Item -LiteralPath $Zip -Force
    }
    if (-not (Test-Path -LiteralPath (Join-Path $SrcRoot 'Makefile'))) { Fail 'the source has no Makefile' }

    # ---- 3. The build, static: the .exe needs no SDL2.dll and no MinGW DLLs. `make build/bernie-max` is the plain build (the plain `make` also runs
    # the developers' test and coverage gate). The build also paints Bernie into an .ico and links it in as the file's icon; if that step ever fails the
    # game is built again without it (the window still gets Bernie as its icon at run time).
    $env:BERNIE_SRC = $SrcRoot
    $countScript = @'
cd "$(cygpath -u "$BERNIE_SRC")"
echo "TOTAL=$(make -n build/bernie-max CC=gcc CFLAGS=-O2 SDL_LIBS="$(pkg-config --static --libs sdl2)" 2>/dev/null | grep -c ' -c ' || true)"
'@
    $buildScript = @'
set -e
cd "$(cygpath -u "$BERNIE_SRC")"
make -j"$(nproc)" build/bernie-max CC=gcc CFLAGS="-O2" LDFLAGS="-static -s" SDL_LIBS="$(pkg-config --static --libs sdl2)" $BERNIE_MAKE_EXTRA 2>&1
'@
    [void](Invoke-Msys $Bash $countScript)
    $TotalSteps = 1
    $countLine = Select-String -LiteralPath $Log -Pattern '^TOTAL=(\d+)' | Select-Object -Last 1
    if ($countLine) { $TotalSteps = [Math]::Max(1, [int]$countLine.Matches[0].Groups[1].Value) }
    $script:Compiled = 0
    $script:BarFrom = 50; $script:BarTo = 96
    $compileBar = {
        param($line)
        if ($line -match ' -c ') {
            $script:Compiled = [Math]::Min($script:Compiled + 1, $TotalSteps)
            Set-Progress ($script:BarFrom + [int](($script:BarTo - $script:BarFrom) * $script:Compiled / $TotalSteps)) "Building the game ($($script:Compiled) of $TotalSteps)"
        }
    }
    Set-Progress 50 'Building the game'
    $Exe = Join-Path $SrcRoot 'build\bernie-max.exe'
    [void](Invoke-Msys $Bash $buildScript $compileBar)
    if (-not (Test-Path -LiteralPath $Exe)) {
        Say 'The icon step failed; building again without the file icon'
        $env:BERNIE_MAKE_EXTRA = 'APP_ICON='
        [void](Invoke-Msys $Bash $buildScript $compileBar)
    }
    if (-not (Test-Path -LiteralPath $Exe)) {
        Get-Content -LiteralPath $Log -Tail 40 | Write-Host
        Fail 'the build failed (the end of its log is above)'
    }

    # ---- 4. Put the one file here, then clear everything else away.
    Set-Progress 98 'Placing the executable'
    $Staged = "$Target.new"
    Copy-Item -LiteralPath $Exe -Destination $Staged -Force
    Move-Item -LiteralPath $Staged -Destination $Target -Force
    Set-Progress 99 'Removing the temporary build folder'
    Set-Location -LiteralPath $env:SystemDrive\
    Remove-Tree $Work
    Write-Progress -Activity 'Bernie Max' -Completed
    $size = [Math]::Round((Get-Item -LiteralPath $Target).Length / 1MB, 1)
    Write-Host ''
    Say "Bernie Max is ready: $Target"
    Say "It is one executable ($size MB, Bernie as its icon); the temporary build folder, the compiler, the source and the logs are already deleted."
    Say 'Your progress is saved beside it, in .bernie-max.json.'
}
finally {
    Set-Location -LiteralPath $env:SystemDrive\
    Remove-Tree $Work
    Write-Progress -Activity 'Bernie Max' -Completed
}
