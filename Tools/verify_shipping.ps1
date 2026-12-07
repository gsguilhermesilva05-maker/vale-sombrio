$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
$archive = [IO.File]::ReadAllText((Join-Path $projectRoot 'Saved\Logs\ShippingArchivePath.txt')).Trim()
$distribution = $archive
if (-not (Test-Path -LiteralPath (Join-Path $distribution 'VilaSombria.exe'))) { $distribution = Join-Path $archive 'Windows' }
$launcher = Join-Path $distribution 'VilaSombria.exe'
$runtime = Join-Path $distribution 'VilaSombria\Binaries\Win64\VilaSombria-Win64-Shipping.exe'
foreach ($file in @($launcher,$runtime)) { if (-not (Test-Path -LiteralPath $file)) { throw "Arquivo ausente: $file" } }
if (-not (Get-ChildItem -LiteralPath (Join-Path $distribution 'VilaSombria\Content\Paks') -Filter '*.utoc')) { throw 'Conteudo empacotado ausente.' }
if (-not (Test-Path -LiteralPath (Join-Path $distribution 'Engine\Extras\Redist\en-us\vc_redist.x64.exe'))) { throw 'Instalador de pre-requisitos ausente.' }
$desktop = [Environment]::GetFolderPath('Desktop')
$shortcutPath = Join-Path $desktop 'Vila Sombria.lnk'
if (Test-Path -LiteralPath $shortcutPath) { Copy-Item -LiteralPath $shortcutPath -Destination (Join-Path $archive ('AtalhoAnterior_' + (Get-Date -Format 'HHmmss') + '.lnk')) }
$wsh = New-Object -ComObject WScript.Shell
$shortcut = $wsh.CreateShortcut($shortcutPath)
$shortcut.TargetPath = $launcher
$shortcut.WorkingDirectory = $distribution
$shortcut.Description = 'Vila Sombria - Vale Sombrio - Windows 64-bit Shipping'
$shortcut.Save()
$savedShortcut = $wsh.CreateShortcut($shortcutPath)
if ($savedShortcut.TargetPath -ne $launcher) { throw 'Destino do atalho incorreto.' }
Start-Process -FilePath $launcher -WindowStyle Hidden -WorkingDirectory $distribution -ArgumentList '-windowed','-ResX=1280','-ResY=720','-nosplash' | Out-Null
[IO.File]::WriteAllText((Join-Path $projectRoot 'Saved\Logs\ShippingLaunch.json'), (@{launcher=$launcher;runtime=$runtime;shortcut=$shortcutPath;shortcut_target=$savedShortcut.TargetPath;distribution=$distribution} | ConvertTo-Json))
Write-Output "Executavel: $launcher"
Write-Output "Atalho: $shortcutPath"
& (Join-Path $PSScriptRoot 'capture_shipping.ps1')
