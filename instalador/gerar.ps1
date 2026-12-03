param(
    [Parameter(Mandatory)] [string] $ReleaseDir,
    [Parameter(Mandatory)] [string] $VCRuntime,
    [Parameter(Mandatory)] [string] $OutputDir,
    [Parameter(Mandatory)] [ValidatePattern('^\d+\.\d+\.\d+$')] [string] $Version,
    [Parameter(Mandatory)] [string] $Commit
)

$ErrorActionPreference = 'Stop'
if ($Commit -notmatch '^[0-9a-f]{40}$') { throw 'Informe o hash completo do commit.' }
$release = (Get-Item -LiteralPath $ReleaseDir).FullName
$runtime = (Get-Item -LiteralPath $VCRuntime).FullName
$output = (New-Item -ItemType Directory -Path $OutputDir).FullName
$payload = (New-Item -ItemType Directory -Path (Join-Path $output 'payload')).FullName
$assets = (New-Item -ItemType Directory -Path (Join-Path $payload 'assets')).FullName
$sounds = (New-Item -ItemType Directory -Path (Join-Path $assets 'audio')).FullName
$fonts = (New-Item -ItemType Directory -Path (Join-Path $assets 'fonts')).FullName

foreach ($name in @('BancadaDeOtica.exe', 'allegro-5.2.dll', 'allegro_image-5.2.dll',
        'allegro_font-5.2.dll', 'allegro_ttf-5.2.dll', 'allegro_audio-5.2.dll',
        'allegro_acodec-5.2.dll', 'allegro_primitives-5.2.dll')) {
    Copy-Item -LiteralPath (Join-Path $release $name) -Destination $payload
}
Copy-Item -LiteralPath $runtime -Destination (Join-Path $payload 'vcruntime140.dll')
Copy-Item -LiteralPath (Join-Path $release 'assets\cientista.png') -Destination $assets
Copy-Item -LiteralPath (Join-Path $release 'assets\bancada-arte.png') -Destination $assets
Copy-Item -LiteralPath (Join-Path $release 'CREDITOS.md') -Destination $payload
foreach ($name in @('Inter.ttf', 'Rajdhani-SemiBold.ttf', 'Inter-OFL.txt', 'Rajdhani-OFL.txt')) {
    Copy-Item -LiteralPath (Join-Path $release "assets\fonts\$name") -Destination $fonts
}
foreach ($name in @('quiet-library.ogg', 'encaixe.wav', 'sensor.wav')) {
    Copy-Item -LiteralPath (Join-Path $release "assets\audio\$name") -Destination $sounds
}
foreach ($name in @('remover.cmd', 'remover.ps1', 'Instalacao.txt', 'LICENCAS-TERCEIROS.txt', 'cientista.ico')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $payload
}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot '..\README.md') -Destination $payload
@("Versao: $Version", "Commit: $Commit") | Set-Content -LiteralPath (Join-Path $payload 'versao.txt') -Encoding ASCII
Compress-Archive -Path (Join-Path $payload '*') -DestinationPath (Join-Path $output 'jogo.zip') -CompressionLevel Optimal
foreach ($name in @('instalar.cmd', 'instalar.ps1', 'Instalacao.txt')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $output
}

$installer = Join-Path $output 'BancadaDeOtica-Setup-x64.exe'
$directive = Join-Path $output 'BancadaDeOtica.sed'
$sed = @"
[Version]
Class=IEXPRESS
SEDVersion=3
[Options]
PackagePurpose=InstallApp
ShowInstallProgramWindow=1
HideExtractAnimation=1
UseLongFileName=1
InsideCompressed=0
CAB_FixedSize=0
CAB_ResvCodeSigning=0
RebootMode=N
InstallPrompt=%InstallPrompt%
DisplayLicense=%DisplayLicense%
FinishMessage=%FinishMessage%
TargetName=%TargetName%
FriendlyName=%FriendlyName%
AppLaunched=%AppLaunched%
PostInstallCmd=%PostInstallCmd%
AdminQuietInstCmd=%AdminQuietInstCmd%
UserQuietInstCmd=%UserQuietInstCmd%
SourceFiles=SourceFiles
[Strings]
InstallPrompt=
DisplayLicense=
FinishMessage=
TargetName=$installer
FriendlyName=Bancada de Otica $Version
AppLaunched=cmd.exe /d /c .\instalar.cmd
PostInstallCmd=<None>
AdminQuietInstCmd=
UserQuietInstCmd=
FILE0="instalar.cmd"
FILE1="instalar.ps1"
FILE2="jogo.zip"
[SourceFiles]
SourceFiles0=$output\
[SourceFiles0]
%FILE0%=
%FILE1%=
%FILE2%=
"@
[IO.File]::WriteAllText($directive, ($sed -replace '\r?\n', "`r`n") + "`r`n", [Text.Encoding]::ASCII)

$iexpress = Join-Path $env:WINDIR 'System32\iexpress.exe'
$process = Start-Process -FilePath $iexpress -ArgumentList '/N BancadaDeOtica.sed' `
    -WorkingDirectory $output -PassThru -Wait -WindowStyle Hidden
if ($process.ExitCode -ne 0 -or -not (Test-Path -LiteralPath $installer -PathType Leaf)) {
    throw "IExpress falhou, codigo $($process.ExitCode)."
}

# Confira o EXE final: a presenca do ZIP na pasta de trabalho nao prova que foi incorporado.
$verification = (New-Item -ItemType Directory -Path (Join-Path $output 'verificacao')).FullName
try {
    $process = Start-Process -FilePath $installer -ArgumentList "/Q /T:`"$verification`" /C" `
        -WorkingDirectory $verification -PassThru -Wait -WindowStyle Hidden
    if ($process.ExitCode -ne 0) { throw "Falha ao extrair o instalador, codigo $($process.ExitCode)." }
    foreach ($name in @('instalar.cmd', 'instalar.ps1', 'jogo.zip')) {
        $extracted = Join-Path $verification $name
        if (-not (Test-Path -LiteralPath $extracted -PathType Leaf) -or
            (Get-FileHash -LiteralPath $extracted).Hash -ne (Get-FileHash -LiteralPath (Join-Path $output $name)).Hash) {
            throw "Conteudo incorporado ausente ou diferente: $name."
        }
    }
} catch {
    Remove-Item -LiteralPath $installer
    throw
} finally {
    if ([IO.Path]::GetDirectoryName($verification) -eq $output) {
        Remove-Item -LiteralPath $verification -Recurse
    }
}
Get-Item -LiteralPath $installer | Select-Object FullName, Length
Get-FileHash -LiteralPath $installer
