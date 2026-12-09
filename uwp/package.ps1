# Packages the UWP build (build_xbox.bat) for Xbox One / Xbox Series in Dev Mode. After the Xbox 360 port's
# tools/empaquetar_uwp.ps1 (NFSMW-Recompiled).
#
#   uwp\package.ps1             the package folder in out\build\xbox-uwp\package
#   uwp\package.ps1 -Register   also registers it on this PC, unpacked (needs Windows' developer mode); it starts
#                               from the Start menu, the same app as on the console
#   uwp\package.ps1 -Sign       also makes out\build\xbox-uwp\mostwanted.msix, signed with a certificate of its own
#                               (mostwanted.cer beside it), to install on the console through the Device Portal
#   -ShaderSeed <file>          a shader cache to carry as the seed (none by default; this PC's is
#                               LocalState\shadercache\d3d12\shaders.bin of the registered package)
#
# The package carries no game data. Version: 1.0.<days since 2026>.<minute of the day>, always growing: Windows will
# not register the same version again once the manifest changes, and uninstalling would wipe LocalState (the saves).
param([switch]$Register, [switch]$Sign, [string]$Version = "", [string]$ShaderSeed = "")
$ErrorActionPreference = "Stop"
if (-not $Version) {
  $now = Get-Date
  $days = [int]($now.Date - (Get-Date -Year 2026 -Month 1 -Day 1).Date).TotalDays
  $Version = "1.0.$days.$([int][math]::Floor($now.TimeOfDay.TotalMinutes))"
}

$repo = Split-Path $PSScriptRoot -Parent
$build = Join-Path $repo "out\build\xbox-uwp"
$package = Join-Path $build "package"
$kitsRoot = "C:\Program Files (x86)\Windows Kits\10"
$kitsVersion = (Get-ChildItem (Join-Path $kitsRoot "bin") -Directory | Where-Object Name -like "10.*" |
  Sort-Object Name -Descending | Select-Object -First 1).Name
$kits = Join-Path $kitsRoot "bin\$kitsVersion\x64"
$exe = Join-Path $build "mostwanted.exe"
if (-not (Test-Path $exe)) { throw "No $exe : build first with build_xbox.bat" }

New-Item -ItemType Directory -Force (Join-Path $package "Assets") | Out-Null
Copy-Item $exe $package -Force
# FXC: the Xbox One in UWP goes no further than shader model 5.1 and its driver takes no DXIL, so the SDK's backend
# compiles its shaders to DXBC with D3DCompile; the package carries the compiler
$fxc = Join-Path $kitsRoot "Redist\D3D\x64\d3dcompiler_47.dll"
if (-not (Test-Path $fxc)) { throw "No $fxc (Windows SDK, Redist\D3D)" }
Copy-Item $fxc $package -Force

