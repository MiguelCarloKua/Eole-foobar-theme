@echo off
setlocal DisableDelayedExpansion
title Eole for foobar2000
set "EOLE_FILE=%~f0"
set "EOLE_HERE=%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -Command "$t = [IO.File]::ReadAllText($env:EOLE_FILE); & ([scriptblock]::Create($t.Substring($t.LastIndexOf('#:' + 'start'))))"
echo.
pause
exit /b
#:start
$ErrorActionPreference = 'Stop'; $ProgressPreference = 'SilentlyContinue'
[Net.ServicePointManager]::SecurityProtocol = 'Tls12'
Add-Type -AssemblyName System.IO.Compression.FileSystem
$eole = 'https://github.com/MiguelCarloKua/Eole-foobar-theme/archive/refs/heads/new-look.zip'
$site = 'https://www.foobar2000.org'
$usual = Join-Path $env:APPDATA 'foobar2000-v2'
$temp = $null

function Say($text, $color = 'Gray') { Write-Host "  $text" -ForegroundColor $color }
function Test-64($exe) { # reads from the program itself whether it is the 64-bit one
  if (-not (Test-Path -LiteralPath $exe)) { return $false }
  $f = [IO.File]::OpenRead($exe)
  try { $b = New-Object byte[] 4096; [void]$f.Read($b, 0, 4096); return [BitConverter]::ToUInt16($b, [BitConverter]::ToInt32($b, 60) + 4) -eq 0x8664 } finally { $f.Dispose() }
}
function Wait-Closed {
  while (Get-Process foobar2000 -ErrorAction Ignore) { Say 'foobar2000 is still open. Close it with File > Exit.' Yellow; [void](Read-Host '  Then press Enter') }
}
function Get-Player { # the official installer, from the official site
  $file = '/downloads/foobar2000-x64_v2.26.5.exe'
  try { $m = [regex]::Matches((Invoke-WebRequest "$site/download" -UseBasicParsing).Content, '/downloads/foobar2000-x64_v[\d.]+\.exe'); if ($m.Count) { $file = $m[0].Value } } catch { }
  Say "Downloading foobar2000 from foobar2000.org ..."
  $exe = Join-Path $temp 'foobar2000-setup.exe'
  Invoke-WebRequest "$site$file" -OutFile $exe -UseBasicParsing
  if (-not (Test-64 $exe) -and (Get-Item $exe).Length -lt 3MB) { throw 'foobar2000 could not be downloaded.' }
  $exe
}
function Get-Eole { # the theme with its components; returns the folder with the files
  Say 'Downloading Eole (about 35 MB) ...'
  $zip = Join-Path $temp 'eole.zip'
  Invoke-WebRequest $eole -OutFile $zip -UseBasicParsing
  [IO.Compression.ZipFile]::ExtractToDirectory($zip, (Join-Path $temp 'x'))
  $from = (Get-ChildItem (Join-Path $temp 'x') -Directory | Select-Object -First 1).FullName
  foreach ($n in 'themes/eole/js/JSdrawer.js', 'user-components-x64/foo_uie_jsplitter/foo_uie_jsplitter.dll', 'installer/starter/config.sqlite') { if (-not (Test-Path -LiteralPath (Join-Path $from $n))) { throw 'The download of Eole is not complete. Please try again.' } }
  $from
}
function Copy-Eole($from, $to) { # into the folder with the settings of foobar2000; returns whether it is ready without further steps
  [void][IO.Directory]::CreateDirectory($to)
  $theme = Join-Path (Join-Path $to 'themes') 'eole'
  if (Test-Path -LiteralPath $theme) {
    $kept = Join-Path (Join-Path $to 'themes') ('eole-backup-' + (Get-Date -Format yyyyMMdd-HHmmss))
    Copy-Item -LiteralPath $theme $kept -Recurse
    Say "Your previous version is kept in $kept"
  }
  Say 'Copying the files ...'
  foreach ($n in 'themes', 'user-components-x64', 'milkdrop2') { Copy-Item -LiteralPath (Join-Path $from $n) $to -Recurse -Force }
  # A setup that exists already is never touched
  $start = Join-Path (Join-Path $from 'installer') 'starter'
  $fresh = [bool]$script:unused -or -not (Test-Path -LiteralPath (Join-Path $to 'config.sqlite'))
  $conf = Join-Path $to 'configuration'; $columns = Join-Path $conf 'foo_ui_columns.dll.cfg'
  if ($fresh) { Copy-Item -LiteralPath (Join-Path $start 'config.sqlite') $to -Force }
  if (-not (Test-Path -LiteralPath $columns)) {
    [void][IO.Directory]::CreateDirectory($conf)
    Copy-Item -LiteralPath (Join-Path (Join-Path $start 'configuration') 'foo_ui_columns.dll.cfg') $conf
    if (-not (Test-Path -LiteralPath (Join-Path $to 'wsh-data'))) { Copy-Item -LiteralPath (Join-Path $start 'wsh-data') $to -Recurse }
  }
  $fresh -or [bool]$script:had
}
function Install-Here {
  $dirs = @($env:ProgramW6432, $env:ProgramFiles) | Where-Object { $_ } | ForEach-Object { Join-Path $_ 'foobar2000' }
  foreach ($k in 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Uninstall\foobar2000 (x64)', 'HKLM:\SOFTWARE\foobar2000') { try { $r = Get-ItemProperty -LiteralPath $k -ErrorAction Stop; $dirs += @($r.InstallLocation, $r.InstallDir) | Where-Object { $_ } } catch { } }
  $exe = $dirs | Where-Object { -not (Test-Path -LiteralPath (Join-Path $_ 'portable_mode_enabled')) } | ForEach-Object { Join-Path $_ 'foobar2000.exe' } | Where-Object { Test-64 $_ } | Select-Object -First 1
  Wait-Closed
  $script:had = Test-Path -LiteralPath (Join-Path $usual 'themes/eole/js')
  # its installer leaves a first settings file, so this has to be known before
  $script:unused = -not (Test-Path -LiteralPath (Join-Path $usual 'config.sqlite'))
  if (-not $exe -and -not $had) {
    Say 'The 64-bit foobar2000 was not found. Its own installer opens now.' Yellow
    Say 'Choose the standard installation, and do not start foobar2000 at the end.' Yellow
    Start-Process -FilePath (Get-Player) -Wait
    Wait-Closed
    $exe = Join-Path (Join-Path $env:ProgramFiles 'foobar2000') 'foobar2000.exe'
    if (-not (Test-64 $exe)) { throw 'foobar2000 was not installed in the usual place. Nothing else was changed.' }
  }
  $ready = Copy-Eole (Get-Eole) $usual
  Say ''; Say 'Done.' Green
  if (-not $ready) {
    Say 'This foobar2000 had settings already, so two steps are left for you:' Yellow
    Say '1. Open foobar2000. If it asks, choose Columns UI. Otherwise: File > Preferences > Display.' Yellow
    Say "2. Preferences > Display > Columns UI > Import configuration, and choose" Yellow
    Say "   $(Join-Path $usual 'themes\eole\columnsUI_eole.fcl')" Yellow
  }
  $exe
}
function Install-Portable {
  $dir = Join-Path $env:EOLE_HERE 'foobar2000 Eole'
  Say 'Where should it go? One folder holds everything: the player, Eole and your settings.'
  Say "Press Enter for:  $dir" Cyan
  $typed = "$(Read-Host '  Or type another folder, for example H:\Music player')".Trim().Trim('"')
  if ($typed) { $dir = $typed }
  if (-not [IO.Path]::IsPathRooted($dir)) { throw 'Please type the whole path, with the drive.' }
  $dir = [IO.Path]::GetFullPath($dir).TrimEnd('\')
  $exe = Join-Path $dir 'foobar2000.exe'; $sign = Join-Path $dir 'portable_mode_enabled'
  if (Test-Path -LiteralPath $exe) { if (-not (Test-Path -LiteralPath $sign)) { throw 'There is a foobar2000 in this folder that is not portable. Please choose another folder.' } }
  elseif ((Test-Path -LiteralPath $dir) -and @(Get-ChildItem -LiteralPath $dir -Force).Count) { throw 'This folder is not empty. Please choose a new or an empty one.' }
  Wait-Closed
  if (-not (Test-Path -LiteralPath $exe)) {
    $setup = Get-Player
    Say 'Setting up foobar2000 ...'
    [void][IO.Directory]::CreateDirectory($dir)
    Start-Process -FilePath $setup -ArgumentList "/S /PORTABLE /D=$dir" -Wait
    for ($i = 0; $i -lt 60 -and -not ((Test-Path -LiteralPath $exe) -and (Test-Path -LiteralPath $sign)); $i++) { Start-Sleep -Milliseconds 500 }
    if (-not ((Test-Path -LiteralPath $exe) -and (Test-Path -LiteralPath $sign))) { throw 'foobar2000 could not be set up in this folder.' }
  }
  $script:had = Test-Path -LiteralPath (Join-Path $dir 'profile/themes/eole/js')
  [void](Copy-Eole (Get-Eole) (Join-Path $dir 'profile'))
  Say ''; Say 'Done.' Green
  Say "Start it with:  $exe"
  Say 'You can move or copy the whole folder, also to a USB stick.'
  $exe
}

try {
  Write-Host ''; Write-Host '  Eole for foobar2000' -ForegroundColor White; Write-Host ''
  Say '1  Install or update Eole on this PC'
  Say '2  Make or update a portable copy (player and Eole in one folder)'
  Say '3  Cancel'; Write-Host ''
  do { $pick = "$(Read-Host '  Type 1, 2 or 3')".Trim() } until ($pick -in '1', '2', '3')
  if ($pick -eq '3') { return }
  Write-Host ''
  $temp = Join-Path ([IO.Path]::GetTempPath()) ('eole-setup-' + [Guid]::NewGuid().ToString('N').Substring(0, 8))
  [void][IO.Directory]::CreateDirectory($temp)
  $exe = if ($pick -eq '1') { Install-Here } else { Install-Portable }
  Write-Host ''
  if ($exe -and (Test-Path -LiteralPath $exe) -and "$(Read-Host '  Open foobar2000 now? (y/n)')" -match '^\s*y') { Start-Process -FilePath $exe }
} catch {
  Write-Host ''; Say "It did not work: $($_.Exception.Message)" Red
} finally {
  if ($temp -and (Test-Path -LiteralPath $temp)) { Remove-Item -LiteralPath $temp -Recurse -Force -ErrorAction Ignore }
}
