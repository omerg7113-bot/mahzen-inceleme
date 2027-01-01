# Kaset ekranina yalniz Unreal penceresine giden tus mesajlari yollar
Add-Type 'using System;using System.Runtime.InteropServices;public class W{[DllImport("user32.dll")]public static extern bool PostMessage(IntPtr h,uint m,IntPtr w,IntPtr l);}'
$p = Get-Process UnrealEditor | Where-Object { $_.MainWindowHandle -ne 0 } | Select-Object -First 1
"pencere: $($p.Id) $($p.MainWindowTitle)"
foreach ($t in 0x27,0x27,0x0D,0x20,0x25,0x52,0x08,0x23) { [void][W]::PostMessage($p.MainWindowHandle,0x100,[IntPtr]$t,[IntPtr]1); Start-Sleep -Milliseconds 120; [void][W]::PostMessage($p.MainWindowHandle,0x101,[IntPtr]$t,[IntPtr]1); Start-Sleep -Milliseconds 1400 }
