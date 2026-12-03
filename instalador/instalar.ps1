$ErrorActionPreference = 'Stop'
$stage = $null
$stagedShortcut = $null
$appMoved = $false
$backup = $null
$previousMoved = $false

try {
    if (-not [Environment]::Is64BitOperatingSystem -or [Environment]::OSVersion.Version.Major -lt 10) {
        throw 'Este pacote requer Windows 10 ou 11 x64.'
    }
    $archive = Join-Path $PSScriptRoot 'jogo.zip'
    if (-not (Test-Path -LiteralPath $archive -PathType Leaf)) {
        throw 'O pacote esta incompleto: jogo.zip nao foi extraido do instalador.'
    }
    $programs = [IO.Path]::GetFullPath((Join-Path $env:LOCALAPPDATA 'Programs'))
    $app = Join-Path $programs 'BancadaDeOtica'
    $exe = Join-Path $app 'BancadaDeOtica.exe'
    $previous = Get-Item -LiteralPath $app -Force -ErrorAction SilentlyContinue
    if ($previous) {
        $versionFile = Join-Path $app 'versao.txt'
        if (-not $previous.PSIsContainer -or ($previous.Attributes -band [IO.FileAttributes]::ReparsePoint) -or
            -not (Test-Path -LiteralPath $exe -PathType Leaf) -or
            -not (Test-Path -LiteralPath $versionFile -PathType Leaf) -or
            (Get-Content -LiteralPath $versionFile -Raw) -notmatch '(?m)^Versao: \d+\.\d+\.\d+\s*$') {
            throw "A pasta existente nao foi reconhecida como instalacao da Bancada de Otica: $app"
        }
        if (Get-Process -Name BancadaDeOtica -ErrorAction SilentlyContinue | Where-Object Path -eq $exe) {
            throw 'Feche a Bancada de Otica antes de atualizar.'
        }
    }
    $desktop = [Environment]::GetFolderPath('DesktopDirectory')
    if (-not $desktop -or -not (Test-Path -LiteralPath $desktop -PathType Container)) {
        throw 'A area de trabalho do usuario nao esta disponivel.'
    }
    $shortcutPath = Join-Path $desktop 'Bancada de Otica.lnk'
    $shell = New-Object -ComObject WScript.Shell
    $replaceShortcut = Test-Path -LiteralPath $shortcutPath
    if ($replaceShortcut -and $shell.CreateShortcut($shortcutPath).TargetPath -ne $exe) {
        throw 'Ja existe um atalho Bancada de Otica na area de trabalho que aponta para outro local.'
    }
    if ([IO.Path]::GetDirectoryName($app) -ne $programs) {
        throw 'Diretorio de instalacao invalido.'
    }

    New-Item -ItemType Directory -Force -Path $programs | Out-Null
    $stage = (New-Item -ItemType Directory -Path (Join-Path $programs ('BancadaDeOtica.instalacao-' + [guid]::NewGuid()))).FullName
    Expand-Archive -LiteralPath $archive -DestinationPath $stage
    foreach ($name in @('BancadaDeOtica.exe', 'cientista.ico', 'versao.txt')) {
        if (-not (Test-Path -LiteralPath (Join-Path $stage $name) -PathType Leaf)) {
            throw "O pacote esta incompleto: $name."
        }
    }

    $packageVersion = Get-Content -LiteralPath (Join-Path $stage 'versao.txt') -Raw
    if ($packageVersion -notmatch '(?m)^Versao: (\d+\.\d+\.\d+)\s*$') {
        throw 'O pacote tem uma versao invalida.'
    }
    $version = $Matches[1]

    $stagedShortcut = Join-Path $desktop ('.BancadaDeOtica-' + [guid]::NewGuid() + '.lnk')
    $shortcut = $shell.CreateShortcut($stagedShortcut)
    $shortcut.TargetPath = $exe
    $shortcut.WorkingDirectory = $app
    $shortcut.IconLocation = (Join-Path $app 'cientista.ico') + ',0'
    $shortcut.Description = 'Bancada de Otica - jogo educacional'
    $shortcut.Save()

    if ($previous) {
        $backup = Join-Path $programs ('BancadaDeOtica.anterior-' + [guid]::NewGuid())
        [IO.Directory]::Move($app, $backup)
        $previousMoved = $true
    }
    [IO.Directory]::Move($stage, $app)
    $stage = $null
    $appMoved = $true
    if ($replaceShortcut) {
        [IO.File]::Replace($stagedShortcut, $shortcutPath, [NullString]::Value)
    } else {
        [IO.File]::Move($stagedShortcut, $shortcutPath)
    }
    $appMoved = $false
    $previousMoved = $false
    if ($backup -and [IO.Path]::GetDirectoryName($backup) -eq $programs) {
        Remove-Item -LiteralPath $backup -Recurse -ErrorAction Continue
    }
    $legacyShortcut = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Bancada de Otica.lnk'
    if ((Test-Path -LiteralPath $legacyShortcut -PathType Leaf) -and $shell.CreateShortcut($legacyShortcut).TargetPath -eq $exe) {
        Remove-Item -LiteralPath $legacyShortcut -ErrorAction Continue
    }
    $uninstallKey = [Microsoft.Win32.Registry]::CurrentUser.CreateSubKey('Software\Microsoft\Windows\CurrentVersion\Uninstall\BancadaDeOtica')
    try {
        $powershell = Join-Path $PSHOME 'powershell.exe'
        $uninstall = Join-Path $app 'remover.ps1'
        $uninstallKey.SetValue('DisplayName', 'Bancada de ' + [char]0x00D3 + 'tica')
        $uninstallKey.SetValue('DisplayVersion', $version)
        $uninstallKey.SetValue('DisplayIcon', (Join-Path $app 'cientista.ico') + ',0')
        $uninstallKey.SetValue('InstallLocation', $app)
        $uninstallKey.SetValue('UninstallString', ('"{0}" -NoProfile -ExecutionPolicy Bypass -File "{1}" -Interactive' -f $powershell, $uninstall))
        $uninstallKey.SetValue('NoModify', 1)
        $uninstallKey.SetValue('NoRepair', 1)
    } finally {
        $uninstallKey.Dispose()
    }
    Write-Host 'Instalacao concluida. Abra Bancada de Otica na area de trabalho.'
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    if ($appMoved) { Remove-Item -LiteralPath $app -Recurse -ErrorAction Continue }
    if ($previousMoved) {
        try { [IO.Directory]::Move($backup, $app) }
        catch { [Console]::Error.WriteLine("Nao foi possivel restaurar a instalacao anterior em $backup. $($_.Exception.Message)") }
    }
    exit 1
} finally {
    if ($stage -and [IO.Path]::GetDirectoryName($stage) -eq $programs) {
        Remove-Item -LiteralPath $stage -Recurse -ErrorAction Continue
    }
    if ($stagedShortcut -and (Test-Path -LiteralPath $stagedShortcut -PathType Leaf)) {
        Remove-Item -LiteralPath $stagedShortcut -ErrorAction Continue
    }
}
