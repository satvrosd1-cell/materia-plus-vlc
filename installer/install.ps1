# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Materia+ contributors
# Materia+ for VLC - installer
# Installs the Materia+ skin and the patched skins2 engine over an existing
# 64-bit VLC 3.0.x, and sets the recommended VLC settings.
# Everything it changes is recorded so uninstall.ps1 can put it back.
#
# Run Install.cmd (double-click). This script runs as you for the per-user
# part and asks Windows for admin rights once, for the VLC program folder.

param(
    [switch]$Machine,          # internal: elevated part
    [string]$VlcDir,           # internal: VLC folder for the elevated part
    [string]$StateFile         # internal: where the elevated part logs
)

$ErrorActionPreference = 'Stop'
$Here    = Split-Path -Parent $MyInvocation.MyCommand.Path
$Files   = Join-Path $Here 'files'
$AddOns  = Join-Path $Here 'addons'      # optional, not part of the public release
$Version = '1.0.0'

function Say($msg, $color = 'Gray') { Write-Host $msg -ForegroundColor $color }

# --------------------------------------------------------------------------
# Elevated part: VLC program folder
# --------------------------------------------------------------------------
if ($Machine) {
    try {
        $gui    = Join-Path $VlcDir 'plugins\gui'
        $dll    = Join-Path $gui 'libskins2_plugin.dll'
        $backup = "$dll.orig"
        if (-not (Test-Path $backup)) { Copy-Item $dll $backup }        # keep VLC's own engine
        Copy-Item (Join-Path $Files 'libskins2_plugin.dll') $dll -Force

        $skins = Join-Path $VlcDir 'skins'
        if (Test-Path $skins) { Copy-Item (Join-Path $Files 'MateriaPlus.vlt') $skins -Force }

        if (Test-Path (Join-Path $AddOns 'smtc\libwin10smtc_plugin.dll')) {
            Copy-Item (Join-Path $AddOns 'smtc\libwin10smtc_plugin.dll') (Join-Path $VlcDir 'plugins\misc') -Force
        }
        if (Test-Path (Join-Path $AddOns 'pauseclick\libpause_click_plugin.dll')) {
            Copy-Item (Join-Path $AddOns 'pauseclick\libpause_click_plugin.dll') (Join-Path $VlcDir 'plugins\video_filter') -Force
        }

        # rebuild VLC's plugin cache so the new modules are picked up
        $cacheGen = Join-Path $VlcDir 'vlc-cache-gen.exe'
        if (Test-Path $cacheGen) { & $cacheGen (Join-Path $VlcDir 'plugins') | Out-Null }
        'OK' | Set-Content -Path $StateFile -Encoding UTF8
        exit 0
    } catch {
        "ERROR: $($_.Exception.Message)" | Set-Content -Path $StateFile -Encoding UTF8
        exit 1
    }
}

# --------------------------------------------------------------------------
# Helpers
# --------------------------------------------------------------------------
function Find-Vlc {
    foreach ($key in 'HKLM:\SOFTWARE\VideoLAN\VLC', 'HKLM:\SOFTWARE\WOW6432Node\VideoLAN\VLC') {
        $p = (Get-ItemProperty $key -ErrorAction SilentlyContinue).InstallDir
        if ($p -and (Test-Path (Join-Path $p 'vlc.exe'))) { return $p }
    }
    $p = Join-Path $env:ProgramFiles 'VideoLAN\VLC'
    if (Test-Path (Join-Path $p 'vlc.exe')) { return $p }
    return $null
}

function Test-Pe64($path) {
    $fs = [IO.File]::OpenRead($path)
    try {
        $br = New-Object IO.BinaryReader($fs)
        $fs.Position = 0x3C; $pe = $br.ReadInt32()
        $fs.Position = $pe + 4
        return ($br.ReadUInt16() -eq 0x8664)
    } finally { $fs.Dispose() }
}

# vlcrc editing: VLC keeps "key=value" lines (or "#key=default" when unset)
# inside [module] sections; the file is UTF-8 without BOM.
function Get-RcValue([string[]]$lines, [string]$key) {
    foreach ($l in $lines) { if ($l -match "^$([regex]::Escape($key))=(.*)$") { return $Matches[1] } }
    return $null   # not set (default)
}

