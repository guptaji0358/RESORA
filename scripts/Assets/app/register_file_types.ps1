<#
.SYNOPSIS
Registers the .resora file type for the current user (HKCU\Software\Classes), or removes it.

.DESCRIPTION
Writes one versioned ProgID (RESORA.resoraFile.1) with a description, DefaultIcon pointing at
resora-file.ico, and shell\open\command "<exe>" "%1". Extension key .resora points at the ProgID and
lists it under OpenWithProgids. Only keys this script owns are removed; an existing association
that points elsewhere is left alone. Finishes with SHChangeNotify(SHCNE_ASSOCCHANGED) so Explorer
refreshes file icons without a restart. Machine-wide (HKLM) and installer registration are not covered.

.PARAMETER ExePath
Path to ImageResolutionAnalyzer.exe. Default: the newest build under out\build (the run.bat output).

.PARAMETER Unregister
Removes the association instead of creating it.

.EXAMPLE
powershell -ExecutionPolicy Bypass -File scripts\Assets\app\register_file_types.ps1
#>
[CmdletBinding()]
param(
    [string]$ExePath,
    [switch]$Unregister
)

$ErrorActionPreference = 'Stop'
$Ext = '.resora'
$ProgId = 'RESORA.resoraFile.1'
$Description = 'RESORA dashboard'
$IconPath = Join-Path $PSScriptRoot 'resora-file.ico'
$ClassesRoot = 'HKCU:\Software\Classes'

function Send-AssocChanged {
    Add-Type -Namespace Win32 -Name Shell -MemberDefinition @'
[System.Runtime.InteropServices.DllImport("shell32.dll")]
public static extern void SHChangeNotify(int wEventId, uint uFlags, System.IntPtr dwItem1, System.IntPtr dwItem2);
'@
    $SHCNE_ASSOCCHANGED = 0x08000000
    $SHCNF_IDLIST = 0x0000
    [Win32.Shell]::SHChangeNotify($SHCNE_ASSOCCHANGED, $SHCNF_IDLIST, [IntPtr]::Zero, [IntPtr]::Zero)
}

if ($Unregister) {
    $extKey = "$ClassesRoot\$Ext"
    if (Test-Path -LiteralPath $extKey) {
        $current = (Get-Item -LiteralPath $extKey).GetValue('')
        if ($current -eq $ProgId) {
            Remove-Item -LiteralPath $extKey -Recurse -Force
            Write-Output "Removed $extKey"
        } else {
            Write-Output "$extKey points at '$current', not $ProgId; left unchanged."
        }
    }
    $progKey = "$ClassesRoot\$ProgId"
    if (Test-Path -LiteralPath $progKey) {
        Remove-Item -LiteralPath $progKey -Recurse -Force
        Write-Output "Removed $progKey"
    }
    Send-AssocChanged
    return
}

if (-not $ExePath) {
    $ExePath = Get-ChildItem -Path (Join-Path $PSScriptRoot '..\..\..\out\build') -Filter 'ImageResolutionAnalyzer.exe' -Recurse -File -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTime -Descending | Select-Object -First 1 -ExpandProperty FullName
}
if (-not $ExePath -or -not (Test-Path -LiteralPath $ExePath)) {
    throw 'ImageResolutionAnalyzer.exe not found. Build first (run.bat /nolaunch) or pass -ExePath.'
}
if (-not (Test-Path -LiteralPath $IconPath)) {
    throw "Document icon not found: $IconPath (run generate_file_icon.py)."
}
$ExePath = (Resolve-Path -LiteralPath $ExePath).Path
$IconPath = (Resolve-Path -LiteralPath $IconPath).Path

$extKey = "$ClassesRoot\$Ext"
New-Item -Path $extKey -Force | Out-Null
Set-Item -Path $extKey -Value $ProgId
New-Item -Path "$extKey\OpenWithProgids" -Force | Out-Null
New-ItemProperty -Path "$extKey\OpenWithProgids" -Name $ProgId -PropertyType String -Value '' -Force | Out-Null

$progKey = "$ClassesRoot\$ProgId"
New-Item -Path $progKey -Force | Out-Null
Set-Item -Path $progKey -Value $Description
New-Item -Path "$progKey\DefaultIcon" -Force | Out-Null
Set-Item -Path "$progKey\DefaultIcon" -Value "`"$IconPath`",0"
New-Item -Path "$progKey\shell\open\command" -Force | Out-Null
Set-Item -Path "$progKey\shell\open\command" -Value "`"$ExePath`" `"%1`""

Send-AssocChanged
Write-Output "Registered $Ext -> $ProgId"
Write-Output "  exe:  $ExePath"
Write-Output "  icon: $IconPath"
