param([switch] $Interactive)

$ErrorActionPreference = 'Stop'

try {
    $app = [IO.Path]::GetFullPath((Join-Path $env:LOCALAPPDATA 'Programs\BancadaDeOtica'))
    if ((Get-Item -LiteralPath $PSScriptRoot).FullName -ne $app -or
        -not (Test-Path -LiteralPath (Join-Path $app 'versao.txt') -PathType Leaf)) {
        throw 'Execute o removedor a partir da pasta de instalacao da Bancada de Otica.'
    }
    $appDirectory = Get-Item -LiteralPath $app
    if ($appDirectory.Attributes -band [IO.FileAttributes]::ReparsePoint) {
        throw 'A pasta instalada foi redirecionada. Remova os arquivos manualmente.'
    }
    $exe = Join-Path $app 'BancadaDeOtica.exe'
    if (Get-Process -Name BancadaDeOtica -ErrorAction SilentlyContinue | Where-Object Path -eq $exe) {
        throw 'Feche a Bancada de Otica antes de remover.'
    }
    $desktop = [Environment]::GetFolderPath('DesktopDirectory')
    $shortcuts = @(Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Bancada de Otica.lnk')
    if ($desktop) { $shortcuts += Join-Path $desktop 'Bancada de Otica.lnk' }
    $shell = New-Object -ComObject WScript.Shell
    Set-Location -LiteralPath (Split-Path -Parent $app)
    [Environment]::CurrentDirectory = (Get-Location).ProviderPath
    Remove-Item -LiteralPath $appDirectory.FullName -Recurse
    foreach ($shortcut in $shortcuts) {
        if ((Test-Path -LiteralPath $shortcut -PathType Leaf) -and $shell.CreateShortcut($shortcut).TargetPath -eq $exe) {
            Remove-Item -LiteralPath $shortcut
        }
    }
    $uninstallKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\BancadaDeOtica'
    if ((Get-ItemPropertyValue -LiteralPath $uninstallKey -Name InstallLocation -ErrorAction SilentlyContinue) -eq $app) {
        Remove-Item -LiteralPath $uninstallKey
    }
    $message = 'Jogo removido. Seu recorde foi preservado.'
    Write-Host $message
    if ($Interactive) { $null = $shell.Popup($message, 8, 'Bancada de Otica', 64) }
} catch {
    $message = $_.Exception.Message
    [Console]::Error.WriteLine($message)
    if ($Interactive) {
        $shell = New-Object -ComObject WScript.Shell
        $null = $shell.Popup($message, 0, 'Bancada de Otica', 16)
    }
    exit 1
}