function Set-RcValue([System.Collections.Generic.List[string]]$lines, [string]$section, [string]$key, $value) {
    $k = [regex]::Escape($key)
    for ($i = 0; $i -lt $lines.Count; $i++) {
        if ($lines[$i] -match "^#?$k=") {
            if ($null -eq $value) { $lines[$i] = "#$key=" } else { $lines[$i] = "$key=$value" }
            return
        }
    }
    if ($null -eq $value) { return }
    $idx = $lines.IndexOf("[$section]")
    if ($idx -lt 0) { $lines.Add(''); $lines.Add("[$section]"); $lines.Add("$key=$value") }
    else { $lines.Insert($idx + 1, "$key=$value") }
}

# --------------------------------------------------------------------------
# Per-user part
# --------------------------------------------------------------------------
Say "Materia+ for VLC $Version - installer" 'Cyan'
Say ''

foreach ($f in 'libskins2_plugin.dll', 'MateriaPlus.vlt') {
    if (-not (Test-Path (Join-Path $Files $f))) { throw "Missing files\$f - extract the whole zip first." }
}
Get-ChildItem $Here -Recurse -File | Unblock-File -ErrorAction SilentlyContinue

$vlc = Find-Vlc
if (-not $vlc) { throw 'VLC was not found. Install VLC 3.0 (64-bit) from videolan.org first.' }
$exe = Join-Path $vlc 'vlc.exe'
$ver = (Get-Item $exe).VersionInfo.ProductVersion
if (-not ($ver -like '3.0*')) { throw "This needs VLC 3.0.x, found $ver." }
if (-not (Test-Pe64 $exe)) { throw 'This needs the 64-bit VLC. Your VLC is 32-bit.' }
Say "VLC $ver found in $vlc"

while (Get-Process vlc -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$vlc*" }) {
    Say 'Please close VLC, then press Enter to continue.' 'Yellow'
    [void](Read-Host)
}

$vlcData  = Join-Path $env:APPDATA 'vlc'
$rcPath   = Join-Path $vlcData 'vlcrc'
$state    = Join-Path $vlcData 'materia-plus-install.json'
New-Item -ItemType Directory -Force $vlcData | Out-Null

# 1) program folder (admin, one UAC prompt)
Say 'Installing the skin engine (Windows will ask for admin rights)...'
$tmp = [IO.Path]::GetTempFileName()
$elevArgs = @('-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', "`"$PSCommandPath`"",
          '-Machine', '-VlcDir', "`"$vlc`"", '-StateFile', "`"$tmp`"")
try { $p = Start-Process powershell.exe -Verb RunAs -Wait -PassThru -WindowStyle Hidden -ArgumentList $elevArgs }
catch { throw 'Admin rights were refused, nothing was changed.' }
$res = (Get-Content $tmp -Raw -ErrorAction SilentlyContinue); Remove-Item $tmp -ErrorAction SilentlyContinue
if ($p.ExitCode -ne 0 -or -not $res -or -not $res.StartsWith('OK')) { throw "Installing into the VLC folder failed. $res" }

# 2) per-user files
$userSkins = Join-Path $vlcData 'skins'
New-Item -ItemType Directory -Force $userSkins | Out-Null
$vlt = Join-Path $userSkins 'MateriaPlus.vlt'
Copy-Item (Join-Path $Files 'MateriaPlus.vlt') $vlt -Force

$luaFiles = @()
if (Test-Path $AddOns) {
    $map = @{
        'autodir\auto_dir_enqueue.lua'              = 'lua\intf'
        'skipper\lua\intf\skipper_intf.lua'         = 'lua\intf'
        'skipper\lua\extensions\super-skipper.lua'  = 'lua\extensions'
    }
    foreach ($src in $map.Keys) {
        $from = Join-Path $AddOns $src
        if (Test-Path $from) {
            $dir = Join-Path $vlcData $map[$src]
            New-Item -ItemType Directory -Force $dir | Out-Null
            Copy-Item $from $dir -Force
            $luaFiles += (Join-Path $dir (Split-Path $from -Leaf))
        }
    }
}

# 3) settings (vlcrc), remembering the previous values
$lines = New-Object 'System.Collections.Generic.List[string]'
if (Test-Path $rcPath) {
    Copy-Item $rcPath "$rcPath.materia-backup-$(Get-Date -Format yyyyMMdd-HHmmss)"
    foreach ($l in [IO.File]::ReadAllLines($rcPath, [Text.Encoding]::UTF8)) { $lines.Add($l) }
}

