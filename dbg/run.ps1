Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type @"
using System; using System.Runtime.InteropServices;
public class W { [DllImport("user32.dll")] public static extern IntPtr FindWindow(string c, string t);
[DllImport("user32.dll")] public static extern bool ClientToScreen(IntPtr h, ref P p); [StructLayout(LayoutKind.Sequential)] public struct P { public int X, Y; }
[DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y); [DllImport("user32.dll")] public static extern void mouse_event(uint f, int x, int y, uint d, UIntPtr e);
[DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l); [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int w, int g, uint f); }
"@
function Shot($n) { $b=[System.Windows.Forms.Screen]::PrimaryScreen.Bounds; $i=New-Object System.Drawing.Bitmap $b.Width,$b.Height; $g=[System.Drawing.Graphics]::FromImage($i); $g.CopyFromScreen(0,0,0,0,$i.Size); $i.Save("shots\$n.png")
 $w=New-Object System.Drawing.Bitmap 640,([int](640*$b.Height/$b.Width)); $k=[System.Drawing.Graphics]::FromImage($w); $k.InterpolationMode="HighQualityBicubic"; $k.DrawImage($i,0,0,$w.Width,$w.Height); $m=New-Object System.IO.MemoryStream; $w.Save($m,[System.Drawing.Imaging.ImageFormat]::Jpeg); $t=[Convert]::ToBase64String($m.ToArray()); for($a=0;$a -lt $t.Length;$a+=4000){ Write-Host "IMG $n $($t.Substring($a,[Math]::Min(4000,$t.Length-$a)))" } }
New-Item -ItemType Directory -Force shots | Out-Null
$srv = Start-Process python -ArgumentList "-m","http.server","8099" -PassThru -NoNewWindow -RedirectStandardError shots\server.txt -RedirectStandardOutput shots\srv.txt
$p = Start-Process .\dbg.exe -ArgumentList "http://127.0.0.1:8099","/dbg/login.html" -PassThru -NoNewWindow -RedirectStandardError shots\trace.txt -RedirectStandardOutput shots\out.txt
Start-Sleep 30
$h = [W]::FindWindow("BloodCordWebLogin", "Entrar en Discord - BloodCord")
[void][W]::SetWindowPos($h,[IntPtr](-1),0,0,960,700,0); Start-Sleep 1
function Click($x,$y) { $q=New-Object W+P; $q.X=$x; $q.Y=$y; [void][W]::ClientToScreen($h,[ref]$q); [void][W]::SetCursorPos($q.X,$q.Y); Start-Sleep -Milliseconds 400; [W]::mouse_event(2,0,0,0,[UIntPtr]::Zero); Start-Sleep -Milliseconds 80; [W]::mouse_event(4,0,0,0,[UIntPtr]::Zero); Start-Sleep 1 }
Shot 1-open
Click 100 110; Click 50 195; Click 55 308; Start-Sleep 4; Shot 2-clicked
[void][W]::SetWindowPos($h,[IntPtr](-1),60,30,900,650,0); Start-Sleep 1
Click 100 110; Click 50 195; Start-Sleep 1; Shot 3-moved
[void][W]::PostMessage($h,0x10,[IntPtr]::Zero,[IntPtr]::Zero); Start-Sleep 5
Stop-Process $srv; Get-Content shots\out.txt; Get-Content shots\server.txt; Write-Host "window $h exited $($p.HasExited)"