# Imports a UWP app may not have: the linker takes them (desktop headers, a default library resolves them), but the
# console would not load the executable. Each function imported by name must be in WindowsApp.lib.
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
$llvm = Join-Path $vs "VC\Tools\Llvm\x64\bin"
$windowsApp = Join-Path $kitsRoot "Lib\$kitsVersion\um\x64\WindowsApp.lib"
if ((Test-Path "$llvm\llvm-readobj.exe") -and (Test-Path $windowsApp)) {
  $allowed = New-Object 'System.Collections.Generic.HashSet[string]'
  foreach ($line in (& "$llvm\llvm-nm.exe" $windowsApp 2>$null)) {
    if ($line -match '__imp_(\S+)$') { [void]$allowed.Add($Matches[1]) }
  }
  $byOrdinal = @("WS2_32.dll", "OLEAUT32.dll")
  $skip = '^(MSVCP|VCRUNTIME|api-ms-win-crt-|d3d12\.dll|dxgi\.dll|d3dcompiler_47\.dll|XAudio2_9\.dll)'
  $outside = @()
  $dll = ""
  foreach ($line in (& "$llvm\llvm-readobj.exe" --coff-imports $exe)) {
    if ($line -match '^\s*Name: (\S+)') { $dll = $Matches[1] }
    elseif ($line -match '^\s*Symbol: (\S+)') {
      $symbol = $Matches[1]
      if ($dll -match $skip) { continue }
      if ($symbol -match '^\(\d+\)$') { if ($byOrdinal -notcontains $dll) { $outside += "$dll $symbol" } }
      elseif (-not $allowed.Contains($symbol)) { $outside += "$dll $symbol" }
    }
  }
  if ($outside.Count) { throw "Imports UWP does not have (the console would not load the executable):`n  $($outside -join "`n  ")" }
  Write-Host "Imports: all in WindowsApp.lib"
} else {
  Write-Warning "No llvm-readobj or WindowsApp.lib: the imports are not checked"
}

(Get-Content (Join-Path $PSScriptRoot "AppxManifest.xml") -Raw).Replace("@VERSION@", $Version) |
  Set-Content (Join-Path $package "AppxManifest.xml") -Encoding utf8
$assets = Join-Path $PSScriptRoot "Assets"
if (-not (Test-Path (Join-Path $assets "SplashScreen.png"))) {
  & python -I (Join-Path $PSScriptRoot "make_assets.py")
  if ($LASTEXITCODE -ne 0) { throw "uwp\make_assets.py failed" }
}
Copy-Item (Join-Path $assets "*") (Join-Path $package "Assets") -Force

# The shader cache's seed, only when asked for: the DXBC the D3D12 backend compiled while the game was played on this PC (FXC's output is
# the same on every GPU), read before the console's own cache, so the console compiles only what was never seen here
$seedDir = Join-Path $package "shadercache"
Remove-Item $seedDir -Recurse -Force -ErrorAction SilentlyContinue
if ($ShaderSeed) {
  if (-not (Test-Path $ShaderSeed)) { throw "No shader cache at $ShaderSeed" }
  New-Item -ItemType Directory -Force $seedDir | Out-Null
  Copy-Item $ShaderSeed (Join-Path $seedDir "shaders.bin") -Force
  Write-Host ("Shader cache seed: {0:N0} KB from {1}" -f ((Get-Item $ShaderSeed).Length / 1KB), $ShaderSeed)
}
Write-Host "Package $Version in $package"

if ($Register) {
  Add-AppxPackage -Register (Join-Path $package "AppxManifest.xml") -ForceApplicationShutdown
  $family = (Get-AppxPackage MostWantedBE.Xbox).PackageFamilyName
  Write-Host "Registered. LocalState: $(Join-Path $env:LOCALAPPDATA "Packages\$family\LocalState")"
}

if ($Sign) {
  $msix = Join-Path $build "mostwanted.msix"
  & (Join-Path $kits "makeappx.exe") pack /o /d $package /p $msix | Out-Host
  if ($LASTEXITCODE -ne 0) { throw "makeappx failed" }
  $pfx = Join-Path $build "mostwanted.pfx"
  $cer = Join-Path $build "mostwanted.cer"
  if (-not (Test-Path $pfx)) {
    # the subject must be the manifest's Publisher
    $cert = New-SelfSignedCertificate -Type Custom -Subject "CN=MostWantedBE-Xbox" -KeyUsage DigitalSignature `
      -FriendlyName "Most Wanted BE Recomp (Xbox Dev Mode)" -CertStoreLocation "Cert:\CurrentUser\My" `
      -TextExtension @("2.5.29.37={text}1.3.6.1.5.5.7.3.3", "2.5.29.19={text}")
    $password = ConvertTo-SecureString -String "mostwanted" -Force -AsPlainText
    Export-PfxCertificate -Cert $cert -FilePath $pfx -Password $password | Out-Null
    Export-Certificate -Cert $cert -FilePath $cer | Out-Null
  }
  & (Join-Path $kits "signtool.exe") sign /fd SHA256 /a /f $pfx /p mostwanted $msix | Out-Host
  if ($LASTEXITCODE -ne 0) { throw "signtool failed" }
  Write-Host "Signed: $msix (certificate $cer)"
}
