$ErrorActionPreference = 'Stop'

try {
    if (-not [Environment]::Is64BitOperatingSystem -or [Environment]::OSVersion.Version.Major -lt 10) {
        throw 'Este pacote requer Windows 10 ou 11 x64.'
    }
    $programs = [IO.Path]::GetFullPath((Join-Path $env:LOCALAPPDATA 'Programs'))
    $app = Join-Path $programs 'BancadaDeOtica'
    if (Test-Path -LiteralPath $app) {
        throw 'Feche o jogo e remova a instalacao anterior antes de instalar novamente.'
    }
    New-Item -ItemType Directory -Force -Path $programs | Out-Null
    $stage = Join-Path $programs ('BancadaDeOtica.instalacao-' + [guid]::NewGuid())
    Expand-Archive -LiteralPath (Join-Path $PSScriptRoot 'jogo.zip') -DestinationPath $stage
    $stageItem = Get-Item -LiteralPath $stage
    if ($stageItem.Parent.FullName -ne $programs -or [IO.Path]::GetDirectoryName($app) -ne $programs) {
        throw 'Diretorio de instalacao invalido.'
    }
    [IO.Directory]::Move($stageItem.FullName, $app)

    $menu = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs'
    New-Item -ItemType Directory -Force -Path $menu | Out-Null
    $shell = New-Object -ComObject WScript.Shell
    $shortcut = $shell.CreateShortcut((Join-Path $menu 'Bancada de Otica.lnk'))
    $shortcut.TargetPath = Join-Path $app 'BancadaDeOtica.exe'
    $shortcut.WorkingDirectory = $app
    $shortcut.Description = 'Bancada de Otica - jogo educacional'
    $shortcut.Save()
    Write-Host 'Instalacao concluida. Abra Bancada de Otica no menu Iniciar.'
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 1
}
