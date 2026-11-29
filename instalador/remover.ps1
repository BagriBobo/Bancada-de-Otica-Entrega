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
    $shortcut = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Bancada de Otica.lnk'
    Remove-Item -LiteralPath $appDirectory.FullName -Recurse
    if (Test-Path -LiteralPath $shortcut -PathType Leaf) {
        $shell = New-Object -ComObject WScript.Shell
        if ($shell.CreateShortcut($shortcut).TargetPath -eq $exe) {
            Remove-Item -LiteralPath $shortcut
        }
    }
    Write-Host 'Jogo removido. Seu recorde foi preservado.'
} catch {
    [Console]::Error.WriteLine($_.Exception.Message)
    exit 1
}