$gpus = @(Get-CimInstance Win32_VideoController -ErrorAction SilentlyContinue | ForEach-Object Name)
$rtx  = [bool]($gpus | Where-Object { $_ -match 'NVIDIA' -and $_ -match 'RTX' })

$settings = [ordered]@{
    'intf'               = @('core',       'skins2')
    'skins2-last'        = @('skins2',     $vlt)
    'skins2-config'      = @('skins2',     $null)        # old window layout of the previous skin
    'video-title-show'   = @('core',       '0')
    'vout'               = @('core',       'direct3d11')
    'avcodec-hw'         = @('avcodec',    'd3d11va')
}
if ($rtx) { $settings['d3d11-upscale-mode'] = @('direct3d11', 'super') }   # RTX Video Super Resolution

if (Test-Path $AddOns) {
    $extra = @()
    $old = Get-RcValue $lines 'extraintf'
    if ($old) { $extra = $old.Split(':') | Where-Object { $_ } }
    $want = @()
    if (Test-Path (Join-Path $AddOns 'smtc'))       { $want += 'win10smtc' }
    if (Test-Path (Join-Path $AddOns 'pauseclick')) { $want += 'pause_click' }
    if (Test-Path (Join-Path $AddOns 'autodir'))    { $want += 'luaintf{intf=auto_dir_enqueue}' }
    if (Test-Path (Join-Path $AddOns 'skipper'))    { $want += 'luaintf{intf=skipper_intf}' }
    foreach ($w in $want) { if ($extra -notcontains $w) { $extra += $w } }
    $settings['extraintf'] = @('core', ($extra -join ':'))
    if (Test-Path (Join-Path $AddOns 'pauseclick')) {
        $vf = @(); $oldVf = Get-RcValue $lines 'video-filter'
        if ($oldVf) { $vf = $oldVf.Split(':') | Where-Object { $_ } }
        if ($vf -notcontains 'pause_click') { $vf += 'pause_click' }
        $settings['video-filter'] = @('core', ($vf -join ':'))
    }
}

# keep the values from before the FIRST install, so uninstall restores them
$previous = @{}
if (Test-Path $state) {
    $prevState = Get-Content $state -Raw | ConvertFrom-Json
    foreach ($p in $prevState.settings.PSObject.Properties) { $previous[$p.Name] = $p.Value }
}
foreach ($key in $settings.Keys) {
    if (-not $previous.ContainsKey($key)) { $previous[$key] = Get-RcValue $lines $key }
    Set-RcValue $lines $settings[$key][0] $key $settings[$key][1]
}
[IO.File]::WriteAllLines($rcPath, $lines, (New-Object Text.UTF8Encoding($false)))

# 4) Windows graphics preference: run VLC on the high-performance GPU
$gpuKey = 'HKCU:\Software\Microsoft\DirectX\UserGpuPreferences'
if (-not (Test-Path $gpuKey)) { New-Item $gpuKey -Force | Out-Null }
$prevGpu = (Get-ItemProperty $gpuKey -Name $exe -ErrorAction SilentlyContinue).$exe
if (Test-Path $state) { if ($prevState.PSObject.Properties.Name -contains 'gpuPreference') { $prevGpu = $prevState.gpuPreference } }
New-ItemProperty $gpuKey -Name $exe -Value 'GpuPreference=2;' -PropertyType String -Force | Out-Null

[ordered]@{
    version       = $Version
    vlcDir        = $vlc
    vlcrc         = $rcPath
    userSkin      = $vlt
    luaFiles      = $luaFiles
    settings      = $previous
    gpuPreference = $prevGpu
} | ConvertTo-Json -Depth 4 | Set-Content -Path $state -Encoding UTF8

# 5) optional: VLC-Waveform has its own installer
$wf = Get-ChildItem (Join-Path $AddOns 'waveform') -Filter 'VLC-Waveform-Setup-*.exe' -ErrorAction SilentlyContinue | Select-Object -First 1
if ($wf) { Say 'Starting the VLC-Waveform setup...'; Start-Process $wf.FullName -Wait }

Say ''
Say 'Done. Start VLC to use Materia+.' 'Green'
if ($rtx) {
    Say 'RTX Video Super Resolution is enabled in VLC. Check its quality in the NVIDIA App:'
    Say '  System > Video > RTX Video Enhancement > Super Resolution (quality 1-2 is light on the GPU).'
}
Say 'To undo everything, run Uninstall.cmd.'
