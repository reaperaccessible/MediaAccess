$ErrorActionPreference = 'Stop'
$proj = 'C:\Claude\MediaAccess'
$tmp  = Join-Path $proj 'tmp\cdtest'
New-Item -ItemType Directory -Force $tmp | Out-Null
$nvdaDir = 'C:\Claude\ScreenReaderMonitoring\NVDA'
$ecoute  = Join-Path $nvdaDir 'ecoute.txt'
$temoin  = Join-Path $nvdaDir 'ecoute.on'

Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class K {
  [StructLayout(LayoutKind.Sequential)] public struct KI { public ushort vk; public ushort scan; public uint flags; public uint time; public IntPtr extra; }
  [StructLayout(LayoutKind.Explicit)] public struct IN { [FieldOffset(0)] public uint type; [FieldOffset(8)] public KI ki; [FieldOffset(8)] public long pad1; [FieldOffset(16)] public long pad2; [FieldOffset(24)] public long pad3; [FieldOffset(32)] public long pad4; }
  [DllImport("user32.dll")] public static extern uint SendInput(uint n, IN[] i, int size);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll")] public static extern IntPtr FindWindowW(string c, string t);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr h, uint m, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int c);
  [DllImport("user32.dll")] public static extern uint MapVirtualKeyW(uint code, uint type);
  public static void Key(ushort vk, bool up) {
    bool ext = vk == 0x21 || vk == 0x22 || vk == 0x23 || vk == 0x24 || (vk >= 0x25 && vk <= 0x28) || vk == 0x2D || vk == 0x2E;
    var a = new IN[1]; a[0].type = 1; a[0].ki.vk = vk; a[0].ki.scan = (ushort)MapVirtualKeyW(vk, 0);
    a[0].ki.flags = (up ? 2u : 0u) | (ext ? 1u : 0u);
    LastSent = SendInput(1, a, Marshal.SizeOf(typeof(IN)));
  }
  public static uint LastSent;
  public delegate bool CB(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(CB cb, IntPtr l);
  public static int PostToProcess(uint pid, uint msg, IntPtr w) {
    int n = 0;
    EnumWindows((h, l) => { uint p; GetWindowThreadProcessId(h, out p); if (p == pid) { PostMessageW(h, msg, w, IntPtr.Zero); n++; } return true; }, IntPtr.Zero);
    return n;
  }
  public static uint FgPid() { uint p; GetWindowThreadProcessId(GetForegroundWindow(), out p); return p; }
}
"@

function Log($m) { Write-Output ("[{0:HH:mm:ss}] {1}" -f (Get-Date), $m) }

function Press([uint16[]]$mods, [uint16]$vk, [int]$waitMs, [int]$devPid) {
  if ([K]::FgPid() -ne $devPid) { throw "Premier plan perdu : arret de l'essai" }
  foreach ($m in $mods) { [K]::Key($m, $false) }
  [K]::Key($vk, $false); if ([K]::LastSent -ne 1) { throw "SendInput a echoue" }; [K]::Key($vk, $true)
  [array]::Reverse($mods); foreach ($m in $mods) { [K]::Key($m, $true) }
  Start-Sleep -Milliseconds $waitMs
}

$VK_CTRL = 0x11; $VK_SHIFT = 0x10; $VK_ALT = 0x12
$VK_UP = 0x26; $VK_DOWN = 0x28; $VK_ESC = 0x1B; $VK_END = 0x23

# 1. Sauvegarde des reglages de la copie de dev, volume a 0
Copy-Item "$proj\MediaAccess.ini" "$tmp\MediaAccess.ini.bak" -Force
Copy-Item "$proj\MediaAccess.db"  "$tmp\MediaAccess.db.bak"  -Force
(Get-Content "$proj\MediaAccess.ini" -Encoding UTF8) -replace '^Volume=\d+$', 'Volume=0' |
  Set-Content "$proj\MediaAccess.ini" -Encoding UTF8

# 2. Fermer proprement la copie installee (instance unique)
$installed = Get-Process MediaAccess -ErrorAction SilentlyContinue | Where-Object { $_.Path -like 'C:\Program Files\*' }
$hadInstalled = $true   # Lee's copy was running before the test: always relaunch it
if ($installed) {
  foreach ($ip in $installed) { [void][K]::PostToProcess([uint32]$ip.Id, 0x0111, [IntPtr]102) }   # IDM_FILE_EXIT
  $installed | Wait-Process -Timeout 15
  Log "Copie installee fermee"
}

try {
  # 3. Lancer la copie de dev
  $dev = Start-Process "$proj\MediaAccess.exe" -WorkingDirectory $proj -PassThru
  $w = [IntPtr]::Zero
  for ($i = 0; $i -lt 50 -and $w -eq [IntPtr]::Zero; $i++) { Start-Sleep -Milliseconds 200; $dev.Refresh(); $w = $dev.MainWindowHandle }
  Start-Sleep -Seconds 2
  [void][K]::SetForegroundWindow($w)
  Start-Sleep -Milliseconds 800
  Log "Copie de dev lancee, PID $($dev.Id)"

  # 4. Ecoute de NVDA
  $start = (Get-Item $ecoute).Length
  New-Item -ItemType File $temoin -Force | Out-Null

  Log "Ctrl+Maj+X : ouverture"
  Press @($VK_CTRL, $VK_SHIFT) 0x58 5000 $dev.Id
  Log "Bas"
  Press @() $VK_DOWN 1500 $dev.Id
  Log "Haut"
  Press @() $VK_UP 1500 $dev.Id
  Log "Haut (bord)"
  Press @() $VK_UP 2000 $dev.Id
  Log "Fin"
  Press @() $VK_END 1500 $dev.Id
  Log "Bas (bord)"
  Press @() $VK_DOWN 2000 $dev.Id
  Log "Alt+J : ejecter"
  Press @($VK_ALT) 0x4A 6000 $dev.Id
  Log "Alt+J : refermer"
  Press @($VK_ALT) 0x4A 25000 $dev.Id
  Log "Echap"
  Press @() $VK_ESC 2000 $dev.Id
}
finally {
  if (Test-Path $temoin) { Remove-Item $temoin -Force }
  $bytes = [IO.File]::ReadAllBytes($ecoute)
  $new = [Text.Encoding]::UTF8.GetString($bytes, $start, $bytes.Length - $start)
  Set-Content "$tmp\nvda_dit.txt" $new -Encoding UTF8
  Clear-Content $ecoute
  Log "Ecoute arretee, temoin retire, fichier vide"

  $devNow = Get-Process MediaAccess -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$proj\*" }
  foreach ($d in $devNow) { if ($d.MainWindowHandle -ne [IntPtr]::Zero) { [void][K]::PostMessageW($d.MainWindowHandle, 0x0111, [IntPtr]102, [IntPtr]0) } }
  Get-Process MediaAccess -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$proj\*" } | Wait-Process -Timeout 15
  Copy-Item "$tmp\MediaAccess.ini.bak" "$proj\MediaAccess.ini" -Force
  Copy-Item "$tmp\MediaAccess.db.bak"  "$proj\MediaAccess.db"  -Force
  Log "Copie de dev fermee, reglages remis"
  if ($hadInstalled) {
    Start-Sleep -Seconds 3
    for ($k = 0; $k -lt 3; $k++) {
      Start-Process 'C:\Program Files\MediaAccess\MediaAccess.exe'
      Start-Sleep -Seconds 6
      if (Get-Process MediaAccess -ErrorAction SilentlyContinue | Where-Object { $_.Path -like 'C:\Program Files\*' }) { break }
    }
    if (Get-Process MediaAccess -ErrorAction SilentlyContinue | Where-Object { $_.Path -like 'C:\Program Files\*' }) { Log "Copie installee relancee et verifiee" } else { Log "ECHEC : copie installee pas relancee" }
  }
}
