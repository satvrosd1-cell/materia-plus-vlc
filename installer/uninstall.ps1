# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Materia+ contributors
# Materia+ for VLC - uninstaller
# Puts back VLC's own skin engine and the settings Materia+ changed.

param(
    [switch]$Machine,
    [string]$VlcDir,
    [string]$StateFile
)

$ErrorActionPreference = 'Stop'
function Say($msg, $color = 'Gray') { Write-Host $msg -ForegroundColor $color }

# --------------------------------------------------------------------------
# Elevated part: VLC program folder
# --------------------------------------------------------------------------
if ($Machine) {
    try {
        $dll = Join-Path $VlcDir 'plugins\gui\libskins2_plugin.dll'
        if (Test-Path "$dll.orig") { Move-Item "$dll.orig" $dll -Force }
        foreach ($f in 'skins\MateriaPlus.vlt',
                       'plugins\misc\libwin10smtc_plugin.dll',
                       'plugins\video_filter\libpause_click_plugin.dll') {
            $p = Join-Path $VlcDir $f
            if (Test-Path $p) { Remove-Item $p -Force }
        }
        $cacheGen = Join-Path $VlcDir 'vlc-cache-gen.exe'
        if (Test-Path $cacheGen) { & $cacheGen (Join-Path $VlcDir 'plugins') | Out-Null }
        'OK' | Set-Content -Path $StateFile -Encoding UTF8
        exit 0
    } catch {
        "ERROR: $($_.Exception.Message)" | Set-Content -Path $StateFile -Encoding UTF8
        exit 1
    }
}

function Set-RcValue([System.Collections.Generic.List[string]]$lines, [string]$key, $value) {
    $k = [regex]::Escape($key)
    for ($i = 0; $i -lt $lines.Count; $i++) {
        if ($lines[$i] -match "^#?$k=") {
            if ($null -eq $value) { $lines[$i] = "#$key=" } else { $lines[$i] = "$key=$value" }
            return
        }
    }
}

Say 'Materia+ for VLC - uninstaller' 'Cyan'
$vlcData = Join-Path $env:APPDATA 'vlc'
$state   = Join-Path $vlcData 'materia-plus-install.json'
if (-not (Test-Path $state)) { throw 'Materia+ does not seem to be installed for this user (no install record found).' }
$s = Get-Content $state -Raw | ConvertFrom-Json

while (Get-Process vlc -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$($s.vlcDir)*" }) {
    Say 'Please close VLC, then press Enter to continue.' 'Yellow'
    [void](Read-Host)
}

# 1) program folder (admin)
Say 'Restoring VLC''s own skin engine (Windows will ask for admin rights)...'
$tmp = [IO.Path]::GetTempFileName()
$elevArgs = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$PSCommandPath`"",
              '-Machine', '-VlcDir', "`"$($s.vlcDir)`"", '-StateFile', "`"$tmp`"")
try { $p = Start-Process powershell.exe -Verb RunAs -Wait -PassThru -WindowStyle Hidden -ArgumentList $elevArgs }
catch { throw 'Admin rights were refused, nothing was changed.' }
$res = (Get-Content $tmp -Raw -ErrorAction SilentlyContinue); Remove-Item $tmp -ErrorAction SilentlyContinue
if ($p.ExitCode -ne 0 -or -not $res -or -not $res.StartsWith('OK')) { throw "Restoring the VLC folder failed. $res" }

# 2) settings back to their values from before the install
if (Test-Path $s.vlcrc) {
    $lines = New-Object 'System.Collections.Generic.List[string]'
    foreach ($l in [IO.File]::ReadAllLines($s.vlcrc, [Text.Encoding]::UTF8)) { $lines.Add($l) }
    foreach ($prop in $s.settings.PSObject.Properties) { Set-RcValue $lines $prop.Name $prop.Value }
    [IO.File]::WriteAllLines($s.vlcrc, $lines, (New-Object Text.UTF8Encoding($false)))
}

# 3) per-user files
foreach ($f in @($s.userSkin) + @($s.luaFiles)) { if ($f -and (Test-Path $f)) { Remove-Item $f -Force } }

# 4) graphics preference
$gpuKey = 'HKCU:\Software\Microsoft\DirectX\UserGpuPreferences'
$exe = Join-Path $s.vlcDir 'vlc.exe'
if ($s.gpuPreference) { New-ItemProperty $gpuKey -Name $exe -Value $s.gpuPreference -PropertyType String -Force | Out-Null }
else { Remove-ItemProperty $gpuKey -Name $exe -ErrorAction SilentlyContinue }

Remove-Item $state -Force
Say 'Materia+ was removed. Your vlcrc backups (vlcrc.materia-backup-*) are kept in %APPDATA%\vlc.' 'Green'
Say 'VLC-Waveform, if installed, has its own uninstaller in Windows Settings > Apps.'
